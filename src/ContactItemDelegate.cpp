#include "ContactItemDelegate.h"
#include <QFontMetrics>
#include <QDateTime>
#include <QDate>
#include <QPainterPath>

ContactItemDelegate::ContactItemDelegate(QObject *parent)
    : QStyledItemDelegate(parent)
{
}

QSize ContactItemDelegate::sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    Q_UNUSED(option);
    Q_UNUSED(index);
    return QSize(280, 72); // Height: 72px для обычного
}

void ContactItemDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setRenderHint(QPainter::SmoothPixmapTransform, true);
    painter->setRenderHint(QPainter::TextAntialiasing, true);
    
    // Получаем данные из модели
    QString name = index.data(Qt::DisplayRole).toString().split('\n').first();
    QString lastMessage = "";
    QString timeStr = "";
    QString avatarColor = index.data(Qt::UserRole + 1).toString();
    bool isOnline = index.data(Qt::UserRole + 2).toBool();
    int unreadCount = index.data(Qt::UserRole + 3).toInt();
    
    QString fullText = index.data(Qt::DisplayRole).toString();
    QStringList lines = fullText.split('\n');
    if (lines.size() > 1) {
        lastMessage = lines[1];
        if (lastMessage.contains(" • ")) {
            int timePos = lastMessage.lastIndexOf(" • ");
            timeStr = lastMessage.mid(timePos + 3);
            lastMessage = lastMessage.left(timePos);
        }
    }
    
    if (avatarColor.isEmpty()) {
        avatarColor = "#6366F1";
    }
    
    QRect rect = option.rect;
    int padding = 16;
    int avatarSize = 44;
    int spacing = 12;
    bool isSelected = option.state & QStyle::State_Selected;
    bool isHovered = option.state & QStyle::State_MouseOver;
    
    // ========================================================================
    // BACKGROUND с мягким скруглением
    // ========================================================================
    QColor bgColor;
    if (isSelected) {
        bgColor = QColor(99, 102, 241, 40); // Indigo с прозрачностью
    } else if (isHovered) {
        bgColor = QColor(37, 37, 37);
    } else {
        bgColor = QColor(26, 26, 26); // #1A1A1A
    }
    
    QPainterPath bgPath;
    bgPath.addRoundedRect(rect.adjusted(4, 2, -4, -2), 10, 10);
    painter->fillPath(bgPath, bgColor);
    
    // Left accent border для selected
    if (isSelected) {
        painter->setPen(Qt::NoPen);
        painter->setBrush(QColor(99, 102, 241)); // #6366F1
        painter->drawRoundedRect(rect.left() + 4, rect.top() + 8, 4, rect.height() - 16, 2, 2);
    }
    
    // ========================================================================
    // AVATAR
    // ========================================================================
    QRect avatarRect(rect.left() + padding + (isSelected ? 8 : 0), 
                     rect.top() + (rect.height() - avatarSize) / 2, 
                     avatarSize, avatarSize);
    drawAvatar(painter, avatarRect, name, avatarColor, isOnline);
    
    // ========================================================================
    // TEXT CONTENT
    // ========================================================================
    int textX = avatarRect.right() + spacing;
    int rightPadding = padding + (unreadCount > 0 ? 30 : 0);
    int textWidth = rect.width() - textX - rightPadding;
    
    // Имя пользователя (14px, DemiBold)
    QFont nameFont;
    nameFont.setFamily("Inter");
    nameFont.setPixelSize(14);
    nameFont.setWeight(QFont::DemiBold);
    painter->setFont(nameFont);
    painter->setPen(QColor(224, 224, 224)); // #E0E0E0
    
    QFontMetrics nameMetrics(nameFont);
    int nameY = rect.top() + (rect.height() / 2) - 4;
    QString elidedName = nameMetrics.elidedText(name, Qt::ElideRight, textWidth - 50);
    painter->drawText(textX, nameY, elidedName);
    
    // Время справа (11px)
    if (!timeStr.isEmpty()) {
        QFont timeFont;
        timeFont.setFamily("Inter");
        timeFont.setPixelSize(11);
        timeFont.setWeight(QFont::Normal);
        painter->setFont(timeFont);
        painter->setPen(QColor(158, 158, 158)); // #9E9E9E
        
        QFontMetrics timeMetrics(timeFont);
        int timeWidth = timeMetrics.horizontalAdvance(timeStr);
        painter->drawText(rect.right() - rightPadding - timeWidth + (unreadCount > 0 ? 30 : 0), 
                         nameY, timeStr);
    }
    
    // Последнее сообщение (13px)
    if (!lastMessage.isEmpty()) {
        QFont messageFont;
        messageFont.setFamily("Inter");
        messageFont.setPixelSize(13);
        messageFont.setWeight(QFont::Normal);
        painter->setFont(messageFont);
        painter->setPen(QColor(158, 158, 158)); // #9E9E9E
        
        QFontMetrics messageMetrics(messageFont);
        QString elidedMessage = messageMetrics.elidedText(lastMessage, Qt::ElideRight, textWidth);
        int messageY = rect.top() + (rect.height() / 2) + messageMetrics.height() - 2;
        painter->drawText(textX, messageY, elidedMessage);
    } else {
        // Placeholder если нет сообщений
        QFont messageFont;
        messageFont.setFamily("Inter");
        messageFont.setPixelSize(13);
        messageFont.setWeight(QFont::Normal);
        messageFont.setItalic(true);
        painter->setFont(messageFont);
        painter->setPen(QColor(110, 110, 110)); // #6E6E6E
        
        QFontMetrics messageMetrics(messageFont);
        int messageY = rect.top() + (rect.height() / 2) + messageMetrics.height() - 2;
        painter->drawText(textX, messageY, "Start a conversation");
    }
    
    // ========================================================================
    // UNREAD BADGE
    // ========================================================================
    if (unreadCount > 0) {
        QFont badgeFont;
        badgeFont.setFamily("Inter");
        badgeFont.setPixelSize(10);
        badgeFont.setWeight(QFont::Bold);
        painter->setFont(badgeFont);
        
        QString badgeText = unreadCount > 99 ? "99+" : QString::number(unreadCount);
        QFontMetrics badgeMetrics(badgeFont);
        int badgeWidth = qMax(20, badgeMetrics.horizontalAdvance(badgeText) + 10);
        int badgeHeight = 20;
        int badgeX = rect.right() - padding - badgeWidth;
        int badgeY = rect.top() + (rect.height() - badgeHeight) / 2;
        
        QRect badgeRect(badgeX, badgeY, badgeWidth, badgeHeight);
        
        // Круглый фон (Indigo accent)
        painter->setBrush(QColor(99, 102, 241)); // #6366F1
        painter->setPen(Qt::NoPen);
        painter->drawRoundedRect(badgeRect, badgeHeight / 2, badgeHeight / 2);
        
        // Текст
        painter->setPen(Qt::white);
        painter->drawText(badgeRect, Qt::AlignCenter, badgeText);
    }
    
    painter->restore();
}

