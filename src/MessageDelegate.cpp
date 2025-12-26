#include "MessageDelegate.h"
#include <QPainterPath>
#include <QDateTime>
#include <QDate>
#include <QMouseEvent>
#include <QApplication>

/**
 * @file MessageDelegate.cpp
 * @brief Implementation of MessageDelegate for message bubble styling
 * 
 * Feature: message-styling
 * Validates: Requirements MS2, MS3, MS4, MS5, MS6, MS7, MS8, MS9
 */

/**
 * @brief Construct a new MessageDelegate
 * 
 * Initializes the delegate with the specified theme and default colors.
 * 
 * @param isDarkTheme Initial theme setting (default: false = light theme)
 * @param parent Parent QObject
 * 
 * Validates: Requirements MS9.1
 */
MessageDelegate::MessageDelegate(bool isDarkTheme, QObject* parent)
    : QStyledItemDelegate(parent)
    , m_colors()
    , m_isDarkTheme(isDarkTheme)
    , m_textDocument()
{
    // Initialize text document settings for rich text rendering
    m_textDocument.setDocumentMargin(0);
}

/**
 * @brief Set the theme for rendering
 * 
 * Switches between light and dark theme colors. This affects all
 * subsequent rendering operations.
 * 
 * @param isDark true for dark theme, false for light theme
 * 
 * Validates: Requirements MS9.4
 */
void MessageDelegate::setTheme(bool isDark)
{
    m_isDarkTheme = isDark;
}

/**
 * @brief Handle editor events (mouse clicks on voice play button)
 */
bool MessageDelegate::editorEvent(QEvent* event, QAbstractItemModel* model,
                                   const QStyleOptionViewItem& option,
                                   const QModelIndex& index)
{
    if (event->type() == QEvent::MouseButtonRelease) {
        QMouseEvent* mouseEvent = static_cast<QMouseEvent*>(event);
        
        // Get MessageData from the model
        QVariant data = index.data(Qt::UserRole);
        if (data.canConvert<MessageData>()) {
            MessageData message = data.value<MessageData>();
            
            if (message.isVoiceMessage()) {
                // Calculate bubble rect to find play button position
                QRect bubbleRect = calculateBubbleRect(option.rect, message);
                
                // Calculate play button rect (same as in drawVoiceMessage)
                const int playButtonSize = 36;
                const int playButtonMargin = 4;
                int bubbleY = bubbleRect.top();
                
                // Text rect inside bubble
                QRect textRect(
                    bubbleRect.left() + MessageLayout::BUBBLE_PADDING_H,
                    bubbleRect.top() + MessageLayout::BUBBLE_PADDING_V,
                    bubbleRect.width() - (2 * MessageLayout::BUBBLE_PADDING_H),
                    bubbleRect.height() - (2 * MessageLayout::BUBBLE_PADDING_V)
                );
                
                QRect playButtonRect(
                    textRect.left() + playButtonMargin,
                    textRect.top() + (textRect.height() - playButtonSize) / 2,
                    playButtonSize,
                    playButtonSize
                );
                
                // Check if click is within play button
                if (playButtonRect.contains(mouseEvent->pos())) {
                    emit voicePlayClicked(index);
                    return true;
                }
            }
        }
    }
    
    return QStyledItemDelegate::editorEvent(event, model, option, index);
}


/**
 * @brief Paint the message item
 * 
 * Renders the complete message including bubble, text, timestamp, and status.
 * Enables antialiasing for smooth rendering.
 * 
 * @param painter QPainter to use for drawing
 * @param option Style options for the item
 * @param index Model index of the item
 * 
 * Validates: Requirements MS9.2, MS9.7, MS9.8
 */
void MessageDelegate::paint(QPainter* painter,
                            const QStyleOptionViewItem& option,
                            const QModelIndex& index) const
{
    using namespace MessageLayout;
    
    // Save painter state
    painter->save();
    
    // Enable antialiasing for smooth rendering (MS9.8)
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setRenderHint(QPainter::TextAntialiasing, true);
    painter->setRenderHint(QPainter::SmoothPixmapTransform, true);
    
    // Draw background with theme color (MS9.7)
    QColor bgColor = m_isDarkTheme ? m_colors.darkBgPrimary : m_colors.lightBgPrimary;
    painter->fillRect(option.rect, bgColor);
    
    // Get MessageData from the model
    QVariant data = index.data(Qt::UserRole);
    if (data.canConvert<MessageData>()) {
        MessageData message = data.value<MessageData>();
        
        // Update interaction state from option flags
        message.isSelected = (option.state & QStyle::State_Selected);
        message.isHovered = (option.state & QStyle::State_MouseOver);
        
        // Draw hover state (MS2.9, MS3.9)
        if (message.isHovered && !message.isSelected) {
            QColor hoverColor = m_isDarkTheme ? m_colors.darkHover : m_colors.lightHover;
            painter->fillRect(option.rect, hoverColor);
        }
        
        // Draw selection state (MS2.8, MS3.8)
        if (message.isSelected) {
            QColor selectedColor = m_isDarkTheme ? m_colors.darkSelected : m_colors.lightSelected;
            painter->fillRect(option.rect, selectedColor);
        }
        
        // Call drawMessage to render content (MS9.2)
        drawMessage(painter, message, option.rect);
    }
    
    // Restore painter state
    painter->restore();
}

