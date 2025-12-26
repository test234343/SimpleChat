// ============================================================================
// src/chat_client.cpp
// Реализация SDK клиента для подключения к серверу по WebSocket
// ============================================================================

#include "chat_client.h"
#include "json_handler.h"
#include <boost/beast/core.hpp>
#include <boost/beast/websocket.hpp>
#include <iostream>
#include <thread>
#include <chrono>

namespace beast = boost::beast;
namespace http = beast::http;
namespace websocket = beast::websocket;
namespace net = boost::asio;
using tcp = boost::asio::ip::tcp;

ChatClient::ChatClient(const std::string& host, uint16_t port)
    : host_(host), port_(std::to_string(port)), work_guard_(nullptr), connected_(false), nextSubscriptionId_(0), writeInProgress_(false) {}

ChatClient::~ChatClient() {
    disconnect();
}

bool ChatClient::connect() {
    try {
        // Resolve and connect synchronously for simplicity of startup
        tcp::resolver resolver(io_context_);
        auto const results = resolver.resolve(host_, port_);

        ws_ = std::make_unique<websocket::stream<beast::tcp_stream>>(io_context_);
        boost::beast::get_lowest_layer(*ws_).connect(results);

        ws_->set_option(websocket::stream_base::decorator(
            [](websocket::request_type& req) {
                req.set(http::field::user_agent,
                    std::string(BOOST_BEAST_VERSION_STRING) +
                        " websocket-client-async");
            }));

        ws_->handshake(host_, "/");
        
        connected_ = true;
        writeInProgress_ = false;

        // Create work guard to keep io_context running
        work_guard_ = std::make_unique<boost::asio::executor_work_guard<boost::asio::io_context::executor_type>>(
            boost::asio::make_work_guard(io_context_));

        // Run the I/O service in a separate thread FIRST
        // This ensures io_context is running before we start operations
        iocThread_ = std::thread([this] {
            io_context_.run();
        });
        
        // Небольшая задержка, чтобы поток io_context запустился и WebSocket полностью инициализировался
        std::this_thread::sleep_for(std::chrono::milliseconds(100));

        // Start async read loop AFTER io_context is running
        // Используем post для гарантии, что операция выполнится в правильном контексте
        net::post(io_context_, [this]() {
            if (connected_ && ws_ && ws_->is_open()) {
                doRead();
            }
        });

        return true;
    } catch (const boost::system::system_error& e) {
        // Улучшенная обработка системных ошибок
        std::string errorMsg;
        if (e.code() == boost::asio::error::connection_refused) {
            errorMsg = "Connection refused - server is not running or not accessible";
        } else if (e.code() == boost::asio::error::timed_out) {
            errorMsg = "Connection timed out";
        } else if (e.code() == boost::asio::error::host_unreachable) {
            errorMsg = "Host unreachable";
        } else {
            errorMsg = "Connection error (code: " + std::to_string(e.code().value()) + ")";
        }
        std::cerr << "[ChatClient] " << errorMsg << std::endl;
        connected_ = false;
        return false;
    } catch (const std::exception& e) {
        std::cerr << "[ChatClient] Connection error: " << e.what() << std::endl;
        connected_ = false;
        return false;
    }
}

void ChatClient::disconnect() {
    if (connected_) {
        connected_ = false;
        
        // Очищаем очередь записи
        {
            std::lock_guard<std::mutex> lock(writeMutex_);
            writeQueue_.clear();
            writeInProgress_ = false;
        }
        
        // Post a close operation to the io_context
        net::post(io_context_, [this]() {
            if (ws_ && ws_->is_open()) {
                ws_->async_close(websocket::close_code::normal,
                    [](beast::error_code /*ec*/) {});
            }
        });
    }

    // Release work guard to allow io_context to stop
    work_guard_.reset();

    if (iocThread_.joinable()) {
        iocThread_.join();
    }
    
    // Reset io_context for next connection
    io_context_.restart();
}

// ============================================================================
// ASYNC I/O
// ============================================================================

void ChatClient::doRead() {
    // Проверяем состояние перед чтением
    if (!ws_ || !connected_) {
        std::cerr << "[ChatClient] doRead() called but not ready (ws_=" << (ws_ ? "ok" : "null") 
                  << ", connected_=" << connected_ << ")" << std::endl;
        return;
    }
    
    // Дополнительная проверка, что WebSocket открыт
    // Используем try-catch для безопасности
    try {
        if (ws_->is_open()) {
            std::cout << "[ChatClient] Starting async read..." << std::endl;
    ws_->async_read(buffer_,
        beast::bind_front_handler(&ChatClient::onRead, this));
        } else {
            std::cerr << "[ChatClient] doRead() called but WebSocket is not open" << std::endl;
            connected_ = false;
        }
    } catch (const std::exception& e) {
        std::cerr << "[ChatClient] Error in doRead: " << e.what() << std::endl;
        connected_ = false;
    }
}

