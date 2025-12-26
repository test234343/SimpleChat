// ============================================================================
// src/main_server.cpp
// Точка входа и асинхронный WebSocket сервер
// ============================================================================

#include "types.h"
#include "chat_service.h"
#include "json_handler.h"
#include "audio_storage.h"
#include "http_audio_api.h"
#include <boost/asio.hpp>
#include <boost/beast/core.hpp>
#include <boost/beast/http.hpp>
#include <boost/beast/websocket.hpp>
#include <nlohmann/json.hpp>
#include <iostream>
#include <memory>
#include <thread>
#include <filesystem>
#include <vector>
#include <atomic>
#include <csignal>
#include <deque>
#include <mutex>
#ifdef _WIN32
#include <windows.h>
#else
#include <signal.h>
#endif

namespace beast = boost::beast;
namespace http = beast::http;
namespace websocket = beast::websocket;
namespace net = boost::asio;
using tcp = boost::asio::ip::tcp;
using json = nlohmann::json;

// ============================================================================
// WebSocket Session
// ============================================================================

class WebSocketSession : public std::enable_shared_from_this<WebSocketSession> {
    websocket::stream<beast::tcp_stream> ws_;
    beast::flat_buffer buffer_;
    http::request<http::string_body> request_;
    ChatService& service_;
    std::string currentUserId_;
    int subscriptionId_ = -1;
    
    // Write queue for synchronization
    std::deque<std::string> writeQueue_;
    std::atomic<bool> writeInProgress_;
    std::mutex writeMutex_;

public:
    WebSocketSession(tcp::socket&& socket, ChatService& service)
        : ws_(std::move(socket)), service_(service), writeInProgress_(false) {}

    ~WebSocketSession() {
        if (subscriptionId_ != -1) {
            service_.unsubscribe(subscriptionId_);
        }
        // Mark user as offline when session ends
        if (!currentUserId_.empty()) {
            service_.setUserOffline(currentUserId_);
        }
    }

    void run() {
        net::dispatch(ws_.get_executor(),
                      beast::bind_front_handler(&WebSocketSession::on_run, shared_from_this()));
    }

    void on_run() {
        ws_.set_option(websocket::stream_base::timeout::suggested(beast::role_type::server));
        ws_.set_option(websocket::stream_base::decorator(
            [](websocket::response_type& res) {
                res.set(http::field::server, std::string(BOOST_BEAST_VERSION_STRING) + " websocket-chat-server");
            }));

        http::async_read(ws_.next_layer(), buffer_, request_,
            beast::bind_front_handler(&WebSocketSession::on_accept, shared_from_this()));
    }

    void on_accept(beast::error_code ec, std::size_t bytes_transferred) {
        boost::ignore_unused(bytes_transferred);

        if (ec) {
            std::cerr << "Accept error: " << ec.message() << std::endl;
            return;
        }

        // This is where you would normally check the request, e.g., for authentication

        ws_.async_accept(request_,
            beast::bind_front_handler(&WebSocketSession::on_handshake, shared_from_this()));
    }

    void on_handshake(beast::error_code ec) {
        if (ec) {
            std::cerr << "Handshake error: " << ec.message() << std::endl;
            return;
        }

        // Subscribe to chat service events
        subscriptionId_ = service_.subscribe([self = shared_from_this()](const Event& event) {
            self->sendEvent(event);
        });

        do_read();
    }

    void do_read() {
        ws_.async_read(buffer_,
            beast::bind_front_handler(&WebSocketSession::on_read, shared_from_this()));
    }

    void on_read(beast::error_code ec, std::size_t bytes_transferred) {
        boost::ignore_unused(bytes_transferred);

        if (ec == websocket::error::closed) {
            std::cout << "[WebSocketSession] Connection closed normally" << std::endl;
            return;
        }

        if (ec) {
            // EOF может быть нормальным закрытием клиентом
            if (ec == net::error::eof) {
                std::cout << "[WebSocketSession] Client closed connection (EOF)" << std::endl;
                return;
            }
            std::cerr << "[WebSocketSession] Read error: " << ec.message() << " (code: " << ec.value() << ")" << std::endl;
            return;
        }

        handleMessage(beast::buffers_to_string(buffer_.data()));
        buffer_.consume(buffer_.size());
        do_read();
    }