/**
 * @brief Calculate the size hint for a message item
 * 
 * Calculates the total height needed for the message including:
 * - Top margin (8px)
 * - Sender name + gap (if incoming and isFirstInSequence)
 * - Bubble height (text height + 2 * BUBBLE_PADDING_V)
 * - Gap + timestamp height
 * - Bottom margin (8px)
 * 
 * For voice messages: uses VOICE_CONTENT_HEIGHT for fixed height (Req 1.3)
 * 
 * @param option Style options for the item
 * @param index Model index of the item
 * @return QSize The recommended size for the item
 * 
 * Feature: voice-player-improvements
 * Validates: Requirements MS4.8, MS5.2, MS5.3, MS9.3, 1.3
 */
QSize MessageDelegate::sizeHint(const QStyleOptionViewItem& option,
                                const QModelIndex& index) const
{
    using namespace MessageLayout;
    
    // Get MessageData from the model
    QVariant data = index.data(Qt::UserRole);
    if (!data.canConvert<MessageData>()) {
        // Return default size if no valid MessageData
        return QSize(option.rect.width(), TOP_MARGIN + MIN_BUBBLE_WIDTH / 2 + BOTTOM_MARGIN);
    }
    
    MessageData message = data.value<MessageData>();
    
    // Calculate container width (use option rect width or a reasonable default)
    int containerWidth = option.rect.width() > 0 ? option.rect.width() : 400;
    
    // Calculate effective max width for text: min(containerWidth * 0.7, MAX_BUBBLE_WIDTH)
    // Using 0.7 for wider bubbles
    int effectiveMaxWidth = qMin(static_cast<int>(containerWidth * 0.7), MAX_BUBBLE_WIDTH);
    int textMaxWidth = effectiveMaxWidth - (2 * BUBBLE_PADDING_H);
    
    int contentHeight;
    
    // Voice messages have fixed height (Req 1.3)
    if (message.isVoiceMessage()) {
        contentHeight = VoiceLayout::VOICE_CONTENT_HEIGHT;  // Fixed height for voice message content
    } else {
        // Use QFontMetrics for accurate text height calculation
        QFont textFont;
        textFont.setPixelSize(MESSAGE_TEXT_SIZE);
        textFont.setWeight(QFont::Normal);
        QFontMetrics fm(textFont);
        
        // Calculate text bounding rect with word wrap
        QRect textBoundingRect = fm.boundingRect(
            QRect(0, 0, textMaxWidth, 10000),  // Large height for wrapping
            Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap,
            message.content
        );
        contentHeight = textBoundingRect.height();
    }
    
    // Calculate total height according to design specification:
    // totalHeight = TOP_MARGIN
    int totalHeight = TOP_MARGIN;
    
    // if (incoming && isFirstInSequence): totalHeight += SENDER_NAME_SIZE + VERTICAL_GAP
    // Using shouldShowSenderName() which checks both conditions (MS5.2, MS5.3)
    if (message.shouldShowSenderName()) {
        totalHeight += SENDER_NAME_SIZE + VERTICAL_GAP;
    }
    
    // totalHeight += contentHeight + 2 * BUBBLE_PADDING_V (bubble height)
    totalHeight += contentHeight + (2 * BUBBLE_PADDING_V);
    
    // totalHeight += VERTICAL_GAP + TIMESTAMP_SIZE (MS4.8)
    totalHeight += VERTICAL_GAP + TIMESTAMP_SIZE;
    
    // totalHeight += BOTTOM_MARGIN
    totalHeight += BOTTOM_MARGIN;
    
    return QSize(containerWidth, totalHeight);
}

// ============================================================================
// Core Drawing Methods (Stubs - to be implemented in tasks 5-6)
// ============================================================================

/**
 * @brief Draw the complete message
 * 
 * Orchestrates drawing of all message elements:
 * - Sender name (for incoming messages when isFirstInSequence)
 * - Message bubble with shadow
 * - Message text content
 * - Timestamp
 * - Status indicator (for outgoing messages)
 * 
 * @param painter QPainter to use
 * @param message MessageData to render
 * @param rect Bounding rectangle for the message
 * 
 * Validates: Requirements MS9.2
 */
