# Requirements Document — Message Styling

## Introduction

Comprehensive specification for message bubble styling, layout, and rendering in SimpleChat. Covers MessageData structure, MessageDelegate implementation, color schemes for light/dark themes, and QSS styling for message lists.

## Glossary

| Term | Definition |
|------|------------|
| **Message_Bubble** | Visual container for message content with rounded corners and theme-specific colors |
| **MessageData** | Data structure containing message content, metadata, and rendering state |
| **MessageDelegate** | Qt delegate responsible for custom rendering of message items |
| **Message_Direction** | Indicates whether message is Incoming (left-aligned) or Outgoing (right-aligned) |
| **Message_Status** | Delivery state: Sending, Sent, Delivered, Read, or Failed |
| **Sender_Name** | Display name shown above incoming message bubbles |
| **Timestamp** | Time display below message bubble in HH:MM format |
| **Status_Indicator** | Visual symbol (✓, ✓✓, ⏱, ✕) showing message delivery status |
| **Message_Sequence** | Group of consecutive messages from the same sender |

---

## Requirement MS1: Message Data Structure

**User Story:** As a developer, I want a well-defined message data structure, so that I can consistently represent and render messages.

### Acceptance Criteria

1. THE MessageData SHALL contain senderId, senderName, and optional senderAvatar fields
2. THE MessageData SHALL support MessageType enum with values: Text, RichText, Image, File, Audio, Video, System
3. THE MessageData SHALL support MessageStatus enum with values: Sending, Sent, Delivered, Read, Failed
4. THE MessageData SHALL support MessageDirection enum with values: Outgoing, Incoming
5. THE MessageData SHALL contain content and plainText string fields
6. THE MessageData SHALL contain timestamp as QDateTime
7. THE MessageData SHALL contain isSelected, isHovered, and isFirstInSequence boolean flags
8. THE MessageData SHALL be registered with Qt's meta-object system via Q_DECLARE_METATYPE

---

## Requirement MS2: Light Theme Colors

**User Story:** As a user, I want visually appealing message colors in light theme, so that I can comfortably read conversations.

### Acceptance Criteria

1. WHEN light theme is active, THE Message_Area background SHALL be #FAFBFC (off-white)
2. WHEN light theme is active, THE Outgoing_Bubble background SHALL be #D4E157 (soft yellow-green)
3. WHEN light theme is active, THE Incoming_Bubble background SHALL be #FFFFFF (pure white)
4. WHEN light theme is active, THE Incoming_Bubble border SHALL be 1px #E8EAED (light gray)
5. WHEN light theme is active, THE Sender_Name color SHALL be #202124 (deep gray) at 12px, weight 500
6. WHEN light theme is active, THE Message_Text color SHALL be #202124 (deep gray) at 14px, weight 400
7. WHEN light theme is active, THE Timestamp color SHALL be #9AA0A6 (mid gray) at 11px, weight 400
8. WHEN light theme is active, THE Selection_Background SHALL be rgba(29, 136, 229, 0.08)
9. WHEN light theme is active, THE Hover_Background SHALL be rgba(0, 0, 0, 0.04)
10. WHEN light theme is active, THE Bubble_Shadow SHALL be 0 2px 4px rgba(0, 0, 0, 0.08)

---

## Requirement MS3: Dark Theme Colors

**User Story:** As a user, I want visually appealing message colors in dark theme, so that I can comfortably read conversations at night.

### Acceptance Criteria

1. WHEN dark theme is active, THE Message_Area background SHALL be #121212 (pure black)
2. WHEN dark theme is active, THE Outgoing_Bubble background SHALL be #7CB342 (dark muted green)
3. WHEN dark theme is active, THE Incoming_Bubble background SHALL be #2A2A2A (dark surface)
4. WHEN dark theme is active, THE Incoming_Bubble border SHALL be 1px #303030 (dark border)
5. WHEN dark theme is active, THE Sender_Name color SHALL be #B3B3B3 (light gray) at 12px, weight 500
6. WHEN dark theme is active, THE Message_Text color SHALL be #FFFBFE (off-white) at 14px, weight 400
7. WHEN dark theme is active, THE Timestamp color SHALL be #808080 (mid gray) at 11px, weight 400
8. WHEN dark theme is active, THE Selection_Background SHALL be rgba(93, 173, 226, 0.12)
9. WHEN dark theme is active, THE Hover_Background SHALL be rgba(93, 173, 226, 0.04)
10. WHEN dark theme is active, THE Bubble_Shadow SHALL be 0 2px 4px rgba(0, 0, 0, 0.4)

---

## Requirement MS4: Message Bubble Layout

**User Story:** As a user, I want properly positioned message bubbles, so that I can easily distinguish between sent and received messages.

### Acceptance Criteria

1. THE Message_Bubble max-width SHALL be 60% of container or 500px (whichever is smaller)
2. THE Message_Bubble min-width SHALL be 100px
3. THE Message_Bubble border-radius SHALL be 16px
4. THE Message_Bubble padding SHALL be 12px horizontal, 10px vertical
5. THE Message_Bubble margin from left/right edge SHALL be 16px
6. WHEN message is Incoming, THE Message_Bubble SHALL be left-aligned
7. WHEN message is Outgoing, THE Message_Bubble SHALL be right-aligned
8. THE vertical gap between elements (sender name, bubble, timestamp) SHALL be 4px

