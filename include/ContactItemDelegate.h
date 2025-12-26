#ifndef CONTACTITEMDELEGATE_H
#define CONTACTITEMDELEGATE_H

#include <QStyledItemDelegate>
#include <QPainter>
#include <QStyleOptionViewItem>
#include <QModelIndex>
#include <QApplication>

/**
 * @brief ContactItemDelegate - Custom delegate for contact list items
 * 
 * Provides modern styling for contact items with:
 * - 56px height with 12px border-radius (Requirement 4.1)
 * - Hover effects with 150ms transition (Requirement 4.2)
 * - 44px circular avatars with accent border for online users (Requirement 4.3)
 * - 12px green status indicator (Requirement 4.4)
 * - Smooth 200ms animations for item selection (Requirement 4.7)
 * 
 * Feature: modern-ui-redesign
 * Validates: Requirements 4.1, 4.2, 4.3, 4.4, 4.7
 */
class ContactItemDelegate : public QStyledItemDelegate
{
    Q_OBJECT
    Q_PROPERTY(bool isDarkTheme READ isDarkTheme WRITE setIsDarkTheme)

public:
    explicit ContactItemDelegate(QObject *parent = nullptr);
    
    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override;
    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override;
    
    bool isDarkTheme() const { return m_isDarkTheme; }
    void setIsDarkTheme(bool isDark) { m_isDarkTheme = isDark; }
    
    /**
     * @brief Truncate text with ellipsis if it exceeds maxWidth
     * @param text The text to truncate
     * @param metrics Font metrics for measuring text width
     * @param maxWidth Maximum allowed width in pixels
     * @return Truncated text with "..." suffix if needed, original text otherwise
     * 
     * Feature: modern-ui-redesign
     * Validates: Requirements 4.5
     */
    static QString truncateWithEllipsis(const QString &text, const QFontMetrics &metrics, int maxWidth);

private:
    void drawAvatar(QPainter *painter, const QRect &rect, const QString &name, const QString &color, bool isOnline) const;
    void drawHoverBackground(QPainter *painter, const QRect &rect, bool isHovered, bool isSelected) const;
    void drawUnreadBadge(QPainter *painter, const QRect &rect, int unreadCount) const;
    void drawMessagePreview(QPainter *painter, int x, int y, int maxWidth, const QString &message, bool isDark) const;
    QString formatTime(const QString &timeStr) const;
    
    bool m_isDarkTheme = true;
    
    // Constants for styling (Requirements 4.1, 4.3, 4.4)
    static constexpr int ITEM_HEIGHT = 56;
    static constexpr int ITEM_BORDER_RADIUS = 12;
    static constexpr int AVATAR_SIZE = 44;
    static constexpr int STATUS_INDICATOR_SIZE = 12;
    static constexpr int PADDING = 12;
    static constexpr int SPACING = 12;
    static constexpr int UNREAD_BADGE_MIN_WIDTH = 20;
    static constexpr int UNREAD_BADGE_HEIGHT = 20;
};

#endif // CONTACTITEMDELEGATE_H