void MessageDelegate::drawMessage(QPainter* painter, const MessageData& message, const QRect& rect) const
{
    using namespace MessageLayout;
    
    // Calculate bubble rectangle (handles direction-based positioning)
    QRect bubbleRect = calculateBubbleRect(rect, message);
    
    // Track current Y position for element placement
    int currentY = rect.top() + TOP_MARGIN;
    
    // 1. Draw sender name if applicable (MS5.1-MS5.3, MS6.1)
    if (message.shouldShowSenderName()) {
        QRect senderNameRect(
            bubbleRect.left(),
            currentY,
            bubbleRect.width(),
            SENDER_NAME_SIZE
        );
        drawSenderName(painter, message.senderName.isEmpty() ? "Unknown" : message.senderName, senderNameRect);
        currentY += SENDER_NAME_SIZE + VERTICAL_GAP;
    }
    
    // 2. Draw message bubble (shadow + background + border)
    drawBubble(painter, bubbleRect, message);
    
    // 3. Draw message content inside bubble
    QRect textRect(
        bubbleRect.left() + BUBBLE_PADDING_H,
        bubbleRect.top() + BUBBLE_PADDING_V,
        bubbleRect.width() - (2 * BUBBLE_PADDING_H),
        bubbleRect.height() - (2 * BUBBLE_PADDING_V)
    );
    
    // Check if this is a voice message and draw appropriately
    if (message.isVoiceMessage()) {
        drawVoiceMessage(painter, textRect, message);
    } else {
        drawText(painter, message.content, textRect, message);
    }
    
    // 4. Draw timestamp below bubble
    int timestampY = bubbleRect.bottom() + VERTICAL_GAP;
    // Ensure timestamp is valid for all message types including voice messages
    QDateTime timestampToFormat = message.timestamp;
    if (!timestampToFormat.isValid()) {
        timestampToFormat = QDateTime::currentDateTime();
    }
    QString formattedTime = formatTimestamp(timestampToFormat);
    
    // Calculate timestamp width for positioning
    QFont timestampFont = painter->font();
    timestampFont.setPixelSize(TIMESTAMP_SIZE);
    QFontMetrics timestampMetrics(timestampFont);
    int timestampWidth = timestampMetrics.horizontalAdvance(formattedTime);
    
    QRect timestampRect;
    if (message.direction == MessageDirection::Incoming) {
        // Left-aligned timestamp for incoming (MS5.4)
        timestampRect = QRect(
            bubbleRect.left(),
            timestampY,
            timestampWidth,
            TIMESTAMP_SIZE
        );
    } else {
        // Right-aligned timestamp for outgoing (MS6.2)
        // Need to account for status indicator width
        int statusWidth = 0;
        if (message.direction == MessageDirection::Outgoing) {
            QString statusSymbol = getStatusSymbol(message.status);
            QFont statusFont = painter->font();
            statusFont.setPixelSize(STATUS_ICON_SIZE);
            QFontMetrics statusMetrics(statusFont);
            statusWidth = statusMetrics.horizontalAdvance(statusSymbol) + STATUS_GAP;
        }
        
        timestampRect = QRect(
            bubbleRect.right() - timestampWidth - statusWidth,
            timestampY,
            timestampWidth,
            TIMESTAMP_SIZE
        );
    }
    drawTimestamp(painter, formattedTime, timestampRect, message);
    
    // 5. Draw status indicator for outgoing messages (MS6.3)
    if (message.direction == MessageDirection::Outgoing) {
        QPoint statusPos(
            timestampRect.right() + STATUS_GAP,
            timestampY + TIMESTAMP_SIZE  // Baseline position
        );
        drawStatus(painter, message.status, statusPos);
    }
}

/**
 * @brief Draw the sender name above the bubble
 * 
 * Draws sender name with:
 * - Correct font size (12px) and weight (500) (MS2.5, MS3.5)
 * - Theme-appropriate color (MS2.5, MS3.5)
 * - Only for incoming messages when isFirstInSequence is true (MS5.1-MS5.3, MS6.1)
 * 
 * Note: The caller should check shouldShowSenderName() before calling this method.
 * 
 * @param painter QPainter to use
 * @param senderName Name to display
 * @param rect Bounding rectangle (left-aligned position)
 * 
 * Validates: Requirements MS2.5, MS3.5, MS5.1-MS5.3, MS6.1
 */
void MessageDelegate::drawSenderName(QPainter* painter, const QString& senderName, const QRect& rect) const
{
    using namespace MessageLayout;
    
    painter->save();
    
    // Set font: 12px, weight 500 (medium) (MS2.5, MS3.5)
    QFont font = painter->font();
    font.setPixelSize(SENDER_NAME_SIZE);
    font.setWeight(QFont::Medium);  // Weight 500
    painter->setFont(font);
    
    // Set theme-appropriate color (MS2.5, MS3.5)
    QColor textColor = m_isDarkTheme ? m_colors.darkSenderName : m_colors.lightSenderName;
    painter->setPen(textColor);
    
    // Draw sender name left-aligned (MS5.1)
    painter->drawText(rect, Qt::AlignLeft | Qt::AlignVCenter, senderName);
    
    painter->restore();
}

