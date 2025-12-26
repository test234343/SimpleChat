# Implementation Plan: Message Styling

## Overview

Implementation of message bubble styling for SimpleChat using Qt's model-view-delegate pattern. Tasks are organized to build incrementally: data structures first, then delegate rendering, followed by integration and testing.

## Tasks

- [x] 1. Create MessageData structure and enumerations
  - [x] 1.1 Create MessageData.h with MessageType, MessageStatus, MessageDirection enums
    - Define all enum values as specified in design
    - Create MessageData struct with all fields
    - Add Q_DECLARE_METATYPE registration
    - _Requirements: MS1.1-MS1.8_
  - [x] 1.2 Write unit tests for MessageData structure
    - Test default construction
    - Test enum value existence
    - Test QVariant storage via Q_DECLARE_METATYPE
    - _Requirements: MS1.1-MS1.8_

- [x] 2. Implement MessageDelegate core structure
  - [x] 2.1 Create MessageDelegate.h with ThemeColors and layout constants
    - Define ThemeColors struct with all light/dark theme colors
    - Define layout constants (padding, margins, sizes)
    - Declare MessageDelegate class extending QStyledItemDelegate
    - _Requirements: MS2.1-MS2.10, MS3.1-MS3.10, MS4.1-MS4.8_
  - [x] 2.2 Implement MessageDelegate constructor and setTheme
    - Initialize theme colors
    - Implement setTheme(bool isDark) method
    - _Requirements: MS9.1, MS9.4_

- [x] 3. Implement bubble layout calculations
  - [x] 3.1 Implement calculateBubbleRect method
    - Calculate content size using QTextDocument
    - Apply min/max width constraints
    - Position based on message direction (left/right alignment)
    - _Requirements: MS4.1-MS4.7_
  - [x] 3.2 Write property test for bubble width constraints
    - **Property 1: Bubble Width Constraints**
    - **Validates: Requirements MS4.1, MS4.2**
  - [x] 3.3 Write property test for direction-based alignment
    - **Property 2: Direction-Based Alignment**
    - **Validates: Requirements MS4.6, MS4.7**

- [x] 4. Implement sizeHint calculation
  - [x] 4.1 Implement sizeHint method
    - Calculate total height including sender name (if applicable)
    - Include bubble height, timestamp, and margins
    - Account for isFirstInSequence flag
    - _Requirements: MS4.8, MS5.2, MS5.3_

- [x] 5. Implement message rendering
  - [x] 5.1 Implement drawBubble method
    - Draw shadow offset
    - Draw rounded rectangle with theme-appropriate color
    - Draw border for incoming messages only
    - _Requirements: MS2.2-MS2.4, MS3.2-MS3.4, MS5.5, MS6.4_
  - [x] 5.2 Implement drawSenderName method
    - Draw sender name with correct font size and color
    - Only draw for incoming messages when isFirstInSequence is true
    - _Requirements: MS2.5, MS3.5, MS5.1-MS5.3, MS6.1_
  - [x] 5.3 Write property test for sender name visibility
    - **Property 3: Sender Name Visibility**
    - **Validates: Requirements MS5.1, MS5.2, MS5.3, MS6.1**
  - [x] 5.4 Implement drawText method
    - Use QTextDocument for rich text rendering
    - Apply theme-appropriate text color
    - _Requirements: MS2.6, MS3.6, MS9.5_
  - [x] 5.5 Implement drawTimestamp method
    - Draw timestamp with correct font size and color
    - Align left for incoming, right for outgoing
    - _Requirements: MS2.7, MS3.7, MS5.4, MS6.2_
  - [x] 5.6 Write property test for timestamp alignment
    - **Property 4: Timestamp Alignment**
    - **Validates: Requirements MS5.4, MS6.2**

- [x] 6. Implement status indicators
  - [x] 6.1 Implement getStatusSymbol method
    - Return correct symbol for each MessageStatus value
    - _Requirements: MS7.1-MS7.7_
  - [x] 6.2 Implement getStatusColor method
    - Return theme-appropriate color for each status
    - _Requirements: MS7.1-MS7.8_
  - [x] 6.3 Implement drawStatus method
    - Draw status symbol with correct color
    - Position right of timestamp for outgoing messages only
    - _Requirements: MS6.3, MS7.8_
  - [x] 6.4 Write property test for status indicator presence
    - **Property 5: Status Indicator Presence**
    - **Validates: Requirements MS6.3**
  - [x] 6.5 Write property test for status symbol mapping
    - **Property 6: Status Symbol Mapping**
    - **Validates: Requirements MS7.1-MS7.7**

- [x] 7. Implement timestamp formatting
  - [x] 7.1 Implement formatTimestamp method
    - Return "HH:MM" for today
    - Return "Yesterday HH:MM" for yesterday
    - Return "dd MMM HH:MM" for this year
    - Return "dd.MM.yyyy HH:MM" for different year
    - _Requirements: MS8.1-MS8.4_
  - [x] 7.2 Write property test for timestamp format by age
    - **Property 7: Timestamp Format by Age**
    - **Validates: Requirements MS8.1-MS8.4**

- [x] 8. Implement paint method
  - [x] 8.1 Implement paint method orchestration
    - Enable antialiasing
    - Draw background with theme color
    - Draw hover/selection states
    - Call drawMessage to render content
    - _Requirements: MS9.2, MS9.7, MS9.8_
  - [x] 8.2 Implement drawMessage method
    - Orchestrate drawing of sender name, bubble, text, timestamp, status
    - Calculate positions for each element
    - _Requirements: MS9.2_

- [ ] 9. Checkpoint - Verify delegate rendering
  - Ensure all rendering methods work correctly
  - Test with sample messages in both themes
  - Ask the user if questions arise

- [x] 10. Implement message sequencing
  - [x] 10.1 Implement updateMessageSequencing in MessageModel
    - Set isFirstInSequence based on sender changes
    - Reset grouping after 5-minute gap
    - _Requirements: MS11.1-MS11.4_
  - [x] 10.2 Write property test for message sequence detection
    - **Property 8: Message Sequence Detection**
    - **Validates: Requirements MS11.1-MS11.4**

- [x] 11. Create QSS stylesheets
  - [x] 11.1 Create light theme QSS for message list
    - Style QListWidget#messageList background, items, scrollbar
    - _Requirements: MS10.1-MS10.7_
  - [x] 11.2 Create dark theme QSS for message list
    - Style QListWidget#messageList for dark theme
    - _Requirements: MS10.1-MS10.7_

- [x] 12. Integrate with MainWindow
  - [x] 12.1 Wire MessageDelegate to message list widget
    - Create and configure QListWidget
    - Set MessageDelegate as item delegate
    - Connect theme change signals
    - _Requirements: MS9.4_
  - [x] 12.2 Add test messages for verification
    - Add sample incoming and outgoing messages
    - Test different status values
    - Test message sequencing
    - _Requirements: MS11.1-MS11.4_

- [ ] 13. Final checkpoint - Ensure all tests pass
  - Run all unit tests and property tests
  - Verify visual appearance in both themes
  - Ask the user if questions arise

## Notes

- All tasks are required for comprehensive testing
- Each task references specific requirements for traceability
- Property tests validate universal correctness properties
- Unit tests validate specific examples and edge cases
- The implementation uses C++ with Qt framework
