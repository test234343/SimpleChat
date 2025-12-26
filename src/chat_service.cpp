// ============================================================================
// src/chat_service.cpp
// Реализация основного сервиса управления чатом
// ============================================================================

#include "chat_service.h"
#include "json_handler.h"
#include <iostream>
#include <algorithm>
#include <cctype>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

ChatService::ChatService(const std::string& dbPath)
    : db_(std::make_unique<Database>(dbPath)),
      nextSubscriptionId_(0),
      running_(false) {

    if (!db_->initialize()) {
        throw std::runtime_error("Failed to initialize database");
    }
}

ChatService::~ChatService() {
    stop();
}

// ============================================================================
// AUTHENTICATION
// ============================================================================

User ChatService::authenticate(const std::string& name, const std::string& password) {
    // Валидация входных данных
    if (name.empty() || password.empty()) {
        throw std::invalid_argument("Username and password cannot be empty");
    }
    
    // Проверка длины имени пользователя
    if (name.length() < 3) {
        throw std::invalid_argument("Username must be at least 3 characters long");
    }
    if (name.length() > 50) {
        throw std::invalid_argument("Username must be no more than 50 characters long");
    }
    
    // Проверка длины пароля
    if (password.length() < 4) {
        throw std::invalid_argument("Password must be at least 4 characters long");
    }
    if (password.length() > 128) {
        throw std::invalid_argument("Password must be no more than 128 characters long");
    }
    
    // Проверка формата имени пользователя (только буквы, цифры, подчеркивания)
    for (char c : name) {
        if (!std::isalnum(c) && c != '_') {
            throw std::invalid_argument("Username can only contain letters, numbers, and underscores");
        }
    }
    
    // Проверка на недопустимые символы в пароле (запрещаем управляющие символы)
    for (char c : password) {
        if (std::iscntrl(c)) {
            throw std::invalid_argument("Password cannot contain control characters");
        }
    }

    // Try to find existing user
    auto existingUser = db_->getUserByName(name);

    if (existingUser) {
        // User exists - verify password
        if (!Utils::verifyPassword(password, existingUser->passwordHash)) {
            throw std::runtime_error("Invalid password");
        }
        return *existingUser;
    }

    // User not found
    throw std::runtime_error("User not found");
}

std::vector<User> ChatService::getAllUsers(const std::string& excludeUserId) {
    auto allUsers = db_->getAllUsers();

    if (!excludeUserId.empty()) {
        allUsers.erase(
            std::remove_if(allUsers.begin(), allUsers.end(),
                          [&excludeUserId](const User& u) { return u.id == excludeUserId; }),
            allUsers.end()
        );
    }

    return allUsers;
}

std::vector<User> ChatService::searchUsers(const std::string& query) {
    if (query.empty()) {
        return std::vector<User>();
    }
    return db_->searchUsers(query);
}

// ============================================================================
// CHAT OPERATIONS
// ============================================================================

std::vector<Chat> ChatService::getChats(const std::string& userId) {
    return db_->getChatsByUserId(userId);
}

Chat ChatService::createChat(const Chat& chat) {
    std::cout << "[ChatService] createChat called: type=" 
              << (chat.type == ChatType::DIRECT ? "DIRECT" : "GROUP")
              << ", participants=" << chat.participants.size() << std::endl;
    
    if (!chat.isValid()) {
        std::string errorMsg = "Invalid chat data: ";
        if (chat.participants.empty()) {
            errorMsg += "no participants";
        } else if (chat.type == ChatType::GROUP && chat.name.empty()) {
            errorMsg += "GROUP chat must have a name";
        } else {
            errorMsg += "unknown validation error";
        }
        std::cerr << "[ChatService] createChat validation failed: " << errorMsg << std::endl;
        throw std::invalid_argument(errorMsg);
    }

    // Для DIRECT чатов проверить дубликаты
    if (chat.type == ChatType::DIRECT && chat.participants.size() >= 2) {
        std::cout << "[ChatService] Checking for duplicate DIRECT chat between " 
                  << chat.participants[0].id << " and " << chat.participants[1].id << std::endl;
        // Проверяем для первого участника
        auto userChats = getChats(chat.participants[0].id);
        std::cout << "[ChatService] Found " << userChats.size() << " existing chats for user" << std::endl;
        for (const auto& existingChat : userChats) {
            if (existingChat.type == ChatType::DIRECT &&
                existingChat.participants.size() == 2 &&
                existingChat.isParticipant(chat.participants[1].id)) {
                std::cout << "[ChatService] Found existing DIRECT chat, returning it" << std::endl;
                return existingChat;
            }
        }
        std::cout << "[ChatService] No duplicate DIRECT chat found, creating new one" << std::endl;
    }

    // Create new chat
    Chat newChat = chat;
    if (newChat.id.empty()) {
        newChat.id = Utils::generateUUID();
        std::cout << "[ChatService] Generated new chat ID: " << newChat.id << std::endl;
    }

    std::cout << "[ChatService] Calling db_->createChat..." << std::endl;
    if (!db_->createChat(newChat)) {
        std::cerr << "[ChatService] db_->createChat returned false" << std::endl;
        throw std::runtime_error("Failed to create chat in database");
    }
    std::cout << "[ChatService] Chat created in database successfully" << std::endl;

    // Broadcast event (не критично, если не удастся - чат уже создан)
    try {
    json payload = JsonHandler::chatToJson(newChat);
    Event event(EventType::NEW_CHAT, payload.dump());
    broadcastEvent(event);
    } catch (const std::exception& e) {
        std::cerr << "[ChatService] Warning: Failed to broadcast NEW_CHAT event: " << e.what() << std::endl;
        // Не бросаем исключение - чат уже создан
    }

    return newChat;
}

