# Design Document: Voice Player Improvements

## Overview

Данный документ описывает изменения в отображении голосовых сообщений для достижения компактного размера и плавной анимации waveform. Основные изменения затрагивают `MessageDelegate` (размеры и отрисовка) и `MessageModel` (сигналы для обновления прогресса воспроизведения).

## Architecture

```mermaid
flowchart TB
    subgraph UI["UI Layer"]
        MW[MainWindow]
        ML[MessageListView]
        MD[MessageDelegate]
    end
    
    subgraph Model["Model Layer"]
        MM[MessageModel]
        MData[MessageData]
    end
    
    subgraph Player["Voice Player"]
        VP[VoicePlayer]
        Timer[QTimer 50ms]
    end
    
    VP -->|"positionChanged(ms)"| MW
    MW -->|"updateVoiceProgress(index, progress)"| MM
    MM -->|"dataChanged(index)"| ML
    ML -->|"repaint item"| MD
    Timer -->|"tick"| VP
    MD -->|"drawVoiceMessage()"| MData
```

## Components and Interfaces

### 1. MessageDelegate Changes

Изменения констант для компактного отображения голосовых сообщений:

```cpp
namespace VoiceLayout {
    // Compact voice message dimensions
    constexpr int VOICE_MAX_WIDTH = 280;      // Maximum bubble width
    constexpr int VOICE_MIN_WIDTH = 180;      // Minimum bubble width
    constexpr int VOICE_CONTENT_HEIGHT = 48;  // Fixed content height
    constexpr int VOICE_PLAY_BUTTON_SIZE = 32; // Smaller play button
    
    // Waveform bar dimensions
    constexpr int BAR_WIDTH = 2;              // Bar width in pixels
    constexpr int BAR_SPACING = 2;            // Space between bars
    constexpr int BAR_MIN_HEIGHT = 4;         // Minimum bar height
    constexpr int BAR_MAX_HEIGHT = 20;        // Maximum bar height
    constexpr int MIN_BARS = 20;              // Minimum number of bars
    constexpr int MAX_BARS = 40;              // Maximum number of bars
}
```

### 2. MessageData Changes

Изменение типа прогресса для миллисекундной точности:

```cpp
struct MessageData {
    // ... existing fields ...
    
    // Voice playback state (updated)
    mutable bool isVoicePlaying = false;
    mutable double voicePlaybackProgress = 0.0;  // Changed from float to double
    mutable qint64 voiceCurrentPositionMs = 0;   // Milliseconds instead of seconds
    
    // Helper for display
    int voiceCurrentPositionSecs() const {
        return static_cast<int>(voiceCurrentPositionMs / 1000);
    }
};
```

### 3. MessageModel Signal Extension

Новый метод для обновления прогресса воспроизведения:

```cpp
class MessageModel : public QAbstractListModel {
    Q_OBJECT
public:
    // ... existing interface ...
    
    /**
     * @brief Update voice playback progress for a specific message
     * @param messageIndex Index of the message in the model
     * @param progressMs Current position in milliseconds
     * @param durationMs Total duration in milliseconds
     * 
     * Emits dataChanged for the specific index to trigger repaint.
     */
    void updateVoiceProgress(int messageIndex, qint64 progressMs, qint64 durationMs);
    
    /**
     * @brief Set voice playing state for a message
     * @param messageIndex Index of the message
     * @param isPlaying Whether voice is currently playing
     */
    void setVoicePlaying(int messageIndex, bool isPlaying);
};
```

### 4. VoicePlayer Timer Integration

Обновление VoicePlayer для более частых сигналов:

```cpp
class VoicePlayer : public QWidget {
    // ... existing interface ...
    
signals:
    // Updated signal with millisecond precision
    void positionChangedMs(qint64 positionMs, qint64 durationMs);
    
private:
    // Timer for smooth progress updates (50ms interval)
    QTimer* m_progressTimer;
    
    void setupProgressTimer();
    void onProgressTimerTick();
};
```

## Data Models

### Voice Message Layout Calculation

```cpp
QRect calculateVoiceBubbleRect(const QRect& containerRect, const MessageData& message) {
    using namespace VoiceLayout;
    
    // Calculate width: min(50% of container, VOICE_MAX_WIDTH)
    int maxWidth = qMin(containerRect.width() / 2, VOICE_MAX_WIDTH);
    int bubbleWidth = qMax(VOICE_MIN_WIDTH, maxWidth);
    
    // Fixed height
    int bubbleHeight = VOICE_CONTENT_HEIGHT + (2 * BUBBLE_PADDING_V);
    
    // Position based on direction
    int bubbleX;
    if (message.direction == MessageDirection::Incoming) {
        bubbleX = containerRect.left() + BUBBLE_MARGIN_SIDES;
    } else {
        bubbleX = containerRect.right() - BUBBLE_MARGIN_SIDES - bubbleWidth;
    }
    
    return QRect(bubbleX, bubbleY, bubbleWidth, bubbleHeight);
}
```

