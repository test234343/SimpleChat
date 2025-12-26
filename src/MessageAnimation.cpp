#include "MessageAnimation.h"
#include "StyleEngine.h"
#include <QVBoxLayout>
#include <QDebug>

// ============================================================================
// MessageAnimation Implementation
// Requirements: MI2.1-MI2.3
// ============================================================================

MessageAnimation::MessageAnimation(QWidget* parent)
    : QWidget(parent)
    , m_yOffset(20)  // Start 20px below final position
    , m_opacityEffect(nullptr)
    , m_animationGroup(nullptr)
{
    // Create opacity effect for fadeIn
    m_opacityEffect = new QGraphicsOpacityEffect(this);
    m_opacityEffect->setOpacity(0.0);  // Start invisible
    setGraphicsEffect(m_opacityEffect);
    
    // Create animation group for parallel slideUp + fadeIn
    m_animationGroup = new QParallelAnimationGroup(this);
    
    connect(m_animationGroup, &QParallelAnimationGroup::finished,
            this, &MessageAnimation::animationFinished);
}

MessageAnimation::~MessageAnimation()
{
    if (m_animationGroup) {
        m_animationGroup->stop();
    }
}

void MessageAnimation::setYOffset(int offset)
{
    if (m_yOffset != offset) {
        m_yOffset = offset;
        // Move widget by updating its geometry
        QPoint pos = this->pos();
        pos.setY(pos.y() + (offset - m_yOffset));
        move(pos);
        update();
    }
}

void MessageAnimation::startEntranceAnimation(int duration, int delay)
{
    // Clear any existing animations
    m_animationGroup->clear();
    
    // Create slideUp animation (Y offset: 20 → 0)
    // Using spring easing: cubic-bezier(0.34, 1.56, 0.64, 1)
    QPropertyAnimation* slideAnim = new QPropertyAnimation(this, "yOffset");
    slideAnim->setDuration(duration);
    slideAnim->setStartValue(20);
    slideAnim->setEndValue(0);
    // Qt doesn't have cubic-bezier, use OutBack for similar spring effect
    slideAnim->setEasingCurve(QEasingCurve::OutBack);
    
    // Create fadeIn animation (opacity: 0 → 1)
    QPropertyAnimation* fadeAnim = new QPropertyAnimation(m_opacityEffect, "opacity");
    fadeAnim->setDuration(duration);
    fadeAnim->setStartValue(0.0);
    fadeAnim->setEndValue(1.0);
    fadeAnim->setEasingCurve(QEasingCurve::OutQuad);
    
    // Add both animations to parallel group
    m_animationGroup->addAnimation(slideAnim);
    m_animationGroup->addAnimation(fadeAnim);
    
    // Start with delay if specified (for staggered animations)
    if (delay > 0) {
        QTimer::singleShot(delay, [this]() {
            m_animationGroup->start();
        });
    } else {
        m_animationGroup->start();
    }
}

void MessageAnimation::animateEntrance(QWidget* widget, int duration, int delay)
{
    if (!widget) return;
    
    // Create opacity effect for the widget
    QGraphicsOpacityEffect* opacityEffect = new QGraphicsOpacityEffect(widget);
    opacityEffect->setOpacity(0.0);
    widget->setGraphicsEffect(opacityEffect);
    
    // Store original position
    QPoint originalPos = widget->pos();
    
    // Move widget down by 20px for slideUp effect
    widget->move(originalPos.x(), originalPos.y() + 20);
    
    // Create parallel animation group
    QParallelAnimationGroup* animGroup = new QParallelAnimationGroup(widget);
    
    // Create slideUp animation using geometry
    QPropertyAnimation* slideAnim = new QPropertyAnimation(widget, "pos");
    slideAnim->setDuration(duration);
    slideAnim->setStartValue(QPoint(originalPos.x(), originalPos.y() + 20));
    slideAnim->setEndValue(originalPos);
    // OutBack provides spring-like overshoot effect similar to cubic-bezier(0.34, 1.56, 0.64, 1)
    slideAnim->setEasingCurve(QEasingCurve::OutBack);
    
    // Create fadeIn animation
    QPropertyAnimation* fadeAnim = new QPropertyAnimation(opacityEffect, "opacity");
    fadeAnim->setDuration(duration);
    fadeAnim->setStartValue(0.0);
    fadeAnim->setEndValue(1.0);
    fadeAnim->setEasingCurve(QEasingCurve::OutQuad);
    
    // Add animations to group
    animGroup->addAnimation(slideAnim);
    animGroup->addAnimation(fadeAnim);
    
    // Clean up opacity effect after animation
    QObject::connect(animGroup, &QParallelAnimationGroup::finished, [opacityEffect, widget]() {
        // Remove the opacity effect to avoid rendering issues
        widget->setGraphicsEffect(nullptr);
        opacityEffect->deleteLater();
    });
    
    // Start with delay if specified
    if (delay > 0) {
        QTimer::singleShot(delay, [animGroup]() {
            animGroup->start(QAbstractAnimation::DeleteWhenStopped);
        });
    } else {
        animGroup->start(QAbstractAnimation::DeleteWhenStopped);
    }
}

