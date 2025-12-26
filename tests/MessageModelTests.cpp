/**
 * @file MessageModelTests.cpp
 * @brief Property-based tests for MessageModel message sequencing
 * 
 * Feature: message-styling
 * Property 8: Message Sequence Detection
 * Validates: Requirements MS11.1-MS11.4
 */

#include <gtest/gtest.h>
#include <rapidcheck.h>
#include <rapidcheck/gtest.h>
#include "MessageModel.h"
#include "MessageData.h"
#include <QApplication>
#include <QDateTime>
#include <vector>

// Global QApplication instance for Qt tests
static int argc = 1;
static char* argv[] = {const_cast<char*>("test")};
static QApplication* app = nullptr;

class MessageModelTest : public ::testing::Test {
protected:
    static void SetUpTestSuite() {
        if (!app) {
            app = new QApplication(argc, argv);
        }
    }
    
    void SetUp() override {
        qRegisterMetaType<MessageData>("MessageData");
    }
};

// ============================================================================
// RapidCheck Generators for MessageModel Tests
// ============================================================================

namespace rc {

/**
 * @brief Generator for sender IDs (limited set to encourage grouping)
 */
Gen<std::string> genSenderId() {
    return gen::element(
        std::string("user1"),
        std::string("user2"),
        std::string("user3")
    );
}

/**
 * @brief Generator for time gaps in seconds
 * Generates gaps that are either within 5 minutes or beyond
 */
Gen<int> genTimeGapSeconds() {
    return gen::oneOf(
        gen::inRange(0, 299),      // Within 5 minutes (0-299 seconds)
        gen::inRange(301, 3600)    // Beyond 5 minutes (301-3600 seconds)
    );
}

/**
 * @brief Generator for message direction
 */
template<>
struct Arbitrary<MessageDirection> {
    static Gen<MessageDirection> arbitrary() {
        return gen::element(MessageDirection::Incoming, MessageDirection::Outgoing);
    }
};

} // namespace rc

// ============================================================================
// Property 8: Message Sequence Detection
// Feature: message-styling, Property 8: Message Sequence Detection
// Validates: Requirements MS11.1-MS11.4
// ============================================================================

/**
 * @brief Property test: Message sequence detection follows all rules
 * 
 * For any ordered list of messages, a message SHALL have isFirstInSequence=true
 * if and only if:
 * - It is the first message in the list (MS11.1), OR
 * - Its senderId differs from the previous message's senderId (MS11.3), OR
 * - Its timestamp is more than 5 minutes after the previous message's timestamp (MS11.4)
 * 
 * Otherwise, isFirstInSequence SHALL be false (MS11.2 - grouping consecutive messages)
 * 
 * Feature: message-styling, Property 8: Message Sequence Detection
 * Validates: Requirements MS11.1-MS11.4
 */
RC_GTEST_FIXTURE_PROP(MessageModelTest, MessageSequenceDetection, ()) {
    // Generate a list of 2-20 messages
    int messageCount = *rc::gen::inRange(2, 20);
    
    // Start with a base timestamp
    QDateTime baseTime = QDateTime::currentDateTime().addDays(-1);
    
    // Generate messages with varying senders and time gaps
    QList<MessageData> messages;
    QDateTime currentTime = baseTime;
    
    for (int i = 0; i < messageCount; ++i) {
        MessageData msg;
        
        // Generate sender ID
        std::string senderIdStd = *rc::gen::element(
            std::string("user1"),
            std::string("user2"),
            std::string("user3")
        );
        msg.senderId = QString::fromStdString(senderIdStd);
        msg.senderName = msg.senderId;
        
        // Generate content
        msg.content = QString("Message %1").arg(i);
        msg.plainText = msg.content;
        
        // Generate direction
        msg.direction = *rc::gen::arbitrary<MessageDirection>();
        
        // Add time gap from previous message
        if (i > 0) {
            int gapSeconds = *rc::gen::oneOf(
                rc::gen::inRange(0, 299),      // Within 5 minutes
                rc::gen::inRange(301, 3600)    // Beyond 5 minutes
            );
            currentTime = currentTime.addSecs(gapSeconds);
        }
        msg.timestamp = currentTime;
        
        messages.append(msg);
    }
    
    // Create model and add messages
    MessageModel model;
    model.addMessages(messages);
    
    // Verify sequencing for each message
    QList<MessageData> resultMessages = model.messages();
    RC_ASSERT(resultMessages.count() == messageCount);
    
    for (int i = 0; i < resultMessages.count(); ++i) {
        const MessageData& msg = resultMessages.at(i);
        
        if (i == 0) {
            // MS11.1: First message is always first in sequence
            RC_ASSERT(msg.isFirstInSequence == true);
        } else {
            const MessageData& prevMsg = resultMessages.at(i - 1);
            
            // Calculate expected isFirstInSequence
            bool senderChanged = (msg.senderId != prevMsg.senderId);
            qint64 timeDiffSecs = prevMsg.timestamp.secsTo(msg.timestamp);
            bool timeGapExceeded = (timeDiffSecs > MessageModel::SEQUENCE_GAP_MINUTES * 60);
            
            bool expectedFirstInSequence = senderChanged || timeGapExceeded;
            
            // MS11.2, MS11.3, MS11.4: Verify sequencing logic
            RC_ASSERT(msg.isFirstInSequence == expectedFirstInSequence);
        }
    }
}

