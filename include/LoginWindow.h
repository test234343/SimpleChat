#ifndef LOGINWINDOW_H
#define LOGINWINDOW_H

#include <QDialog>
#include "chat_client.h"
#include <QLabel>
#include <QPushButton>
#include <QWidget>

namespace Ui {
class LoginWindow;
}

class LoginWindow : public QDialog
{
    Q_OBJECT

public:
    explicit LoginWindow(QWidget *parent = nullptr);
    ~LoginWindow();

signals:
    void loginSuccessful(std::shared_ptr<ChatClient> client);
    void showRegisterRequested();

private slots:
    void on_loginButton_clicked();
    void on_registerButton_clicked();
    void toggleTheme();

private:
    void applyTheme(bool isDark);
    
    Ui::LoginWindow *ui;
    
    // Persistent client instance to keep connection alive across attempts
    std::shared_ptr<ChatClient> client_;
    bool isDarkTheme_;

    // UI Pointers for theme switching
    QPushButton* themeToggleBtn_;
    QLabel* iconLabel_;
    QLabel* titleLabel_;
    QLabel* descLabel_;
    QLabel* usernameLabel_;
    QLabel* passwordLabel_;
    QWidget* usernameContainer_;
    QWidget* passwordContainer_;
    QLabel* forgotPasswordLinkLabel_;
};

#endif // LOGINWINDOW_H