    void sendEvent(const Event& event) {
        json eventJson = JsonHandler::eventToJson(event);
        std::string eventString = eventJson.dump();

        auto self = shared_from_this();
        net::post(ws_.get_executor(), [self, eventString]() {
            self->write(eventString);
        });
    }

    void write(const std::string& message) {
        if (!ws_.is_open()) {
            return;
        }
        
        bool shouldStartWrite = false;
        {
            std::lock_guard<std::mutex> lock(writeMutex_);
            writeQueue_.push_back(message);
            // Запускаем запись только если она еще не идет
            if (!writeInProgress_) {
                writeInProgress_ = true;
                shouldStartWrite = true;
            }
        }
        
        if (shouldStartWrite) {
            do_write();
        }
    }

    void do_write() {
        if (!ws_.is_open()) {
            std::lock_guard<std::mutex> lock(writeMutex_);
            writeQueue_.clear();
            writeInProgress_ = false;
            return;
        }
        
        {
            std::lock_guard<std::mutex> lock(writeMutex_);
            if (writeQueue_.empty()) {
                writeInProgress_ = false;
                return;
            }
        }
        
        // IMPORTANT: Use the string directly from the queue - do NOT copy to local variable!
        // The buffer must remain valid until async_write completes.
        // We pop from queue in on_write() after the write is done.
        ws_.async_write(net::buffer(writeQueue_.front()),
            beast::bind_front_handler(&WebSocketSession::on_write, shared_from_this()));
    }

    void on_write(beast::error_code ec, std::size_t bytes_transferred) {
        boost::ignore_unused(bytes_transferred);
        if (ec) {
            std::cerr << "[WebSocketSession] Write error: " << ec.message() << std::endl;
            std::lock_guard<std::mutex> lock(writeMutex_);
            writeQueue_.clear();
            writeInProgress_ = false;
            return;
        }

        bool hasMore = false;
        {
            std::lock_guard<std::mutex> lock(writeMutex_);
            // Pop the message we just finished writing
            if (!writeQueue_.empty()) {
                writeQueue_.pop_front();
            }
            hasMore = !writeQueue_.empty();
            if (!hasMore) {
                writeInProgress_ = false;
            }
        }
        
        // Продолжаем запись, если есть еще сообщения
        if (hasMore && ws_.is_open()) {
            do_write();
        }
    }

    void handleMessage(const std::string& rawMessage) {
        try {
            auto msg = json::parse(rawMessage);
            std::string type = msg.value("type", "");
            std::string requestId = msg.value("requestId", "");
            std::cout << "[WebSocketSession] Received message type: " << type;
            if (!requestId.empty()) {
                std::cout << ", requestId: " << requestId;
            }
            std::cout << std::endl;

            if (type == "AUTH") {
                handleAuth(msg);
            } else if (type == "REGISTER") {
                handleRegister(msg);
            } else if (type == "SEND_MESSAGE") {
                handleSendMessage(msg);
            } else if (type == "GET_CHATS") {
                handleGetChats(msg);
            } else if (type == "TYPING") {
                handleTyping(msg);
            } else if (type == "GET_MESSAGES") {
                handleGetMessages(msg);
            } else if (type == "CREATE_CHAT") {
                handleCreateChat(msg);
            } else if (type == "GET_ALL_USERS") {
                handleGetAllUsers(msg);
            } else if (type == "SEARCH_USERS") {
                handleSearchUsers(msg);
            } else if (type == "EDIT_MESSAGE") {
                handleEditMessage(msg);
            } else if (type == "DELETE_MESSAGE") {
                handleDeleteMessage(msg);
            } else if (type == "ADD_CHAT_PARTICIPANT") {
                handleAddChatParticipant(msg);
            } else if (type == "REMOVE_CHAT_PARTICIPANT") {
                handleRemoveChatParticipant(msg);
            } else {
                json error = JsonHandler::buildErrorResponse("Unknown message type");
                addRequestId(error, msg);
                write(error.dump());
            }
        } catch (const json::exception& e) {
            std::cerr << "[WebSocketSession] JSON error: " << e.what() << std::endl;
            json error = JsonHandler::buildErrorResponse(std::string("JSON parse error: ") + e.what());
            // Try to extract requestId from raw message
            try {
                auto msg = json::parse(rawMessage);
                addRequestId(error, msg);
            } catch (...) {
                // If parsing fails, just send error without requestId
            }
            write(error.dump());
        } catch (const std::exception& e) {
            std::cerr << "[WebSocketSession] Error: " << e.what() << std::endl;
            json error = JsonHandler::buildErrorResponse(e.what());
            // Try to extract requestId from raw message
            try {
                auto msg = json::parse(rawMessage);
                addRequestId(error, msg);
            } catch (...) {
                // If parsing fails, just send error without requestId
            }
            write(error.dump());
        }
    }