/**
 * @brief Property test: First message is always first in sequence
 * 
 * For any non-empty list of messages, the first message SHALL always
 * have isFirstInSequence=true.
 * 
 * Feature: message-styling, Property 8: Message Sequence Detection
 * Validates: Requirement MS11.1
 */
RC_GTEST_FIXTURE_PROP(MessageModelTest, FirstMessageAlwaysFirstInSequence, ()) {
    // Generate 1-10 messages
    int messageCount = *rc::gen::inRange(1, 10);
    
    QList<MessageData> messages;
    QDateTime baseTime = QDateTime::currentDateTime();
    
    for (int i = 0; i < messageCount; ++i) {
        MessageData msg;
        msg.senderId = "user1";  // Same sender for all
        msg.senderName = "User 1";
        msg.content = QString("Message %1").arg(i);
        msg.plainText = msg.content;
        msg.timestamp = baseTime.addSecs(i * 60);  // 1 minute apart
        msg.direction = MessageDirection::Incoming;
        messages.append(msg);
    }
    
    MessageModel model;
    model.addMessages(messages);
    
    QList<MessageData> resultMessages = model.messages();
    RC_ASSERT(!resultMessages.isEmpty());
    
    // MS11.1: First message is always first in sequence
    RC_ASSERT(resultMessages.first().isFirstInSequence == true);
}

/**
 * @brief Property test: Sender change triggers new sequence
 * 
 * When the sender changes between consecutive messages, the new message
 * SHALL have isFirstInSequence=true.
 * 
 * Feature: message-styling, Property 8: Message Sequence Detection
 * Validates: Requirement MS11.3
 */
RC_GTEST_FIXTURE_PROP(MessageModelTest, SenderChangeTriggerNewSequence, ()) {
    QDateTime baseTime = QDateTime::currentDateTime();
    
    // Create two messages from different senders, close in time
    MessageData msg1;
    msg1.senderId = "user1";
    msg1.senderName = "User 1";
    msg1.content = "Hello";
    msg1.plainText = "Hello";
    msg1.timestamp = baseTime;
    msg1.direction = MessageDirection::Incoming;
    
    MessageData msg2;
    msg2.senderId = "user2";  // Different sender
    msg2.senderName = "User 2";
    msg2.content = "Hi there";
    msg2.plainText = "Hi there";
    msg2.timestamp = baseTime.addSecs(30);  // Only 30 seconds later (within 5 min)
    msg2.direction = MessageDirection::Incoming;
    
    MessageModel model;
    model.addMessages({msg1, msg2});
    
    QList<MessageData> resultMessages = model.messages();
    RC_ASSERT(resultMessages.count() == 2);
    
    // MS11.3: Sender change triggers new sequence
    RC_ASSERT(resultMessages.at(0).isFirstInSequence == true);
    RC_ASSERT(resultMessages.at(1).isFirstInSequence == true);
}

/**
 * @brief Property test: Time gap exceeding 5 minutes triggers new sequence
 * 
 * When the time gap between consecutive messages from the same sender
 * exceeds 5 minutes, the new message SHALL have isFirstInSequence=true.
 * 
 * Feature: message-styling, Property 8: Message Sequence Detection
 * Validates: Requirement MS11.4
 */
