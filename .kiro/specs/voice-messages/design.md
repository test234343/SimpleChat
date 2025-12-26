# Design Document: Voice Messages System

## Overview

Данный документ описывает архитектуру системы голосовых сообщений для SimpleChat. Ключевое изменение — переход от inline хранения Base64 аудио данных к файловому хранилищу с HTTP API для загрузки/скачивания. Это решает проблемы таймаутов и блокировки WebSocket соединения при отправке больших аудио файлов.

## Architecture

```mermaid
flowchart TB
    subgraph Client["Qt Client"]
        VR[VoiceRecorder]
        VP[VoicePlayer]
        MW[MainWindow]
        HC[HttpClient]
    end
    
    subgraph Server["C++ Server"]
        WS[WebSocket Server]
        HTTP[HTTP Server]
        CS[ChatService]
        AS[AudioStorage]
        DB[(SQLite DB)]
        FS[(File System)]
    end
    
    VR -->|"1. Record audio"| MW
    MW -->|"2. Upload via HTTP"| HTTP
    HTTP -->|"3. Store file"| AS
    AS -->|"4. Save to disk"| FS
    AS -->|"5. Return fileId"| HTTP
    HTTP -->|"6. fileId + URL"| MW
    MW -->|"7. Send message (metadata only)"| WS
    WS -->|"8. Store message"| CS
    CS -->|"9. Save metadata"| DB
    CS -->|"10. Broadcast event"| WS
    
    VP -->|"Download audio"| HTTP
    HTTP -->|"Stream file"| AS
    AS -->|"Read from disk"| FS
```

## Components and Interfaces

### 1. AudioStorage (Server)

Компонент для хранения и управления аудио файлами.

```cpp
class AudioStorage {
public:
    explicit AudioStorage(const std::string& basePath);
    
    // Store audio file, returns fileId
    std::string storeAudio(const std::vector<uint8_t>& data, 
                           const std::string& mimeType);
    
    // Retrieve audio file by ID
    std::optional<std::vector<uint8_t>> getAudio(const std::string& fileId);
    
    // Get file path for streaming
    std::optional<std::string> getFilePath(const std::string& fileId);
    
    // Delete audio file
    bool deleteAudio(const std::string& fileId);
    
    // Validate file size (max 10MB)
    static bool isValidSize(size_t bytes);
    
    // Validate audio format
    static bool isValidFormat(const std::vector<uint8_t>& data);
    
private:
    std::string basePath_;
    std::string generateFilePath(const std::string& fileId);
};
```

### 2. VoiceMetadata (Shared)

Структура метаданных голосового сообщения.

```cpp
struct VoiceMetadata {
    std::string fileId;      // UUID файла
    int durationSecs;        // Длительность в секундах
    std::string mimeType;    // "audio/wav"
    std::string url;         // URL для скачивания
    
    bool isValid() const {
        return !fileId.empty() && durationSecs > 0 && !mimeType.empty();
    }
    
    // Serialize to JSON
    nlohmann::json toJson() const;
    
    // Deserialize from JSON
    static VoiceMetadata fromJson(const nlohmann::json& j);
};
```

### 3. HTTP Audio API (Server)

REST API для работы с аудио файлами.

```
POST /api/audio/upload
  Headers: Authorization: Bearer <token>
  Body: multipart/form-data
    - file: audio file (WAV)
    - duration: integer (seconds)
  Response: { "fileId": "uuid", "url": "/api/audio/{fileId}" }

GET /api/audio/{fileId}
  Headers: Authorization: Bearer <token>
  Response: audio/wav stream
  Supports: Range requests
```

### 4. Extended Message Structure

Расширение структуры сообщения для поддержки голосовых сообщений.

```cpp
struct Message {
    std::string id;
    std::string senderId;
    std::string text;
    std::optional<std::string> imageUrl;
    std::optional<VoiceMetadata> voiceData;  // NEW: Voice message metadata
    int64_t timestamp;
    std::optional<ReplyContext> replyTo;
    
    bool isVoiceMessage() const {
        return voiceData.has_value();
    }
    
    bool isValid() const {
        return !id.empty() && !senderId.empty() &&
               (!text.empty() || imageUrl.has_value() || voiceData.has_value());
    }
};
```

