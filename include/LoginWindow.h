#ifndef LOGINWINDOW_H
#define LOGINWINDOW_H

#include <QDialog>
#include "chat_client.h"
#include <QLabel>
#include <QPushButton>
#include <QWidget>
#include <QGraphicsDropShadowEffect>

namespace Ui {
class LoginWindow;
}

/**
 * @brief LoginWindow - Modern login dialog with centered card design
 * 
 * Feature: modern-ui-redesign
 * Validates: Requirements 7.1, 7.2, 7.4, 7.5
 */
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
    void showErrorWithShake(const QString& message);
    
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
    
    // Card container with shadow (Requirement 7.1)
    QWidget* loginCard_;
    QGraphicsDropShadowEffect* cardShadow_;
};

#endif // LOGINWINDOW_H
