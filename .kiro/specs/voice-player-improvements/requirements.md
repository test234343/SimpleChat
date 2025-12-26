# Requirements Document

## Introduction

Данный документ описывает требования к улучшению отображения голосовых сообщений в чат-приложении SimpleChat. Текущая реализация имеет две проблемы:
1. Голосовые сообщения занимают слишком много места по сравнению с текстовыми сообщениями
2. Анимация waveform обновляется дискретно (раз в секунду), что создаёт дёрганый визуальный эффект

## Glossary

- **Voice_Message_Bubble**: Пузырь сообщения, содержащий голосовое сообщение с кнопкой воспроизведения и waveform
- **Waveform_Visualization**: Визуализация звуковой волны в виде вертикальных полосок
- **Playback_Progress**: Прогресс воспроизведения голосового сообщения (0.0-1.0)
- **Message_Delegate**: Компонент Qt для отрисовки сообщений в списке
- **Voice_Player**: Виджет для воспроизведения голосовых сообщений

## Requirements

### Requirement 1: Компактный размер голосовых сообщений

**User Story:** As a user, I want voice messages to have a compact size similar to short text messages, so that the chat doesn't look cluttered with oversized voice bubbles.

#### Acceptance Criteria

1. THE Voice_Message_Bubble SHALL have a maximum width of 280 pixels
2. THE Voice_Message_Bubble SHALL have a minimum width of 180 pixels
3. THE Voice_Message_Bubble SHALL have a fixed height of 48 pixels for the content area
4. WHEN displaying a voice message, THE Message_Delegate SHALL use compact layout with smaller play button (32px)
5. THE Voice_Message_Bubble width SHALL NOT exceed 50% of the container width

### Requirement 2: Плавная анимация waveform

**User Story:** As a user, I want the waveform animation to be smooth during playback, so that I have a pleasant visual experience.

#### Acceptance Criteria

1. WHILE a voice message is playing, THE Waveform_Visualization SHALL update at least 20 times per second (50ms interval)
2. THE Playback_Progress SHALL be stored as a floating-point value with millisecond precision
3. WHEN the playback position changes, THE Message_Delegate SHALL receive updates via signal and trigger repaint
4. THE Waveform_Visualization SHALL smoothly transition the active/inactive bar colors based on precise progress
5. IF playback is paused, THEN THE Waveform_Visualization SHALL maintain its current position without animation

### Requirement 3: Оптимизация отрисовки waveform

**User Story:** As a developer, I want the waveform rendering to be efficient, so that smooth animation doesn't cause performance issues.

#### Acceptance Criteria

1. THE Message_Delegate SHALL only repaint the voice message item when playback progress changes
2. THE Waveform_Visualization SHALL use anti-aliased rendering for smooth bar edges
3. WHEN calculating bar heights, THE Message_Delegate SHALL use a deterministic algorithm based on message ID
4. THE Waveform_Visualization SHALL display between 20-40 bars depending on available width
5. EACH bar in the Waveform_Visualization SHALL have a width of 2-3 pixels with 1-2 pixel spacing