### 5. HttpClient (Client)

HTTP клиент для загрузки/скачивания аудио.

```cpp
class HttpClient : public QObject {
    Q_OBJECT
public:
    explicit HttpClient(const QString& baseUrl, QObject* parent = nullptr);
    
    // Upload audio file
    void uploadAudio(const QByteArray& audioData, int durationSecs);
    
    // Download audio file
    void downloadAudio(const QString& fileId);
    
    // Set authentication token
    void setAuthToken(const QString& token);
    
signals:
    void uploadComplete(const QString& fileId, const QString& url);
    void uploadFailed(const QString& error);
    void downloadComplete(const QString& fileId, const QByteArray& data);
    void downloadFailed(const QString& fileId, const QString& error);
    void uploadProgress(int percent);
    void downloadProgress(const QString& fileId, int percent);
    
private:
    QNetworkAccessManager* networkManager_;
    QString baseUrl_;
    QString authToken_;
};
```

### 6. Updated VoiceRecorder (Client)

Обновлённый рекордер с поддержкой HTTP загрузки.

```cpp
class VoiceRecorder : public QObject {
    // ... existing interface ...
    
    // NEW: Get raw audio data for upload
    QByteArray getRecordedAudioData() const;
    
signals:
    // ... existing signals ...
    
    // NEW: Signal when ready to upload
    void readyToUpload(const QByteArray& audioData, int durationSecs);
};
```

### 7. AudioCache (Client)

Кэш для загруженных аудио файлов.

```cpp
class AudioCache {
public:
    static AudioCache& instance();
    
    // Store audio in cache
    void store(const QString& fileId, const QByteArray& data);
    
    // Get audio from cache
    std::optional<QByteArray> get(const QString& fileId);
    
    // Check if audio is cached
    bool contains(const QString& fileId);
    
    // Clear cache
    void clear();
    
    // Set max cache size (bytes)
    void setMaxSize(size_t bytes);
    
private:
    QMap<QString, QByteArray> cache_;
    size_t maxSize_ = 50 * 1024 * 1024; // 50MB default
    size_t currentSize_ = 0;
};
```

## Data Models

### Database Schema Extension

```sql
-- Add voice_data column to messages table
ALTER TABLE messages ADD COLUMN voice_file_id TEXT;
ALTER TABLE messages ADD COLUMN voice_duration INTEGER;
ALTER TABLE messages ADD COLUMN voice_mime_type TEXT;

-- Index for voice messages
CREATE INDEX IF NOT EXISTS idx_messages_voice ON messages(voice_file_id) 
    WHERE voice_file_id IS NOT NULL;
```

### File Storage Structure

```
data/
├── chat.db
└── audio/
    └── 2025/
        └── 12/
            └── 25/
                ├── a1b2c3d4-e5f6-7890-abcd-ef1234567890.wav
                └── b2c3d4e5-f6a7-8901-bcde-f12345678901.wav
```

### JSON Message Format (WebSocket)

```json
{
  "id": "msg-uuid",
  "senderId": "user-uuid",
  "text": "",
  "voiceData": {
    "fileId": "audio-uuid",
    "durationSecs": 15,
    "mimeType": "audio/wav",
    "url": "/api/audio/audio-uuid"
  },
  "timestamp": 1735156800000
}
```

## Correctness Properties

*A property is a characteristic or behavior that should hold true across all valid executions of a system—essentially, a formal statement about what the system should do. Properties serve as the bridge between human-readable specifications and machine-verifiable correctness guarantees.*

### Property 1: File ID Uniqueness

*For any* two audio files uploaded to the system, their generated fileIds SHALL be unique (no collisions).

**Validates: Requirements 1.2**

### Property 2: Size Validation

*For any* audio file, if its size exceeds 10MB, the upload SHALL be rejected; if its size is ≤ 10MB and format is valid, the upload SHALL succeed.

**Validates: Requirements 1.4, 1.5**

### Property 3: Date-based Storage Path

*For any* uploaded audio file, the storage path SHALL contain the current date in YYYY/MM/DD format.

**Validates: Requirements 1.6**

### Property 4: Upload Response Completeness

*For any* successful audio upload, the response SHALL contain both a non-empty fileId and a valid URL; for any failed upload, the response SHALL contain an error code and message.

