/**
 * @file MessageDataTests.cpp
 * @brief Unit tests for MessageData structure and enumerations
 * 
 * Feature: message-styling
 * Validates: Requirements MS1.1-MS1.8
 */

#include <gtest/gtest.h>
#include "MessageData.h"
#include <QVariant>
#include <QDateTime>

class MessageDataTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Register metatype for QVariant usage
        qRegisterMetaType<MessageData>("MessageData");
    }
};

// ============================================================================
// MessageType Enum Tests (Requirement MS1.2)
// ============================================================================

/**
 * Test: MessageType enum contains all required values
 * Validates: Requirement MS1.2 - MessageType enum with Text, RichText, Image, File, Audio, Video, System
 * Feature: message-styling
 */
TEST_F(MessageDataTest, MessageTypeEnumValues) {
    // Verify all enum values exist and are distinct
    EXPECT_NE(static_cast<int>(MessageType::Text), static_cast<int>(MessageType::RichText));
    EXPECT_NE(static_cast<int>(MessageType::Text), static_cast<int>(MessageType::Image));
    EXPECT_NE(static_cast<int>(MessageType::Text), static_cast<int>(MessageType::File));
    EXPECT_NE(static_cast<int>(MessageType::Text), static_cast<int>(MessageType::Audio));
    EXPECT_NE(static_cast<int>(MessageType::Text), static_cast<int>(MessageType::Video));
    EXPECT_NE(static_cast<int>(MessageType::Text), static_cast<int>(MessageType::System));
    
    // Verify enum values can be assigned
    MessageType type = MessageType::Text;
    EXPECT_EQ(type, MessageType::Text);
    
    type = MessageType::RichText;
    EXPECT_EQ(type, MessageType::RichText);
    
    type = MessageType::Image;
    EXPECT_EQ(type, MessageType::Image);
    
    type = MessageType::File;
    EXPECT_EQ(type, MessageType::File);
    
    type = MessageType::Audio;
    EXPECT_EQ(type, MessageType::Audio);
    
    type = MessageType::Video;
    EXPECT_EQ(type, MessageType::Video);
    
    type = MessageType::System;
    EXPECT_EQ(type, MessageType::System);
}

// ============================================================================
// MessageStatus Enum Tests (Requirement MS1.3)
// ============================================================================

/**
 * Test: MessageStatus enum contains all required values
 * Validates: Requirement MS1.3 - MessageStatus enum with Sending, Sent, Delivered, Read, Failed
 * Feature: message-styling
 */
TEST_F(MessageDataTest, MessageStatusEnumValues) {
    // Verify all enum values exist and are distinct
    EXPECT_NE(static_cast<int>(MessageStatus::Sending), static_cast<int>(MessageStatus::Sent));
    EXPECT_NE(static_cast<int>(MessageStatus::Sending), static_cast<int>(MessageStatus::Delivered));
    EXPECT_NE(static_cast<int>(MessageStatus::Sending), static_cast<int>(MessageStatus::Read));
    EXPECT_NE(static_cast<int>(MessageStatus::Sending), static_cast<int>(MessageStatus::Failed));
    
    // Verify enum values can be assigned
    MessageStatus status = MessageStatus::Sending;
    EXPECT_EQ(status, MessageStatus::Sending);
    
    status = MessageStatus::Sent;
    EXPECT_EQ(status, MessageStatus::Sent);
    
    status = MessageStatus::Delivered;
    EXPECT_EQ(status, MessageStatus::Delivered);
    
    status = MessageStatus::Read;
    EXPECT_EQ(status, MessageStatus::Read);
    
    status = MessageStatus::Failed;
    EXPECT_EQ(status, MessageStatus::Failed);
}

// ============================================================================
// MessageDirection Enum Tests (Requirement MS1.4)
// ============================================================================

/**
 * Test: MessageDirection enum contains all required values
 * Validates: Requirement MS1.4 - MessageDirection enum with Outgoing, Incoming
 * Feature: message-styling
 */
TEST_F(MessageDataTest, MessageDirectionEnumValues) {
    // Verify enum values are distinct
    EXPECT_NE(static_cast<int>(MessageDirection::Outgoing), static_cast<int>(MessageDirection::Incoming));
    
    // Verify enum values can be assigned
    MessageDirection dir = MessageDirection::Outgoing;
    EXPECT_EQ(dir, MessageDirection::Outgoing);
    
    dir = MessageDirection::Incoming;
    EXPECT_EQ(dir, MessageDirection::Incoming);
}

// ============================================================================
// MessageData Structure Tests (Requirements MS1.1, MS1.5-MS1.7)
// ============================================================================