/**
 * @brief Draw the message bubble background
 * 
 * Draws the bubble with:
 * - Shadow offset (MS2.10, MS3.10)
 * - Rounded rectangle with theme-appropriate color (MS2.2-MS2.3, MS3.2-MS3.3)
 * - Border for incoming messages only (MS2.4, MS3.4, MS5.5, MS6.4)
 * 
 * @param painter QPainter to use
 * @param bubbleRect Rectangle for the bubble
 * @param message MessageData for styling
 * 
 * Validates: Requirements MS2.2-MS2.4, MS3.2-MS3.4, MS5.5, MS6.4
 */
void MessageDelegate::drawBubble(QPainter* painter, const QRect& bubbleRect, const MessageData& message) const
{
    using namespace MessageLayout;
    
    painter->save();
    
    // Create rounded rect path for bubble
    QPainterPath bubblePath;
    bubblePath.addRoundedRect(bubbleRect, BUBBLE_RADIUS, BUBBLE_RADIUS);
    
    // Draw shadow first (MS2.10, MS3.10)
    // Shadow is offset by SHADOW_OFFSET_X, SHADOW_OFFSET_Y
    QRect shadowRect = bubbleRect.translated(SHADOW_OFFSET_X, SHADOW_OFFSET_Y);
    QPainterPath shadowPath;
    shadowPath.addRoundedRect(shadowRect, BUBBLE_RADIUS, BUBBLE_RADIUS);
    
    QColor shadowColor = m_isDarkTheme ? m_colors.darkShadow : m_colors.lightShadow;
    painter->fillPath(shadowPath, shadowColor);
    
    // Draw bubble background with theme-appropriate color (MS2.2-MS2.3, MS3.2-MS3.3)
    QColor bubbleColor;
    if (message.direction == MessageDirection::Outgoing) {
        bubbleColor = m_isDarkTheme ? m_colors.darkOutgoingBubble : m_colors.lightOutgoingBubble;
    } else {
        bubbleColor = m_isDarkTheme ? m_colors.darkIncomingBubble : m_colors.lightIncomingBubble;
    }
    painter->fillPath(bubblePath, bubbleColor);
    
    // Draw border for incoming messages only (MS2.4, MS3.4, MS5.5, MS6.4)
    if (message.direction == MessageDirection::Incoming) {
        QColor borderColor = m_isDarkTheme ? m_colors.darkBorder : m_colors.lightBorder;
        QPen borderPen(borderColor, INCOMING_BORDER_WIDTH);
        painter->setPen(borderPen);
        painter->drawPath(bubblePath);
    }
    
    painter->restore();
}

/**
 * @brief Draw the message text content
 * 
 * Uses QTextDocument for rich text rendering with:
 * - Theme-appropriate text color (MS2.6, MS3.6)
 * - 14px font size, weight 400 (MS2.6, MS3.6)
 * - Support for HTML content (MS9.5)
 * 
 * @param painter QPainter to use
 * @param text Text content to render (may contain HTML)
 * @param rect Bounding rectangle for text
 * @param message MessageData for styling
 * 
 * Validates: Requirements MS2.6, MS3.6, MS9.5
 */
void MessageDelegate::drawText(QPainter* painter, const QString& text, const QRect& rect, const MessageData& message) const
{
    using namespace MessageLayout;
    Q_UNUSED(message);
    
    painter->save();
    
    // Set theme-appropriate text color (MS2.6, MS3.6)
    // Use black text for light theme (visible on both white and light green backgrounds)
    // Use white text for dark theme
    QColor textColor = m_isDarkTheme ? m_colors.darkText : m_colors.lightText;
    
    // Set font: 14px, weight 400 (normal) (MS2.6, MS3.6)
    QFont font = painter->font();
    font.setPixelSize(MESSAGE_TEXT_SIZE);
    font.setWeight(QFont::Normal);  // Weight 400
    painter->setFont(font);
    painter->setPen(textColor);
    
    // Draw text directly with QPainter for reliable color rendering
    // Use TextWordWrap for proper text wrapping
    painter->drawText(rect, Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap, text);
    
    painter->restore();
}