    void addRequestId(json& response, const json& request) {
        if (request.contains("requestId")) {
            response["requestId"] = request["requestId"];
        }
    }

    void handleAuth(const json& msg) {
        try {
            std::string username = msg.at("username");
            std::string password = msg.at("password");

            User user = service_.authenticate(username, password);
            currentUserId_ = user.id;

            // Update subscription with user ID BEFORE sending response
            // This ensures events are filtered correctly
            if (subscriptionId_ != -1) {
                service_.setSubscriptionUser(subscriptionId_, currentUserId_);
            }

            json response = JsonHandler::buildResponse("success", {
                {"type", "AUTH"},
                {"user", JsonHandler::userToJson(user)}
            });
            addRequestId(response, msg);
            std::cout << "[WebSocketSession] Sending AUTH response with requestId: " << response.value("requestId", "none") << std::endl;
            write(response.dump());

            // Mark user as online AFTER sending response
            // This prevents race condition where USER_ONLINE event might be sent before AUTH response
            service_.setUserOnline(currentUserId_);
        } catch (const std::exception& e) {
            json error = JsonHandler::buildErrorResponse(e.what());
            addRequestId(error, msg);
            write(error.dump());
        }
    }

    void handleRegister(const json& msg) {
        try {
            std::string username = msg.at("username");
            std::string password = msg.at("password");

            User user = service_.registerUser(username, password);
            currentUserId_ = user.id;

            // Update subscription with user ID BEFORE sending response
            if (subscriptionId_ != -1) {
                service_.setSubscriptionUser(subscriptionId_, currentUserId_);
            }

            json response = JsonHandler::buildResponse("success", {
                {"type", "REGISTER"},
                {"user", JsonHandler::userToJson(user)}
            });
            addRequestId(response, msg);
            std::cout << "[WebSocketSession] Sending REGISTER response with requestId: " << response.value("requestId", "none") << std::endl;
            write(response.dump());

            // Mark user as online AFTER sending response
            // This prevents race condition where USER_ONLINE event might be sent before REGISTER response
            service_.setUserOnline(currentUserId_);
        } catch (const std::exception& e) {
            json error = JsonHandler::buildErrorResponse(e.what());
            addRequestId(error, msg);
            write(error.dump());
        }
    }

