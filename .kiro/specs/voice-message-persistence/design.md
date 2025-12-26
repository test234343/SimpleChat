# Design Document: Voice Message Persistence

## Overview

Данный документ описывает исправление критического бага, при котором голосовые сообщения не сохраняются на сервере. Основная проблема: функция `handleSendMessage` в `main_server.cpp` не парсит поле `voiceData` из JSON-запроса клиента.

## Architecture

```mermaid
sequenceDiagram
    participant Client
    participant WebSocket as WebSocketSession
    participant Service as ChatService
    participant DB as Database

    Client->>WebSocket: SEND_MESSAGE {chatId, text:"", voiceData:{...}}
    WebSocket->>WebSocket: Parse voiceData JSON
    WebSocket->>WebSocket: Create Message with voiceData
    WebSocket->>Service: sendMessage(chatId, message)
    Service->>Service: Validate message.isValid()
    Service->>DB: insertMessage(chatId, message)
    DB-->>Service: success
    Service->>Service: Broadcast NEW_MESSAGE event
    Service-->>WebSocket: success
    WebSocket-->>Client: MESSAGE_SENT response
```

## Components and Interfaces

### 1. WebSocketSession::handleSendMessage (main_server.cpp)

Текущая реализация:
```cpp
void handleSendMessage(const json& msg) {
    std::string chatId = msg.at("chatId");
    std::string text = msg.value("text", "");

    Message message;
    message.id = Utils::generateUUID();
    message.senderId = currentUserId_;
    message.text = text;  // Empty for voice messages
    message.timestamp = Utils::getCurrentTimestamp();
    // BUG: voiceData is NOT parsed!
    
    service_.sendMessage(chatId, message);  // Fails validation
}
```

Исправленная реализация:
```cpp
void handleSendMessage(const json& msg) {
    std::string chatId = msg.at("chatId");
    std::string text = msg.value("text", "");

    Message message;
    message.id = Utils::generateUUID();
    message.senderId = currentUserId_;
    message.text = text;
    message.timestamp = Utils::getCurrentTimestamp();

    // Parse voiceData if present
    if (msg.contains("voiceData") && !msg.at("voiceData").is_null()) {
        auto voiceJson = msg.at("voiceData");
        VoiceMetadata voice;
        voice.fileId = voiceJson.value("fileId", "");
        voice.durationSecs = voiceJson.value("durationSecs", 0);
        voice.mimeType = voiceJson.value("mimeType", "audio/wav");
        voice.url = voiceJson.value("url", "");
        
        if (voice.isValid()) {
            message.voiceData = voice;
        }
    }

    // Handle reply if present (existing code)
    // ...

    service_.sendMessage(chatId, message);
}
```

### 2. JsonHandler (json_handler.cpp)

Существующие функции уже корректно обрабатывают voiceData:
- `messageToJson()` - сериализует voiceData в JSON
- `jsonToMessage()` - десериализует voiceData из JSON
- `voiceMetadataToJson()` - сериализует VoiceMetadata
- `jsonToVoiceMetadata()` - десериализует VoiceMetadata

### 3. Database (database.cpp)

Существующая реализация уже корректно сохраняет voiceData:
- `insertMessage()` - сохраняет voice_file_id, voice_duration, voice_mime_type
- `getMessages()` - восстанавливает voiceData из колонок

## Data Models

### Message Validation Flow

```cpp
// types.h - Message::isValid()
bool isValid() const {
    return !id.empty() && !senderId.empty() &&
           (!text.empty() || imageUrl.has_value() || isVoiceMessage());
}

// isVoiceMessage() returns true if voiceData is set and valid
bool isVoiceMessage() const {
    return voiceData.has_value() && voiceData->isValid();
}

// VoiceMetadata::isValid()
bool isValid() const {
    return !fileId.empty() && durationSecs > 0 && !mimeType.empty();
}
```

### JSON Request Format

```json
{
    "type": "SEND_MESSAGE",
    "chatId": "uuid-of-chat",
    "text": "",
    "voiceData": {
        "fileId": "uuid-of-audio-file",
        "durationSecs": 5,
        "mimeType": "audio/wav",
        "url": "/api/audio/uuid-of-audio-file"
    }
}
```

## Correctness Properties

*A property is a characteristic or behavior that should hold true across all valid executions of a system—essentially, a formal statement about what the system should do. Properties serve as the bridge between human-readable specifications and machine-verifiable correctness guarantees.*

### Property 1: Voice Metadata Parsing Round-Trip

*For any* valid VoiceMetadata object, serializing to JSON and parsing back SHALL produce an equivalent VoiceMetadata object with the same fileId, durationSecs, mimeType, and url.

**Validates: Requirements 1.1, 1.2, 1.3**

### Property 2: Voice Message Validation with Empty Text

*For any* Message with empty text but valid voiceData (non-empty fileId, positive durationSecs, non-empty mimeType), the isValid() method SHALL return true.

**Validates: Requirements 2.1**

### Property 3: Voice Message Database Round-Trip

*For any* valid voice message stored in the database, retrieving it SHALL return a message with equivalent voiceData (same fileId, durationSecs, mimeType).

**Validates: Requirements 3.1, 3.2**

### Property 4: Voice Message Broadcast Contains Metadata Only

*For any* voice message broadcast event, the payload SHALL contain voiceData with fileId, durationSecs, mimeType, and url, but SHALL NOT contain base64-encoded audio data.

**Validates: Requirements 4.1, 4.2, 4.3**

## Error Handling

| Scenario | Handling |
|----------|----------|
| voiceData field missing | Treat as text message (existing behavior) |
| voiceData.fileId empty | VoiceMetadata::isValid() returns false, message rejected |
| voiceData.durationSecs <= 0 | VoiceMetadata::isValid() returns false, message rejected |
| voiceData.mimeType empty | VoiceMetadata::isValid() returns false, message rejected |
| Database insert fails | Return error to client, no broadcast |

## Testing Strategy

### Unit Tests

- `handleSendMessage` with voiceData: Verify message.voiceData is set
- `handleSendMessage` without voiceData: Verify existing text message behavior
- `VoiceMetadata::isValid()`: Edge cases (empty fileId, zero duration)

### Property-Based Tests

Используем Google Test с ручной генерацией тестовых данных (C++ не имеет стандартной PBT библиотеки):

1. **Voice metadata round-trip**: Generate random VoiceMetadata, serialize/deserialize, compare
2. **Message validation**: Generate messages with various combinations of text/voiceData
3. **Database round-trip**: Insert and retrieve voice messages, compare voiceData

### Integration Tests

- Full flow: Client sends voice message → Server saves → Client retrieves → voiceData preserved
- Chat switch: Send voice message → Switch chat → Return → Voice message still visible

### Configuration

- Property tests: minimum 100 iterations per property
- Test tag format: **Feature: voice-message-persistence, Property {N}: {description}**
