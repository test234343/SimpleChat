# Design Document — Message Styling

## Overview

This design specifies the implementation of message bubble styling for SimpleChat, including data structures, delegate rendering, theme-aware colors, and layout calculations. The implementation uses Qt's model-view-delegate pattern with custom painting for optimal performance and visual fidelity.

## Architecture

```mermaid
classDiagram
    class MessageData {
        +QString senderId
        +QString senderName
        +QPixmap senderAvatar
        +MessageType type
        +QString content
        +QString plainText
        +QDateTime timestamp
        +MessageStatus status
        +MessageDirection direction
        +bool isSelected
        +bool isHovered
        +bool isFirstInSequence
    }
    
    class MessageDelegate {
        -ThemeColors colors
        -bool isDarkTheme
        -QTextDocument textDocument
        +paint(QPainter*, QStyleOptionViewItem, QModelIndex)
        +sizeHint(QStyleOptionViewItem, QModelIndex)
        +setTheme(bool isDark)
        -drawMessage(QPainter*, MessageData, QRect)
        -drawSenderName(QPainter*, QString, QRect)
        -drawBubble(QPainter*, QRect, MessageData)
        -drawText(QPainter*, QString, QRect, MessageData)
        -drawTimestamp(QPainter*, QString, QRect, MessageData)
        -drawStatus(QPainter*, MessageStatus, QPoint)
        -calculateBubbleRect(QRect, MessageData)
        -formatTimestamp(QDateTime)
        -getStatusSymbol(MessageStatus)
        -getStatusColor(MessageStatus)
    }
    
    class MessageModel {
        +addMessage(MessageData)
        +updateMessageSequencing()
    }
    
    MessageDelegate --> MessageData : renders
    MessageModel --> MessageData : manages
```

## Components and Interfaces

### Enumerations

```cpp
enum class MessageType {
    Text,
    RichText,
    Image,
    File,
    Audio,
    Video,
    System
};

enum class MessageStatus {
    Sending,    // ⏱ yellow
    Sent,       // ✓ gray
    Delivered,  // ✓✓ blue
    Read,       // ✓✓ green (light) / light blue (dark)
    Failed      // ✕ red
};

enum class MessageDirection {
    Outgoing,   // Right-aligned, no sender name
    Incoming    // Left-aligned, shows sender name
};
```

### MessageData Structure

```cpp
struct MessageData {
    // Identity
    QString senderId;
    QString senderName;
    QPixmap senderAvatar;
    
    // Content
    MessageType type = MessageType::Text;
    QString content;
    QString plainText;
    
    // Metadata
    QDateTime timestamp;
    MessageStatus status = MessageStatus::Sent;
    MessageDirection direction = MessageDirection::Incoming;
    
    // Rendering state
    mutable QPixmap renderedCache;
    mutable bool isCacheDirty = true;
    
    // Interaction state
    bool isSelected = false;
    bool isHovered = false;
    bool isFirstInSequence = true;
};
```

### ThemeColors Structure

```cpp
struct ThemeColors {
    // Light Theme
    QColor lightBgPrimary = QColor("#FAFBFC");
    QColor lightOutgoingBubble = QColor("#D4E157");
    QColor lightIncomingBubble = QColor("#FFFFFF");
    QColor lightText = QColor("#202124");
    QColor lightSenderName = QColor("#202124");
    QColor lightTimestamp = QColor("#9AA0A6");
    QColor lightBorder = QColor("#E8EAED");
    QColor lightShadow = QColor(0, 0, 0, 20);  // 8% opacity
    QColor lightSelected = QColor(29, 136, 229, 20);
    
    // Light Status Colors
    QColor lightStatusSending = QColor("#FBBC04");
    QColor lightStatusSent = QColor("#9AA0A6");
    QColor lightStatusDelivered = QColor("#1D88E5");
    QColor lightStatusRead = QColor("#34A853");
    QColor lightStatusFailed = QColor("#EA4335");
    
    // Dark Theme
    QColor darkBgPrimary = QColor("#121212");
    QColor darkOutgoingBubble = QColor("#7CB342");
    QColor darkIncomingBubble = QColor("#2A2A2A");
    QColor darkText = QColor("#FFFBFE");
    QColor darkSenderName = QColor("#B3B3B3");
    QColor darkTimestamp = QColor("#808080");
    QColor darkBorder = QColor("#303030");
    QColor darkShadow = QColor(0, 0, 0, 102);  // 40% opacity
    QColor darkSelected = QColor(93, 173, 226, 30);
    
    // Dark Status Colors
    QColor darkStatusSending = QColor("#FBBC04");
    QColor darkStatusSent = QColor("#9AA0A6");
    QColor darkStatusDelivered = QColor("#5DADE2");
    QColor darkStatusRead = QColor("#5DADE2");
    QColor darkStatusFailed = QColor("#EF5350");
};
```