// ============================================================================
// ReactionAnimation Implementation
// Requirements: MI2.6
// ============================================================================

ReactionAnimation::ReactionAnimation(QWidget* parent)
    : QWidget(parent)
    , m_yOffset(0)
    , m_emojiLabel(nullptr)
    , m_opacityEffect(nullptr)
    , m_animationGroup(nullptr)
{
    // Set up as a frameless, transparent overlay
    setWindowFlags(Qt::FramelessWindowHint | Qt::Tool | Qt::WindowStaysOnTopHint);
    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_ShowWithoutActivating);
    
    // Create emoji label
    m_emojiLabel = new QLabel(this);
    m_emojiLabel->setAlignment(Qt::AlignCenter);
    m_emojiLabel->setStyleSheet("font-size: 32px; background: transparent;");
    
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(m_emojiLabel);
    
    // Create opacity effect
    m_opacityEffect = new QGraphicsOpacityEffect(this);
    m_opacityEffect->setOpacity(1.0);
    setGraphicsEffect(m_opacityEffect);
    
    // Create animation group
    m_animationGroup = new QParallelAnimationGroup(this);
    
    connect(m_animationGroup, &QParallelAnimationGroup::finished,
            this, &ReactionAnimation::animationFinished);
    connect(m_animationGroup, &QParallelAnimationGroup::finished,
            this, &ReactionAnimation::deleteLater);
    
    setFixedSize(48, 48);
}

ReactionAnimation::~ReactionAnimation()
{
    if (m_animationGroup) {
        m_animationGroup->stop();
    }
}

void ReactionAnimation::setYOffset(int offset)
{
    if (m_yOffset != offset) {
        int delta = offset - m_yOffset;
        m_yOffset = offset;
        // Move widget up as offset increases (negative direction)
        move(x(), y() + delta);
    }
}

void ReactionAnimation::showReaction(const QString& emoji, const QPoint& startPos, int duration)
{
    // Set emoji text
    m_emojiLabel->setText(emoji);
    
    // Position at start
    move(startPos);
    show();
    raise();
    
    // Clear any existing animations
    m_animationGroup->clear();
    
    // Create float up animation (Y: 0 → -50)
    QPropertyAnimation* floatAnim = new QPropertyAnimation(this, "yOffset");
    floatAnim->setDuration(duration);
    floatAnim->setStartValue(0);
    floatAnim->setEndValue(-50);
    floatAnim->setEasingCurve(QEasingCurve::OutQuad);
    
    // Create fade out animation (opacity: 1 → 0)
    QPropertyAnimation* fadeAnim = new QPropertyAnimation(m_opacityEffect, "opacity");
    fadeAnim->setDuration(duration);
    fadeAnim->setStartValue(1.0);
    fadeAnim->setEndValue(0.0);
    fadeAnim->setEasingCurve(QEasingCurve::InQuad);
    
    // Add animations to group
    m_animationGroup->addAnimation(floatAnim);
    m_animationGroup->addAnimation(fadeAnim);
    
    // Start animation
    m_animationGroup->start();
}

// ============================================================================
// MessageAnimationManager Implementation
// Requirements: MI2.3
// ============================================================================

MessageAnimationManager& MessageAnimationManager::instance()
{
    static MessageAnimationManager instance;
    return instance;
}

MessageAnimationManager::MessageAnimationManager()
    : QObject(nullptr)
    , m_pendingCount(0)
    , m_resetTimer(nullptr)
{
    // Timer to reset pending count after animations complete
    m_resetTimer = new QTimer(this);
    m_resetTimer->setSingleShot(true);
    m_resetTimer->setInterval(500);  // Reset after 500ms of no new animations
    connect(m_resetTimer, &QTimer::timeout, this, &MessageAnimationManager::resetPendingCount);
}

MessageAnimationManager::~MessageAnimationManager()
{
}

void MessageAnimationManager::queueAnimation(QWidget* widget, int duration)
{
    if (!widget) return;
    
    // Calculate stagger delay based on pending count
    // 50ms delay between consecutive messages (MI2.3)
    int delay = m_pendingCount * AnimationConfig::TYPING_DOT_DELAY / 4;  // 50ms = 200/4
    
    // Increment pending count
    m_pendingCount++;
    
    // Restart reset timer
    m_resetTimer->start();
    
    // Animate with calculated delay
    MessageAnimation::animateEntrance(widget, duration, delay);
}

void MessageAnimationManager::clearQueue()
{
    m_pendingCount = 0;
    m_resetTimer->stop();
}

int MessageAnimationManager::getNextStaggerDelay() const
{
    // 50ms stagger delay per MI2.3
    return m_pendingCount * 50;
}

void MessageAnimationManager::onAnimationFinished()
{
    if (m_pendingCount > 0) {
        m_pendingCount--;
    }
}

void MessageAnimationManager::resetPendingCount()
{
    m_pendingCount = 0;
}
