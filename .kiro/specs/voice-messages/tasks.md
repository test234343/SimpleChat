# Implementation Plan: Voice Messages System

## Overview

Реализация системы голосовых сообщений с файловым хранилищем и HTTP API. Задачи организованы для инкрементальной разработки: сначала серверная часть (хранилище, API), затем клиентская интеграция.

## Tasks

- [x] 1. Создать структуру VoiceMetadata и расширить Message
  - Добавить `VoiceMetadata` в `include/types.h`
  - Расширить структуру `Message` полем `voiceData`
  - Обновить `isValid()` для поддержки голосовых сообщений
  - _Requirements: 4.4_

- [x] 2. Реализовать AudioStorage на сервере
  - [x] 2.1 Создать класс AudioStorage с базовыми операциями
    - Создать `include/audio_storage.h` и `src/audio_storage.cpp`
    - Реализовать `storeAudio()`, `getAudio()`, `getFilePath()`, `deleteAudio()`
    - Реализовать генерацию пути по дате (YYYY/MM/DD)
    - _Requirements: 1.1, 1.2, 1.6_
  - [ ]* 2.2 Написать property test для уникальности fileId
    - **Property 1: File ID Uniqueness**
    - **Validates: Requirements 1.2**
  - [x] 2.3 Реализовать валидацию размера и формата
    - Добавить `isValidSize()` (max 10MB)
    - Добавить `isValidFormat()` для WAV
    - _Requirements: 1.4, 1.5, 2.5_
  - [ ]* 2.4 Написать property test для валидации размера
    - **Property 2: Size Validation**
    - **Validates: Requirements 1.4, 1.5**

- [ ] 3. Checkpoint - Проверить AudioStorage
  - Убедиться, что все тесты проходят
  - Спросить пользователя при возникновении вопросов

- [x] 4. Добавить HTTP сервер для аудио API
  - [x] 4.1 Интегрировать HTTP listener в main_server.cpp
    - Добавить HTTP endpoint handler рядом с WebSocket
    - Настроить маршрутизацию для `/api/audio/*`
    - _Requirements: 2.1, 3.1_
  - [x] 4.2 Реализовать POST /api/audio/upload
    - Парсинг multipart/form-data
    - Валидация и сохранение через AudioStorage
    - Возврат JSON с fileId и URL
    - _Requirements: 2.2, 2.3, 2.4_
  - [ ]* 4.3 Написать property test для upload response
    - **Property 4: Upload Response Completeness**
    - **Validates: Requirements 2.3, 2.4**
  - [x] 4.4 Реализовать GET /api/audio/{fileId}
    - Стриминг файла с правильными заголовками
    - Поддержка Range requests
    - Обработка 404 для несуществующих файлов
    - _Requirements: 3.2, 3.3, 3.4, 3.5_
  - [ ]* 4.5 Написать property test для download headers
    - **Property 7: Download Response Headers**
    - **Validates: Requirements 3.2, 3.5**
  - [x] 4.6 Добавить аутентификацию для API
    - Проверка токена в заголовке Authorization
    - Возврат 401 для неавторизованных запросов
    - _Requirements: 2.6_
  - [ ]* 4.7 Написать property test для аутентификации
    - **Property 6: Authentication Required**
    - **Validates: Requirements 2.6**

- [ ] 5. Checkpoint - Проверить HTTP API
  - Убедиться, что все тесты проходят
  - Спросить пользователя при возникновении вопросов

- [x] 6. Обновить схему базы данных
  - [x] 6.1 Добавить колонки для voice metadata в messages
    - Добавить `voice_file_id`, `voice_duration`, `voice_mime_type`
    - Создать индекс для voice_file_id
    - _Requirements: 4.1_
  - [x] 6.2 Обновить Database методы для voice messages
    - Обновить `insertMessage()` для сохранения voice metadata
    - Обновить `getMessages()` для загрузки voice metadata
    - _Requirements: 4.1, 4.5_
  - [ ]* 6.3 Написать property test для metadata-only storage
    - **Property 9: Metadata-Only Storage**
    - **Validates: Requirements 4.1, 4.2**

