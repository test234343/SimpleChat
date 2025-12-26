/**
 * @file ContactItemDelegateTests.cpp
 * @brief Property-based tests for ContactItemDelegate text truncation
 * 
 * Feature: modern-ui-redesign
 * Uses RapidCheck for property-based testing with minimum 100 iterations
 */

#include <gtest/gtest.h>
#include <rapidcheck.h>
#include <rapidcheck/gtest.h>

#include "ContactItemDelegate.h"
#include <QApplication>
#include <QFont>
#include <QFontMetrics>

// Global QApplication for tests (required for QFontMetrics)
static QApplication* g_app = nullptr;

class ContactItemDelegateTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Set up a consistent font for testing
        testFont.setFamily("Inter");
        testFont.setPixelSize(12);
    }
    
    QFont testFont;
};

/**
 * Property 7: Text Truncation with Ellipsis
 * 
 * For any text string longer than the available display width, the truncated output
 * SHALL end with "..." and the total length SHALL not exceed the display width.
 * 
 * Feature: modern-ui-redesign, Property 7: Text Truncation with Ellipsis
 * Validates: Requirements 4.5
 */
RC_GTEST_FIXTURE_PROP(ContactItemDelegateTest, TextTruncationWithEllipsis, ()) {
    // Generate random text (non-empty, reasonable length for UI)
    auto text = *rc::gen::nonEmpty<std::string>();
    QString qText = QString::fromStdString(text);
    
    // Generate random max width (reasonable range for UI: 50-500 pixels)
    auto maxWidth = *rc::gen::inRange(50, 501);
    
    QFont font;
    font.setFamily("Inter");
    font.setPixelSize(12);
    QFontMetrics metrics(font);
    
    // Get the truncated result
    QString result = ContactItemDelegate::truncateWithEllipsis(qText, metrics, maxWidth);
    
    int originalWidth = metrics.horizontalAdvance(qText);
    int resultWidth = metrics.horizontalAdvance(result);
    
    // Property 1: Result width should not exceed maxWidth
    RC_ASSERT(resultWidth <= maxWidth);
    
    // Property 2: If original text was longer than maxWidth, result should end with "..."
    if (originalWidth > maxWidth) {
        RC_ASSERT(result.endsWith(QStringLiteral("...")));
    }
    
    // Property 3: If original text fits, it should be returned unchanged
    if (originalWidth <= maxWidth) {
        RC_ASSERT(result == qText);
    }
}

/**
 * Property: Empty text handling
 * 
 * For empty text input, the truncation function should return empty string.
 */
RC_GTEST_FIXTURE_PROP(ContactItemDelegateTest, EmptyTextReturnsEmpty, ()) {
    auto maxWidth = *rc::gen::inRange(1, 501);
    
    QFont font;
    font.setFamily("Inter");
    font.setPixelSize(12);
    QFontMetrics metrics(font);
    
    QString result = ContactItemDelegate::truncateWithEllipsis(QString(), metrics, maxWidth);
    
    RC_ASSERT(result.isEmpty());
}

/**
 * Property: Zero or negative width handling
 * 
 * For zero or negative maxWidth, the function should return empty string.
 */
RC_GTEST_FIXTURE_PROP(ContactItemDelegateTest, ZeroWidthReturnsEmpty, ()) {
    auto text = *rc::gen::nonEmpty<std::string>();
    QString qText = QString::fromStdString(text);
    
    // Generate zero or negative width
    auto maxWidth = *rc::gen::inRange(-100, 1);
    
    QFont font;
    font.setFamily("Inter");
    font.setPixelSize(12);
    QFontMetrics metrics(font);
    
    QString result = ContactItemDelegate::truncateWithEllipsis(qText, metrics, maxWidth);
    
    RC_ASSERT(result.isEmpty());
}

// Unit test: Short text that fits should not be truncated
TEST_F(ContactItemDelegateTest, ShortTextNotTruncated) {
    QFontMetrics metrics(testFont);
    QString shortText = "Hi";
    int maxWidth = 200;
    
    QString result = ContactItemDelegate::truncateWithEllipsis(shortText, metrics, maxWidth);
    
    EXPECT_EQ(result, shortText);
    EXPECT_FALSE(result.endsWith("..."));
}

// Unit test: Long text should be truncated with ellipsis
TEST_F(ContactItemDelegateTest, LongTextTruncatedWithEllipsis) {
    QFontMetrics metrics(testFont);
    QString longText = "This is a very long message that should definitely be truncated because it exceeds the maximum width";
    int maxWidth = 100;
    
    QString result = ContactItemDelegate::truncateWithEllipsis(longText, metrics, maxWidth);
    
    EXPECT_TRUE(result.endsWith("..."));
    EXPECT_LE(metrics.horizontalAdvance(result), maxWidth);
}

// Unit test: Empty text returns empty
TEST_F(ContactItemDelegateTest, EmptyTextReturnsEmptyUnit) {
    QFontMetrics metrics(testFont);
    QString result = ContactItemDelegate::truncateWithEllipsis(QString(), metrics, 200);
    
    EXPECT_TRUE(result.isEmpty());
}

// Unit test: Zero width returns empty
TEST_F(ContactItemDelegateTest, ZeroWidthReturnsEmptyUnit) {
    QFontMetrics metrics(testFont);
    QString result = ContactItemDelegate::truncateWithEllipsis("Some text", metrics, 0);
    
    EXPECT_TRUE(result.isEmpty());
}

// Unit test: Negative width returns empty
TEST_F(ContactItemDelegateTest, NegativeWidthReturnsEmptyUnit) {
    QFontMetrics metrics(testFont);
    QString result = ContactItemDelegate::truncateWithEllipsis("Some text", metrics, -50);
    
    EXPECT_TRUE(result.isEmpty());
}

int main(int argc, char** argv) {
    // Initialize Qt application for QFontMetrics (must be before GTest)
    g_app = new QApplication(argc, argv);
    
    ::testing::InitGoogleTest(&argc, argv);
    int result = RUN_ALL_TESTS();
    
    delete g_app;
    return result;
}
