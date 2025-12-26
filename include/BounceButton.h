#ifndef BOUNCEBUTTON_H
#define BOUNCEBUTTON_H

#include <QPushButton>
#include <QPropertyAnimation>
#include <QGraphicsOpacityEffect>
#include "StyleEngine.h"

/**
 * @brief BounceButton - QPushButton with bounce animation on hover
 * 
 * A button that displays a bounce animation (scale 1 → 1.05 → 1) when hovered.
 * Optionally includes ripple effect on click.
 * Requirements: MI1.5-MI1.6
 */
class BounceButton : public QPushButton {
    Q_OBJECT
    Q_PROPERTY(qreal scale READ scale WRITE setScale)
    
public:
    /**
     * @brief Constructor
     * @param parent Parent widget
     */
    explicit BounceButton(QWidget* parent = nullptr);
    
    /**
     * @brief Constructor with text
     * @param text Button text
     * @param parent Parent widget
     */
    explicit BounceButton(const QString& text, QWidget* parent = nullptr);
    
    /**
     * @brief Constructor with icon and text
     * @param icon Button icon
     * @param text Button text
     * @param parent Parent widget
     */
    BounceButton(const QIcon& icon, const QString& text, QWidget* parent = nullptr);
    
    ~BounceButton();
    
    /**
     * @brief Enable or disable bounce animation
     * @param enabled Whether bounce animation is enabled
     */
    void setBounceEnabled(bool enabled);
    bool isBounceEnabled() const { return bounceEnabled_; }
    
    /**
     * @brief Enable or disable ripple effect
     * @param enabled Whether ripple effect is enabled
     */
    void setRippleEnabled(bool enabled);
    bool isRippleEnabled() const { return rippleEnabled_; }
    
    /**
     * @brief Set dark theme mode
     * @param isDark Whether dark theme is active
     */
    void setDarkTheme(bool isDark);
    bool isDarkTheme() const { return isDark_; }
    
    /**
     * @brief Set bounce scale factor
     * @param scale Maximum scale factor (default 1.05)
     */
    void setBounceScale(qreal scale);
    qreal bounceScale() const { return bounceScale_; }
    
    /**
     * @brief Set bounce duration
     * @param duration Duration in milliseconds (default 200ms)
     */
    void setBounceDuration(int duration);
    int bounceDuration() const { return bounceDuration_; }
    
    // Property accessors for animation
    qreal scale() const { return currentScale_; }
    void setScale(qreal scale);
    
protected:
    void enterEvent(QEnterEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    
private:
    void init();
    void startBounceIn();
    void startBounceOut();
    
    bool bounceEnabled_;
    bool rippleEnabled_;
    bool isDark_;
    
    qreal bounceScale_;      // Maximum scale (1.05)
    int bounceDuration_;     // Animation duration (200ms)
    qreal currentScale_;     // Current scale factor
    
    QPropertyAnimation* bounceAnimation_;
    
    // Animation parameters (MI1.5-MI1.6)
    static constexpr qreal DEFAULT_BOUNCE_SCALE = 1.05;
    static constexpr int DEFAULT_BOUNCE_DURATION = 200;  // ms
};

#endif // BOUNCEBUTTON_H