RC_GTEST_FIXTURE_PROP(MessageModelTest, TimeGapTriggerNewSequence, ()) {
    QDateTime baseTime = QDateTime::currentDateTime();
    
    // Generate a time gap that exceeds 5 minutes
    int gapSeconds = *rc::gen::inRange(301, 3600);  // 5+ minutes to 1 hour
    
    // Create two messages from same sender with large time gap
    MessageData msg1;
    msg1.senderId = "user1";
    msg1.senderName = "User 1";
    msg1.content = "First message";
    msg1.plainText = "First message";
    msg1.timestamp = baseTime;
    msg1.direction = MessageDirection::Incoming;
    
    MessageData msg2;
    msg2.senderId = "user1";  // Same sender
    msg2.senderName = "User 1";
    msg2.content = "Second message";
    msg2.plainText = "Second message";
    msg2.timestamp = baseTime.addSecs(gapSeconds);  // More than 5 minutes later
    msg2.direction = MessageDirection::Incoming;
    
    MessageModel model;
    model.addMessages({msg1, msg2});
    
    QList<MessageData> resultMessages = model.messages();
    RC_ASSERT(resultMessages.count() == 2);
    
    // MS11.4: Time gap > 5 minutes triggers new sequence
    RC_ASSERT(resultMessages.at(0).isFirstInSequence == true);
    RC_ASSERT(resultMessages.at(1).isFirstInSequence == true);
}

/**
 * @brief Property test: Consecutive messages from same sender within 5 minutes are grouped
 * 
 * When consecutive messages are from the same sender and within 5 minutes,
 * only the first message SHALL have isFirstInSequence=true.
 * 
 * Feature: message-styling, Property 8: Message Sequence Detection
 * Validates: Requirement MS11.2
 */
RC_GTEST_FIXTURE_PROP(MessageModelTest, ConsecutiveMessagesGrouped, ()) {
    QDateTime baseTime = QDateTime::currentDateTime();
    
    // Generate 2-5 messages from same sender within 5 minutes
    int messageCount = *rc::gen::inRange(2, 5);
    
    QList<MessageData> messages;
    QDateTime currentTime = baseTime;
    
    for (int i = 0; i < messageCount; ++i) {
        MessageData msg;
        msg.senderId = "user1";  // Same sender
        msg.senderName = "User 1";
        msg.content = QString("Message %1").arg(i);
        msg.plainText = msg.content;
        msg.timestamp = currentTime;
        msg.direction = MessageDirection::Incoming;
        messages.append(msg);
        
        // Add small time gap (within 5 minutes)
        int gapSeconds = *rc::gen::inRange(1, 60);  // 1-60 seconds
        currentTime = currentTime.addSecs(gapSeconds);
    }
    
    MessageModel model;
    model.addMessages(messages);
    
    QList<MessageData> resultMessages = model.messages();
    RC_ASSERT(resultMessages.count() == messageCount);
    
    // MS11.2: Only first message in sequence should have isFirstInSequence=true
    RC_ASSERT(resultMessages.at(0).isFirstInSequence == true);
    for (int i = 1; i < resultMessages.count(); ++i) {
        RC_ASSERT(resultMessages.at(i).isFirstInSequence == false);
    }
}

// ============================================================================
// Unit Tests for Edge Cases
// ============================================================================

/**
 * @brief Unit test: Empty model has no messages
 * Feature: message-styling
 */
TEST_F(MessageModelTest, EmptyModelNoMessages) {
    MessageModel model;
    EXPECT_EQ(model.rowCount(), 0);
    EXPECT_TRUE(model.messages().isEmpty());
}

/**
 * @brief Unit test: Single message is first in sequence
 * Validates: Requirement MS11.1
 * Feature: message-styling
 */
TEST_F(MessageModelTest, SingleMessageFirstInSequence) {
    MessageModel model;
    
    MessageData msg;
    msg.senderId = "user1";
    msg.senderName = "User 1";
    msg.content = "Hello";
    msg.plainText = "Hello";
    msg.timestamp = QDateTime::currentDateTime();
    msg.direction = MessageDirection::Incoming;
    
    model.addMessage(msg);
    
    EXPECT_EQ(model.rowCount(), 1);
    EXPECT_TRUE(model.messageAt(0).isFirstInSequence);
}

/**
 * @brief Unit test: Exact 5-minute boundary (should NOT trigger new sequence)
 * Validates: Requirement MS11.4 - "more than 5 minutes"
 * Feature: message-styling
 */