/**
 * @brief Draw the timestamp below the bubble
 * 
 * Draws timestamp with:
 * - Correct font size (11px) and weight (400) (MS2.7, MS3.7)
 * - Theme-appropriate color (MS2.7, MS3.7)
 * - Left alignment for incoming, right alignment for outgoing (MS5.4, MS6.2)
 * 
 * @param painter QPainter to use
 * @param timestamp Formatted timestamp string
 * @param rect Bounding rectangle for timestamp
 * @param message MessageData for alignment direction
 * 
 * Validates: Requirements MS2.7, MS3.7, MS5.4, MS6.2
 */
void MessageDelegate::drawTimestamp(QPainter* painter, const QString& timestamp, const QRect& rect, const MessageData& message) const
{
    using namespace MessageLayout;
    
    painter->save();
    
    // Set font: 11px, weight 400 (normal) (MS2.7, MS3.7)
    QFont font = painter->font();
    font.setPixelSize(TIMESTAMP_SIZE);
    font.setWeight(QFont::Normal);  // Weight 400
    painter->setFont(font);
    
    // Set theme-appropriate color (MS2.7, MS3.7)
    QColor textColor = m_isDarkTheme ? m_colors.darkTimestamp : m_colors.lightTimestamp;
    painter->setPen(textColor);
    
    // Determine alignment based on direction (MS5.4, MS6.2)
    Qt::Alignment alignment;
    if (message.direction == MessageDirection::Incoming) {
        alignment = Qt::AlignLeft | Qt::AlignVCenter;  // MS5.4
    } else {
        alignment = Qt::AlignRight | Qt::AlignVCenter;  // MS6.2
    }
    
    painter->drawText(rect, alignment, timestamp);
    
    painter->restore();
}

/**
 * @brief Draw the status indicator for outgoing messages
 * 
 * Draws the status symbol with:
 * - Correct symbol for each status (MS7.1-MS7.7)
 * - Theme-appropriate color (MS7.1-MS7.8)
 * - Font size 10px (MS7.8)
 * - Positioned right of timestamp with 4px gap (MS6.3)
 * 
 * Note: This method should only be called for outgoing messages.
 * The caller is responsible for checking message direction.
 * 
 * @param painter QPainter to use
 * @param status Message status to display
 * @param pos Position to draw at (top-left of status indicator)
 * 
 * Feature: message-styling, Property 5: Status Indicator Presence
 * Validates: Requirements MS6.3, MS7.1-MS7.8
 */
void MessageDelegate::drawStatus(QPainter* painter, MessageStatus status, const QPoint& pos) const
{
    using namespace MessageLayout;
    
    painter->save();
    
    // Set font: 10px (MS7.8)
    QFont font = painter->font();
    font.setPixelSize(STATUS_ICON_SIZE);
    painter->setFont(font);
    
    // Get theme-appropriate color for the status (MS7.1-MS7.8)
    QColor statusColor = getStatusColor(status);
    painter->setPen(statusColor);
    
    // Get the status symbol (MS7.1-MS7.7)
    QString symbol = getStatusSymbol(status);
    
    // Draw the status symbol at the specified position
    painter->drawText(pos, symbol);
    
    painter->restore();
}


// ============================================================================
// Calculation Helpers (Stubs - to be implemented in tasks 3, 6, 7)
// ============================================================================

/**
 * @brief Calculate the bubble rectangle based on content and direction
 * 
 * Calculates the position and size of the message bubble:
 * - Uses QTextDocument to measure content size
 * - Applies min/max width constraints (MS4.1, MS4.2)
 * - Positions based on message direction (MS4.6, MS4.7)
 * - Applies proper margins (MS4.5)
 * - For voice messages: uses compact VoiceLayout dimensions (Req 1.1-1.5)
 * 
 * @param containerRect Container rectangle (typically the list item rect)
 * @param message MessageData for content and direction
 * @return QRect The calculated bubble rectangle
 * 
 * Feature: message-styling, Property 1: Bubble Width Constraints
 * Feature: message-styling, Property 2: Direction-Based Alignment
 * Feature: voice-player-improvements, Property 1: Voice Bubble Width Constraints
 * Validates: Requirements MS4.1-MS4.7, 1.1, 1.2, 1.3, 1.5
 */