std::optional<Chat> ChatService::getChat(const std::string& chatId) {
    auto chat = db_->getChatById(chatId);
    if (!chat) {
        return std::nullopt;
    }

    json payload = JsonHandler::chatToJson(*chat);
    Event event(EventType::CHAT_INFO, payload.dump());
    broadcastEvent(event);

    return chat;
}

// ============================================================================
// MESSAGE OPERATIONS
// ============================================================================

void ChatService::sendMessage(const std::string& chatId, const Message& message) {
    if (!message.isValid()) {
        throw std::invalid_argument("Invalid message data");
    }

    auto chat = db_->getChatById(chatId);
    if (!chat) {
        throw std::runtime_error("Chat not found");
    }

    Message msg = message;
    if (msg.id.empty()) {
        msg.id = Utils::generateUUID();
    }
    if (msg.timestamp == 0) {
        msg.timestamp = Utils::getCurrentTimestamp();
    }

    // Log voice message details (metadata only, no audio data)
    if (msg.isVoiceMessage()) {
        std::cout << "[ChatService] Processing voice message: fileId=" 
                  << msg.voiceData->fileId 
                  << ", duration=" << msg.voiceData->durationSecs << "s"
                  << ", mimeType=" << msg.voiceData->mimeType << std::endl;
    }

    // Insert to database (stores only metadata for voice messages, not audio data)
    if (!db_->insertMessage(chatId, msg)) {
        throw std::runtime_error("Failed to save message");
    }

    // Broadcast event to all clients in chat
    // Note: For voice messages, only metadata is included (fileId, duration, mimeType, url)
    // Audio data is NOT included in the broadcast - clients download via HTTP API
    json payload = JsonHandler::messageToJson(msg);
    payload["chatId"] = chatId;
    auto sender = db_->getUserById(msg.senderId);
    if(sender) payload["senderName"] = sender->name;

    std::cout << "[ChatService] Broadcasting NEW_MESSAGE event for chatId: " << chatId << std::endl;
    if (msg.isVoiceMessage()) {
        std::cout << "[ChatService] Voice message broadcast (metadata only, no audio data)" << std::endl;
    }
    std::cout << "[ChatService] Payload: " << payload.dump() << std::endl;

    Event event(EventType::NEW_MESSAGE, payload.dump());
    notifyClients(chatId, event);
}

std::vector<Message> ChatService::getMessages(const std::string& chatId,
                                             size_t limit,
                                             size_t offset) {
    return db_->getMessages(chatId, limit, offset);
}

void ChatService::editMessage(const std::string& messageId, const std::string& newText) {
    if (newText.empty()) {
        throw std::invalid_argument("Message text cannot be empty");
    }

    // Get chatId for the message
    std::string chatId = db_->getChatIdByMessageId(messageId);
    if (chatId.empty()) {
        throw std::runtime_error("Message not found");
    }

    // Update message in database
    if (!db_->updateMessage(messageId, newText)) {
        throw std::runtime_error("Failed to update message");
    }

    // Broadcast MESSAGE_EDITED event
    json payload = {
        {"messageId", messageId},
        {"chatId", chatId},
        {"newText", newText}
    };
    Event event(EventType::MESSAGE_EDITED, payload.dump());
    notifyClients(chatId, event);
}