### Layout Constants

```cpp
static constexpr int BUBBLE_PADDING_H = 12;     // Horizontal padding
static constexpr int BUBBLE_PADDING_V = 10;     // Vertical padding
static constexpr int BUBBLE_RADIUS = 16;
static constexpr int BUBBLE_MARGIN_SIDES = 16;  // From left/right edge
static constexpr int SENDER_NAME_SIZE = 12;
static constexpr int MESSAGE_TEXT_SIZE = 14;
static constexpr int TIMESTAMP_SIZE = 11;
static constexpr int STATUS_ICON_SIZE = 10;
static constexpr int VERTICAL_GAP = 4;          // Between elements
static constexpr int MAX_BUBBLE_WIDTH = 500;
static constexpr int MIN_BUBBLE_WIDTH = 100;
static constexpr int SEQUENCE_GAP_MINUTES = 5;  // Reset grouping after 5 min
```

### MessageDelegate Interface

```cpp
class MessageDelegate : public QStyledItemDelegate {
    Q_OBJECT
public:
    explicit MessageDelegate(bool isDarkTheme = false, QObject* parent = nullptr);
    
    void paint(QPainter* painter,
               const QStyleOptionViewItem& option,
               const QModelIndex& index) const override;
    
    QSize sizeHint(const QStyleOptionViewItem& option,
                   const QModelIndex& index) const override;
    
    void setTheme(bool isDark);

private:
    // Core drawing methods
    void drawMessage(QPainter* painter, const MessageData& message, const QRect& rect) const;
    void drawSenderName(QPainter* painter, const QString& senderName, const QRect& rect) const;
    void drawBubble(QPainter* painter, const QRect& bubbleRect, const MessageData& message) const;
    void drawText(QPainter* painter, const QString& text, const QRect& rect, const MessageData& message) const;
    void drawTimestamp(QPainter* painter, const QString& timestamp, const QRect& rect, const MessageData& message) const;
    void drawStatus(QPainter* painter, MessageStatus status, const QPoint& pos) const;
    
    // Calculation helpers
    QRect calculateBubbleRect(const QRect& containerRect, const MessageData& message) const;
    QString formatTimestamp(const QDateTime& time) const;
    QString getStatusSymbol(MessageStatus status) const;
    QColor getStatusColor(MessageStatus status) const;
    
    ThemeColors colors;
    bool isDarkTheme = false;
    mutable QTextDocument textDocument;
};
```

## Data Models

### Bubble Width Calculation

```
bubbleWidth = min(contentWidth + 2 * BUBBLE_PADDING_H, MAX_BUBBLE_WIDTH)
bubbleWidth = max(bubbleWidth, MIN_BUBBLE_WIDTH)
effectiveMaxWidth = min(containerWidth * 0.6, MAX_BUBBLE_WIDTH)
```

### Bubble Position Calculation

For Incoming messages:
```
bubbleRect.left = containerRect.left + BUBBLE_MARGIN_SIDES
```

For Outgoing messages:
```
bubbleRect.right = containerRect.right - BUBBLE_MARGIN_SIDES
bubbleRect.left = bubbleRect.right - bubbleWidth
```

### Size Hint Calculation

```
totalHeight = TOP_MARGIN (8px)
if (incoming && isFirstInSequence):
    totalHeight += SENDER_NAME_SIZE + VERTICAL_GAP
totalHeight += textHeight + 2 * BUBBLE_PADDING_V  // bubble
totalHeight += VERTICAL_GAP + TIMESTAMP_SIZE
totalHeight += BOTTOM_MARGIN (8px)
```

### Message Sequencing Algorithm

```
for each message in list:
    if (previousMessage == null):
        message.isFirstInSequence = true
    else if (message.senderId != previousMessage.senderId):
        message.isFirstInSequence = true
    else if (message.timestamp - previousMessage.timestamp > 5 minutes):
        message.isFirstInSequence = true
    else:
        message.isFirstInSequence = false
```

## Correctness Properties