    void handleSendMessage(const json& msg) {
        try {
            std::string chatId = msg.at("chatId");
            std::string text = msg.value("text", "");

            Message message;
            message.id = Utils::generateUUID();
            message.senderId = currentUserId_;
            message.text = text;
            message.timestamp = Utils::getCurrentTimestamp();

            // Handle voiceData if present
            if (msg.contains("voiceData") && !msg.at("voiceData").is_null()) {
                auto voiceJson = msg.at("voiceData");
                VoiceMetadata voice;
                voice.fileId = voiceJson.value("fileId", "");
                voice.durationSecs = voiceJson.value("durationSecs", 0);
                voice.mimeType = voiceJson.value("mimeType", "audio/wav");
                voice.url = voiceJson.value("url", "");
                
                if (voice.isValid()) {
                    message.voiceData = voice;
                    std::cout << "[WebSocketSession] Voice message: fileId=" << voice.fileId 
                              << ", duration=" << voice.durationSecs << "s" << std::endl;
                }
            }

            // Handle reply if present
            if (msg.contains("replyToId") && !msg.at("replyToId").is_null()) {
                std::string replyToId = msg.at("replyToId");
                // Get the original message to create reply context
                auto allMessages = getMessagesForChat(chatId);
                for (const auto& m : allMessages) {
                    if (m.id == replyToId) {
                        ReplyContext reply;
                        reply.id = m.id;
                        reply.text = m.text;
                        reply.senderName = m.senderId == currentUserId_ ? "You" : "Unknown";
                        // Try to get sender name
                        try {
                            auto sender = service_.getUserById(m.senderId);
                            reply.senderName = sender.name;
                        } catch (...) {}
                        message.replyTo = reply;
                        break;
                    }
                }
            }

            service_.sendMessage(chatId, message);

            json response = JsonHandler::buildResponse("success", {
                {"type", "MESSAGE_SENT"},
                {"messageId", message.id}
            });
            addRequestId(response, msg);
            write(response.dump());
        } catch (const std::exception& e) {
            json error = JsonHandler::buildErrorResponse(e.what());
            addRequestId(error, msg);
            write(error.dump());
        }
    }

    void handleGetChats(const json& msg) {
        try {
            auto chats = service_.getChats(currentUserId_);

            json chatList = json::array();
            for (const auto& chat : chats) {
                // Отправляем полную информацию о чате, включая участников
                json chatJson = JsonHandler::chatToJson(chat);
                chatList.push_back(chatJson);
            }

            json response = JsonHandler::buildResponse("success", {
                {"type", "CHATS_LIST"},
                {"chats", chatList}
            });
            addRequestId(response, msg);
            write(response.dump());
        } catch (const std::exception& e) {
            json error = JsonHandler::buildErrorResponse(e.what());
            addRequestId(error, msg);
            write(error.dump());
        }
    }

    void handleTyping(const json& msg) {
        try {
            std::string chatId = msg.at("chatId");
            bool isTyping = msg.at("isTyping");

            service_.sendTyping(chatId, currentUserId_, isTyping);

            json response = JsonHandler::buildResponse("success", {
                {"type", "TYPING"}
            });
            addRequestId(response, msg);
            write(response.dump());
        } catch (const std::exception& e) {
            json error = JsonHandler::buildErrorResponse(e.what());
            addRequestId(error, msg);
            write(error.dump());
        }
    }

    void handleGetMessages(const json& msg) {
        try {
            std::string chatId = msg.at("chatId");
            size_t limit = msg.value("limit", 50);
            size_t offset = msg.value("offset", 0);

            auto messages = service_.getMessages(chatId, limit, offset);
            json msgsJson = json::array();
            for (const auto& m : messages) {
                msgsJson.push_back(JsonHandler::messageToJson(m));
            }

            json response = JsonHandler::buildResponse("success", {
                {"type", "MESSAGES_LIST"},
                {"chatId", chatId},
                {"messages", msgsJson}
            });
            addRequestId(response, msg);
            write(response.dump());
        } catch (const std::exception& e) {
            json error = JsonHandler::buildErrorResponse(e.what());
            addRequestId(error, msg);
            write(error.dump());
        }
    }

