# Requirements Document

## Introduction

Данный документ описывает требования к исправлению проблемы с сохранением голосовых сообщений. Текущая реализация имеет критический баг: голосовые сообщения не сохраняются в базе данных на сервере, что приводит к их исчезновению при смене чата или перезагрузке приложения.

Корневая причина: функция `handleSendMessage` на сервере не обрабатывает поле `voiceData` из JSON-запроса клиента, поэтому объект `Message` создаётся без голосовых метаданных и не проходит валидацию `isValid()`.

## Glossary

- **Voice_Message**: Сообщение, содержащее голосовые метаданные (fileId, duration, mimeType)
- **Voice_Metadata**: Структура VoiceMetadata с информацией о голосовом файле
- **Chat_Service**: Серверный компонент для обработки сообщений
- **WebSocket_Session**: Сессия WebSocket для обработки клиентских запросов
- **Message_Validation**: Проверка корректности сообщения через метод isValid()

## Requirements

### Requirement 1: Парсинг голосовых метаданных на сервере

**User Story:** As a user, I want my voice messages to be saved on the server, so that they persist when I switch chats or restart the application.

#### Acceptance Criteria

1. WHEN a SEND_MESSAGE request contains voiceData field, THE WebSocket_Session SHALL parse the voiceData JSON into VoiceMetadata structure
2. WHEN voiceData is parsed, THE WebSocket_Session SHALL set the voiceData field in the Message object
3. THE Voice_Metadata SHALL contain fileId, durationSecs, mimeType, and url fields
4. IF voiceData.fileId is empty, THEN THE WebSocket_Session SHALL reject the message with an error

### Requirement 2: Валидация голосовых сообщений

**User Story:** As a developer, I want voice messages to be properly validated, so that only valid voice messages are stored.

#### Acceptance Criteria

1. THE Message_Validation SHALL accept messages with valid voiceData even if text is empty
2. WHEN a message has voiceData, THE Voice_Metadata SHALL be validated using VoiceMetadata::isValid()
3. IF voiceData is present but invalid, THEN THE Chat_Service SHALL reject the message with "Invalid voice message data" error

### Requirement 3: Сохранение голосовых сообщений в базе данных

**User Story:** As a user, I want voice messages to be stored in the database, so that I can access them later.

#### Acceptance Criteria

1. WHEN a voice message is sent, THE Chat_Service SHALL store the voiceData metadata in the database
2. WHEN messages are retrieved, THE Chat_Service SHALL include voiceData metadata in the response
3. THE Database SHALL store voiceData as JSON in the messages table

### Requirement 4: Трансляция голосовых сообщений

**User Story:** As a user, I want to receive voice messages from other users in real-time.

#### Acceptance Criteria

1. WHEN a voice message is saved, THE Chat_Service SHALL broadcast the message with voiceData to all chat participants
2. THE broadcast payload SHALL include voiceData with fileId, durationSecs, mimeType, and url
3. THE broadcast SHALL NOT include the actual audio data (only metadata)
