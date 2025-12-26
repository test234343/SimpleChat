#ifndef FEEDBACKANIMATION_H
#define FEEDBACKANIMATION_H

#include <QWidget>
#include <QPropertyAnimation>
#include <QSequentialAnimationGroup>
#include <QParallelAnimationGroup>
#include <QTimer>
#include <QColor>

/**
 * @brief FeedbackType - Enum for feedback animation types
 */
enum class FeedbackType {
    Success,  // Green checkmark with bounce
    Error,    // Red with shake
    Warning   // Yellow with pulse
};

/**
 * @brief FeedbackAnimation - Animated feedback widget
 * 
 * Displays animated feedback for user actions:
 * - Success: checkmark with scale up bounce animation (300ms)
 * - Error: shake animation (rotateZ -3deg ↔ 3deg, 600ms)
 * - Warning: pulse animation (opacity 0.7 ↔ 1, infinite)
 * 
 * Requirements: CP3.1-CP3.6
 */
class FeedbackAnimation : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(qreal scale READ scale WRITE setScale)
    Q_PROPERTY(qreal rotation READ rotation WRITE setRotation)
    Q_PROPERTY(qreal opacity READ opacity WRITE setOpacity)

public:
    explicit FeedbackAnimation(QWidget* parent = nullptr);
    ~FeedbackAnimation();

    /**
     * @brief Show success feedback with checkmark bounce animation
     * @param duration Animation duration in ms (default 300ms per CP3.1)
     * Requirements: CP3.1-CP3.2
     */
    void showSuccess(int duration = 300);

    /**
     * @brief Show error feedback with shake animation
     * @param duration Animation duration in ms (default 600ms per CP3.3)
     * Requirements: CP3.3-CP3.4
     */
    void showError(int duration = 600);

    /**
     * @brief Show warning feedback with pulse animation
     * Requirements: CP3.5-CP3.6
     */
    void showWarning();

    /**
     * @brief Stop any ongoing animation
     */
    void stop();

    /**
     * @brief Set whether to use dark theme colors
     * @param isDark True for dark theme, false for light theme
     */
    void setDarkTheme(bool isDark);

    /**
     * @brief Set the feedback type
     * @param type The feedback type to display
     */
    void setType(FeedbackType type);

    // Property accessors
    qreal scale() const { return m_scale; }
    void setScale(qreal scale);
    qreal rotation() const { return m_rotation; }
    void setRotation(qreal rotation);
    qreal opacity() const { return m_opacity; }
    void setOpacity(qreal opacity);

    QSize sizeHint() const override;

signals:
    void animationFinished();

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    void setupAnimations();
    void drawCheckmark(QPainter& painter, const QRectF& rect);
    void drawCross(QPainter& painter, const QRectF& rect);
    void drawExclamation(QPainter& painter, const QRectF& rect);
    QColor getColor() const;

    FeedbackType m_type;
    bool m_isDarkTheme;
    bool m_isAnimating;

    // Animation properties
    qreal m_scale;
    qreal m_rotation;
    qreal m_opacity;

    // Animations
    QSequentialAnimationGroup* m_bounceAnimation;
    QSequentialAnimationGroup* m_shakeAnimation;
    QPropertyAnimation* m_pulseAnimation;
};

/**
 * @brief Helper function to apply shake animation to any widget
 * @param widget The widget to shake
 * @param duration Animation duration in ms (default 600ms)
 * Requirements: CP3.3-CP3.4
 */
void applyShakeAnimation(QWidget* widget, int duration = 600);

/**
 * @brief Helper function to apply bounce animation to any widget
 * @param widget The widget to bounce
 * @param duration Animation duration in ms (default 300ms)
 * Requirements: CP3.1-CP3.2
 */
void applyBounceAnimation(QWidget* widget, int duration = 300);

/**
 * @brief Helper function to apply pulse animation to any widget
 * @param widget The widget to pulse
 * Requirements: CP3.5-CP3.6
 */
void applyPulseAnimation(QWidget* widget);

#endif // FEEDBACKANIMATION_H