/**
 * Test: MessageData default construction
 * Validates: Requirements MS1.1-MS1.7 - Default values for all fields
 * Feature: message-styling
 */
TEST_F(MessageDataTest, DefaultConstruction) {
    MessageData msg;
    
    // Identity fields should be empty
    EXPECT_TRUE(msg.senderId.isEmpty());
    EXPECT_TRUE(msg.senderName.isEmpty());
    EXPECT_TRUE(msg.senderAvatar.isNull());
    
    // Content fields
    EXPECT_EQ(msg.type, MessageType::Text);
    EXPECT_TRUE(msg.content.isEmpty());
    EXPECT_TRUE(msg.plainText.isEmpty());
    
    // Metadata defaults
    EXPECT_EQ(msg.status, MessageStatus::Sent);
    EXPECT_EQ(msg.direction, MessageDirection::Incoming);
    
    // Rendering state
    EXPECT_TRUE(msg.renderedCache.isNull());
    EXPECT_TRUE(msg.isCacheDirty);
    
    // Interaction state
    EXPECT_FALSE(msg.isSelected);
    EXPECT_FALSE(msg.isHovered);
    EXPECT_TRUE(msg.isFirstInSequence);
}

/**
 * Test: MessageData convenience constructor
 * Validates: Requirements MS1.1, MS1.5, MS1.6 - Constructor with content, direction, sender
 * Feature: message-styling
 */
TEST_F(MessageDataTest, ConvenienceConstructor) {
    QString testContent = "Hello, World!";
    QString testSender = "John";
    
    MessageData msg(testContent, MessageDirection::Incoming, testSender);
    
    EXPECT_EQ(msg.content, testContent);
    EXPECT_EQ(msg.plainText, testContent);
    EXPECT_EQ(msg.direction, MessageDirection::Incoming);
    EXPECT_EQ(msg.senderName, testSender);
    EXPECT_FALSE(msg.timestamp.isNull());
}

/**
 * Test: MessageData convenience constructor with default sender
 * Validates: Requirements MS1.1, MS1.5 - Default sender name "You"
 * Feature: message-styling
 */
TEST_F(MessageDataTest, ConvenienceConstructorDefaultSender) {
    MessageData msg("Test message", MessageDirection::Outgoing);
    
    EXPECT_EQ(msg.senderName, "You");
    EXPECT_EQ(msg.direction, MessageDirection::Outgoing);
}

/**
 * Test: MessageData identity fields
 * Validates: Requirement MS1.1 - senderId, senderName, senderAvatar fields
 * Feature: message-styling
 */
TEST_F(MessageDataTest, IdentityFields) {
    MessageData msg;
    
    msg.senderId = "user123";
    msg.senderName = "Alice";
    msg.senderAvatar = QPixmap(32, 32);
    
    EXPECT_EQ(msg.senderId, "user123");
    EXPECT_EQ(msg.senderName, "Alice");
    EXPECT_FALSE(msg.senderAvatar.isNull());
    EXPECT_EQ(msg.senderAvatar.width(), 32);
    EXPECT_EQ(msg.senderAvatar.height(), 32);
}

/**
 * Test: MessageData content fields
 * Validates: Requirement MS1.5 - content and plainText string fields
 * Feature: message-styling
 */
TEST_F(MessageDataTest, ContentFields) {
    MessageData msg;
    
    msg.content = "<b>Bold text</b>";
    msg.plainText = "Bold text";
    
    EXPECT_EQ(msg.content, "<b>Bold text</b>");
    EXPECT_EQ(msg.plainText, "Bold text");
}

/**
 * Test: MessageData timestamp field
 * Validates: Requirement MS1.6 - timestamp as QDateTime
 * Feature: message-styling
 */
TEST_F(MessageDataTest, TimestampField) {
    MessageData msg;
    
    QDateTime testTime = QDateTime::currentDateTime();
    msg.timestamp = testTime;
    
    EXPECT_EQ(msg.timestamp, testTime);
    EXPECT_FALSE(msg.timestamp.isNull());
}

/**
 * Test: MessageData boolean flags
 * Validates: Requirement MS1.7 - isSelected, isHovered, isFirstInSequence flags
 * Feature: message-styling
 */
TEST_F(MessageDataTest, BooleanFlags) {
    MessageData msg;
    
    // Test isSelected
    EXPECT_FALSE(msg.isSelected);
    msg.isSelected = true;
    EXPECT_TRUE(msg.isSelected);
    
    // Test isHovered
    EXPECT_FALSE(msg.isHovered);
    msg.isHovered = true;
    EXPECT_TRUE(msg.isHovered);
    
    // Test isFirstInSequence (default true)
    EXPECT_TRUE(msg.isFirstInSequence);
    msg.isFirstInSequence = false;
    EXPECT_FALSE(msg.isFirstInSequence);
}