*A property is a characteristic or behavior that should hold true across all valid executions of a system—essentially, a formal statement about what the system should do. Properties serve as the bridge between human-readable specifications and machine-verifiable correctness guarantees.*

### Property 1: Bubble Width Constraints

*For any* message and container width, the calculated bubble width SHALL be between MIN_BUBBLE_WIDTH (100px) and the minimum of (containerWidth * 0.6, MAX_BUBBLE_WIDTH).

**Validates: Requirements 4.1, 4.2**

### Property 2: Direction-Based Alignment

*For any* message, if direction is Incoming the bubble SHALL be positioned starting from the left margin, and if direction is Outgoing the bubble SHALL be positioned ending at the right margin.

**Validates: Requirements 4.6, 4.7**

### Property 3: Sender Name Visibility

*For any* message, the sender name SHALL be visible if and only if (direction is Incoming AND isFirstInSequence is true). For all Outgoing messages, sender name SHALL never be visible.

**Validates: Requirements 5.1, 5.2, 5.3, 6.1**

### Property 4: Timestamp Alignment

*For any* message, the timestamp alignment SHALL be left if direction is Incoming, and right if direction is Outgoing.

**Validates: Requirements 5.4, 6.2**

### Property 5: Status Indicator Presence

*For any* message, the status indicator SHALL be present if and only if direction is Outgoing.

**Validates: Requirements 6.3**

### Property 6: Status Symbol Mapping

*For any* MessageStatus value, getStatusSymbol SHALL return: "⏱" for Sending, "✓" for Sent, "✓✓" for Delivered or Read, "✕" for Failed.

**Validates: Requirements 7.1, 7.2, 7.3, 7.4, 7.5, 7.6, 7.7**

### Property 7: Timestamp Format by Age

*For any* timestamp, formatTimestamp SHALL return:
- "HH:MM" format if timestamp is from today
- "Yesterday HH:MM" if timestamp is from yesterday
- "dd MMM HH:MM" if timestamp is from this year (but not today/yesterday)
- "dd.MM.yyyy HH:MM" if timestamp is from a different year

**Validates: Requirements 8.1, 8.2, 8.3, 8.4**

### Property 8: Message Sequence Detection

*For any* ordered list of messages, a message SHALL have isFirstInSequence=true if and only if:
- It is the first message in the list, OR
- Its senderId differs from the previous message's senderId, OR
- Its timestamp is more than 5 minutes after the previous message's timestamp

**Validates: Requirements 11.1, 11.2, 11.3, 11.4**

## Error Handling

| Error Condition | Handling Strategy |
|-----------------|-------------------|
| Empty message content | Display empty bubble with minimum width |
| Missing sender name | Display "Unknown" as sender name |
| Invalid timestamp | Display current time |
| Missing avatar | Display default avatar placeholder |
| Render cache invalid | Re-render and update cache |
| Theme not set | Default to light theme |

## Testing Strategy

### Unit Tests

Unit tests verify specific examples and edge cases:

1. **MessageData Construction**: Verify default values and constructor behavior
2. **Enum Values**: Verify all enum values are defined correctly
3. **Layout Constants**: Verify constant values match specification
4. **Edge Cases**: Empty content, very long content, special characters

### Property-Based Tests

Property-based tests verify universal properties across many generated inputs. Each property test should run minimum 100 iterations.

**Testing Framework**: Google Test with custom generators for MessageData

**Property Test Tags**: Each test must be tagged with:
- Feature: message-styling
- Property number and description
- Requirements reference

Example:
```cpp
// Feature: message-styling, Property 1: Bubble Width Constraints
// Validates: Requirements 4.1, 4.2
TEST(MessageDelegateProperties, BubbleWidthConstraints) {
    // Generate random container widths and message content
    // Verify bubble width is always within bounds
}
```

### Test Coverage Matrix

| Property | Requirements | Test Type |
|----------|--------------|-----------|
| Bubble Width Constraints | 4.1, 4.2 | Property |
| Direction-Based Alignment | 4.6, 4.7 | Property |
| Sender Name Visibility | 5.1-5.3, 6.1 | Property |
| Timestamp Alignment | 5.4, 6.2 | Property |
| Status Indicator Presence | 6.3 | Property |
| Status Symbol Mapping | 7.1-7.7 | Property |
| Timestamp Format by Age | 8.1-8.4 | Property |
| Message Sequence Detection | 11.1-11.4 | Property |
