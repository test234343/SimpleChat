#ifndef SWIPEGESTUREHANDLER_H
#define SWIPEGESTUREHANDLER_H

#include <QObject>
#include <QWidget>
#include <QPoint>
#include <QPropertyAnimation>
#include <QTimer>

/**
 * @brief SwipeDirection - Enum for swipe directions
 */
enum class SwipeDirection {
    None,
    Left,
    Right,
    Up,
    Down
};

/**
 * @brief SwipeGestureHandler - Handles swipe gestures on widgets
 * 
 * Detects and handles swipe gestures with spring effect animation.
 * Threshold: 50px minimum movement (GT2.4)
 * 
 * Message swipe actions:
 * - Swipe right = reply (GT2.1)
 * - Swipe left = delete/archive (GT2.2)
 * 
 * Contact swipe actions:
 * - Swipe right = mute (GT2.5)
 * - Swipe left = delete (GT2.6)
 * 
 * Requirements: GT2.1-GT2.6
 */
class SwipeGestureHandler : public QObject
{
    Q_OBJECT

public:
    explicit SwipeGestureHandler(QWidget* target, QObject* parent = nullptr);
    ~SwipeGestureHandler();

    /**
     * @brief Set the swipe threshold in pixels
     * @param threshold Minimum distance to trigger swipe (default 50px per GT2.4)
     */
    void setThreshold(int threshold);
    int threshold() const { return m_threshold; }

    /**
     * @brief Enable/disable swipe gestures
     */
    void setEnabled(bool enabled);
    bool isEnabled() const { return m_enabled; }

    /**
     * @brief Set whether to use spring effect animation
     * @param enabled True to enable spring effect (GT2.3)
     */
    void setSpringEffectEnabled(bool enabled);
    bool isSpringEffectEnabled() const { return m_springEffectEnabled; }

    /**
     * @brief Set the maximum swipe distance
     * @param distance Maximum distance the widget can be swiped
     */
    void setMaxSwipeDistance(int distance);
    int maxSwipeDistance() const { return m_maxSwipeDistance; }

signals:
    /**
     * @brief Emitted when a swipe gesture is detected
     * @param direction The direction of the swipe
     */
    void swipeDetected(SwipeDirection direction);

    /**
     * @brief Emitted when swipe right action should be triggered
     * For messages: reply (GT2.1)
     * For contacts: mute (GT2.5)
     */
    void swipeRightAction();

    /**
     * @brief Emitted when swipe left action should be triggered
     * For messages: delete/archive (GT2.2)
     * For contacts: delete (GT2.6)
     */
    void swipeLeftAction();

    /**
     * @brief Emitted during swipe with current offset
     * @param offset Current horizontal offset
     */
    void swipeProgress(int offset);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void handleMousePress(const QPoint& pos);
    void handleMouseMove(const QPoint& pos);
    void handleMouseRelease();
    void animateBack();
    void animateToAction(SwipeDirection direction);

    QWidget* m_target;
    bool m_enabled;
    bool m_springEffectEnabled;
    bool m_isSwiping;
    int m_threshold;
    int m_maxSwipeDistance;
    
    QPoint m_startPos;
    QPoint m_currentPos;
    int m_currentOffset;
    
    QPropertyAnimation* m_animation;
};

#endif // SWIPEGESTUREHANDLER_H
