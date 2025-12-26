//  ============================================================================
// src/json_handler.cpp
// Реализация JSON сериализации
// ============================================================================

#include "json_handler.h"
#include <nlohmann/json.hpp>

using json = nlohmann::json;

namespace JsonHandler {

// ============================================================================
// SERIALIZATION (struct → JSON)
// ============================================================================

json userToJson(const User& user, bool includePassword) {
    json j = {
        {"id", user.id},
        {"name", user.name},
        {"avatarColor", user.avatarColor}
    };

    if (includePassword && !user.passwordHash.empty()) {
        j["passwordHash"] = user.passwordHash;
    }

    return j;
}

json messageToJson(const Message& message) {
    json j = {
        {"id", message.id},
        {"senderId", message.senderId},
        {"text", message.text},
        {"timestamp", message.timestamp}
    };

    if (message.imageUrl) {
        j["imageUrl"] = message.imageUrl.value();
    }

    // Voice metadata
    if (message.voiceData && message.voiceData->isValid()) {
        j["voiceData"] = voiceMetadataToJson(*message.voiceData);
    }

    if (message.replyTo && message.replyTo->isValid()) {
        json replyJson = {
            {"id", message.replyTo->id},
            {"senderName", message.replyTo->senderName},
            {"text", message.replyTo->text}
        };
        if (message.replyTo->imageUrl) {
            replyJson["imageUrl"] = message.replyTo->imageUrl.value();
        }
        j["replyTo"] = replyJson;
    }

    return j;
}

json voiceMetadataToJson(const VoiceMetadata& voice) {
    return {
        {"fileId", voice.fileId},
        {"durationSecs", voice.durationSecs},
        {"mimeType", voice.mimeType},
        {"url", voice.getUrl()}
    };
}

json chatToJson(const Chat& chat) {
    json participants = json::array();
    for (const auto& user : chat.participants) {
        participants.push_back(userToJson(user));
    }

    json messages = json::array();
    for (const auto& msg : chat.messages) {
        messages.push_back(messageToJson(msg));
    }

    json j = {
        {"id", chat.id},
        {"type", chat.type == ChatType::DIRECT ? "DIRECT" : "GROUP"},
        {"participants", participants},
        {"messages", messages},
        {"typingUserIds", chat.typingUserIds}
    };

    if (!chat.name.empty()) {
        j["name"] = chat.name;
    }

    if (chat.lastMessage) {
        j["lastMessage"] = chat.lastMessage.value();
    }

    if (chat.lastMessageTimestamp) {
        j["lastMessageTimestamp"] = chat.lastMessageTimestamp.value();
    }

    return j;
}

json eventToJson(const Event& event) {
    std::string typeStr = "UNKNOWN";
    switch (event.type) {
        case EventType::NEW_MESSAGE: typeStr = "NEW_MESSAGE"; break;
        case EventType::NEW_CHAT: typeStr = "NEW_CHAT"; break;
        case EventType::USER_JOINED: typeStr = "USER_JOINED"; break;
        case EventType::USER_ONLINE: typeStr = "USER_ONLINE"; break;
        case EventType::USER_OFFLINE: typeStr = "USER_OFFLINE"; break;
        case EventType::TYPING: typeStr = "TYPING"; break;
        case EventType::CHAT_INFO: typeStr = "CHAT_INFO"; break;
        case EventType::MESSAGE_EDITED: typeStr = "MESSAGE_EDITED"; break;
        case EventType::MESSAGE_DELETED: typeStr = "MESSAGE_DELETED"; break;
    }

    return json{
        {"type", typeStr},
        {"payload", event.payload},
        {"timestamp", event.timestamp}
    };
}

// ============================================================================
// DESERIALIZATION (JSON → struct)
// ============================================================================

User jsonToUser(const json& j) {
    User user;
    user.id = j.at("id");
    user.name = j.at("name");
    user.avatarColor = j.at("avatarColor");

    if (j.contains("passwordHash")) {
        user.passwordHash = j.at("passwordHash");
    }

    return user;
}

Message jsonToMessage(const json& j) {
    Message msg;
    msg.id = j.at("id");
    msg.senderId = j.at("senderId");
    msg.text = j.value("text", "");
    msg.timestamp = j.at("timestamp");

    if (j.contains("imageUrl") && !j.at("imageUrl").is_null()) {
        msg.imageUrl = j.at("imageUrl").get<std::string>();
    }

    // Voice metadata
    if (j.contains("voiceData") && !j.at("voiceData").is_null()) {
        msg.voiceData = jsonToVoiceMetadata(j.at("voiceData"));
    }

    if (j.contains("replyTo") && !j.at("replyTo").is_null()) {
        auto reply = j.at("replyTo");
        ReplyContext replyCtx;
        replyCtx.id = reply.at("id");
        replyCtx.senderName = reply.at("senderName");
        replyCtx.text = reply.value("text", "");
        if (reply.contains("imageUrl") && !reply.at("imageUrl").is_null()) {
            replyCtx.imageUrl = reply.at("imageUrl").get<std::string>();
        }
        msg.replyTo = replyCtx;
    }

    return msg;
}

VoiceMetadata jsonToVoiceMetadata(const json& j) {
    VoiceMetadata voice;
    voice.fileId = j.value("fileId", "");
    voice.durationSecs = j.value("durationSecs", 0);
    voice.mimeType = j.value("mimeType", "audio/wav");
    voice.url = j.value("url", "");
    return voice;
}

Chat jsonToChat(const json& j) {
    Chat chat;
    // ID может быть пустым при создании (будет сгенерирован на сервере)
    if (j.contains("id") && !j.at("id").is_null()) {
    chat.id = j.at("id");
    } else {
        chat.id = "";
    }

    std::string typeStr = j.at("type");
    chat.type = (typeStr == "DIRECT") ? ChatType::DIRECT : ChatType::GROUP;

    if (j.contains("name")) {
        chat.name = j.at("name");
    }

    // Deserialize participants
    if (j.contains("participants")) {
        for (const auto& userJson : j.at("participants")) {
            chat.participants.push_back(jsonToUser(userJson));
        }
    }

    // Deserialize messages
    if (j.contains("messages")) {
        for (const auto& msgJson : j.at("messages")) {
            chat.messages.push_back(jsonToMessage(msgJson));
        }
    }

    if (j.contains("typingUserIds")) {
        chat.typingUserIds = j.at("typingUserIds").get<std::vector<std::string>>();
    }

    return chat;
}

Event jsonToEvent(const json& j) {
    Event event;
    std::string typeStr = j.at("type");

    if (typeStr == "NEW_MESSAGE") event.type = EventType::NEW_MESSAGE;
    else if (typeStr == "NEW_CHAT") event.type = EventType::NEW_CHAT;
    else if (typeStr == "USER_JOINED") event.type = EventType::USER_JOINED;
    else if (typeStr == "USER_ONLINE") event.type = EventType::USER_ONLINE;
    else if (typeStr == "USER_OFFLINE") event.type = EventType::USER_OFFLINE;
    else if (typeStr == "TYPING") event.type = EventType::TYPING;
    else if (typeStr == "CHAT_INFO") event.type = EventType::CHAT_INFO;
    else if (typeStr == "MESSAGE_EDITED") event.type = EventType::MESSAGE_EDITED;
    else if (typeStr == "MESSAGE_DELETED") event.type = EventType::MESSAGE_DELETED;

    if (j.contains("payload")) {
        // payload может быть строкой или объектом
        if (j.at("payload").is_string()) {
            event.payload = j.at("payload").get<std::string>();
        } else {
        event.payload = j.at("payload").dump();
        }
    }

    return event;
}

// ============================================================================
// VALIDATION
// ============================================================================

bool isValidAuthRequest(const json& j) {
    return j.contains("type") &&
           j.at("type") == "AUTH" &&
           j.contains("username") &&
           j.contains("password");
}

bool isValidMessageRequest(const json& j) {
    return j.contains("type") &&
           j.at("type") == "SEND_MESSAGE" &&
           j.contains("chatId") &&
           (j.contains("text") || j.contains("imageUrl"));
}
bool isValidCreateChatRequest(const json& j) {
    return j.contains("type") &&
           j.at("type") == "CREATE_CHAT" &&
           j.contains("participants") &&
           j.at("participants").is_array();
}

// ============================================================================
// RESPONSE BUILDERS
// ============================================================================

json buildResponse(const std::string& status, const json& data) {
    json response = {
        {"status", status}
    };

    if (!data.empty()) {
        response.update(data);
    }

    return response;
}

json buildErrorResponse(const std::string& message) {
    return json{
        {"status", "error"},
        {"message", message}
    };
}

} // namespace JsonHandler