    void handleCreateChat(const json& msg) {
        try {
            std::cout << "[WebSocketSession] handleCreateChat: parsing chat from JSON" << std::endl;
            Chat chat = JsonHandler::jsonToChat(msg.at("chat"));
            std::cout << "[WebSocketSession] handleCreateChat: chat parsed, type=" 
                      << (chat.type == ChatType::DIRECT ? "DIRECT" : "GROUP")
                      << ", participants=" << chat.participants.size() << std::endl;
            
            // Ensure creator is participant
            bool creatorFound = false;
            for(const auto& p : chat.participants) {
                if (p.id == currentUserId_) {
                    creatorFound = true;
                    break;
                }
            }
            if (!creatorFound) {
                std::cout << "[WebSocketSession] handleCreateChat: adding creator as participant" << std::endl;
                 User me = service_.getUserById(currentUserId_);
                 chat.participants.push_back(me);
            }

            // Для DIRECT чатов устанавливаем имя как имя собеседника, если имя не задано
            if (chat.type == ChatType::DIRECT && chat.name.empty() && chat.participants.size() >= 2) {
                // Находим имя собеседника (не текущего пользователя)
                for (const auto& p : chat.participants) {
                    if (p.id != currentUserId_) {
                        chat.name = p.name;
                        std::cout << "[WebSocketSession] handleCreateChat: set DIRECT chat name to: " << chat.name << std::endl;
                        break;
                    }
                }
            }

            std::cout << "[WebSocketSession] handleCreateChat: calling service_.createChat" << std::endl;
            Chat created = service_.createChat(chat);
            std::cout << "[WebSocketSession] handleCreateChat: chat created, id=" << created.id << std::endl;

            std::cout << "[WebSocketSession] handleCreateChat: serializing response" << std::endl;
            json response = JsonHandler::buildResponse("success", {
                {"type", "CHAT_CREATED"},
                {"chat", JsonHandler::chatToJson(created)}
            });
            addRequestId(response, msg);
            std::cout << "[WebSocketSession] handleCreateChat: sending response" << std::endl;
            write(response.dump());
            std::cout << "[WebSocketSession] handleCreateChat: response sent" << std::endl;
        } catch (const std::exception& e) {
            std::cerr << "[WebSocketSession] handleCreateChat ERROR: " << e.what() << std::endl;
            json error = JsonHandler::buildErrorResponse(e.what());
            addRequestId(error, msg);
            write(error.dump());
        }
    }

    void handleGetAllUsers(const json& msg) {
        try {
            bool excludeSelf = msg.value("excludeSelf", false);
            std::string excludeId = excludeSelf ? currentUserId_ : "";
            auto users = service_.getAllUsers(excludeId);

            json usersJson = json::array();
            for (const auto& u : users) {
                usersJson.push_back(JsonHandler::userToJson(u, false));
            }

            json response = JsonHandler::buildResponse("success", {
                {"type", "USERS_LIST"},
                {"users", usersJson}
            });
            addRequestId(response, msg);
            write(response.dump());
        } catch (const std::exception& e) {
            json error = JsonHandler::buildErrorResponse(e.what());
            addRequestId(error, msg);
            write(error.dump());
        }
    }

    void handleSearchUsers(const json& msg) {
        try {
            std::string query = msg.value("query", "");
            auto users = service_.searchUsers(query);

            json usersJson = json::array();
            for (const auto& u : users) {
                // Don't show current user in search results?
                // Or maybe the client filters it.
                // Let's filter it out if it is the current user.
                if (u.id != currentUserId_) {
                    usersJson.push_back(JsonHandler::userToJson(u, false));
                }
            }

            json response = JsonHandler::buildResponse("success", {
                {"type", "SEARCH_RESULTS"},
                {"users", usersJson}
            });
            addRequestId(response, msg);
            write(response.dump());
        } catch (const std::exception& e) {
            json error = JsonHandler::buildErrorResponse(e.what());
            addRequestId(error, msg);
            write(error.dump());
        }
    }

    void handleEditMessage(const json& msg) {
        try {
            std::string messageId = msg.at("messageId");
            std::string newText = msg.at("newText");

            service_.editMessage(messageId, newText);

            json response = JsonHandler::buildResponse("success", {
                {"type", "MESSAGE_EDITED"},
                {"messageId", messageId}
            });
            addRequestId(response, msg);
            write(response.dump());
        } catch (const std::exception& e) {
            json error = JsonHandler::buildErrorResponse(e.what());
            addRequestId(error, msg);
            write(error.dump());
        }
    }

