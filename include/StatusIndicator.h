#ifndef STATUSINDICATOR_H
#define STATUSINDICATOR_H

#include <QWidget>
#include <QPropertyAnimation>
#include <QParallelAnimationGroup>
#include <QSequentialAnimationGroup>
#include <QTimer>
#include <QColor>

/**
 * @brief UserStatus - Enum for user status types
 * 
 * Requirements: CP2.1-CP2.5
 */
enum class UserStatus {
    Online,      // Green - available, positive
    Away,        // Yellow - caution, not immediately available
    Offline,     // Gray - unavailable, neutral
    DoNotDisturb // Red - stop, urgent
};

/**
 * @brief StatusIndicator - Animated status indicator widget
 * 
 * Displays user status with smooth animations:
 * - Online: green with optional pulse animation
 * - Away: yellow with subtle animation
 * - Offline: gray, static
 * - Do Not Disturb: red with prohibition symbol
 * 
 * Animations:
 * - Status transition: color change over 300ms (MI4.1)
 * - Online pulse: scale 1 → 1.15 → 1 (MI4.2)
 * - Typing pulse: opacity 0.7 → 1 over 500ms (MI4.3)
 * 
 * Requirements: CP2.1-CP2.5, MI4.1-MI4.3
 */
class StatusIndicator : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(QColor currentColor READ currentColor WRITE setCurrentColor)
    Q_PROPERTY(qreal scale READ scale WRITE setScale)
    Q_PROPERTY(qreal pulseOpacity READ pulseOpacity WRITE setPulseOpacity)

public:
    explicit StatusIndicator(QWidget* parent = nullptr);
    ~StatusIndicator();

    /**
     * @brief Set the user status with animated transition
     * @param status The new status to display
     * @param animate Whether to animate the transition (default true)
     * Requirements: CP2.1-CP2.5, MI4.1-MI4.2
     */
    void setStatus(UserStatus status, bool animate = true);

    /**
     * @brief Get the current status
     */
    UserStatus status() const { return m_status; }

    /**
     * @brief Set whether to use dark theme colors
     * @param isDark True for dark theme, false for light theme
     */
    void setDarkTheme(bool isDark);

    /**
     * @brief Enable/disable pulse animation for online status
     * @param enabled True to enable pulse animation
     * Requirements: MI4.2
     */
    void setPulseEnabled(bool enabled);

    /**
     * @brief Start typing indicator pulse animation
     * Requirements: MI4.3
     */
    void startTypingPulse();

    /**
     * @brief Stop typing indicator pulse animation
     */
    void stopTypingPulse();

    // Property accessors
    QColor currentColor() const { return m_currentColor; }
    void setCurrentColor(const QColor& color);
    qreal scale() const { return m_scale; }
    void setScale(qreal scale);
    qreal pulseOpacity() const { return m_pulseOpacity; }
    void setPulseOpacity(qreal opacity);

    /**
     * @brief Get the recommended size for the indicator
     * @return QSize(8, 8) per CP2.5
     */
    QSize sizeHint() const override;

signals:
    void statusChanged(UserStatus newStatus);
    void animationFinished();

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    void setupAnimations();
    void startColorTransition(const QColor& targetColor);
    void startPulseAnimation();
    void stopPulseAnimation();
    QColor getStatusColor(UserStatus status) const;

    UserStatus m_status;
    bool m_isDarkTheme;
    bool m_pulseEnabled;
    bool m_isTyping;

    // Animation properties
    QColor m_currentColor;
    qreal m_scale;
    qreal m_pulseOpacity;

    // Animations
    QPropertyAnimation* m_colorAnimation;
    QSequentialAnimationGroup* m_pulseAnimation;
    QPropertyAnimation* m_typingPulseAnimation;
    QTimer* m_pulseTimer;
};

#endif // STATUSINDICATOR_H