TEST_F(MessageModelTest, ExactFiveMinuteBoundary) {
    MessageModel model;
    QDateTime baseTime = QDateTime::currentDateTime();
    
    MessageData msg1;
    msg1.senderId = "user1";
    msg1.senderName = "User 1";
    msg1.content = "First";
    msg1.plainText = "First";
    msg1.timestamp = baseTime;
    msg1.direction = MessageDirection::Incoming;
    
    MessageData msg2;
    msg2.senderId = "user1";
    msg2.senderName = "User 1";
    msg2.content = "Second";
    msg2.plainText = "Second";
    msg2.timestamp = baseTime.addSecs(300);  // Exactly 5 minutes
    msg2.direction = MessageDirection::Incoming;
    
    model.addMessages({msg1, msg2});
    
    QList<MessageData> messages = model.messages();
    EXPECT_EQ(messages.count(), 2);
    EXPECT_TRUE(messages.at(0).isFirstInSequence);
    // Exactly 5 minutes should NOT trigger new sequence (must be MORE than 5 minutes)
    EXPECT_FALSE(messages.at(1).isFirstInSequence);
}

/**
 * @brief Unit test: Just over 5-minute boundary triggers new sequence
 * Validates: Requirement MS11.4
 * Feature: message-styling
 */
TEST_F(MessageModelTest, JustOverFiveMinuteBoundary) {
    MessageModel model;
    QDateTime baseTime = QDateTime::currentDateTime();
    
    MessageData msg1;
    msg1.senderId = "user1";
    msg1.senderName = "User 1";
    msg1.content = "First";
    msg1.plainText = "First";
    msg1.timestamp = baseTime;
    msg1.direction = MessageDirection::Incoming;
    
    MessageData msg2;
    msg2.senderId = "user1";
    msg2.senderName = "User 1";
    msg2.content = "Second";
    msg2.plainText = "Second";
    msg2.timestamp = baseTime.addSecs(301);  // Just over 5 minutes
    msg2.direction = MessageDirection::Incoming;
    
    model.addMessages({msg1, msg2});
    
    QList<MessageData> messages = model.messages();
    EXPECT_EQ(messages.count(), 2);
    EXPECT_TRUE(messages.at(0).isFirstInSequence);
    EXPECT_TRUE(messages.at(1).isFirstInSequence);  // New sequence due to time gap
}

/**
 * @brief Unit test: Clear model resets all messages
 * Feature: message-styling
 */
TEST_F(MessageModelTest, ClearModelResetsMessages) {
    MessageModel model;
    
    MessageData msg;
    msg.senderId = "user1";
    msg.content = "Test";
    msg.plainText = "Test";
    msg.timestamp = QDateTime::currentDateTime();
    
    model.addMessage(msg);
    EXPECT_EQ(model.rowCount(), 1);
    
    model.clear();
    EXPECT_EQ(model.rowCount(), 0);
    EXPECT_TRUE(model.messages().isEmpty());
}

/**
 * @brief Unit test: Model data role returns correct MessageData
 * Feature: message-styling
 */
TEST_F(MessageModelTest, DataRoleReturnsMessageData) {
    MessageModel model;
    
    MessageData msg;
    msg.senderId = "user1";
    msg.senderName = "User 1";
    msg.content = "Test content";
    msg.plainText = "Test content";
    msg.timestamp = QDateTime::currentDateTime();
    msg.direction = MessageDirection::Outgoing;
    msg.status = MessageStatus::Sent;
    
    model.addMessage(msg);
    
    QModelIndex index = model.index(0);
    QVariant data = model.data(index, MessageModel::MessageDataRole);
    
    EXPECT_TRUE(data.isValid());
    EXPECT_TRUE(data.canConvert<MessageData>());
    
    MessageData retrieved = data.value<MessageData>();
    EXPECT_EQ(retrieved.senderId, msg.senderId);
    EXPECT_EQ(retrieved.content, msg.content);
    EXPECT_EQ(retrieved.direction, msg.direction);
}

/**
 * @brief Unit test: Invalid index returns empty QVariant
 * Feature: message-styling
 */
TEST_F(MessageModelTest, InvalidIndexReturnsEmptyVariant) {
    MessageModel model;
    
    QModelIndex invalidIndex = model.index(999);
    QVariant data = model.data(invalidIndex, MessageModel::MessageDataRole);
    
    EXPECT_FALSE(data.isValid());
}

/**
 * @brief Unit test: messageAt with invalid index returns empty MessageData
 * Feature: message-styling
 */
TEST_F(MessageModelTest, MessageAtInvalidIndexReturnsEmpty) {
    MessageModel model;
    
    MessageData msg = model.messageAt(-1);
    EXPECT_TRUE(msg.senderId.isEmpty());
    EXPECT_TRUE(msg.content.isEmpty());
    
    msg = model.messageAt(999);
    EXPECT_TRUE(msg.senderId.isEmpty());
    EXPECT_TRUE(msg.content.isEmpty());
}