QRect MessageDelegate::calculateBubbleRect(const QRect& containerRect, const MessageData& message) const
{
    using namespace MessageLayout;
    
    int contentWidth;
    int contentHeight;
    int effectiveMaxWidth;
    int effectiveMinWidth;
    
    // Voice messages use compact VoiceLayout dimensions (Requirements 1.1-1.5)
    if (message.isVoiceMessage()) {
        // Calculate max width: min(50% of container, VOICE_MAX_WIDTH) (Req 1.5, 1.1)
        effectiveMaxWidth = qMin(containerRect.width() / 2, VoiceLayout::VOICE_MAX_WIDTH);
        effectiveMinWidth = VoiceLayout::VOICE_MIN_WIDTH;  // Req 1.2
        
        // Use compact dimensions
        contentWidth = effectiveMaxWidth - (2 * BUBBLE_PADDING_H);
        contentHeight = VoiceLayout::VOICE_CONTENT_HEIGHT;  // Fixed height (Req 1.3)
    } else {
        // Calculate effective max width: min(containerWidth * 0.7, MAX_BUBBLE_WIDTH)
        // Using 0.7 for wider bubbles
        effectiveMaxWidth = qMin(static_cast<int>(containerRect.width() * 0.7), MAX_BUBBLE_WIDTH);
        effectiveMinWidth = MIN_BUBBLE_WIDTH;
        
        // Set text width constraint for proper text wrapping
        int textMaxWidth = effectiveMaxWidth - (2 * BUBBLE_PADDING_H);
        
        // Use QFontMetrics for accurate text size calculation (same as sizeHint)
        QFont textFont;
        textFont.setPixelSize(MESSAGE_TEXT_SIZE);
        textFont.setWeight(QFont::Normal);
        QFontMetrics fm(textFont);
        
        // Calculate text bounding rect with word wrap
        QRect textBoundingRect = fm.boundingRect(
            QRect(0, 0, textMaxWidth, 10000),  // Large height for wrapping
            Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap,
            message.content
        );
        contentWidth = textBoundingRect.width();
        contentHeight = textBoundingRect.height();
    }
    
    // Calculate bubble width with padding
    int bubbleWidth = contentWidth + (2 * BUBBLE_PADDING_H);
    
    // Apply min/max constraints (MS4.1, MS4.2, Req 1.1, 1.2)
    bubbleWidth = qMax(bubbleWidth, effectiveMinWidth);
    bubbleWidth = qMin(bubbleWidth, effectiveMaxWidth);
    
    // Calculate bubble height with padding
    int bubbleHeight = contentHeight + (2 * BUBBLE_PADDING_V);
    
    // Calculate bubble X position based on direction (MS4.6, MS4.7)
    int bubbleX;
    if (message.direction == MessageDirection::Incoming) {
        // Left-aligned for incoming messages (MS4.6)
        bubbleX = containerRect.left() + BUBBLE_MARGIN_SIDES;
    } else {
        // Right-aligned for outgoing messages (MS4.7)
        bubbleX = containerRect.right() - BUBBLE_MARGIN_SIDES - bubbleWidth;
    }
    
    // Calculate Y position (accounting for sender name if applicable)
    int bubbleY = containerRect.top() + TOP_MARGIN;
    if (message.shouldShowSenderName()) {
        bubbleY += SENDER_NAME_SIZE + VERTICAL_GAP;
    }
    
    return QRect(bubbleX, bubbleY, bubbleWidth, bubbleHeight);
}

/**
 * @brief Format timestamp based on message age
 * 
 * Formats the timestamp according to how old the message is:
 * - Today: "HH:MM" (MS8.1)
 * - Yesterday: "Yesterday HH:MM" (MS8.2)
 * - This year (but not today/yesterday): "dd MMM HH:MM" (MS8.3)
 * - Different year: "dd.MM.yyyy HH:MM" (MS8.4)
 * 
 * @param time QDateTime to format
 * @return QString Formatted timestamp string
 * 
 * Feature: message-styling, Property 7: Timestamp Format by Age
 * Validates: Requirements MS8.1-MS8.4
 */
QString MessageDelegate::formatTimestamp(const QDateTime& time) const
{
    if (!time.isValid()) {
        return QString();
    }
    
    QDate messageDate = time.date();
    QDate today = QDate::currentDate();
    QDate yesterday = today.addDays(-1);
    
    // MS8.1: Today - return "HH:MM" format only
    if (messageDate == today) {
        return time.toString("HH:mm");
    }
    
    // MS8.2: Yesterday - return "Yesterday HH:MM"
    if (messageDate == yesterday) {
        return QString("Yesterday %1").arg(time.toString("HH:mm"));
    }
    
    // MS8.3: This year (but not today/yesterday) - return "dd MMM HH:MM"
    if (messageDate.year() == today.year()) {
        return time.toString("dd MMM HH:mm");
    }
    
    // MS8.4: Different year - return "dd.MM.yyyy HH:MM"
    return time.toString("dd.MM.yyyy HH:mm");
}

/**
 * @brief Get the status symbol for a message status
 * 
 * Returns the appropriate Unicode symbol for each status:
 * - Sending: ⏱ (clock)
 * - Sent: ✓ (single check)
 * - Delivered: ✓✓ (double check)
 * - Read: ✓✓ (double check)
 * - Failed: ✕ (cross)
 * 
 * @param status MessageStatus value
 * @return QString Unicode symbol for the status
 * 
 * Feature: message-styling, Property 6: Status Symbol Mapping
 * Validates: Requirements MS7.1-MS7.7
 */
