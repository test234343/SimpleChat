#ifndef MESSAGEANIMATION_H
#define MESSAGEANIMATION_H

#include <QWidget>
#include <QPropertyAnimation>
#include <QGraphicsOpacityEffect>
#include <QSequentialAnimationGroup>
#include <QParallelAnimationGroup>
#include <QLabel>
#include <QTimer>
#include <functional>

/**
 * @brief MessageAnimation - Animated message widget with slideUp + fadeIn effect
 * 
 * Provides smooth entrance animations for new messages:
 * - slideUp: translateY(20px) → translateY(0)
 * - fadeIn: opacity 0 → 1
 * - Duration: 300ms with spring easing
 * - Staggered delay: 50ms between multiple messages
 * 
 * Requirements: MI2.1-MI2.3
 */
class MessageAnimation : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(int yOffset READ yOffset WRITE setYOffset)

public:
    explicit MessageAnimation(QWidget* parent = nullptr);
    ~MessageAnimation();

    /**
     * @brief Animate a widget with slideUp + fadeIn effect
     * @param widget The widget to animate
     * @param duration Animation duration in ms (default 300ms per MI2.1)
     * @param delay Stagger delay in ms (default 0, use 50ms for multiple messages per MI2.3)
     * Requirements: MI2.1-MI2.3
     */
    static void animateEntrance(QWidget* widget, int duration = 300, int delay = 0);

    /**
     * @brief Get the current Y offset for animation
     */
    int yOffset() const { return m_yOffset; }

    /**
     * @brief Set the Y offset for animation
     */
    void setYOffset(int offset);

    /**
     * @brief Start the entrance animation
     * @param duration Animation duration in ms
     * @param delay Delay before starting in ms
     */
    void startEntranceAnimation(int duration = 300, int delay = 0);

signals:
    void animationFinished();

private:
    int m_yOffset;
    QGraphicsOpacityEffect* m_opacityEffect;
    QParallelAnimationGroup* m_animationGroup;
};

/**
 * @brief ReactionAnimation - Animated reaction widget with float up + fade out effect
 * 
 * Provides smooth reaction animations:
 * - Float up: translateY(0) → translateY(-50px)
 * - Fade out: opacity 1 → 0
 * - Duration: 1000ms
 * 
 * Requirements: MI2.6
 */
class ReactionAnimation : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(int yOffset READ yOffset WRITE setYOffset)

public:
    explicit ReactionAnimation(QWidget* parent = nullptr);
    ~ReactionAnimation();

    /**
     * @brief Show a reaction emoji with float up + fade out animation
     * @param emoji The emoji character to display
     * @param startPos The starting position for the animation
     * @param duration Animation duration in ms (default 1000ms per MI2.6)
     * Requirements: MI2.6
     */
    void showReaction(const QString& emoji, const QPoint& startPos, int duration = 1000);

    /**
     * @brief Get the current Y offset for animation
     */
    int yOffset() const { return m_yOffset; }

    /**
     * @brief Set the Y offset for animation
     */
    void setYOffset(int offset);

signals:
    void animationFinished();

private:
    int m_yOffset;
    QLabel* m_emojiLabel;
    QGraphicsOpacityEffect* m_opacityEffect;
    QParallelAnimationGroup* m_animationGroup;
};

/**
 * @brief MessageAnimationManager - Manages staggered message animations
 * 
 * Handles multiple message animations with proper staggering:
 * - Tracks pending animations
 * - Applies 50ms delay between consecutive messages
 * 
 * Requirements: MI2.3
 */
class MessageAnimationManager : public QObject
{
    Q_OBJECT

public:
    static MessageAnimationManager& instance();

    /**
     * @brief Queue a widget for animated entrance
     * @param widget The widget to animate
     * @param duration Animation duration in ms
     * Requirements: MI2.1-MI2.3
     */
    void queueAnimation(QWidget* widget, int duration = 300);

    /**
     * @brief Clear all pending animations
     */
    void clearQueue();

    /**
     * @brief Get the stagger delay for the next animation
     * @return Delay in ms (50ms * queue position)
     * Requirements: MI2.3
     */
    int getNextStaggerDelay() const;

private:
    MessageAnimationManager();
    ~MessageAnimationManager();

    int m_pendingCount;
    QTimer* m_resetTimer;

private slots:
    void onAnimationFinished();
    void resetPendingCount();
};

#endif // MESSAGEANIMATION_H