---

## Requirement MS5: Incoming Message Layout

**User Story:** As a user, I want incoming messages to display sender information, so that I know who sent each message.

### Acceptance Criteria

1. WHEN message is Incoming, THE Sender_Name SHALL display above the bubble (left-aligned)
2. WHEN message is Incoming AND isFirstInSequence is true, THE Sender_Name SHALL be visible
3. WHEN message is Incoming AND isFirstInSequence is false, THE Sender_Name SHALL be hidden
4. WHEN message is Incoming, THE Timestamp SHALL be left-aligned below the bubble
5. WHEN message is Incoming, THE Message_Bubble SHALL have a 1px border (theme-specific color)

---

## Requirement MS6: Outgoing Message Layout

**User Story:** As a user, I want outgoing messages to show delivery status, so that I know if my messages were received.

### Acceptance Criteria

1. WHEN message is Outgoing, THE Sender_Name SHALL NOT be displayed
2. WHEN message is Outgoing, THE Timestamp SHALL be right-aligned below the bubble
3. WHEN message is Outgoing, THE Status_Indicator SHALL display right of timestamp with 4px gap
4. WHEN message is Outgoing, THE Message_Bubble SHALL NOT have a border (only shadow)

---

## Requirement MS7: Status Indicator Colors

**User Story:** As a user, I want clear visual indicators for message status, so that I understand the delivery state.

### Acceptance Criteria

1. WHEN status is Sending, THE Status_Indicator SHALL display "⏱" in #FBBC04 (yellow)
2. WHEN status is Sent, THE Status_Indicator SHALL display "✓" in #9AA0A6 (gray)
3. WHEN status is Delivered AND light theme, THE Status_Indicator SHALL display "✓✓" in #1D88E5 (blue)
4. WHEN status is Read AND light theme, THE Status_Indicator SHALL display "✓✓" in #34A853 (green)
5. WHEN status is Delivered OR Read AND dark theme, THE Status_Indicator SHALL display "✓✓" in #5DADE2 (light blue)
6. WHEN status is Failed AND light theme, THE Status_Indicator SHALL display "✕" in #EA4335 (red)
7. WHEN status is Failed AND dark theme, THE Status_Indicator SHALL display "✕" in #EF5350 (red)
8. THE Status_Indicator font size SHALL be 10px

---

## Requirement MS8: Timestamp Formatting

**User Story:** As a user, I want timestamps formatted appropriately based on message age, so that I can understand when messages were sent.

### Acceptance Criteria

1. WHEN message is from today, THE Timestamp SHALL display "HH:MM" format only
2. WHEN message is from yesterday, THE Timestamp SHALL display "Yesterday HH:MM"
3. WHEN message is from this year (but not today/yesterday), THE Timestamp SHALL display "dd MMM HH:MM"
4. WHEN message is from a different year, THE Timestamp SHALL display "dd.MM.yyyy HH:MM"

---

## Requirement MS9: Message Delegate Rendering

**User Story:** As a developer, I want a custom delegate for message rendering, so that messages display with proper styling.

### Acceptance Criteria

1. THE MessageDelegate SHALL extend QStyledItemDelegate
2. THE MessageDelegate SHALL implement paint() method for custom rendering
3. THE MessageDelegate SHALL implement sizeHint() method for proper item sizing
4. THE MessageDelegate SHALL support setTheme(bool isDark) method for theme switching
5. THE MessageDelegate SHALL use QTextDocument for rich text rendering
6. THE MessageDelegate SHALL cache rendered content when possible (isCacheDirty flag)
7. THE MessageDelegate SHALL draw shadow before bubble background
8. THE MessageDelegate SHALL apply antialiasing for smooth rendering

---

## Requirement MS10: QSS Styling for Message List

**User Story:** As a developer, I want QSS styles for the message list widget, so that it integrates with the theme system.

### Acceptance Criteria

1. THE QListWidget#messageList SHALL have theme-appropriate background color
2. THE QListWidget#messageList SHALL have no border, 8px vertical padding
3. THE QListWidget#messageList::item SHALL have transparent background
4. THE QListWidget#messageList::item:hover SHALL have subtle hover background
5. THE QListWidget#messageList::item:selected SHALL have selection background without outline
6. THE vertical scrollbar width SHALL be 8px with rounded handle
7. THE horizontal scrollbar SHALL be hidden (height: 0px)

---

## Requirement MS11: Message Grouping

**User Story:** As a user, I want consecutive messages from the same sender grouped together, so that conversations are easier to follow.

### Acceptance Criteria

1. THE system SHALL show sender name only for first message in a sequence
2. THE system SHALL group consecutive messages from the same sender
3. THE system SHALL reset grouping when sender changes
4. THE system SHALL reset grouping after 5-minute gap between messages

---

## Requirement MS12: Accessibility

**User Story:** As a user with accessibility needs, I want messages to be accessible, so that I can use the chat effectively.

### Acceptance Criteria

1. THE color contrast ratio SHALL be minimum 4.5:1 for all text
2. THE system SHALL support keyboard navigation with arrow keys for scrolling
3. THE message content SHALL be screen reader friendly
4. THE system SHALL limit message history to 1000 recent messages for performance
5. THE system SHALL lazy load older messages on scroll demand