QString MessageDelegate::getStatusSymbol(MessageStatus status) const
{
    switch (status) {
        case MessageStatus::Sending:
            return QStringLiteral("⏱");   // MS7.1: Clock symbol for sending
        case MessageStatus::Sent:
            return QStringLiteral("✓");   // MS7.2: Single check for sent
        case MessageStatus::Delivered:
            return QStringLiteral("✓✓");  // MS7.3: Double check for delivered
        case MessageStatus::Read:
            return QStringLiteral("✓✓");  // MS7.4, MS7.5: Double check for read
        case MessageStatus::Failed:
            return QStringLiteral("✕");   // MS7.6, MS7.7: Cross for failed
        default:
            return QString();
    }
}

/**
 * @brief Get the color for a message status
 * 
 * Returns the theme-appropriate color for each status:
 * - Sending: Yellow (#FBBC04) - same for both themes
 * - Sent: Gray (#9AA0A6) - same for both themes
 * - Delivered: Blue (#1D88E5 light, #5DADE2 dark)
 * - Read: Green (#34A853 light), Light blue (#5DADE2 dark)
 * - Failed: Red (#EA4335 light, #EF5350 dark)
 * 
 * @param status MessageStatus value
 * @return QColor Theme-appropriate color for the status
 * 
 * Feature: message-styling, Property 5: Status Indicator Presence
 * Validates: Requirements MS7.1-MS7.8
 */
QColor MessageDelegate::getStatusColor(MessageStatus status) const
{
    if (m_isDarkTheme) {
        // Dark theme colors (MS7.1-MS7.7 dark variants)
        switch (status) {
            case MessageStatus::Sending:
                return m_colors.darkStatusSending;   // MS7.1: Yellow
            case MessageStatus::Sent:
                return m_colors.darkStatusSent;      // MS7.2: Gray
            case MessageStatus::Delivered:
                return m_colors.darkStatusDelivered; // MS7.5: Light blue
            case MessageStatus::Read:
                return m_colors.darkStatusRead;      // MS7.5: Light blue
            case MessageStatus::Failed:
                return m_colors.darkStatusFailed;    // MS7.7: Red
            default:
                return m_colors.darkTimestamp;
        }
    } else {
        // Light theme colors (MS7.1-MS7.7 light variants)
        switch (status) {
            case MessageStatus::Sending:
                return m_colors.lightStatusSending;   // MS7.1: Yellow
            case MessageStatus::Sent:
                return m_colors.lightStatusSent;      // MS7.2: Gray
            case MessageStatus::Delivered:
                return m_colors.lightStatusDelivered; // MS7.3: Blue
            case MessageStatus::Read:
                return m_colors.lightStatusRead;      // MS7.4: Green
            case MessageStatus::Failed:
                return m_colors.lightStatusFailed;    // MS7.6: Red
            default:
                return m_colors.lightTimestamp;
        }
    }
}

/**
 * @brief Draw voice message content with play button and waveform visualization
 * 
 * Renders a voice message with:
 * - Play/Pause button circle on the left (32px, Req 1.4)
 * - Waveform visualization in the middle with playback progress (20-40 bars, Req 3.4)
 * - Duration/current position text on the right
 * - Deterministic bar heights based on message ID (Req 3.3)
 * 
 * Feature: voice-player-improvements
 * Validates: Requirements 1.4, 3.3, 3.4, 3.5
 * 
 * @param painter QPainter to use
 * @param rect Bounding rectangle for the voice message content
 * @param message MessageData containing voice info
 */
