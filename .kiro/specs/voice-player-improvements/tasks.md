# Implementation Plan: Voice Player Improvements

## Overview

Реализация компактного отображения голосовых сообщений и плавной анимации waveform. Изменения затрагивают MessageDelegate, MessageData, MessageModel и VoicePlayer.

## Tasks

- [x] 1. Добавить константы для компактного layout голосовых сообщений
  - Добавить namespace `VoiceLayout` в MessageDelegate.h с константами размеров
  - VOICE_MAX_WIDTH = 280, VOICE_MIN_WIDTH = 180, VOICE_CONTENT_HEIGHT = 48
  - VOICE_PLAY_BUTTON_SIZE = 32, BAR_WIDTH = 2, BAR_SPACING = 2
  - _Requirements: 1.1, 1.2, 1.3, 1.4, 3.5_

- [x] 2. Обновить MessageData для миллисекундной точности
  - [x] 2.1 Изменить voicePlaybackProgress на double
    - Добавить voiceCurrentPositionMs (qint64) вместо voiceCurrentPosition (int)
    - Добавить helper метод voiceCurrentPositionSecs()
    - _Requirements: 2.2_
  - [ ]* 2.2 Написать property test для точности прогресса
    - **Property: Playback progress precision**
    - **Validates: Requirements 2.2**

- [x] 3. Обновить calculateBubbleRect для голосовых сообщений
  - [x] 3.1 Реализовать компактные размеры для voice messages
    - Использовать VoiceLayout константы вместо общих
    - Ограничить ширину до min(50% container, VOICE_MAX_WIDTH)
    - Установить фиксированную высоту VOICE_CONTENT_HEIGHT
    - _Requirements: 1.1, 1.2, 1.3, 1.5_
  - [ ]* 3.2 Написать property test для ограничений ширины
    - **Property 1: Voice Bubble Width Constraints**
    - **Validates: Requirements 1.1, 1.2, 1.5**

- [x] 4. Обновить sizeHint для голосовых сообщений
  - Использовать VOICE_CONTENT_HEIGHT для расчёта высоты
  - _Requirements: 1.3_

- [x] 5. Обновить drawVoiceMessage для компактного отображения
  - [x] 5.1 Уменьшить размер кнопки play до 32px
    - Обновить playButtonSize и связанные расчёты
    - _Requirements: 1.4_
  - [x] 5.2 Оптимизировать отрисовку waveform
    - Использовать BAR_WIDTH и BAR_SPACING из VoiceLayout
    - Ограничить количество полосок до 20-40
    - Использовать детерминистичный алгоритм для высот (hash от senderId + timestamp)
    - _Requirements: 3.3, 3.4, 3.5_
  - [ ]* 5.3 Написать property test для количества полосок
    - **Property 7: Waveform Bar Count Bounds**
    - **Validates: Requirements 3.4**

- [x] 6. Добавить метод updateVoiceProgress в MessageModel
  - [x] 6.1 Реализовать updateVoiceProgress(index, progressMs, durationMs)
    - Обновить voicePlaybackProgress и voiceCurrentPositionMs в MessageData
    - Emit dataChanged для конкретного индекса
    - _Requirements: 2.3_
  - [x] 6.2 Реализовать setVoicePlaying(index, isPlaying)
    - Обновить isVoicePlaying в MessageData
    - Emit dataChanged для конкретного индекса
    - _Requirements: 2.5_

- [x] 7. Добавить таймер для плавных обновлений в VoicePlayer
  - [x] 7.1 Создать QTimer с интервалом 50ms
    - Добавить m_progressTimer в VoicePlayer
    - Запускать при play(), останавливать при pause()/stop()
    - _Requirements: 2.1_
  - [x] 7.2 Добавить сигнал positionChangedMs
    - Emit positionChangedMs(positionMs, durationMs) из таймера
    - _Requirements: 2.1, 2.3_

- [x] 8. Интегрировать обновления прогресса в MainWindow
  - Подключить VoicePlayer::positionChangedMs к MessageModel::updateVoiceProgress
  - Подключить VoicePlayer::playingChanged к MessageModel::setVoicePlaying
  - _Requirements: 2.3_

- [ ] 9. Checkpoint - Проверить работу
  - Ensure all tests pass, ask the user if questions arise.
  - Визуально проверить компактный размер и плавность анимации

## Notes

- Tasks marked with `*` are optional and can be skipped for faster MVP
- Изменения в MessageDelegate требуют перекомпиляции UI
- Таймер 50ms даёт ~20 FPS для анимации waveform
- Property tests используют RapidCheck или аналогичную библиотеку

