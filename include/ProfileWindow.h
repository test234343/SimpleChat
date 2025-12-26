#ifndef PROFILEWINDOW_H
#define PROFILEWINDOW_H

#include <QDialog>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <memory>
#include "chat_client.h"
#include "ThemeManager.h"

namespace Ui {
class ProfileWindow;
}

/**
 * @brief ProfileWindow - Modern profile editing dialog
 * 
 * Feature: modern-ui-redesign
 * Design: Telegram-style matching Create Chat dialog
 */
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
    void onThemeChanged(ThemeManager::Theme newTheme);
    void onSaveClicked();

private:
    Ui::ProfileWindow *ui;
    std::shared_ptr<ChatClient> client_;
    bool isDarkTheme_;
    QString originalName_;
    QString avatarColor_;
    
    // Modern UI elements (created programmatically)
    QLabel* headerIcon_;
    QLabel* titleLabel_;
    QLabel* subtitleLabel_;
    QLabel* avatarLabel_;
    QLabel* currentNameLabel_;
    QLabel* nameFieldLabel_;
    QLabel* hintLabel_;
    QLineEdit* nameEdit_;
    QPushButton* cancelButton_;
    QPushButton* saveButton_;
    
    void setupModernUI();
    void applyTheme(bool isDark);
    void createAvatar(const QString& name, const QString& avatarColor);
    void createHeaderIcon();
    QColor getAvatarColor(const QString& avatarColorName);
};

#endif // PROFILEWINDOW_H