### Waveform Bar Generation

```cpp
struct WaveformBar {
    int x;
    int height;
    bool isActive;
};

std::vector<WaveformBar> generateWaveformBars(
    int availableWidth,
    double progress,
    const QString& messageId
) {
    using namespace VoiceLayout;
    
    // Calculate number of bars
    int totalBarWidth = BAR_WIDTH + BAR_SPACING;
    int numBars = qBound(MIN_BARS, availableWidth / totalBarWidth, MAX_BARS);
    
    // Determine which bars are active based on progress
    int activeBars = static_cast<int>(numBars * progress);
    
    std::vector<WaveformBar> bars;
    bars.reserve(numBars);
    
    // Generate deterministic heights based on message ID
    uint32_t seed = qHash(messageId);
    for (int i = 0; i < numBars; i++) {
        // Simple deterministic pseudo-random
        seed = seed * 1103515245 + 12345;
        int height = BAR_MIN_HEIGHT + (seed % (BAR_MAX_HEIGHT - BAR_MIN_HEIGHT));
        
        bars.push_back({
            i * totalBarWidth,
            height,
            i < activeBars
        });
    }
    
    return bars;
}
```

## Correctness Properties

*A property is a characteristic or behavior that should hold true across all valid executions of a system—essentially, a formal statement about what the system should do. Properties serve as the bridge between human-readable specifications and machine-verifiable correctness guarantees.*

### Property 1: Voice Bubble Width Constraints

*For any* voice message and any container width, the bubble width SHALL be:
- At least VOICE_MIN_WIDTH (180px)
- At most VOICE_MAX_WIDTH (280px)
- At most 50% of the container width

**Validates: Requirements 1.1, 1.2, 1.5**

### Property 2: Voice Content Height Invariant

*For any* voice message, the content area height SHALL be exactly VOICE_CONTENT_HEIGHT (48px).

**Validates: Requirements 1.3**

### Property 3: Play Button Size

*For any* voice message, the play button size SHALL be exactly VOICE_PLAY_BUTTON_SIZE (32px).

**Validates: Requirements 1.4**

### Property 4: Waveform Bar Coloring by Progress

*For any* voice message with playback progress P (0.0 to 1.0) and N total bars, exactly floor(N * P) bars SHALL be rendered in active color.

**Validates: Requirements 2.4**

### Property 5: Paused State Preservation

*For any* voice message that is paused, the voicePlaybackProgress value SHALL remain unchanged until playback resumes.

**Validates: Requirements 2.5**

### Property 6: Deterministic Bar Heights

*For any* message ID, calling generateWaveformBars multiple times with the same ID SHALL produce identical bar heights.

**Validates: Requirements 3.3**

### Property 7: Waveform Bar Count Bounds

*For any* available width, the number of waveform bars SHALL be between MIN_BARS (20) and MAX_BARS (40).

**Validates: Requirements 3.4**

### Property 8: Waveform Bar Dimensions

*For any* waveform bar, the width SHALL be BAR_WIDTH (2px) and spacing SHALL be BAR_SPACING (2px).

**Validates: Requirements 3.5**

## Error Handling

| Scenario | Handling |
|----------|----------|
| Container width < VOICE_MIN_WIDTH | Use VOICE_MIN_WIDTH |
| Progress > 1.0 | Clamp to 1.0 |
| Progress < 0.0 | Clamp to 0.0 |
| Invalid message ID for bar generation | Use empty string hash |
| Timer fails to start | Fall back to second-based updates |

## Testing Strategy

### Unit Tests

- `calculateVoiceBubbleRect`: Various container widths, verify constraints
- `generateWaveformBars`: Verify bar count, heights, determinism
- Progress clamping: Edge cases (negative, > 1.0)

### Property-Based Tests

Используем библиотеку для property-based testing (RapidCheck или аналог для C++/Qt):

1. **Bubble width constraints**: Generate random container widths, verify all constraints
2. **Bar count bounds**: Generate random widths, verify bar count in range
3. **Deterministic heights**: Generate random message IDs, verify same heights on repeated calls
4. **Progress-based coloring**: Generate random progress values, verify correct active bar count

### Integration Tests

- Full playback flow: Start → progress updates → pause → resume → complete
- Visual regression: Compare rendered waveforms at various progress points

### Configuration

- Property tests: minimum 100 iterations per property
- Test tag format: **Feature: voice-player-improvements, Property {N}: {description}**

