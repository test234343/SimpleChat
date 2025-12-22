#ifndef REGISTERWINDOW_H
#define REGISTERWINDOW_H

#include <QDialog>
#include "chat_client.h"
#include <QTimer>
#include <QRegularExpression>
#include <QLabel>
#include <QPushButton>
#include <QWidget>

namespace Ui {
class RegisterWindow;
}

class RegisterWindow : public QDialog
{
    Q_OBJECT

public:
    explicit RegisterWindow(QWidget *parent = nullptr);
    ~RegisterWindow();

signals:
    void registerSuccessful(std::shared_ptr<ChatClient> client);
    void showLoginRequested();

private slots:
    void on_signUpButton_clicked();
    void on_emailEdit_textChanged(const QString& text);
    void on_usernameEdit_textChanged(const QString& text);
    void on_passwordEdit_textChanged(const QString& text);
    void on_confirmPasswordEdit_textChanged(const QString& text);
    void checkUsernameAvailability();
    void updatePasswordStrength();
    void validateForm();
    void toggleTheme();

private:
    void applyTheme(bool isDark);
    void resetFormState();
    
    Ui::RegisterWindow *ui;
    std::shared_ptr<ChatClient> client_;
    QTimer* usernameCheckTimer_;
    QTimer* passwordStrengthTimer_;
    bool isDarkTheme_;
    
    // UI Pointers for theme switching
    QPushButton* themeToggleBtn_;
    QLabel* iconLabel_;
    QLabel* titleLabel_;
    QLabel* descLabel_;
    QLabel* emailLabel_;
    QLabel* usernameLabel_;
    QLabel* passwordLabel_;
    QLabel* confirmPasswordLabel_;
    QWidget* emailContainer_;
    QWidget* usernameContainer_;
    QWidget* passwordContainer_;
    QWidget* confirmContainer_;
    QWidget* strengthWidget_;
    QLabel* loginLinkLabel_;
    
    enum PasswordStrength {
        Weak,
        Medium,
        Strong
    };
    
    PasswordStrength calculatePasswordStrength(const QString& password);
    bool isValidEmail(const QString& email);
    void updatePasswordStrengthIndicator(PasswordStrength strength);
    void updateConfirmPasswordMatch(bool matches);
};

#endif // REGISTERWINDOW_H
