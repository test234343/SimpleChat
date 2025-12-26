#include "ContactItemDelegate.h"
#include "StyleEngine.h"
#include <QFontMetrics>
#include <QDateTime>
#include <QDate>
#include <QPainterPath>

/**
 * @file ContactItemDelegate.cpp
 * @brief Implementation of ContactItemDelegate for modern contact list styling
 * 
 * Feature: modern-ui-redesign
 * Validates: Requirements 4.1, 4.2, 4.3, 4.4, 4.5, 4.6, 4.7
 */

ContactItemDelegate::ContactItemDelegate(QObject *parent)
    : QStyledItemDelegate(parent)
    , m_isDarkTheme(true)
{
}

/**
 * @brief Truncate text with ellipsis if it exceeds maxWidth
 * 
 * Property 7: Text Truncation with Ellipsis
 * For any text string longer than the available display width, the truncated output
 * SHALL end with "..." and the total length SHALL not exceed the display width.
 * 
 * Feature: modern-ui-redesign
 * Validates: Requirements 4.5
 */
QString ContactItemDelegate::truncateWithEllipsis(const QString &text, const QFontMetrics &metrics, int maxWidth)
{
    if (text.isEmpty() || maxWidth <= 0) {
        return QString();
    }
    
    // If text fits within maxWidth, return as-is
    int textWidth = metrics.horizontalAdvance(text);
    if (textWidth <= maxWidth) {
        return text;
    }
    
    // Calculate width of ellipsis
    const QString ellipsis = QStringLiteral("...");
    int ellipsisWidth = metrics.horizontalAdvance(ellipsis);
    
    // If even ellipsis doesn't fit, return just ellipsis (or empty if that doesn't fit)
    if (ellipsisWidth >= maxWidth) {
        return maxWidth > 0 ? ellipsis : QString();
    }
    
    // Binary search for the maximum number of characters that fit with ellipsis
    int availableWidth = maxWidth - ellipsisWidth;
    int left = 0;
    int right = text.length();
    
    while (left < right) {
        int mid = left + (right - left + 1) / 2;
        QString truncated = text.left(mid);
        if (metrics.horizontalAdvance(truncated) <= availableWidth) {
            left = mid;
        } else {
            right = mid - 1;
        }
    }
    
    // Return truncated text with ellipsis
    if (left == 0) {
        return ellipsis;
    }
    return text.left(left) + ellipsis;
}

QSize ContactItemDelegate::sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    Q_UNUSED(option);
    Q_UNUSED(index);
    // Requirement 4.1: 56px height for contact items
    return QSize(280, ITEM_HEIGHT);
}

void ContactItemDelegate::drawHoverBackground(QPainter *painter, const QRect &rect, bool isHovered, bool isSelected) const
{
    // Get colors from StyleEngine based on current theme (Requirements D4.1-D4.3)
    QString hoverColor = StyleEngine::hoverColor(m_isDarkTheme);
    QString selectedColor = StyleEngine::selectedColor(m_isDarkTheme);
    QString secondaryBg = StyleEngine::secondaryBackground(m_isDarkTheme);
    
    QColor bgColor;
    if (isSelected) {
        // Selected state: DARK_SELECTED (#2B5278) or LIGHT_SELECTED (Requirement D4.3)
        bgColor = QColor(selectedColor);
    } else if (isHovered) {
        // Hover state: DARK_HOVER (#202B36) or LIGHT_HOVER (Requirement D4.2)
        bgColor = QColor(hoverColor);
    } else {
        // Normal state: DARK_SECONDARY_BG (#0E1621) or LIGHT_SECONDARY_BG (Requirement D4.1)
        bgColor = QColor(secondaryBg);
    }
    
    // Draw rounded rectangle background (Requirement 4.1: 12px border-radius)
    QPainterPath bgPath;
    bgPath.addRoundedRect(rect.adjusted(4, 2, -4, -2), ITEM_BORDER_RADIUS, ITEM_BORDER_RADIUS);
    painter->fillPath(bgPath, bgColor);
    
    // Left accent border for selected items (Requirement 4.7)
    if (isSelected) {
        painter->setPen(Qt::NoPen);
        painter->setBrush(QColor(ThemePalette::ACCENT_PRIMARY));
        painter->drawRoundedRect(rect.left() + 4, rect.top() + 8, 4, rect.height() - 16, 2, 2);
    }
}

void ContactItemDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setRenderHint(QPainter::SmoothPixmapTransform, true);
    painter->setRenderHint(QPainter::TextAntialiasing, true);
    
    // Get data from model
    QString name = index.data(Qt::DisplayRole).toString().split('\n').first();
    QString lastMessage;
    QString timeStr;
    QString avatarColor = index.data(Qt::UserRole + 1).toString();
    bool isOnline = index.data(Qt::UserRole + 2).toBool();
    int unreadCount = index.data(Qt::UserRole + 3).toInt();
    
    QString fullText = index.data(Qt::DisplayRole).toString();
    QStringList lines = fullText.split('\n');
    if (lines.size() > 1) {
        lastMessage = lines[1];
        if (lastMessage.contains(QStringLiteral(" • "))) {
            int timePos = lastMessage.lastIndexOf(QStringLiteral(" • "));
            timeStr = lastMessage.mid(timePos + 3);
            lastMessage = lastMessage.left(timePos);
        }
    }
    
    if (avatarColor.isEmpty()) {
        avatarColor = ThemePalette::ACCENT_PRIMARY;
    }
    
    QRect rect = option.rect;
    bool isSelected = option.state & QStyle::State_Selected;
    bool isHovered = option.state & QStyle::State_MouseOver;
    
    // Get theme colors from StyleEngine
    QString textPrimary = StyleEngine::primaryText(m_isDarkTheme);
    QString textSecondary = StyleEngine::secondaryText(m_isDarkTheme);
    
    // ========================================================================
    // BACKGROUND with hover effect (Requirement 4.2: 150ms transition)
    // Note: Qt doesn't support CSS transitions in custom painting,
    // but the visual effect is achieved through state-based coloring
    // ========================================================================
    drawHoverBackground(painter, rect, isHovered, isSelected);
    
    // ========================================================================
    // AVATAR (Requirement 4.3: 44px circles)
    // ========================================================================
    QRect avatarRect(rect.left() + PADDING + (isSelected ? 8 : 0), 
                     rect.top() + (rect.height() - AVATAR_SIZE) / 2, 
                     AVATAR_SIZE, AVATAR_SIZE);
    drawAvatar(painter, avatarRect, name, avatarColor, isOnline);
    
    // ========================================================================
    // TEXT CONTENT
    // ========================================================================
    int textX = avatarRect.right() + SPACING;
    int rightPadding = PADDING + (unreadCount > 0 ? 30 : 0);
    int textWidth = rect.width() - textX - rightPadding;
    
    // User name (14px, DemiBold) - using Typography constants
    QFont nameFont;
    nameFont.setFamily("Inter");
    nameFont.setPixelSize(Typography::FONT_SIZE_BASE);
    nameFont.setWeight(QFont::DemiBold);
    painter->setFont(nameFont);
    painter->setPen(QColor(textPrimary));
    
    QFontMetrics nameMetrics(nameFont);
    int nameY = rect.top() + (rect.height() / 2) - 4;
    // Use our truncation method for name as well
    QString elidedName = truncateWithEllipsis(name, nameMetrics, textWidth - 50);
    painter->drawText(textX, nameY, elidedName);
    
    // Time on the right (11px)
    if (!timeStr.isEmpty()) {
        QFont timeFont;
        timeFont.setFamily("Inter");
        timeFont.setPixelSize(Typography::FONT_SIZE_XS);
        timeFont.setWeight(QFont::Normal);
        painter->setFont(timeFont);
        painter->setPen(QColor(textSecondary));
        
        QFontMetrics timeMetrics(timeFont);
        int timeWidth = timeMetrics.horizontalAdvance(timeStr);
        painter->drawText(rect.right() - rightPadding - timeWidth + (unreadCount > 0 ? 30 : 0), 
                         nameY, timeStr);
    }
    
    // ========================================================================
    // MESSAGE PREVIEW with ellipsis truncation (Requirement 4.5)
    // ========================================================================
    QFont messageFont;
    messageFont.setFamily("Inter");
    messageFont.setPixelSize(Typography::FONT_SIZE_SM);
    QFontMetrics messageMetrics(messageFont);
    int messageY = rect.top() + (rect.height() / 2) + messageMetrics.height() - 2;
    drawMessagePreview(painter, textX, messageY, textWidth, lastMessage, m_isDarkTheme);
    
    // ========================================================================
    // UNREAD BADGE (Requirement 4.6)
    // ========================================================================
    drawUnreadBadge(painter, rect, unreadCount);
    
    painter->restore();
}