- [-] 7. Обновить ChatService и JsonHandler
  - [x] 7.1 Обновить JsonHandler для VoiceMetadata
    - Добавить `voiceMetadataToJson()` и `jsonToVoiceMetadata()`
    - Обновить `messageToJson()` для включения voiceData
    - _Requirements: 4.3, 4.4_
  - [ ]* 7.2 Написать property test для event payload size
    - **Property 10: Event Payload Size**
    - **Validates: Requirements 4.3, 4.4**
  - [x] 7.3 Обновить ChatService для voice messages
    - Обновить `sendMessage()` для обработки voice metadata
    - Убедиться, что broadcast не содержит аудио данных
    - _Requirements: 4.3_

- [ ] 8. Checkpoint - Проверить серверную часть
  - Убедиться, что все тесты проходят
  - Спросить пользователя при возникновении вопросов

- [x] 9. Создать HttpClient на клиенте
  - [x] 9.1 Создать класс HttpClient
    - Создать `include/HttpClient.h` и `src/HttpClient.cpp`
    - Реализовать `uploadAudio()` с progress signals
    - Реализовать `downloadAudio()` с progress signals
    - _Requirements: 2.1, 3.1_
  - [x] 9.2 Добавить retry логику для upload
    - Реализовать до 3 попыток при ошибках
    - Добавить exponential backoff
    - _Requirements: 8.1_
  - [ ]* 9.3 Написать property test для retry логики
    - **Property 15: Upload Retry Logic**
    - **Validates: Requirements 8.1**

- [x] 10. Создать AudioCache на клиенте
  - [x] 10.1 Реализовать AudioCache singleton
    - Создать `include/AudioCache.h` и `src/AudioCache.cpp`
    - Реализовать LRU кэширование с лимитом 50MB
    - _Requirements: 6.5_
  - [ ]* 10.2 Написать property test для кэширования
    - **Property 13: Audio Caching**
    - **Validates: Requirements 6.5**

- [x] 11. Обновить VoiceRecorder
  - [x] 11.1 Добавить метод getRecordedAudioData()
    - Возвращать QByteArray вместо Base64 string
    - Добавить signal `readyToUpload()`
    - _Requirements: 5.6_
  - [ ]* 11.2 Написать property test для лимита длительности
    - **Property 12: Recording Duration Limit**
    - **Validates: Requirements 5.4**

- [x] 12. Обновить VoicePlayer
  - [x] 12.1 Интегрировать с HttpClient и AudioCache
    - Загружать аудио через HttpClient
    - Использовать AudioCache для кэширования
    - _Requirements: 6.2, 6.5_
  - [x] 12.2 Добавить форматирование длительности
    - Реализовать MM:SS формат с zero-padding
    - _Requirements: 7.2_
  - [ ]* 12.3 Написать property test для форматирования
    - **Property 14: Duration Formatting**
    - **Validates: Requirements 7.2**

- [ ] 13. Checkpoint - Проверить клиентские компоненты
  - Убедиться, что все тесты проходят
  - Спросить пользователя при возникновении вопросов

- [-] 14. Интегрировать в MainWindow
  - [x] 14.1 Обновить sendVoiceMessage()
    - Загружать аудио через HttpClient
    - Отправлять сообщение с metadata после успешной загрузки
    - _Requirements: 5.6, 4.1_
  - [x] 14.2 Обновить отображение голосовых сообщений
    - Показывать иконку микрофона и длительность
    - Интегрировать VoicePlayer для воспроизведения
    - _Requirements: 7.1, 7.2, 7.3_
  - [x] 14.3 Добавить обработку ошибок загрузки
    - Показывать toast при ошибках
    - Сохранять локально при неудаче
    - _Requirements: 8.1, 8.2_

- [ ] 15. Написать интеграционный property test
  - [ ]* 15.1 Round-trip test для аудио данных
    - **Property 16: Round-trip Consistency**
    - **Validates: Requirements 1.1, 3.1**
  - [ ]* 15.2 Property test для полноты metadata
    - **Property 11: Voice Metadata Completeness**
    - **Validates: Requirements 4.4, 4.5**

- [x] 16. Final Checkpoint - Полная проверка ✅
  - Убедиться, что все тесты проходят
  - Проверить работу голосовых сообщений end-to-end
  - Спросить пользователя при возникновении вопросов
  - **Completed**: All voice message components implemented and integrated

## Notes

- Задачи с `*` являются опциональными (тесты) и могут быть пропущены для быстрого MVP
- Каждая задача ссылается на конкретные требования для трaceability
- Checkpoints позволяют валидировать прогресс инкрементально
- Property tests используют RapidCheck или аналогичную библиотеку для C++