    void handleDeleteMessage(const json& msg) {
        try {
            std::string messageId = msg.at("messageId");

            service_.deleteMessage(messageId);

            json response = JsonHandler::buildResponse("success", {
                {"type", "MESSAGE_DELETED"},
                {"messageId", messageId}
            });
            addRequestId(response, msg);
            write(response.dump());
        } catch (const std::exception& e) {
            json error = JsonHandler::buildErrorResponse(e.what());
            addRequestId(error, msg);
            write(error.dump());
        }
    }

    void handleAddChatParticipant(const json& msg) {
        try {
            std::string chatId = msg.at("chatId");
            std::string userId = msg.at("userId");

            service_.addChatParticipant(chatId, userId);

            json response = JsonHandler::buildResponse("success", {
                {"type", "PARTICIPANT_ADDED"},
                {"chatId", chatId},
                {"userId", userId}
            });
            addRequestId(response, msg);
            write(response.dump());
        } catch (const std::exception& e) {
            json error = JsonHandler::buildErrorResponse(e.what());
            addRequestId(error, msg);
            write(error.dump());
        }
    }

    void handleRemoveChatParticipant(const json& msg) {
        try {
            std::string chatId = msg.at("chatId");
            std::string userId = msg.at("userId");

            service_.removeChatParticipant(chatId, userId);

            json response = JsonHandler::buildResponse("success", {
                {"type", "PARTICIPANT_REMOVED"},
                {"chatId", chatId},
                {"userId", userId}
            });
            addRequestId(response, msg);
            write(response.dump());
        } catch (const std::exception& e) {
            json error = JsonHandler::buildErrorResponse(e.what());
            addRequestId(error, msg);
            write(error.dump());
        }
    }

private:
    std::vector<Message> getMessagesForChat(const std::string& chatId) {
        return service_.getMessages(chatId, 1000, 0);
    }
};

// ============================================================================
// HTTP Listener
// ============================================================================

class HttpListener : public std::enable_shared_from_this<HttpListener> {
    net::io_context& ioc_;
    tcp::acceptor acceptor_;
    ChatService& service_;

public:
    HttpListener(net::io_context& ioc, tcp::endpoint endpoint, ChatService& service)
        : ioc_(ioc), acceptor_(ioc), service_(service) {
        beast::error_code ec;

        acceptor_.open(endpoint.protocol(), ec);
        if (ec) {
            std::cerr << "Open error: " << ec.message() << std::endl;
            return;
        }

        acceptor_.set_option(net::socket_base::reuse_address(true), ec);
        if (ec) {
            std::cerr << "Set option error: " << ec.message() << std::endl;
            return;
        }

        acceptor_.bind(endpoint, ec);
        if (ec) {
            std::cerr << "Bind error: " << ec.message() << std::endl;
            return;
        }

        acceptor_.listen(net::socket_base::max_listen_connections, ec);
        if (ec) {
            std::cerr << "Listen error: " << ec.message() << std::endl;
            return;
        }
    }

    void run() {
        do_accept();
    }

private:
    void do_accept() {
        acceptor_.async_accept(
            net::make_strand(ioc_),
            beast::bind_front_handler(&HttpListener::on_accept, shared_from_this()));
    }

    void on_accept(beast::error_code ec, tcp::socket socket) {
        if (ec) {
            std::cerr << "Accept error: " << ec.message() << std::endl;
        } else {
            std::make_shared<WebSocketSession>(std::move(socket), service_)->run();
        }
        do_accept();
    }
};

// ============================================================================
// MAIN FUNCTION
// ============================================================================

// Глобальный флаг для корректного завершения
std::atomic<bool> g_shutdown_requested{false};
net::io_context* g_ioc_ptr = nullptr;

