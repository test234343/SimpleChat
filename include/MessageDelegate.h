#ifndef MESSAGEDELEGATE_H
#define MESSAGEDELEGATE_H

#include <QStyledItemDelegate>
#include <QPainter>
#include <QStyleOptionViewItem>
#include <QModelIndex>
#include <QTextDocument>
#include <QColor>
#include "MessageData.h"

/**
 * @brief Theme colors for message rendering
 * 
 * Contains all color definitions for both light and dark themes
 * as specified in Requirements MS2 and MS3.
 */
struct ThemeColors {
    // Light Theme - Background and Bubbles (MS2.1-MS2.4)
    QColor lightBgPrimary = QColor("#FAFBFC");      ///< Off-white background
    QColor lightOutgoingBubble = QColor("#EFFDDE"); ///< Telegram-style light green
    QColor lightIncomingBubble = QColor("#FFFFFF"); ///< Pure white
    QColor lightBorder = QColor("#E8EAED");         ///< Light gray border
    
    // Light Theme - Text Colors (MS2.5-MS2.7)
    QColor lightSenderName = QColor("#2AABEE");     ///< Telegram blue for sender name
    QColor lightText = QColor("#000000");           ///< Black text for readability
    QColor lightTimestamp = QColor("#9AA0A6");      ///< Mid gray, 11px, weight 400
    
    // Light Theme - States (MS2.8-MS2.10)
    QColor lightSelected = QColor(29, 136, 229, 20);    ///< rgba(29, 136, 229, 0.08)
    QColor lightHover = QColor(0, 0, 0, 10);            ///< rgba(0, 0, 0, 0.04)
    QColor lightShadow = QColor(0, 0, 0, 20);           ///< rgba(0, 0, 0, 0.08)

    // Light Theme - Status Colors (MS7.1-MS7.7)
    QColor lightStatusSending = QColor("#FBBC04");   ///< Yellow for sending
    QColor lightStatusSent = QColor("#9AA0A6");      ///< Gray for sent
    QColor lightStatusDelivered = QColor("#1D88E5"); ///< Blue for delivered
    QColor lightStatusRead = QColor("#34A853");      ///< Green for read
    QColor lightStatusFailed = QColor("#EA4335");    ///< Red for failed
    
    // Dark Theme - Background and Bubbles (MS3.1-MS3.4)
    QColor darkBgPrimary = QColor("#0E1621");        ///< Telegram dark background
    QColor darkOutgoingBubble = QColor("#2B5278");   ///< Telegram dark blue for outgoing
    QColor darkIncomingBubble = QColor("#182533");   ///< Telegram dark surface for incoming
    QColor darkBorder = QColor("#303030");           ///< Dark border
    
    // Dark Theme - Text Colors (MS3.5-MS3.7)
    QColor darkSenderName = QColor("#6AB3F3");       ///< Light blue for sender name
    QColor darkText = QColor("#FFFFFF");             ///< White text for dark theme
    QColor darkTimestamp = QColor("#6D7F8F");        ///< Muted gray for timestamp
    
    // Dark Theme - States (MS3.8-MS3.10)
    QColor darkSelected = QColor(93, 173, 226, 30);  ///< rgba(93, 173, 226, 0.12)
    QColor darkHover = QColor(93, 173, 226, 10);     ///< rgba(93, 173, 226, 0.04)
    QColor darkShadow = QColor(0, 0, 0, 102);        ///< rgba(0, 0, 0, 0.4)
    
    // Dark Theme - Status Colors (MS7.1-MS7.7)
    QColor darkStatusSending = QColor("#FBBC04");    ///< Yellow for sending
    QColor darkStatusSent = QColor("#6D7F8F");       ///< Gray for sent
    QColor darkStatusDelivered = QColor("#5DADE2"); ///< Light blue for delivered
    QColor darkStatusRead = QColor("#5DADE2");       ///< Light blue for read
    QColor darkStatusFailed = QColor("#EF5350");     ///< Red for failed
};


/**
 * @brief Layout constants for message bubble rendering
 * 
 * Defines all spacing, sizing, and layout values as specified
 * in Requirements MS4 (Message Bubble Layout).
 */
namespace MessageLayout {
    // Bubble dimensions (MS4.1-MS4.5)
    static constexpr int BUBBLE_PADDING_H = 12;      ///< Horizontal padding inside bubble
    static constexpr int BUBBLE_PADDING_V = 14;      ///< Vertical padding inside bubble (increased for text visibility)
    static constexpr int BUBBLE_RADIUS = 16;         ///< Border radius for rounded corners
    static constexpr int BUBBLE_MARGIN_SIDES = 16;   ///< Margin from left/right edge
    static constexpr int MAX_BUBBLE_WIDTH = 500;     ///< Maximum bubble width in pixels
    static constexpr int MIN_BUBBLE_WIDTH = 100;     ///< Minimum bubble width in pixels
    