void ChatClient::onRead(beast::error_code ec, std::size_t bytes_transferred) {
    boost::ignore_unused(bytes_transferred);

    if (ec) {
        // Не выводим ошибку для нормального закрытия соединения
        if (ec == websocket::error::closed) {
            connected_ = false;
            return;
        }
        
        // EOF может быть нормальным закрытием соединения, не всегда ошибка
        if (ec == net::error::eof) {
            // Проверяем, действительно ли соединение закрыто
            if (!ws_ || !ws_->is_open()) {
                // Соединение закрыто нормально
                connected_ = false;
                std::cout << "[ChatClient] Connection closed normally (EOF)" << std::endl;
                return;
            }
            // Если соединение еще открыто, это странно - возможно, это ложный EOF
            // Продолжаем чтение, но логируем для отладки
            std::cerr << "[ChatClient] Warning: EOF received but connection still open, continuing..." << std::endl;
            // Продолжаем чтение
            if (connected_ && ws_ && ws_->is_open()) {
                doRead();
            }
            return;
        }
        
        // Выводим понятное сообщение об ошибке
        std::string errorMsg;
        if (ec == net::error::operation_aborted || ec == net::error::connection_aborted) {
            errorMsg = "Connection was aborted";
        } else if (ec == net::error::connection_reset) {
            errorMsg = "Connection was reset by peer";
        } else if (ec == net::error::broken_pipe) {
            errorMsg = "Connection broken";
        } else if (ec == net::error::timed_out) {
            errorMsg = "Connection timed out";
        } else {
            // Пытаемся вывести код ошибки и категорию
            errorMsg = "Read error (code: " + std::to_string(ec.value()) + 
                      ", category: " + ec.category().name() + ")";
        }
        std::cerr << "[ChatClient] " << errorMsg << std::endl;
        connected_ = false;
        // Reconnection will be handled by MainWindow's timer
        return;
    }

    // Проверяем, что соединение все еще активно перед обработкой сообщения
    if (!connected_ || !ws_ || !ws_->is_open()) {
        connected_ = false;
        return;
    }

    try {
    std::string message = beast::buffers_to_string(buffer_.data());
    buffer_.consume(buffer_.size());
    
        std::cout << "[ChatClient] Received message: " << message.substr(0, 200) << std::endl;
    handleMessage(message);

        // Проверяем состояние перед следующим чтением
        if (connected_ && ws_ && ws_->is_open()) {
            std::cout << "[ChatClient] Continuing read after message processing" << std::endl;
            doRead();
        } else {
            std::cerr << "[ChatClient] Not continuing read - connection not ready" << std::endl;
        }
    } catch (const std::exception& e) {
        std::cerr << "[ChatClient] Error processing message: " << e.what() << std::endl;
        // Продолжаем чтение даже при ошибке обработки сообщения
        if (connected_ && ws_ && ws_->is_open()) {
            std::cout << "[ChatClient] Continuing read after error" << std::endl;
        doRead();
        }
    }
}

