// ============================================================================
// include/json_handler.h
// JSON сериализация - объявления
// ============================================================================

#pragma once

#include "types.h"
#include <nlohmann/json.hpp>

namespace JsonHandler {

using json = nlohmann::json;

// ============================================================================
// SERIALIZATION (struct → JSON)
// ============================================================================

json userToJson(const User& user, bool includePassword = false);
json messageToJson(const Message& message);
json chatToJson(const Chat& chat);
json eventToJson(const Event& event);
json voiceMetadataToJson(const VoiceMetadata& voice);

// ============================================================================
// DESERIALIZATION (JSON → struct)
// ============================================================================

User jsonToUser(const json& j);
Message jsonToMessage(const json& j);
Chat jsonToChat(const json& j);
Event jsonToEvent(const json& j);
VoiceMetadata jsonToVoiceMetadata(const json& j);

// ============================================================================
// VALIDATION
// ============================================================================

bool isValidAuthRequest(const json& j);
bool isValidMessageRequest(const json& j);
bool isValidCreateChatRequest(const json& j);

// ============================================================================
// RESPONSE BUILDERS
// ============================================================================

json buildResponse(const std::string& status, const json& data = json::object());
json buildErrorResponse(const std::string& message);

} // namespace JsonHandler