**Validates: Requirements 2.3, 2.4**

### Property 5: Format Validation

*For any* uploaded file, if it is not a valid audio format (WAV), the upload SHALL be rejected with an appropriate error.

**Validates: Requirements 2.5**

### Property 6: Authentication Required

*For any* upload or download request without a valid authentication token, the API SHALL return 401 Unauthorized.

**Validates: Requirements 2.6**

### Property 7: Download Response Headers

*For any* successful audio download, the response SHALL include correct Content-Type header (audio/wav) and Cache-Control header.

**Validates: Requirements 3.2, 3.5**

### Property 8: File Not Found Handling

*For any* download request with a non-existent fileId, the API SHALL return 404 Not Found.

**Validates: Requirements 3.3**

### Property 9: Metadata-Only Storage

*For any* voice message stored in the database, the record SHALL contain only metadata (fileId, duration, mimeType) and SHALL NOT contain Base64 audio data in any field.

**Validates: Requirements 4.1, 4.2**

### Property 10: Event Payload Size

*For any* voice message broadcast event, the payload size SHALL be less than 1KB (metadata only, no audio data).

**Validates: Requirements 4.3, 4.4**

### Property 11: Voice Metadata Completeness

*For any* voice message retrieved from the system, the voiceData field SHALL contain all required fields: fileId (non-empty string), durationSecs (positive integer), mimeType (non-empty string).

**Validates: Requirements 4.4, 4.5**

### Property 12: Recording Duration Limit

*For any* voice recording, the duration SHALL NOT exceed 300 seconds (5 minutes).

**Validates: Requirements 5.4**

### Property 13: Audio Caching

*For any* voice message played twice, the second playback SHALL NOT trigger a new download request if the first download succeeded.

**Validates: Requirements 6.5**

### Property 14: Duration Formatting

*For any* duration in seconds, the formatted string SHALL be in MM:SS format with zero-padding (e.g., "01:05" for 65 seconds).

**Validates: Requirements 7.2**

### Property 15: Upload Retry Logic

*For any* failed upload, the system SHALL retry up to 3 times before reporting failure to the user.

**Validates: Requirements 8.1**

### Property 16: Round-trip Consistency

*For any* valid audio data uploaded to the system, downloading the same file by fileId SHALL return identical audio data.

**Validates: Requirements 1.1, 3.1**

## Error Handling

### Upload Errors

| Error Code | Description | Client Action |
|------------|-------------|---------------|
| 400 | Invalid file format | Show error, don't retry |
| 401 | Unauthorized | Re-authenticate |
| 413 | File too large | Show error, don't retry |
| 500 | Server error | Retry up to 3 times |
| Network | Connection failed | Retry with backoff |

### Download Errors

| Error Code | Description | Client Action |
|------------|-------------|---------------|
| 401 | Unauthorized | Re-authenticate |
| 404 | File not found | Show "Audio unavailable" |
| 500 | Server error | Retry up to 3 times |
| Network | Connection failed | Show error, offer retry |

### Local Fallback

При неудачной загрузке после всех попыток:
1. Сохранить аудио локально в `%TEMP%/simplechat/pending/`
2. Показать уведомление пользователю
3. При восстановлении сети предложить повторить загрузку

## Testing Strategy

### Unit Tests

- AudioStorage: file operations, path generation, validation
- VoiceMetadata: serialization/deserialization
- AudioCache: LRU eviction, size limits
- Duration formatting function

### Property-Based Tests

Используем библиотеку для property-based testing (например, RapidCheck для C++):

1. **File ID uniqueness**: Generate many uploads, verify no collisions
2. **Size validation**: Generate files of various sizes, verify correct accept/reject
3. **Round-trip**: Upload random audio, download, compare bytes
4. **Metadata completeness**: Generate voice messages, verify all fields present
5. **Duration formatting**: Generate random durations, verify MM:SS format

### Integration Tests

- Full upload → message → download flow
- WebSocket event broadcasting with voice messages
- Client-server authentication flow
- Error recovery scenarios

### Configuration

- Property tests: minimum 100 iterations per property
- Test tag format: **Feature: voice-messages, Property {N}: {description}**
