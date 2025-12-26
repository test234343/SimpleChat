#ifndef RIPPLEEFFECT_H
#define RIPPLEEFFECT_H

#include <QWidget>
#include <QTimer>
#include <QPoint>
#include <QColor>
#include <QList>
#include "StyleEngine.h"

/**
 * @brief RippleEffect - Material Design ripple effect for buttons
 * 
 * A widget overlay that displays a radial gradient ripple animation
 * from the cursor position when clicked.
 * Requirements: MI1.1-MI1.4
 */
class RippleEffect : public QWidget {
    Q_OBJECT
    
public:
    /**
     * @brief Constructor
     * @param parent Parent widget (typically a button)
     */
    explicit RippleEffect(QWidget* parent = nullptr);
    ~RippleEffect();
    
    /**
     * @brief Start a ripple animation at the given position
     * @param pos Position where the ripple starts (relative to parent)
     */
    void startRipple(const QPoint& pos);
    
    /**
     * @brief Set dark theme mode
     * @param isDark Whether dark theme is active
     */
    void setDarkTheme(bool isDark);
    bool isDarkTheme() const { return isDark_; }
    
    /**
     * @brief Set custom ripple color
     * @param color Ripple color
     */
    void setRippleColor(const QColor& color);
    QColor rippleColor() const { return rippleColor_; }
    
    /**
     * @brief Set ripple duration
     * @param duration Duration in milliseconds
     */
    void setDuration(int duration);
    int duration() const { return duration_; }
    
    /**
     * @brief Install ripple effect on a widget (typically a button)
     * @param widget Widget to install ripple effect on
     * @param isDark Whether dark theme is active
     * @return Pointer to the created RippleEffect
     */
    static RippleEffect* install(QWidget* widget, bool isDark = false);
    
protected:
    void paintEvent(QPaintEvent* event) override;
    bool eventFilter(QObject* obj, QEvent* event) override;
    
private slots:
    void updateAnimation();
    void cleanupFinishedRipples();
    
private:
    /**
     * @brief Internal ripple data structure
     */
    struct Ripple {
        QPoint center;      // Center point of ripple
        qreal progress;     // Animation progress (0.0 to 1.0)
        qreal maxRadius;    // Maximum radius to reach
        bool finished;      // Whether animation is complete
    };
    
    void init();
    void updateColors();
    qreal easeOut(qreal t) const;
    
    bool isDark_;
    QColor rippleColor_;
    int duration_;
    
    QTimer* animationTimer_;
    QList<Ripple> ripples_;
    
    // Animation parameters (MI1.1-MI1.2)
    static constexpr int ANIMATION_INTERVAL = 16;  // ~60fps
};

#endif // RIPPLEEFFECT_H