    // Font sizes (MS2.5-MS2.7, MS3.5-MS3.7, MS7.8)
    static constexpr int SENDER_NAME_SIZE = 12;      ///< Sender name font size
    static constexpr int MESSAGE_TEXT_SIZE = 14;     ///< Message text font size
    static constexpr int TIMESTAMP_SIZE = 11;        ///< Timestamp font size
    static constexpr int STATUS_ICON_SIZE = 10;      ///< Status indicator font size
    
    // Spacing (MS4.8)
    static constexpr int VERTICAL_GAP = 4;           ///< Gap between elements
    static constexpr int TOP_MARGIN = 8;             ///< Top margin for item
    static constexpr int BOTTOM_MARGIN = 8;          ///< Bottom margin for item
    static constexpr int STATUS_GAP = 4;             ///< Gap between timestamp and status
    
    // Message sequencing (MS11.4)
    static constexpr int SEQUENCE_GAP_MINUTES = 5;   ///< Reset grouping after 5 minutes
    
    // Border width (MS2.4, MS3.4)
    static constexpr int INCOMING_BORDER_WIDTH = 1;  ///< Border width for incoming bubbles
    
    // Shadow offset (MS2.10, MS3.10)
    static constexpr int SHADOW_OFFSET_X = 0;        ///< Shadow horizontal offset
    static constexpr int SHADOW_OFFSET_Y = 2;        ///< Shadow vertical offset
    static constexpr int SHADOW_BLUR = 4;            ///< Shadow blur radius
}

/**
 * @brief Layout constants for compact voice message rendering
 * 
 * Defines dimensions for voice messages to achieve compact display
 * as specified in Requirements 1.1-1.5, 3.4-3.5.
 * 
 * Feature: voice-player-improvements
 * Validates: Requirements 1.1, 1.2, 1.3, 1.4, 3.4, 3.5
 */
namespace VoiceLayout {
    // Compact voice message dimensions (Requirements 1.1-1.3)
    static constexpr int VOICE_MAX_WIDTH = 280;          ///< Maximum bubble width (Req 1.1)
    static constexpr int VOICE_MIN_WIDTH = 180;          ///< Minimum bubble width (Req 1.2)
    static constexpr int VOICE_CONTENT_HEIGHT = 48;      ///< Fixed content height (Req 1.3)
    static constexpr int VOICE_PLAY_BUTTON_SIZE = 32;    ///< Smaller play button (Req 1.4)
    
    // Waveform bar dimensions (Requirements 3.4-3.5)
    static constexpr int BAR_WIDTH = 2;                  ///< Bar width in pixels (Req 3.5)
    static constexpr int BAR_SPACING = 2;                ///< Space between bars (Req 3.5)
    static constexpr int BAR_MIN_HEIGHT = 4;             ///< Minimum bar height
    static constexpr int BAR_MAX_HEIGHT = 20;            ///< Maximum bar height
    static constexpr int MIN_BARS = 20;                  ///< Minimum number of bars (Req 3.4)
    static constexpr int MAX_BARS = 40;                  ///< Maximum number of bars (Req 3.4)
}


/**
 * @brief MessageDelegate - Custom delegate for message list items
 * 
 * Provides custom rendering for chat messages with:
 * - Theme-aware bubble colors (light/dark)
 * - Direction-based alignment (left for incoming, right for outgoing)
 * - Sender name display for incoming messages
 * - Status indicators for outgoing messages
 * - Timestamp formatting based on message age
 * 
 * Feature: message-styling
 * Validates: Requirements MS2, MS3, MS4, MS5, MS6, MS7, MS8, MS9
 */
class MessageDelegate : public QStyledItemDelegate
{
    Q_OBJECT
    Q_PROPERTY(bool isDarkTheme READ isDarkTheme WRITE setTheme)

public:
    /**
     * @brief Construct a new MessageDelegate
     * @param isDarkTheme Initial theme setting (default: false = light theme)
     * @param parent Parent QObject
     */
    explicit MessageDelegate(bool isDarkTheme = false, QObject* parent = nullptr);
    
    /**
     * @brief Paint the message item
     * @param painter QPainter to use for drawing
     * @param option Style options for the item
     * @param index Model index of the item
     * 
     * Validates: Requirements MS9.2, MS9.7, MS9.8
     */
    void paint(QPainter* painter,
               const QStyleOptionViewItem& option,
               const QModelIndex& index) const override;
    
    /**
     * @brief Calculate the size hint for a message item
     * @param option Style options for the item
     * @param index Model index of the item
     * @return QSize The recommended size for the item
     * 
     * Validates: Requirements MS9.3
     */
    QSize sizeHint(const QStyleOptionViewItem& option,
                   const QModelIndex& index) const override;
    
