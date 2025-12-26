#ifndef SETTINGSWINDOW_H
#define SETTINGSWINDOW_H

#include <QDialog>
#include <QLabel>
#include <QPushButton>
#include <QWidget>
#include <memory>
#include "chat_client.h"
#include "ThemeManager.h"

/**
 * @brief SettingsWindow - Modern settings dialog with Telegram-style design
 * @version 2.0 - Redesigned with programmatic UI (no .ui file)
 */
class SettingsWindow : public QDialog
{
    Q_OBJECT

public:
    explicit SettingsWindow(std::shared_ptr<ChatClient> client, QWidget *parent = nullptr);
    ~SettingsWindow();

signals:
    void themeChanged(bool isDark);

private slots:
    void onDarkThemeClicked();
    void onLightThemeClicked();
    void onThemeChanged(ThemeManager::Theme newTheme);
    void on_closeButton_clicked();

private:
    std::shared_ptr<ChatClient> client_;
    bool isDarkTheme_;

    // Modern UI elements
    QLabel* headerIcon_;
    QLabel* titleLabel_;
    QLabel* subtitleLabel_;

    // Appearance section
    QLabel* appearanceSectionLabel_;
    QLabel* themeLabel_;
    QLabel* themeDescLabel_;
    QPushButton* darkThemeBtn_;
    QPushButton* lightThemeBtn_;
    QLabel* previewLabel_;
    QWidget* chatPreviewWidget_;
    QLabel* incomingBubble_;
    QLabel* outgoingBubble_;

    // Notifications section
    QLabel* notificationsSectionLabel_;
    QPushButton* soundToggle_;
    QPushButton* desktopNotifToggle_;

    // Chat section
    QLabel* chatSectionLabel_;
    QPushButton* enterToSendToggle_;
    QPushButton* showTimestampsToggle_;

    // Button
    QPushButton* closeButton_;

    void setupModernUI();
    void applyTheme(bool isDark);
    void createHeaderIcon();
    void loadSettings();
    void saveSettings();
    void updateToggleSwitches();
    QWidget* createToggleRow(const QString& title, const QString& description, QPushButton*& toggle);
    QWidget* createSettingRow(const QString& title, const QString& description, QPushButton*& toggle, bool isLast);
};

#endif // SETTINGSWINDOW_H
