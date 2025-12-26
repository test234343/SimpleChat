#ifndef THEMEMANAGER_H
#define THEMEMANAGER_H

#include <QObject>
#include <QString>
#include <QSettings>

/**
 * @brief ThemeManager - Singleton class for managing application themes
 * 
 * Provides dark and light theme support with persistence via QSettings.
 * Emits themeChanged signal when theme is switched.
 * 
 * Feature: modern-ui-redesign
 * Validates: Requirements 1.1, 1.2, 1.4
 */
class ThemeManager : public QObject {
    Q_OBJECT

public:
    enum Theme { Dark, Light };
    Q_ENUM(Theme)

    /**
     * @brief Get the singleton instance of ThemeManager
     * @return Pointer to the ThemeManager instance
     */
    static ThemeManager* instance();

    /**
     * @brief Get the current theme
     * @return Current theme (Dark or Light)
     */
    Theme currentTheme() const;

    /**
     * @brief Set the theme
     * @param theme Theme to set (Dark or Light)
     */
    void setTheme(Theme theme);

    /**
     * @brief Toggle between dark and light themes
     */
    void toggleTheme();

    // Color getters for current theme
    QString primaryBackground() const;
    QString secondaryBackground() const;
    QString accentColor() const;
    QString primaryText() const;
    QString secondaryText() const;
    QString borderColor() const;
    QString successColor() const;
    QString errorColor() const;

signals:
    /**
     * @brief Signal emitted when theme changes
     * @param newTheme The new theme that was set
     */
    void themeChanged(Theme newTheme);

private:
    ThemeManager();
    ~ThemeManager() = default;

    // Prevent copying
    ThemeManager(const ThemeManager&) = delete;
    ThemeManager& operator=(const ThemeManager&) = delete;

    void loadThemePreference();
    void saveThemePreference();

    Theme m_currentTheme;
    static ThemeManager* s_instance;
};

#endif // THEMEMANAGER_H