void ChatService::deleteMessage(const std::string& messageId) {
    // Get chatId for the message
    std::string chatId = db_->getChatIdByMessageId(messageId);
    if (chatId.empty()) {
        throw std::runtime_error("Message not found");
    }

    // Delete from database
    if (!db_->deleteMessage(messageId)) {
        throw std::runtime_error("Failed to delete message");
    }

    // Broadcast MESSAGE_DELETED event
    json payload = {
        {"messageId", messageId},
        {"chatId", chatId}
    };
    Event event(EventType::MESSAGE_DELETED, payload.dump());
    notifyClients(chatId, event);
}

void ChatService::addChatParticipant(const std::string& chatId, const std::string& userId) {
    auto chat = db_->getChatById(chatId);
    if (!chat) {
        throw std::runtime_error("Chat not found");
    }
    
    if (chat->type != ChatType::GROUP) {
        throw std::invalid_argument("Can only add participants to GROUP chats");
    }

    // Check if user is already a participant
    if (chat->isParticipant(userId)) {
        return; // Already a participant
    }

    // Add participant
    if (!db_->addChatParticipant(chatId, userId)) {
        throw std::runtime_error("Failed to add participant");
    }

    // Broadcast updated chat info
    auto updatedChat = db_->getChatById(chatId);
    if (updatedChat) {
        json payload = JsonHandler::chatToJson(*updatedChat);
        Event event(EventType::CHAT_INFO, payload.dump());
        notifyClients(chatId, event);
    }
}

void ChatService::removeChatParticipant(const std::string& chatId, const std::string& userId) {
    auto chat = db_->getChatById(chatId);
    if (!chat) {
        throw std::runtime_error("Chat not found");
    }

    // Remove participant
    if (!db_->removeChatParticipant(chatId, userId)) {
        throw std::runtime_error("Failed to remove participant");
    }

    // Broadcast updated chat info
    auto updatedChat = db_->getChatById(chatId);
    if (updatedChat) {
        json payload = JsonHandler::chatToJson(*updatedChat);
        Event event(EventType::CHAT_INFO, payload.dump());
        notifyClients(chatId, event);
    }
}

// ============================================================================
// TYPING INDICATORS
// ============================================================================

void ChatService::sendTyping(const std::string& chatId,
                            const std::string& userId,
                            bool isTyping) {
    json payload = {
        {"chatId", chatId},
        {"userId", userId},
        {"isTyping", isTyping}
    };
    Event event(EventType::TYPING, payload.dump());
    notifyClients(chatId, event);
}

// ============================================================================
// EVENT SYSTEM
// ============================================================================

int ChatService::subscribe(EventCallback callback) {
    std::lock_guard<std::mutex> lock(subscribers_mutex_);

    int id = nextSubscriptionId_++;
    subscribers_[id] = {callback, ""};
    return id;
}

void ChatService::unsubscribe(int subscriptionId) {
    std::lock_guard<std::mutex> lock(subscribers_mutex_);
    subscribers_.erase(subscriptionId);
}

void ChatService::setSubscriptionUser(int subscriptionId, const std::string& userId) {
    std::lock_guard<std::mutex> lock(subscribers_mutex_);
    auto it = subscribers_.find(subscriptionId);
    if (it != subscribers_.end()) {
        it->second.userId = userId;
    }
}

// ============================================================================
// PRIVATE METHODS
// ============================================================================

User ChatService::registerUser(const std::string& name, const std::string& password) {
    // Валидация входных данных (та же, что и в authenticate)
    if (name.empty() || password.empty()) {
        throw std::invalid_argument("Username and password cannot be empty");
    }
    
    if (name.length() < 3) {
        throw std::invalid_argument("Username must be at least 3 characters long");
    }
    if (name.length() > 50) {
        throw std::invalid_argument("Username must be no more than 50 characters long");
    }
    
    if (password.length() < 4) {
        throw std::invalid_argument("Password must be at least 4 characters long");
    }
    if (password.length() > 128) {
        throw std::invalid_argument("Password must be no more than 128 characters long");
    }
    
    // Проверка формата имени пользователя
    for (char c : name) {
        if (!std::isalnum(c) && c != '_') {
            throw std::invalid_argument("Username can only contain letters, numbers, and underscores");
        }
    }
    
    // Проверка на недопустимые символы в пароле
    for (char c : password) {
        if (std::iscntrl(c)) {
            throw std::invalid_argument("Password cannot contain control characters");
        }
    }

    // Проверяем, не существует ли уже пользователь с таким именем
    auto existingUser = db_->getUserByName(name);
    if (existingUser) {
        throw std::runtime_error("User with this username already exists");
    }

    // Создаем нового пользователя
    return createNewUser(name, password);
}

