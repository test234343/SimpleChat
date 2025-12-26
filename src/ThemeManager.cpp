#include "ThemeManager.h"

// Initialize static instance pointer
ThemeManager* ThemeManager::s_instance = nullptr;

ThemeManager::ThemeManager()
    : QObject(nullptr)
    , m_currentTheme(Dark)  // Default to dark theme (Requirement 1.1)
{
    loadThemePreference();
}

ThemeManager* ThemeManager::instance()
{
    if (!s_instance) {
        s_instance = new ThemeManager();
    }
    return s_instance;
}

ThemeManager::Theme ThemeManager::currentTheme() const
{
    return m_currentTheme;
}

void ThemeManager::setTheme(Theme theme)
{
    if (m_currentTheme != theme) {
        m_currentTheme = theme;
        saveThemePreference();
        emit themeChanged(m_currentTheme);
    }
}

void ThemeManager::toggleTheme()
{
    // Requirement 1.2: Toggle between dark and light themes
    setTheme(m_currentTheme == Dark ? Light : Dark);
}

void ThemeManager::loadThemePreference()
{
    // Requirement 1.4: Persist theme preference between sessions
    QSettings settings("ChatApp", "ModernUI");
    bool ok;
    int themeValue = settings.value("theme", static_cast<int>(Dark)).toInt(&ok);

    if (!ok || (themeValue != Dark && themeValue != Light)) {
        // Invalid or corrupted setting - default to Dark
        m_currentTheme = Dark;
        saveThemePreference();
        return;
    }

    m_currentTheme = static_cast<Theme>(themeValue);
}

void ThemeManager::saveThemePreference()
{
    // Requirement 1.4: Persist theme preference between sessions
    QSettings settings("ChatApp", "ModernUI");
    settings.setValue("theme", static_cast<int>(m_currentTheme));
    settings.sync();
}

// Color getters - Dark theme colors from Requirements 2.1-2.7
// Light theme colors from Requirements 3.1-3.6
QString ThemeManager::primaryBackground() const
{
    return m_currentTheme == Dark ? "#0D0D0D" : "#FFFFFF";
}

QString ThemeManager::secondaryBackground() const
{
    return m_currentTheme == Dark ? "#1A1A1A" : "#F5F5F5";
}

QString ThemeManager::accentColor() const
{
    // Same accent color for both themes (Requirements 2.3, 3.3)
    return "#6366F1";
}

QString ThemeManager::primaryText() const
{
    return m_currentTheme == Dark ? "#E0E0E0" : "#1A1A1A";
}

QString ThemeManager::secondaryText() const
{
    return m_currentTheme == Dark ? "#9E9E9E" : "#6E6E6E";
}

QString ThemeManager::borderColor() const
{
    return m_currentTheme == Dark ? "#2C2C2C" : "#E0E0E0";
}

QString ThemeManager::successColor() const
{
    return "#22C55E";
}

QString ThemeManager::errorColor() const
{
    return "#EF4444";
}