void ContactItemDelegate::drawAvatar(QPainter *painter, const QRect &rect, const QString &name, const QString &color, bool isOnline) const
{
    painter->save();
    
    // Тень для аватара (subtle)
    QColor shadowColor(0, 0, 0, 40);
    painter->setBrush(shadowColor);
    painter->setPen(Qt::NoPen);
    painter->drawEllipse(rect.adjusted(1, 2, 1, 2));
    
    // Основной круг с градиентом
    QColor avatarColor(color);
    QLinearGradient gradient(rect.topLeft(), rect.bottomRight());
    gradient.setColorAt(0, avatarColor.lighter(110));
    gradient.setColorAt(1, avatarColor.darker(110));
    painter->setBrush(gradient);
    painter->setPen(Qt::NoPen);
    painter->drawEllipse(rect);
    
    // Инициалы (крупный bold шрифт)
    QString initial = name.isEmpty() ? "?" : name.left(1).toUpper();
    QFont font;
    font.setFamily("Inter");
    font.setPixelSize(18);
    font.setWeight(QFont::Bold);
    painter->setFont(font);
    painter->setPen(Qt::white);
    painter->drawText(rect, Qt::AlignCenter, initial);
    
    // Online indicator (зеленая точка)
    if (isOnline) {
        int indicatorSize = 12;
        int indicatorX = rect.right() - indicatorSize + 2;
        int indicatorY = rect.bottom() - indicatorSize + 2;
        QRect indicatorRect(indicatorX, indicatorY, indicatorSize, indicatorSize);
        
        // Темный border вокруг индикатора
        painter->setBrush(QColor(26, 26, 26)); // #1A1A1A
        painter->setPen(Qt::NoPen);
        painter->drawEllipse(indicatorRect.adjusted(-2, -2, 2, 2));
        
        // Зеленый индикатор с легким градиентом
        QRadialGradient greenGrad(indicatorRect.center(), indicatorSize / 2);
        greenGrad.setColorAt(0, QColor(100, 200, 120));
        greenGrad.setColorAt(1, QColor(76, 175, 80)); // #4CAF50
        painter->setBrush(greenGrad);
        painter->drawEllipse(indicatorRect);
    }
    
    painter->restore();
}

QString ContactItemDelegate::formatTime(const QString &timeStr) const
{
    return timeStr;
}