// ============================================================================
// Q_DECLARE_METATYPE Tests (Requirement MS1.8)
// ============================================================================

/**
 * Test: MessageData can be stored in QVariant
 * Validates: Requirement MS1.8 - Q_DECLARE_METATYPE registration
 * Feature: message-styling
 */
TEST_F(MessageDataTest, QVariantStorage) {
    MessageData original("Test content", MessageDirection::Outgoing, "Sender");
    original.status = MessageStatus::Delivered;
    original.isFirstInSequence = false;
    
    // Store in QVariant
    QVariant variant = QVariant::fromValue(original);
    EXPECT_TRUE(variant.isValid());
    EXPECT_TRUE(variant.canConvert<MessageData>());
    
    // Retrieve from QVariant
    MessageData retrieved = variant.value<MessageData>();
    EXPECT_EQ(retrieved.content, original.content);
    EXPECT_EQ(retrieved.direction, original.direction);
    EXPECT_EQ(retrieved.senderName, original.senderName);
    EXPECT_EQ(retrieved.status, original.status);
    EXPECT_EQ(retrieved.isFirstInSequence, original.isFirstInSequence);
}

/**
 * Test: MessageData metatype ID is valid
 * Validates: Requirement MS1.8 - Q_DECLARE_METATYPE registration
 * Feature: message-styling
 */
TEST_F(MessageDataTest, MetatypeIdValid) {
    int typeId = qMetaTypeId<MessageData>();
    EXPECT_GT(typeId, 0);
}

// ============================================================================
// Helper Method Tests
// ============================================================================

/**
 * Test: isOutgoing helper method
 * Feature: message-styling
 */
TEST_F(MessageDataTest, IsOutgoingHelper) {
    MessageData outgoing("Test", MessageDirection::Outgoing);
    MessageData incoming("Test", MessageDirection::Incoming);
    
    EXPECT_TRUE(outgoing.isOutgoing());
    EXPECT_FALSE(outgoing.isIncoming());
    
    EXPECT_FALSE(incoming.isOutgoing());
    EXPECT_TRUE(incoming.isIncoming());
}

/**
 * Test: shouldShowSenderName helper method
 * Validates: Requirements MS5.2, MS5.3, MS6.1 - Sender name visibility logic
 * Feature: message-styling
 */
TEST_F(MessageDataTest, ShouldShowSenderNameHelper) {
    // Incoming, first in sequence - should show
    MessageData msg1("Test", MessageDirection::Incoming, "Alice");
    msg1.isFirstInSequence = true;
    EXPECT_TRUE(msg1.shouldShowSenderName());
    
    // Incoming, not first in sequence - should not show
    MessageData msg2("Test", MessageDirection::Incoming, "Alice");
    msg2.isFirstInSequence = false;
    EXPECT_FALSE(msg2.shouldShowSenderName());
    
    // Outgoing, first in sequence - should not show
    MessageData msg3("Test", MessageDirection::Outgoing);
    msg3.isFirstInSequence = true;
    EXPECT_FALSE(msg3.shouldShowSenderName());
    
    // Outgoing, not first in sequence - should not show
    MessageData msg4("Test", MessageDirection::Outgoing);
    msg4.isFirstInSequence = false;
    EXPECT_FALSE(msg4.shouldShowSenderName());
}

// ============================================================================
// Edge Cases
// ============================================================================

/**
 * Test: MessageData with empty content
 * Feature: message-styling
 */
TEST_F(MessageDataTest, EmptyContent) {
    MessageData msg("", MessageDirection::Incoming, "Sender");
    
    EXPECT_TRUE(msg.content.isEmpty());
    EXPECT_TRUE(msg.plainText.isEmpty());
    EXPECT_EQ(msg.senderName, "Sender");
}

/**
 * Test: MessageData with special characters
 * Feature: message-styling
 */
TEST_F(MessageDataTest, SpecialCharacters) {
    QString specialContent = "Hello 🎉 <script>alert('xss')</script> & \"quotes\"";
    MessageData msg(specialContent, MessageDirection::Incoming, "User<>Name");
    
    EXPECT_EQ(msg.content, specialContent);
    EXPECT_EQ(msg.senderName, "User<>Name");
}

/**
 * Test: MessageData with very long content
 * Feature: message-styling
 */
TEST_F(MessageDataTest, VeryLongContent) {
    QString longContent = QString(10000, 'A');
    MessageData msg(longContent, MessageDirection::Incoming);
    
    EXPECT_EQ(msg.content.length(), 10000);
    EXPECT_EQ(msg.plainText.length(), 10000);
}