void MessageDelegate::drawVoiceMessage(QPainter* painter, const QRect& rect, const MessageData& message) const
{
    painter->save();
    
    // Colors based on theme
    QColor accentColor("#2AABEE");  // Telegram blue
    QColor textColor = m_isDarkTheme ? m_colors.darkText : m_colors.lightText;
    QColor waveformColor = m_isDarkTheme ? QColor(255, 255, 255, 100) : QColor(0, 0, 0, 60);
    QColor waveformActiveColor = accentColor;
    
    // Use VoiceLayout constants (Req 1.4, 3.4, 3.5)
    const int playButtonSize = VoiceLayout::VOICE_PLAY_BUTTON_SIZE;  // 32px (Req 1.4)
    const int playButtonMargin = 4;
    const int barWidth = VoiceLayout::BAR_WIDTH;      // 2px (Req 3.5)
    const int barSpacing = VoiceLayout::BAR_SPACING;  // 2px (Req 3.5)
    const int barMinHeight = VoiceLayout::BAR_MIN_HEIGHT;
    const int barMaxHeight = VoiceLayout::BAR_MAX_HEIGHT;
    const int minBars = VoiceLayout::MIN_BARS;        // 20 (Req 3.4)
    const int maxBars = VoiceLayout::MAX_BARS;        // 40 (Req 3.4)
    const int durationWidth = 50;
    
    // 1. Draw play/pause button (circle with icon) - 32px (Req 1.4)
    QRect playButtonRect(
        rect.left() + playButtonMargin,
        rect.top() + (rect.height() - playButtonSize) / 2,
        playButtonSize,
        playButtonSize
    );
    
    // Store play button rect for click detection
    m_lastPlayButtonRect = playButtonRect;
    
    // Draw circle background
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setBrush(accentColor);
    painter->setPen(Qt::NoPen);
    painter->drawEllipse(playButtonRect);
    
    // Draw play or pause icon based on state
    painter->setBrush(Qt::white);
    int cx = playButtonRect.center().x();
    int cy = playButtonRect.center().y();
    
    if (message.isVoicePlaying) {
        // Draw pause icon (two vertical bars) - scaled for 32px button
        int barW = 3;
        int barH = 12;
        int gap = 3;
        painter->drawRect(cx - gap - barW/2, cy - barH/2, barW, barH);
        painter->drawRect(cx + gap - barW/2, cy - barH/2, barW, barH);
    } else {
        // Draw play triangle - scaled for 32px button
        int triangleSize = 10;
        cx += 2;  // Offset slightly right for visual balance
        QPolygon playTriangle;
        playTriangle << QPoint(cx - triangleSize/2, cy - triangleSize/2)
                     << QPoint(cx - triangleSize/2, cy + triangleSize/2)
                     << QPoint(cx + triangleSize/2, cy);
        painter->drawPolygon(playTriangle);
    }
    
    // 2. Draw waveform visualization with progress (Req 3.3, 3.4, 3.5)
    int waveformLeft = playButtonRect.right() + 10;
    int waveformRight = rect.right() - durationWidth - 8;
    int waveformWidth = waveformRight - waveformLeft;
    int waveformHeight = barMaxHeight;
    int waveformY = rect.top() + (rect.height() - waveformHeight) / 2;
    
    if (waveformWidth > 20) {
        painter->setPen(Qt::NoPen);
        
        // Calculate number of bars based on available width (Req 3.4: 20-40 bars)
        int totalBarWidth = barWidth + barSpacing;
        int numBars = waveformWidth / totalBarWidth;
        numBars = qBound(minBars, numBars, maxBars);  // Clamp to 20-40 range
        
        // Calculate which bars should be "played" based on progress
        int playedBars = static_cast<int>(numBars * message.voicePlaybackProgress);
        
        // Generate deterministic heights based on senderId + timestamp (Req 3.3)
        // This ensures same message always has same waveform pattern
        QString messageId = message.senderId + message.timestamp.toString(Qt::ISODate);
        uint32_t seed = qHash(messageId);
        
        for (int i = 0; i < numBars; i++) {
            // Deterministic pseudo-random using LCG algorithm (Req 3.3)
            seed = seed * 1103515245 + 12345;
            int barHeight = barMinHeight + (seed % (barMaxHeight - barMinHeight));
            
            int barX = waveformLeft + i * totalBarWidth;
            int barY = waveformY + (waveformHeight - barHeight) / 2;
            
            // Use active color for played portion (Req 2.4)
            if (i < playedBars) {
                painter->setBrush(waveformActiveColor);
            } else {
                painter->setBrush(waveformColor);
            }
            
            // Draw rounded bar (Req 3.2 - anti-aliased)
            painter->drawRoundedRect(barX, barY, barWidth, barHeight, 1, 1);
        }
    }
    
    // 3. Draw duration/position text
    QString durationText;
    int currentPosSecs = message.voiceCurrentPositionSecs();
    if (message.isVoicePlaying || currentPosSecs > 0) {
        // Show current position / total duration
        int currentMins = currentPosSecs / 60;
        int currentSecs = currentPosSecs % 60;
        int totalMins = message.voiceDuration / 60;
        int totalSecs = message.voiceDuration % 60;
        durationText = QString("%1:%2/%3:%4")
            .arg(currentMins)
            .arg(currentSecs, 2, 10, QChar('0'))
            .arg(totalMins)
            .arg(totalSecs, 2, 10, QChar('0'));
    } else {
        // Show only total duration
        int mins = message.voiceDuration / 60;
        int secs = message.voiceDuration % 60;
        durationText = QString("%1:%2")
            .arg(mins)
            .arg(secs, 2, 10, QChar('0'));
    }
    
    QFont durationFont = painter->font();
    durationFont.setPixelSize(11);
    painter->setFont(durationFont);
    painter->setPen(textColor);
    
    QRect durationRect(
        rect.right() - durationWidth,
        rect.top(),
        durationWidth,
        rect.height()
    );
    painter->drawText(durationRect, Qt::AlignRight | Qt::AlignVCenter, durationText);
    
    painter->restore();
}