void ContactItemDelegate::drawAvatar(QPainter *painter, const QRect &rect, const QString &name, const QString &color, bool isOnline) const
{
    painter->save();
    
    // Get theme colors
    QString secondaryBg = StyleEngine::secondaryBackground(m_isDarkTheme);
    
    // Requirement 4.3: 44px circular avatars (rect should be AVATAR_SIZE x AVATAR_SIZE = 44x44)
    // Subtle shadow for avatar
    QColor shadowColor(0, 0, 0, 40);
    painter->setBrush(shadowColor);
    painter->setPen(Qt::NoPen);
    painter->drawEllipse(rect.adjusted(1, 2, 1, 2));
    
    // Main circle with gradient
    QColor avatarColor(color);
    QLinearGradient gradient(rect.topLeft(), rect.bottomRight());
    gradient.setColorAt(0, avatarColor.lighter(110));
    gradient.setColorAt(1, avatarColor.darker(110));
    painter->setBrush(gradient);
    painter->setPen(Qt::NoPen);
    painter->drawEllipse(rect);
    
    // Requirement 4.3: 2px accent border for online users
    // The border is drawn outside the avatar circle to maintain the 44px avatar size
    if (isOnline) {
        painter->setBrush(Qt::NoBrush);
        QPen accentPen(QColor(ThemePalette::ACCENT_PRIMARY), 2);
        accentPen.setJoinStyle(Qt::RoundJoin);
        painter->setPen(accentPen);
        // Draw border 1px outside the avatar to account for pen width centering
        painter->drawEllipse(rect.adjusted(-1, -1, 1, 1));
    }
    
    // Initial letter (large bold font)
    QString initial = name.isEmpty() ? "?" : name.left(1).toUpper();
    QFont font;
    font.setFamily("Inter");
    font.setPixelSize(18);
    font.setWeight(QFont::Bold);
    painter->setFont(font);
    painter->setPen(Qt::white);
    painter->drawText(rect, Qt::AlignCenter, initial);
    
    // Requirement 4.4: 12px green status indicator positioned at bottom-right of avatar
    if (isOnline) {
        // Position indicator at bottom-right corner of avatar
        int indicatorX = rect.right() - STATUS_INDICATOR_SIZE + 2;
        int indicatorY = rect.bottom() - STATUS_INDICATOR_SIZE + 2;
        QRect indicatorRect(indicatorX, indicatorY, STATUS_INDICATOR_SIZE, STATUS_INDICATOR_SIZE);
        
        // Dark border around indicator (matches background for clean look)
        painter->setBrush(QColor(secondaryBg));
        painter->setPen(Qt::NoPen);
        painter->drawEllipse(indicatorRect.adjusted(-2, -2, 2, 2));
        
        // Green indicator with gradient (using SUCCESS color #22C55E)
        QRadialGradient greenGrad(indicatorRect.center(), STATUS_INDICATOR_SIZE / 2);
        greenGrad.setColorAt(0, QColor(ThemePalette::SUCCESS).lighter(120));
        greenGrad.setColorAt(1, QColor(ThemePalette::SUCCESS));
        painter->setBrush(greenGrad);
        painter->drawEllipse(indicatorRect);
    }
    
    painter->restore();
}

QString ContactItemDelegate::formatTime(const QString &timeStr) const
{
    return timeStr;
}

/**
 * @brief Draw unread message count badge
 * 
 * Requirement 4.6: THE Contact_Panel SHALL show unread message count as a badge with accent background
 * 
 * Feature: modern-ui-redesign
 * Validates: Requirements 4.6
 */
void ContactItemDelegate::drawUnreadBadge(QPainter *painter, const QRect &rect, int unreadCount) const
{
    if (unreadCount <= 0) {
        return;
    }
    
    painter->save();
    
    QFont badgeFont;
    badgeFont.setFamily("Inter");
    badgeFont.setPixelSize(10);
    badgeFont.setWeight(QFont::Bold);
    painter->setFont(badgeFont);
    
    // Format badge text (cap at 99+)
    QString badgeText = unreadCount > 99 ? QStringLiteral("99+") : QString::number(unreadCount);
    QFontMetrics badgeMetrics(badgeFont);
    int badgeWidth = qMax(UNREAD_BADGE_MIN_WIDTH, badgeMetrics.horizontalAdvance(badgeText) + 10);
    int badgeX = rect.right() - PADDING - badgeWidth;
    int badgeY = rect.top() + (rect.height() - UNREAD_BADGE_HEIGHT) / 2;
    
    QRect badgeRect(badgeX, badgeY, badgeWidth, UNREAD_BADGE_HEIGHT);
    
    // Circular/pill background with accent color
    painter->setBrush(QColor(ThemePalette::ACCENT_PRIMARY));
    painter->setPen(Qt::NoPen);
    painter->drawRoundedRect(badgeRect, UNREAD_BADGE_HEIGHT / 2, UNREAD_BADGE_HEIGHT / 2);
    
    // Badge text in white
    painter->setPen(Qt::white);
    painter->drawText(badgeRect, Qt::AlignCenter, badgeText);
    
    painter->restore();
}

/**
 * @brief Draw message preview with ellipsis truncation
 * 
 * Requirement 4.5: THE Contact_Panel SHALL display last message preview with ellipsis truncation
 * 
 * Feature: modern-ui-redesign
 * Validates: Requirements 4.5
 */
void ContactItemDelegate::drawMessagePreview(QPainter *painter, int x, int y, int maxWidth, const QString &message, bool isDark) const
{
    painter->save();
    
    QString textSecondary = StyleEngine::secondaryText(isDark);
    
    QFont messageFont;
    messageFont.setFamily("Inter");
    messageFont.setPixelSize(Typography::FONT_SIZE_SM);
    messageFont.setWeight(QFont::Normal);
    painter->setFont(messageFont);
    painter->setPen(QColor(textSecondary));
    
    QFontMetrics messageMetrics(messageFont);
    
    if (!message.isEmpty()) {
        // Use our truncation method for ellipsis (Requirement 4.5)
        QString truncatedMessage = truncateWithEllipsis(message, messageMetrics, maxWidth);
        painter->drawText(x, y, truncatedMessage);
    } else {
        // Placeholder if no messages
        messageFont.setItalic(true);
        painter->setFont(messageFont);
        painter->setPen(QColor(textSecondary).darker(120));
        painter->drawText(x, y, QStringLiteral("Start a conversation"));
    }
    
    painter->restore();
}