void ChatClient::write(const std::string& message) {
    if (!connected_ || !ws_) {
        std::cerr << "[ChatClient] write() called but not connected or ws_ is null" << std::endl;
        return;
    }
    
    // Проверяем, что io_context_ работает, и перезапускаем если нужно
    if (io_context_.stopped()) {
        std::cerr << "[ChatClient] io_context_ is stopped, restarting..." << std::endl;
        io_context_.restart();
        // Recreate work guard
        if (!work_guard_) {
            work_guard_ = std::make_unique<boost::asio::executor_work_guard<boost::asio::io_context::executor_type>>(
                boost::asio::make_work_guard(io_context_));
        }
        // Restart the thread if it's not running
        if (!iocThread_.joinable()) {
            iocThread_ = std::thread([this] {
                io_context_.run();
            });
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
    }
    
    net::post(io_context_, [this, message]() {
        // Проверяем состояние соединения перед записью
        if (!connected_ || !ws_ || !ws_->is_open()) {
            std::cerr << "[ChatClient] write() lambda: connection not ready" << std::endl;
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
            std::cout << "[ChatClient] Starting write operation" << std::endl;
            doWrite();
        } else {
            std::cout << "[ChatClient] Write queued, waiting for current write to complete" << std::endl;
        }
    });
}

void ChatClient::doWrite() {
    // Дополнительная проверка перед записью
    if (!ws_ || !ws_->is_open() || !connected_) {
        std::lock_guard<std::mutex> lock(writeMutex_);
        writeQueue_.clear();
        writeInProgress_ = false;
        return;
    }
    
    std::string messageToWrite;
    {
        std::lock_guard<std::mutex> lock(writeMutex_);
        if (writeQueue_.empty()) {
            writeInProgress_ = false;
            return;
        }
        messageToWrite = writeQueue_.front();
    }
    
    // Выполняем запись только если WebSocket открыт
    if (ws_->is_open()) {
        ws_->async_write(net::buffer(messageToWrite),
        beast::bind_front_handler(&ChatClient::onWrite, this));
    } else {
        std::lock_guard<std::mutex> lock(writeMutex_);
        writeQueue_.clear();
        writeInProgress_ = false;
        connected_ = false;
    }
}

void ChatClient::onWrite(beast::error_code ec, std::size_t bytes_transferred) {
    boost::ignore_unused(bytes_transferred);

    if (ec) {
        std::cerr << "[ChatClient] onWrite error: " << ec.message() << std::endl;
        // Выводим понятное сообщение об ошибке
        std::string errorMsg;
        if (ec == websocket::error::closed) {
            errorMsg = "WebSocket connection closed";
            connected_ = false;
        } else if (ec == net::error::operation_aborted || ec == net::error::connection_aborted) {
            errorMsg = "Write operation was aborted";
        } else if (ec == net::error::connection_reset) {
            errorMsg = "Connection was reset during write";
            connected_ = false;
        } else if (ec == net::error::broken_pipe) {
            errorMsg = "Connection broken during write";
            connected_ = false;
        } else {
            errorMsg = "Write error (code: " + std::to_string(ec.value()) + 
                      ", category: " + ec.category().name() + ")";
        }
        std::cerr << "[ChatClient] " << errorMsg << std::endl;
        
        {
            std::lock_guard<std::mutex> lock(writeMutex_);
        writeQueue_.clear();
            writeInProgress_ = false;
        }
        return;
    }

    bool hasMore = false;
    {
        std::lock_guard<std::mutex> lock(writeMutex_);
        if (!writeQueue_.empty()) {
    writeQueue_.pop_front();
            hasMore = !writeQueue_.empty();
            std::cout << "[ChatClient] Write completed, " << (hasMore ? "more messages in queue" : "queue empty") << std::endl;
        }
        // Если больше нет сообщений, сбрасываем флаг
        if (!hasMore) {
            writeInProgress_ = false;
        }
    }
    
    // Проверяем состояние перед следующей записью
    if (hasMore && ws_ && ws_->is_open() && connected_) {
        doWrite();
    }
}

// ============================================================================
// REQUEST/RESPONSE
// ============================================================================

json ChatClient::sendRequest(const json& request) {
    if (!connected_) {
        throw std::runtime_error("Not connected to server");
    }

    std::string requestId = Utils::generateUUID();
    json reqWithId = request;
    reqWithId["requestId"] = requestId;

    auto promise = std::make_shared<std::promise<json>>();
    auto future = promise->get_future();

    {
        std::lock_guard<std::mutex> lock(requests_mutex_);
        pendingRequests_[requestId] = promise;
    }

    // Use safe write
    std::string requestStr = reqWithId.dump();
    std::cout << "[ChatClient] Sending request with requestId: " << requestId << std::endl;
    std::cout << "[ChatClient] Request: " << requestStr << std::endl;
    write(requestStr);
    
    // Небольшая задержка, чтобы дать io_context_ время обработать задачу записи
    std::this_thread::sleep_for(std::chrono::milliseconds(50));

    // Wait for response with timeout
    if (future.wait_for(std::chrono::seconds(5)) == std::future_status::timeout) {
        std::lock_guard<std::mutex> lock(requests_mutex_);
        pendingRequests_.erase(requestId);
        std::cerr << "[ChatClient] Request timed out for requestId: " << requestId << std::endl;
        throw std::runtime_error("Request timed out");
    }

    return future.get();
}

void ChatClient::handleMessage(const std::string& message) {
    try {
        json jsonMsg = json::parse(message);

        // Check if it is a response to a request
        if (jsonMsg.contains("requestId")) {
            std::string reqId = jsonMsg["requestId"];
            std::lock_guard<std::mutex> lock(requests_mutex_);
            if (pendingRequests_.count(reqId)) {
                std::cout << "[ChatClient] Received response for requestId: " << reqId << std::endl;
                pendingRequests_[reqId]->set_value(jsonMsg);
                pendingRequests_.erase(reqId);
                // НЕ возвращаемся здесь - продолжаем обработку, так как сообщение
                // может быть одновременно и ответом, и событием
            } else {
                std::cout << "[ChatClient] Received message with requestId but no pending request: " << reqId << std::endl;
            }
        }

        // Обрабатываем события отдельно от ответов
        // События имеют поле "type" и "payload", но НЕ имеют "status" (ответы имеют "status")
        // Также события могут иметь типы: NEW_MESSAGE, NEW_CHAT, USER_ONLINE, USER_OFFLINE, TYPING, etc.
        std::string msgType = jsonMsg.value("type", "");
        bool isEventType = (msgType == "NEW_MESSAGE" || msgType == "NEW_CHAT" || 
                           msgType == "USER_ONLINE" || msgType == "USER_OFFLINE" || 
                           msgType == "USER_JOINED" || msgType == "TYPING" ||
                           msgType == "CHAT_INFO" || msgType == "MESSAGE_EDITED" || 
                           msgType == "MESSAGE_DELETED");
        
        if (isEventType && !jsonMsg.contains("status")) {
            std::cout << "[ChatClient] Processing event: " << msgType << std::endl;
            Event event = JsonHandler::jsonToEvent(jsonMsg);
            std::lock_guard<std::mutex> lock(subscribers_mutex_);
            std::cout << "[ChatClient] Notifying " << subscribers_.size() << " subscribers" << std::endl;
            for (const auto& [id, callback] : subscribers_) {
                try {
                callback(event);
                } catch (const std::exception& e) {
                    std::cerr << "[ChatClient] Error in event callback: " << e.what() << std::endl;
                }
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "[ChatClient] Error parsing message: " << e.what() << std::endl;
        std::cerr << "[ChatClient] Message was: " << message << std::endl;
    } catch (...) {
        std::cerr << "[ChatClient] Unknown error parsing message" << std::endl;
        std::cerr << "[ChatClient] Message was: " << message << std::endl;
    }
}

// ============================================================================
// API METHODS
// ============================================================================

User ChatClient::authenticate(const std::string& username, const std::string& password) {
    json request = {
        {"type", "AUTH"},
        {"username", username},
        {"password", password}
    };

    json response = sendRequest(request);
    if (response.value("status", "") != "success") {
        throw std::runtime_error(response.value("message", "Authentication failed"));
    }

    currentUser_ = JsonHandler::jsonToUser(response.at("user"));
    
    // Store credentials for reconnection (in real app, use secure storage)
    lastUsername_ = username;
    lastPassword_ = password;
    
    return currentUser_;
}

User ChatClient::registerUser(const std::string& username, const std::string& password) {
    json request = {
        {"type", "REGISTER"},
        {"username", username},
        {"password", password}
    };

    json response = sendRequest(request);
    if (response.value("status", "") != "success") {
        throw std::runtime_error(response.value("message", "Registration failed"));
    }

    currentUser_ = JsonHandler::jsonToUser(response.at("user"));
    
    // Store credentials for reconnection (in real app, use secure storage)
    lastUsername_ = username;
    lastPassword_ = password;
    
    return currentUser_;
}

void ChatClient::enableAutoReconnect(bool enable) {
    autoReconnect_ = enable;
}

void ChatClient::setReconnectInterval(int milliseconds) {
    reconnectInterval_ = milliseconds;
}

std::vector<Chat> ChatClient::getChats() {
    json request = { {"type", "GET_CHATS"} };
    json response = sendRequest(request);

    if (response.value("status", "") != "success") {
        return {};
    }

    std::vector<Chat> chats;
    for (const auto& chatJson : response.at("chats")) {
        chats.push_back(JsonHandler::jsonToChat(chatJson));
    }
    return chats;
}

std::vector<Message> ChatClient::getMessages(const std::string& chatId, size_t limit, size_t offset) {
    json request = {
        {"type", "GET_MESSAGES"},
        {"chatId", chatId},
        {"limit", limit},
        {"offset", offset}
    };
    json response = sendRequest(request);

    if (response.value("status", "") != "success") {
        return {};
    }

    std::vector<Message> messages;
    for (const auto& msgJson : response.at("messages")) {
        messages.push_back(JsonHandler::jsonToMessage(msgJson));
    }
    return messages;
}

Chat ChatClient::createChat(const Chat& chat) {
    json request = {
        {"type", "CREATE_CHAT"},
        {"chat", JsonHandler::chatToJson(chat)}
    };
    json response = sendRequest(request);

    if (response.value("status", "") != "success") {
        throw std::runtime_error(response.value("message", "Failed to create chat"));
    }

    return JsonHandler::jsonToChat(response.at("chat"));
}

std::vector<User> ChatClient::getAllUsers(bool excludeSelf) {
    json request = {
        {"type", "GET_ALL_USERS"},
        {"excludeSelf", excludeSelf}
    };
    json response = sendRequest(request);

    if (response.value("status", "") != "success") {
        return {};
    }

    std::vector<User> users;
    for (const auto& uJson : response.at("users")) {
        users.push_back(JsonHandler::jsonToUser(uJson));
    }
    return users;
}

std::vector<User> ChatClient::searchUsers(const std::string& query) {
    json request = {
        {"type", "SEARCH_USERS"},
        {"query", query}
    };
    json response = sendRequest(request);

    if (response.value("status", "") != "success") {
        return {};
    }

    std::vector<User> users;
    for (const auto& uJson : response.at("users")) {
        users.push_back(JsonHandler::jsonToUser(uJson));
    }
    return users;
}

void ChatClient::sendMessage(const std::string& chatId, const std::string& text) {
    json request = {
        {"type", "SEND_MESSAGE"},
        {"chatId", chatId},
        {"text", text}
    };
    // Use safe write
    write(request.dump());
}

void ChatClient::sendMessageWithReply(const std::string& chatId, const std::string& text, const std::string& replyToId) {
    json request = {
        {"type", "SEND_MESSAGE"},
        {"chatId", chatId},
        {"text", text},
        {"replyToId", replyToId}
    };
    write(request.dump());
}

void ChatClient::sendVoiceMessage(const std::string& chatId, const VoiceMetadata& voiceData) {
    json voiceJson = {
        {"fileId", voiceData.fileId},
        {"durationSecs", voiceData.durationSecs},
        {"mimeType", voiceData.mimeType},
        {"url", voiceData.getUrl()}
    };
    
    json request = {
        {"type", "SEND_MESSAGE"},
        {"chatId", chatId},
        {"text", ""},  // Empty text for voice messages
        {"voiceData", voiceJson}
    };
    write(request.dump());
}

void ChatClient::sendTyping(const std::string& chatId, bool isTyping) {
    json request = {
        {"type", "TYPING"},
        {"chatId", chatId},
        {"isTyping", isTyping}
    };
    write(request.dump());
}

void ChatClient::editMessage(const std::string& messageId, const std::string& newText) {
    json request = {
        {"type", "EDIT_MESSAGE"},
        {"messageId", messageId},
        {"newText", newText}
    };
    json response = sendRequest(request);
    if (response.value("status", "") != "success") {
        throw std::runtime_error(response.value("message", "Failed to edit message"));
    }
}

void ChatClient::deleteMessage(const std::string& messageId) {
    json request = {
        {"type", "DELETE_MESSAGE"},
        {"messageId", messageId}
    };
    json response = sendRequest(request);
    if (response.value("status", "") != "success") {
        throw std::runtime_error(response.value("message", "Failed to delete message"));
    }
}

void ChatClient::addChatParticipant(const std::string& chatId, const std::string& userId) {
    json request = {
        {"type", "ADD_CHAT_PARTICIPANT"},
        {"chatId", chatId},
        {"userId", userId}
    };
    json response = sendRequest(request);
    if (response.value("status", "") != "success") {
        throw std::runtime_error(response.value("message", "Failed to add participant"));
    }
}

void ChatClient::removeChatParticipant(const std::string& chatId, const std::string& userId) {
    json request = {
        {"type", "REMOVE_CHAT_PARTICIPANT"},
        {"chatId", chatId},
        {"userId", userId}
    };
    json response = sendRequest(request);
    if (response.value("status", "") != "success") {
        throw std::runtime_error(response.value("message", "Failed to remove participant"));
    }
}

// ============================================================================
// EVENTS
// ============================================================================

int ChatClient::subscribe(EventCallback callback) {
    std::lock_guard<std::mutex> lock(subscribers_mutex_);
    int id = nextSubscriptionId_++;
    subscribers_[id] = callback;
    return id;
}

void ChatClient::unsubscribe(int subscriptionId) {
    std::lock_guard<std::mutex> lock(subscribers_mutex_);
    subscribers_.erase(subscriptionId);
}

