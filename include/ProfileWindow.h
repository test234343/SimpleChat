#ifndef PROFILEWINDOW_H
#define PROFILEWINDOW_H

#include <QDialog>
#include <memory>
#include "chat_client.h"

namespace Ui {
class ProfileWindow;
}

class ProfileWindow : public QDialog
{
    Q_OBJECT

public:
    explicit ProfileWindow(std::shared_ptr<ChatClient> client, QWidget *parent = nullptr);
    ~ProfileWindow();

signals:
    void userNameChanged(const QString& newName);

private slots:
    void on_changeNameButton_clicked();
    void on_cancelButton_clicked();

private:
    Ui::ProfileWindow *ui;
    std::shared_ptr<ChatClient> client_;
    void applyTheme(bool isDark);
    bool isDarkTheme_;
    QString originalName_;
};

#endif // PROFILEWINDOW_H

