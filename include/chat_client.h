// ============================================================================
// include/chat_client.h
// SDK клиента для подключения к серверу
// ============================================================================

#pragma once

#include "types.h"
#include <string>
#include <vector>
#include <functional>
#include <map>
#include <memory>
#include <thread>
#include <mutex>
#include <future>
#include <deque>
#include <atomic>
#include <boost/asio.hpp>
#include <boost/beast.hpp>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

/**
 * @brief Клиент для чата (WebSocket)
 */
class ChatClient {
public:
    using EventCallback = std::function<void(const Event&)>;

    ChatClient(const std::string& host, uint16_t port);
    ~ChatClient();

    bool connect();
    void disconnect();
    bool isConnected() const { return connected_; }
    
    // Reconnection support
    void enableAutoReconnect(bool enable = true);
    void setReconnectInterval(int milliseconds);

    // API methods
    User authenticate(const std::string& username, const std::string& password);
    User registerUser(const std::string& username, const std::string& password);
    const User& getCurrentUser() const { return currentUser_; }

    std::vector<Chat> getChats();
    std::vector<Message> getMessages(const std::string& chatId, size_t limit = 50, size_t offset = 0);
    Chat createChat(const Chat& chat);
    std::vector<User> getAllUsers(bool excludeSelf = true);
    std::vector<User> searchUsers(const std::string& query);
    void sendMessage(const std::string& chatId, const std::string& text);
    void sendMessageWithReply(const std::string& chatId, const std::string& text, const std::string& replyToId);
    void sendVoiceMessage(const std::string& chatId, const VoiceMetadata& voiceData);
    void sendTyping(const std::string& chatId, bool isTyping);
    void editMessage(const std::string& messageId, const std::string& newText);
    void deleteMessage(const std::string& messageId);
    void addChatParticipant(const std::string& chatId, const std::string& userId);
    void removeChatParticipant(const std::string& chatId, const std::string& userId);

    // Events
    int subscribe(EventCallback callback);
    void unsubscribe(int subscriptionId);

private:
    // Async operations
    void doRead();
    void onRead(boost::beast::error_code ec, std::size_t bytes_transferred);
    
    void write(const std::string& message);
    void doWrite();
    void onWrite(boost::beast::error_code ec, std::size_t bytes_transferred);

    void handleMessage(const std::string& message);
    json sendRequest(const json& request);

    std::string host_;
    std::string port_;

    boost::asio::io_context io_context_;
    std::unique_ptr<boost::asio::executor_work_guard<boost::asio::io_context::executor_type>> work_guard_;
    std::unique_ptr<boost::beast::websocket::stream<boost::beast::tcp_stream>> ws_;
    std::thread iocThread_;
    boost::beast::flat_buffer buffer_;

    std::atomic<bool> connected_;

    std::map<int, EventCallback> subscribers_;
    int nextSubscriptionId_;
    std::mutex subscribers_mutex_;

    std::map<std::string, std::shared_ptr<std::promise<json>>> pendingRequests_;
    std::mutex requests_mutex_;

    User currentUser_;
    
    // Write queue
    std::deque<std::string> writeQueue_;
    std::atomic<bool> writeInProgress_;
    std::mutex writeMutex_;
    
    // Reconnection
    bool autoReconnect_;
    int reconnectInterval_;
    std::string lastUsername_;
    std::string lastPassword_;
};