#ifndef SETTINGSWINDOW_H
#define SETTINGSWINDOW_H

#include <QDialog>
#include <memory>
#include "chat_client.h"

namespace Ui {
class SettingsWindow;
}

class SettingsWindow : public QDialog
{
    Q_OBJECT

public:
    explicit SettingsWindow(std::shared_ptr<ChatClient> client, QWidget *parent = nullptr);
    ~SettingsWindow();

signals:
    void themeChanged(bool isDark);

private slots:
    void on_themeToggle_clicked();
    void on_closeButton_clicked();

private:
    Ui::SettingsWindow *ui;
    std::shared_ptr<ChatClient> client_;
    bool isDarkTheme_;
    void applyTheme(bool isDark);
};

#endif // SETTINGSWINDOW_H

