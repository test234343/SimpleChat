#ifndef CONTACTITEMDELEGATE_H
#define CONTACTITEMDELEGATE_H

#include <QStyledItemDelegate>
#include <QPainter>
#include <QStyleOptionViewItem>
#include <QModelIndex>
#include <QApplication>

class ContactItemDelegate : public QStyledItemDelegate
{
    Q_OBJECT

public:
    explicit ContactItemDelegate(QObject *parent = nullptr);
    
    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override;
    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override;

private:
    void drawAvatar(QPainter *painter, const QRect &rect, const QString &name, const QString &color, bool isOnline) const;
    QString formatTime(const QString &timeStr) const;
};

#endif // CONTACTITEMDELEGATE_H