    /**
     * @brief Handle editor events (mouse clicks)
     */
    bool editorEvent(QEvent* event, QAbstractItemModel* model,
                     const QStyleOptionViewItem& option,
                     const QModelIndex& index) override;
    
    /**
     * @brief Get current theme setting
     * @return true if dark theme, false if light theme
     */
    bool isDarkTheme() const { return m_isDarkTheme; }
    
    /**
     * @brief Set the theme for rendering
     * @param isDark true for dark theme, false for light theme
     * 
     * Validates: Requirements MS9.4
     */
    void setTheme(bool isDark);

    // Calculation helpers (public for testing)
    
    /**
     * @brief Calculate the bubble rectangle based on content and direction
     * @param containerRect Container rectangle
     * @param message MessageData for sizing
     * @return QRect The calculated bubble rectangle
     * 
     * Validates: Requirements MS4.1-MS4.7
     */
    QRect calculateBubbleRect(const QRect& containerRect, const MessageData& message) const;
    
    /**
     * @brief Format timestamp based on message age
     * @param time QDateTime to format
     * @return QString Formatted timestamp string
     * 
     * Validates: Requirements MS8.1-MS8.4
     */
    QString formatTimestamp(const QDateTime& time) const;
    
    /**
     * @brief Get the status symbol for a message status
     * @param status MessageStatus value
     * @return QString Unicode symbol for the status
     * 
     * Validates: Requirements MS7.1-MS7.7
     */
    QString getStatusSymbol(MessageStatus status) const;
    
    /**
     * @brief Get the color for a message status
     * @param status MessageStatus value
     * @return QColor Theme-appropriate color for the status
     * 
     * Validates: Requirements MS7.1-MS7.8
     */
    QColor getStatusColor(MessageStatus status) const;


private:
    // Core drawing methods
    
    /**
     * @brief Draw the complete message
     * @param painter QPainter to use
     * @param message MessageData to render
     * @param rect Bounding rectangle for the message
     */
    void drawMessage(QPainter* painter, const MessageData& message, const QRect& rect) const;
    
    /**
     * @brief Draw the sender name above the bubble
     * @param painter QPainter to use
     * @param senderName Name to display
     * @param rect Bounding rectangle
     * 
     * Validates: Requirements MS5.1-MS5.3, MS6.1
     */
    void drawSenderName(QPainter* painter, const QString& senderName, const QRect& rect) const;
    
    /**
     * @brief Draw the message bubble background
     * @param painter QPainter to use
     * @param bubbleRect Rectangle for the bubble
     * @param message MessageData for styling
     * 
     * Validates: Requirements MS2.2-MS2.4, MS3.2-MS3.4, MS5.5, MS6.4
     */
    void drawBubble(QPainter* painter, const QRect& bubbleRect, const MessageData& message) const;
    
    /**
     * @brief Draw the message text content
     * @param painter QPainter to use
     * @param text Text content to render
     * @param rect Bounding rectangle
     * @param message MessageData for styling
     * 
     * Validates: Requirements MS2.6, MS3.6, MS9.5
     */
    void drawText(QPainter* painter, const QString& text, const QRect& rect, const MessageData& message) const;
    
    /**
     * @brief Draw the timestamp below the bubble
     * @param painter QPainter to use
     * @param timestamp Formatted timestamp string
     * @param rect Bounding rectangle
     * @param message MessageData for alignment
     * 
     * Validates: Requirements MS2.7, MS3.7, MS5.4, MS6.2
     */
    void drawTimestamp(QPainter* painter, const QString& timestamp, const QRect& rect, const MessageData& message) const;
    
    /**
     * @brief Draw the status indicator for outgoing messages
     * @param painter QPainter to use
     * @param status Message status to display
     * @param pos Position to draw at
     * 
     * Validates: Requirements MS6.3, MS7.1-MS7.8
     */
    void drawStatus(QPainter* painter, MessageStatus status, const QPoint& pos) const;
    
    /**
     * @brief Draw voice message content with play button and waveform
     * @param painter QPainter to use
     * @param rect Bounding rectangle
     * @param message MessageData containing voice info
     */
    void drawVoiceMessage(QPainter* painter, const QRect& rect, const MessageData& message) const;

signals:
    /**
     * @brief Emitted when voice play button is clicked
     * @param index Model index of the message
     */
    void voicePlayClicked(const QModelIndex& index);

private:
    // Member variables
    ThemeColors m_colors;                    ///< Theme color definitions
    bool m_isDarkTheme = false;              ///< Current theme setting
    mutable QTextDocument m_textDocument;    ///< Reusable text document for rendering
    mutable QRect m_lastPlayButtonRect;      ///< Last drawn play button rect for click detection
    mutable QModelIndex m_lastVoiceIndex;    ///< Index of last drawn voice message
};

#endif // MESSAGEDELEGATE_H
