# Requirements Document

## Introduction

Данный документ описывает требования к системе голосовых сообщений для чат-приложения SimpleChat. Текущая реализация имеет критическую проблему: аудио данные передаются inline в тексте сообщения (Base64), что приводит к таймаутам, ошибкам записи на сервере и блокировке чата. Новая архитектура предусматривает отдельное хранение аудио файлов и загрузку по запросу.

## Glossary

- **Voice_Message_System**: Система для записи, хранения, передачи и воспроизведения голосовых сообщений
- **Audio_Storage**: Файловое хранилище для аудио данных на сервере
- **Voice_Metadata**: Метаданные голосового сообщения (duration, fileId, mimeType)
- **Audio_API**: HTTP API для загрузки и скачивания аудио файлов
- **Voice_Recorder**: Клиентский компонент для записи аудио с микрофона
- **Voice_Player**: Клиентский компонент для воспроизведения голосовых сообщений
- **Message_Service**: Серверный сервис обработки сообщений

## Requirements

### Requirement 1: Хранение аудио файлов на сервере

**User Story:** As a system administrator, I want voice message audio data to be stored separately from message text, so that the system remains performant and stable.

#### Acceptance Criteria

1. THE Audio_Storage SHALL store audio files in a dedicated directory on the server filesystem
2. WHEN a voice message is uploaded, THE Audio_Storage SHALL generate a unique file identifier (UUID)
3. THE Audio_Storage SHALL support WAV audio format with configurable sample rate
4. WHEN storing an audio file, THE Audio_Storage SHALL validate file size does not exceed 10MB
5. IF an audio file exceeds the size limit, THEN THE Audio_Storage SHALL reject the upload with an error message
6. THE Audio_Storage SHALL organize files by date (YYYY/MM/DD subdirectories) for efficient management

### Requirement 2: HTTP API для загрузки аудио

**User Story:** As a client application, I want to upload voice recordings via HTTP, so that large audio data doesn't block the WebSocket connection.

#### Acceptance Criteria

1. THE Audio_API SHALL provide a POST endpoint for uploading audio files
2. WHEN uploading audio, THE Audio_API SHALL accept multipart/form-data with audio file and metadata
3. WHEN upload succeeds, THE Audio_API SHALL return a JSON response with fileId and file URL
4. IF upload fails, THEN THE Audio_API SHALL return an appropriate error code and message
5. THE Audio_API SHALL validate that the uploaded file is a valid audio format
6. WHEN processing upload, THE Audio_API SHALL authenticate the user via session token

### Requirement 3: HTTP API для скачивания аудио

**User Story:** As a client application, I want to download voice message audio on demand, so that chat loading remains fast.

#### Acceptance Criteria

1. THE Audio_API SHALL provide a GET endpoint for downloading audio files by fileId
2. WHEN downloading audio, THE Audio_API SHALL stream the file with appropriate Content-Type header
3. IF the requested file does not exist, THEN THE Audio_API SHALL return 404 Not Found
4. THE Audio_API SHALL support Range requests for partial content delivery
5. WHEN serving audio, THE Audio_API SHALL set Cache-Control headers for client-side caching

### Requirement 4: Интеграция с системой сообщений

**User Story:** As a user, I want voice messages to appear in chat like regular messages, so that I have a unified chat experience.

#### Acceptance Criteria

1. WHEN a voice message is sent, THE Message_Service SHALL store only metadata (fileId, duration, mimeType) in the message record
2. THE Message_Service SHALL NOT store Base64 audio data in the message text field
3. WHEN broadcasting a new voice message event, THE Message_Service SHALL include only metadata, not audio data
4. THE Voice_Metadata SHALL include: fileId (string), duration (integer seconds), mimeType (string)
5. WHEN retrieving messages, THE Message_Service SHALL return voice metadata for voice messages

### Requirement 5: Клиентская запись голосовых сообщений

**User Story:** As a user, I want to record voice messages using my microphone, so that I can send audio instead of typing.

#### Acceptance Criteria

1. WHEN the user presses the voice button, THE Voice_Recorder SHALL start recording audio from the microphone
2. WHILE recording, THE Voice_Recorder SHALL display recording duration in real-time
3. WHEN the user releases the voice button, THE Voice_Recorder SHALL stop recording
4. THE Voice_Recorder SHALL limit recording duration to 5 minutes maximum
5. IF recording exceeds 5 minutes, THEN THE Voice_Recorder SHALL automatically stop and prompt to send
6. WHEN recording completes, THE Voice_Recorder SHALL upload audio via Audio_API before sending message
7. IF microphone is unavailable, THEN THE Voice_Recorder SHALL display an error message

### Requirement 6: Клиентское воспроизведение голосовых сообщений

**User Story:** As a user, I want to play received voice messages, so that I can listen to audio content.

#### Acceptance Criteria

1. WHEN a voice message is displayed, THE Voice_Player SHALL show a play button and duration
2. WHEN the user clicks play, THE Voice_Player SHALL download audio from Audio_API and start playback
3. WHILE playing, THE Voice_Player SHALL display playback progress and elapsed time
4. WHEN the user clicks pause, THE Voice_Player SHALL pause playback at current position
5. THE Voice_Player SHALL cache downloaded audio to avoid re-downloading on replay
6. IF audio download fails, THEN THE Voice_Player SHALL display an error message

### Requirement 7: Отображение голосовых сообщений в UI

**User Story:** As a user, I want voice messages to be visually distinct from text messages, so that I can easily identify them.

#### Acceptance Criteria

1. THE Voice_Message_System SHALL display voice messages with a microphone icon
2. THE Voice_Message_System SHALL show message duration in MM:SS format
3. THE Voice_Message_System SHALL display a waveform visualization or progress bar
4. WHILE a voice message is playing, THE Voice_Message_System SHALL highlight the active message
5. THE Voice_Message_System SHALL support both dark and light themes for voice message UI

### Requirement 8: Обработка ошибок и восстановление

**User Story:** As a user, I want the system to handle errors gracefully, so that I don't lose my voice recordings.

#### Acceptance Criteria

1. IF audio upload fails, THEN THE Voice_Message_System SHALL retry upload up to 3 times
2. IF all upload retries fail, THEN THE Voice_Message_System SHALL save recording locally and notify user
3. WHEN network connection is restored, THE Voice_Message_System SHALL offer to retry failed uploads
4. IF audio playback fails, THEN THE Voice_Player SHALL display error and offer retry option
5. THE Voice_Message_System SHALL log all errors for debugging purposes