#ifdef _WIN32
BOOL WINAPI ConsoleHandler(DWORD dwType) {
    if (dwType == CTRL_C_EVENT || dwType == CTRL_CLOSE_EVENT) {
        std::cout << "\n[Main] Shutdown signal received, stopping server..." << std::endl;
        g_shutdown_requested = true;
        if (g_ioc_ptr) {
            g_ioc_ptr->stop();
        }
        return TRUE;
    }
    return FALSE;
}
#else
void signalHandler(int signal) {
    if (signal == SIGINT || signal == SIGTERM) {
        std::cout << "\n[Main] Shutdown signal received, stopping server..." << std::endl;
        g_shutdown_requested = true;
        if (g_ioc_ptr) {
            g_ioc_ptr->stop();
        }
    }
}
#endif

int main([[maybe_unused]] int argc, [[maybe_unused]] char* argv[]) {

    try {
        auto const address = net::ip::make_address("0.0.0.0");
        auto const wsPort = static_cast<unsigned short>(8080);
        auto const httpPort = static_cast<unsigned short>(8081);  // HTTP API port
        auto const threads = 4;

        std::cout << std::endl;
        std::cout << "╔═════════════════════════════════════════╗" << std::endl;
        std::cout << "║   Multi-User Chat Server (WebSocket)    ║" << std::endl;
        std::cout << "╚═════════════════════════════════════════╝" << std::endl;
        std::cout << std::endl;

        std::string dbPath = "data/chat.db";
        std::string dbDir = "data";
        std::string audioDir = "data/audio";
        
        if (!std::filesystem::exists(dbDir)) {
            std::filesystem::create_directory(dbDir);
            std::cout << "[Main] Created directory: " << dbDir << std::endl;
        }
        
        if (!std::filesystem::exists(audioDir)) {
            std::filesystem::create_directories(audioDir);
            std::cout << "[Main] Created directory: " << audioDir << std::endl;
        }

        std::cout << "[Main] Initializing ChatService..." << std::endl;
        ChatService chatService(dbPath);
        std::cout << "[Main] ChatService initialized" << std::endl;
        
        std::cout << "[Main] Initializing AudioStorage..." << std::endl;
        AudioStorage audioStorage(audioDir);
        std::cout << "[Main] AudioStorage initialized" << std::endl;

        net::io_context ioc{threads};
        g_ioc_ptr = &ioc;

        // Установка обработчиков сигналов для корректного завершения
#ifdef _WIN32
        SetConsoleCtrlHandler(ConsoleHandler, TRUE);
#else
        signal(SIGINT, signalHandler);
        signal(SIGTERM, signalHandler);
#endif

        // WebSocket server
        std::make_shared<HttpListener>(ioc, tcp::endpoint{address, wsPort}, chatService)->run();
        
        // HTTP Audio API server
        std::make_shared<HttpApiListener>(ioc, tcp::endpoint{address, httpPort}, audioStorage, chatService)->run();

        std::cout << "[Main] Server started successfully" << std::endl;
        std::cout << "[Main] WebSocket listening on " << address << ":" << wsPort << std::endl;
        std::cout << "[Main] HTTP API listening on " << address << ":" << httpPort << std::endl;
        std::cout << "[Main] Press Ctrl+C to shutdown" << std::endl;
        std::cout << std::endl;

        std::vector<std::thread> v;
        v.reserve(threads - 1);
        for(auto i = threads - 1; i > 0; --i) {
            v.emplace_back([&ioc] { 
                try {
                    ioc.run();
                } catch (const std::exception& e) {
                    std::cerr << "[Thread] Error: " << e.what() << std::endl;
                }
            });
        }
        
        // Запускаем основной поток
        try {
            ioc.run();
        } catch (const std::exception& e) {
            std::cerr << "[Main] IO context error: " << e.what() << std::endl;
        }

        // Корректное завершение: останавливаем io_context и ждем завершения потоков
        std::cout << "[Main] Stopping server..." << std::endl;
        ioc.stop();
        chatService.stop();

        // Ждем завершения всех потоков
        for (auto& t : v) {
            if (t.joinable()) {
                t.join();
            }
        }

        std::cout << "[Main] Server stopped successfully" << std::endl;

    } catch (std::exception& e) {
        std::cerr << "[Error] " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}