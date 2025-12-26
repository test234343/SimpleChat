#ifndef TYPINGINDICATOR_H
#define TYPINGINDICATOR_H

#include <QWidget>
#include <QTimer>
#include <QPropertyAnimation>
#include <QList>
#include "StyleEngine.h"

/**
 * @brief TypingIndicator - Three dots wave animation for typing status
 * 
 * A widget that displays three animated dots to indicate someone is typing.
 * Uses staggered scale animation with 200ms delay between dots.
 * Also supports pulse opacity animation (0.7 → 1 over 500ms).
 * Requirements: MI2.4-MI2.5, MI4.3
 */
class TypingIndicator : public QWidget {
    Q_OBJECT
    Q_PROPERTY(qreal pulseOpacity READ pulseOpacity WRITE setPulseOpacity)
    
public:
    /**
     * @brief Constructor
     * @param parent Parent widget
     */
    explicit TypingIndicator(QWidget* parent = nullptr);
    ~TypingIndicator();
    
    /**
     * @brief Start the typing animation
     */
    void start();
    
    /**
     * @brief Stop the typing animation
     */
    void stop();
    
    /**
     * @brief Check if animation is running
     * @return true if animation is active
     */
    bool isAnimating() const { return isAnimating_; }
    
    /**
     * @brief Set dark theme mode
     * @param isDark Whether dark theme is active
     */
    void setDarkTheme(bool isDark);
    bool isDarkTheme() const { return isDark_; }
    
    /**
     * @brief Set the dot color
     * @param color Dot color
     */
    void setDotColor(const QColor& color);
    QColor dotColor() const { return dotColor_; }
    
    /**
     * @brief Set the dot size
     * @param size Dot diameter in pixels
     */
    void setDotSize(int size);
    int dotSize() const { return dotSize_; }
    
    /**
     * @brief Set spacing between dots
     * @param spacing Spacing in pixels
     */
    void setSpacing(int spacing);
    int spacing() const { return spacing_; }
    
    /**
     * @brief Enable/disable pulse opacity animation
     * @param enabled True to enable pulse animation
     * Requirements: MI4.3
     */
    void setPulseEnabled(bool enabled);
    bool isPulseEnabled() const { return pulseEnabled_; }
    
    /**
     * @brief Get current pulse opacity
     * @return Opacity value (0.7 - 1.0)
     */
    qreal pulseOpacity() const { return pulseOpacity_; }
    
    /**
     * @brief Set pulse opacity (used by animation)
     * @param opacity Opacity value
     */
    void setPulseOpacity(qreal opacity);
    
protected:
    void paintEvent(QPaintEvent* event) override;
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;
    
private slots:
    void updateAnimation();
    
private:
    void init();
    void updateColors();
    void startPulseAnimation();
    void stopPulseAnimation();
    qreal calculateDotScale(int dotIndex) const;
    
    bool isAnimating_;
    bool isDark_;
    bool pulseEnabled_;
    
    QColor dotColor_;
    int dotSize_;
    int spacing_;
    qreal pulseOpacity_;
    
    QTimer* animationTimer_;
    QPropertyAnimation* pulseAnimation_;
    int animationPhase_;  // 0-5 for wave animation
    
    // Animation parameters (MI2.5)
    static constexpr int DOT_COUNT = 3;
    static constexpr int ANIMATION_INTERVAL = 100;  // ms per phase
    static constexpr qreal MIN_SCALE = 1.0;
    static constexpr qreal MAX_SCALE = 1.2;  // Scale 1 → 1.2 → 1
};

#endif // TYPINGINDICATOR_H
