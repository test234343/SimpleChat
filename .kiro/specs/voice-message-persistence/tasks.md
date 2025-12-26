# Implementation Plan: Voice Message Persistence

## Overview

Исправление бага с сохранением голосовых сообщений. Основное изменение - добавить парсинг `voiceData` в `handleSendMessage` на сервере.

## Tasks

- [x] 1. Добавить парсинг voiceData в handleSendMessage
  - [x] 1.1 Обновить handleSendMessage в main_server.cpp
    - Добавить проверку наличия поля voiceData в JSON
    - Парсить voiceData в структуру VoiceMetadata
    - Установить message.voiceData если данные валидны
    - _Requirements: 1.1, 1.2, 1.3, 1.4_
  - [ ]* 1.2 Написать unit test для handleSendMessage с voiceData
    - Проверить что voiceData корректно парсится
    - Проверить что сообщение без voiceData работает как раньше
    - _Requirements: 1.1, 1.2_

- [ ] 2. Checkpoint - Проверить работу
  - Пересобрать сервер
  - Протестировать отправку голосового сообщения
  - Проверить что сообщение сохраняется при смене чата
  - Ensure all tests pass, ask the user if questions arise.

## Notes

- Tasks marked with `*` are optional and can be skipped for faster MVP
- Изменение минимальное - только один файл main_server.cpp
- Остальные компоненты (Database, JsonHandler, ChatService) уже корректно работают с voiceData