User ChatService::createNewUser(const std::string& name, const std::string& password) {
    User user;
    user.id = Utils::generateUUID();
    user.name = name;
    user.avatarColor = Utils::getRandomAvatarColor();
    user.passwordHash = Utils::hashPassword(password);

    if (!db_->insertUser(user)) {
        throw std::runtime_error("Failed to create user");
    }

    // Broadcast event
    json payload = JsonHandler::userToJson(user);
    Event event(EventType::USER_JOINED, payload.dump());
    broadcastEvent(event);

    return user;
}

User ChatService::getUserById(const std::string& userId) {
    auto user = db_->getUserById(userId);
    if (!user) {
        throw std::runtime_error("User not found");
    }
    return *user;
}

void ChatService::broadcastEvent(const Event& event) {
    std::lock_guard<std::mutex> lock(subscribers_mutex_);

    for (const auto& [id, subscription] : subscribers_) {
        try {
            subscription.callback(event);
        } catch (const std::exception& e) {
            std::cerr << "[ChatService] Error in callback: " << e.what() << std::endl;
        }
    }
}

void ChatService::notifyClients(const std::string& chatId, const Event& event) {
    auto chat = db_->getChatById(chatId);
    if (!chat) {
        std::cerr << "[ChatService] notifyClients: Chat not found: " << chatId << std::endl;
        return;
    }

    auto participantIds = db_->getChatParticipantIds(chatId);
    std::cout << "[ChatService] notifyClients: Notifying " << participantIds.size() << " participants for chat " << chatId << std::endl;
    
    std::lock_guard<std::mutex> lock(subscribers_mutex_);
    std::cout << "[ChatService] notifyClients: Total subscribers: " << subscribers_.size() << std::endl;
    
    int notifiedCount = 0;
    for (const auto& [id, subscription] : subscribers_) {
        if (std::find(participantIds.begin(), participantIds.end(), subscription.userId) != participantIds.end()) {
            try {
                std::cout << "[ChatService] notifyClients: Notifying subscriber " << id << " (userId: " << subscription.userId << ")" << std::endl;
                subscription.callback(event);
                notifiedCount++;
            } catch (const std::exception& e) {
                std::cerr << "[ChatService] Error in callback: " << e.what() << std::endl;
            }
        }
    }
    std::cout << "[ChatService] notifyClients: Notified " << notifiedCount << " clients" << std::endl;
}

// ============================================================================
// SERVER MANAGEMENT
// ============================================================================

void ChatService::startServer(uint16_t port) {
    running_ = true;
    std::cout << "[ChatService] Starting server on port " << port << std::endl;
}

void ChatService::stop() {
    running_ = false;
    std::cout << "[ChatService] Server stopped" << std::endl;
}

// ============================================================================
// USER STATUS MANAGEMENT
// ============================================================================

void ChatService::setUserOnline(const std::string& userId) {
    std::lock_guard<std::mutex> lock(onlineUsers_mutex_);
    bool wasOnline = onlineUsers_[userId];
    onlineUsers_[userId] = true;
    
    if (!wasOnline) {
        // Broadcast USER_ONLINE event
        json payload = {
            {"userId", userId}
        };
        Event event(EventType::USER_ONLINE, payload.dump());
        broadcastEvent(event);
    }
}

void ChatService::setUserOffline(const std::string& userId) {
    std::lock_guard<std::mutex> lock(onlineUsers_mutex_);
    bool wasOnline = onlineUsers_[userId];
    onlineUsers_[userId] = false;
    
    if (wasOnline) {
        // Broadcast USER_OFFLINE event
        json payload = {
            {"userId", userId}
        };
        Event event(EventType::USER_OFFLINE, payload.dump());
        broadcastEvent(event);
    }
}

bool ChatService::isUserOnline(const std::string& userId) const {
    std::lock_guard<std::mutex> lock(onlineUsers_mutex_);
    auto it = onlineUsers_.find(userId);
    return it != onlineUsers_.end() && it->second;
}

std::vector<std::string> ChatService::getOnlineUsers() const {
    std::lock_guard<std::mutex> lock(onlineUsers_mutex_);
    std::vector<std::string> online;
    for (const auto& [userId, isOnline] : onlineUsers_) {
        if (isOnline) {
            online.push_back(userId);
        }
    }
    return online;
}