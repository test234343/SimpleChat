#ifndef LONGPRESSHANDLER_H
#define LONGPRESSHANDLER_H

#include <QObject>
#include <QWidget>
#include <QTimer>
#include <QPoint>
#include <QPropertyAnimation>
#include <QGraphicsDropShadowEffect>

/**
 * @brief LongPressHandler - Detects long press gestures on widgets
 * 
 * Provides long press detection with visual feedback:
 * - Duration: 500ms (GT3.1)
 * - Visual feedback: scale(1.05) + shadow elevation (GT3.2)
 * - Emits signal to show context menu (GT3.3)
 * 
 * Requirements: GT3.1-GT3.3
 */
class LongPressHandler : public QObject
{
    Q_OBJECT
    Q_PROPERTY(qreal scale READ scale WRITE setScale NOTIFY scaleChanged)

public:
    /**
     * @brief Constructor
     * @param target Widget to monitor for long press
     * @param parent Parent QObject
     */
    explicit LongPressHandler(QWidget* target, QObject* parent = nullptr);
    ~LongPressHandler();

    /**
     * @brief Set long press duration in milliseconds
     * @param duration Duration in ms (default: 500ms per GT3.1)
     */
    void setDuration(int duration);
    
    /**
     * @brief Get current long press duration
     * @return Duration in milliseconds
     */
    int duration() const { return m_duration; }

    /**
     * @brief Enable or disable long press detection
     * @param enabled True to enable, false to disable
     */
    void setEnabled(bool enabled);
    
    /**
     * @brief Check if long press detection is enabled
     * @return True if enabled
     */
    bool isEnabled() const { return m_enabled; }

    /**
     * @brief Enable or disable visual feedback
     * @param enabled True to enable scale + shadow feedback
     */
    void setVisualFeedbackEnabled(bool enabled);
    
    /**
     * @brief Check if visual feedback is enabled
     * @return True if visual feedback is enabled
     */
    bool isVisualFeedbackEnabled() const { return m_visualFeedbackEnabled; }

    /**
     * @brief Get current scale value
     * @return Current scale (1.0 = normal, 1.05 = pressed)
     */
    qreal scale() const { return m_scale; }
    
    /**
     * @brief Set scale value (used by animation)
     * @param scale Scale value
     */
    void setScale(qreal scale);

signals:
    /**
     * @brief Emitted when long press is detected
     * @param pos Position where long press occurred (in widget coordinates)
     * Requirements: GT3.3
     */
    void longPressDetected(const QPoint& pos);
    
    /**
     * @brief Emitted when long press starts (press down)
     * @param pos Position where press started
     */
    void pressStarted(const QPoint& pos);
    
    /**
     * @brief Emitted when press is cancelled (moved or released early)
     */
    void pressCancelled();
    
    /**
     * @brief Emitted when scale changes (for visual feedback)
     * @param scale Current scale value
     */
    void scaleChanged(qreal scale);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private slots:
    void onLongPressTimeout();

private:
    void handleMousePress(const QPoint& pos);
    void handleMouseMove(const QPoint& pos);
    void handleMouseRelease();
    void cancelPress();
    
    void startVisualFeedback();
    void stopVisualFeedback();
    void applyScale(qreal scale);
    void applyShadowElevation(bool elevated);

private:
    QWidget* m_target;
    QTimer* m_timer;
    QPropertyAnimation* m_scaleAnimation;
    QGraphicsDropShadowEffect* m_shadowEffect;
    
    QPoint m_pressPos;
    int m_duration;
    int m_moveThreshold;  // Max movement before cancelling
    qreal m_scale;
    
    bool m_enabled;
    bool m_visualFeedbackEnabled;
    bool m_isPressed;
    bool m_longPressTriggered;
};

#endif // LONGPRESSHANDLER_H
