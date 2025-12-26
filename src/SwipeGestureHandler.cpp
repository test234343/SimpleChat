#include "SwipeGestureHandler.h"
#include "StyleEngine.h"
#include <QMouseEvent>
#include <QDebug>
#include <cmath>

SwipeGestureHandler::SwipeGestureHandler(QWidget* target, QObject* parent)
    : QObject(parent)
    , m_target(target)
    , m_enabled(true)
    , m_springEffectEnabled(true)
    , m_isSwiping(false)
    , m_threshold(SwipeGestures::THRESHOLD)  // 50px per GT2.4
    , m_maxSwipeDistance(150)
    , m_currentOffset(0)
    , m_animation(nullptr)
{
    if (m_target) {
        m_target->installEventFilter(this);
    }
    
    // Setup animation for spring effect (GT2.3)
    m_animation = new QPropertyAnimation(this);
    m_animation->setDuration(AnimationConfig::BOUNCE_DURATION);
    m_animation->setEasingCurve(QEasingCurve::OutBack);  // Spring effect
}

SwipeGestureHandler::~SwipeGestureHandler()
{
    if (m_target) {
        m_target->removeEventFilter(this);
    }
}

void SwipeGestureHandler::setThreshold(int threshold)
{
    m_threshold = threshold;
}

void SwipeGestureHandler::setEnabled(bool enabled)
{
    m_enabled = enabled;
    if (!enabled && m_isSwiping) {
        handleMouseRelease();
    }
}

void SwipeGestureHandler::setSpringEffectEnabled(bool enabled)
{
    m_springEffectEnabled = enabled;
}

void SwipeGestureHandler::setMaxSwipeDistance(int distance)
{
    m_maxSwipeDistance = distance;
}

bool SwipeGestureHandler::eventFilter(QObject* watched, QEvent* event)
{
    if (!m_enabled || watched != m_target) {
        return QObject::eventFilter(watched, event);
    }
    
    switch (event->type()) {
        case QEvent::MouseButtonPress: {
            QMouseEvent* mouseEvent = static_cast<QMouseEvent*>(event);
            if (mouseEvent->button() == Qt::LeftButton) {
                handleMousePress(mouseEvent->pos());
            }
            break;
        }
        case QEvent::MouseMove: {
            if (m_isSwiping) {
                QMouseEvent* mouseEvent = static_cast<QMouseEvent*>(event);
                handleMouseMove(mouseEvent->pos());
            }
            break;
        }
        case QEvent::MouseButtonRelease: {
            if (m_isSwiping) {
                handleMouseRelease();
            }
            break;
        }
        default:
            break;
    }
    
    return QObject::eventFilter(watched, event);
}

void SwipeGestureHandler::handleMousePress(const QPoint& pos)
{
    m_startPos = pos;
    m_currentPos = pos;
    m_isSwiping = true;
    m_currentOffset = 0;
    
    // Stop any ongoing animation
    if (m_animation->state() == QAbstractAnimation::Running) {
        m_animation->stop();
    }
}

void SwipeGestureHandler::handleMouseMove(const QPoint& pos)
{
    if (!m_isSwiping) return;
    
    m_currentPos = pos;
    int deltaX = pos.x() - m_startPos.x();
    int deltaY = pos.y() - m_startPos.y();
    
    // Check if horizontal movement is dominant
    if (std::abs(deltaX) > std::abs(deltaY)) {
        // Clamp to max swipe distance
        m_currentOffset = qBound(-m_maxSwipeDistance, deltaX, m_maxSwipeDistance);
        
        // Apply resistance at edges
        if (std::abs(m_currentOffset) > m_threshold) {
            // Reduce movement beyond threshold for rubber band effect
            int excess = std::abs(m_currentOffset) - m_threshold;
            int sign = m_currentOffset > 0 ? 1 : -1;
            m_currentOffset = sign * (m_threshold + excess / 2);
        }
        
        emit swipeProgress(m_currentOffset);
    }
}

void SwipeGestureHandler::handleMouseRelease()
{
    if (!m_isSwiping) return;
    
    m_isSwiping = false;
    
    int deltaX = m_currentPos.x() - m_startPos.x();
    
    // Check if swipe threshold was reached
    if (std::abs(deltaX) >= m_threshold) {
        SwipeDirection direction = deltaX > 0 ? SwipeDirection::Right : SwipeDirection::Left;
        emit swipeDetected(direction);
        
        if (direction == SwipeDirection::Right) {
            emit swipeRightAction();
        } else {
            emit swipeLeftAction();
        }
        
        // Animate to action position then back
        animateToAction(direction);
    } else {
        // Animate back to original position
        animateBack();
    }
}

void SwipeGestureHandler::animateBack()
{
    if (!m_springEffectEnabled) {
        m_currentOffset = 0;
        emit swipeProgress(0);
        return;
    }
    
    // Animate offset back to 0 with spring effect
    QVariantAnimation* anim = new QVariantAnimation(this);
    anim->setDuration(AnimationConfig::BOUNCE_DURATION);
    anim->setStartValue(m_currentOffset);
    anim->setEndValue(0);
    anim->setEasingCurve(QEasingCurve::OutBack);  // Spring effect (GT2.3)
    
    connect(anim, &QVariantAnimation::valueChanged, [this](const QVariant& value) {
        m_currentOffset = value.toInt();
        emit swipeProgress(m_currentOffset);
    });
    
    connect(anim, &QVariantAnimation::finished, anim, &QObject::deleteLater);
    
    anim->start();
}

void SwipeGestureHandler::animateToAction(SwipeDirection direction)
{
    if (!m_springEffectEnabled) {
        m_currentOffset = 0;
        emit swipeProgress(0);
        return;
    }
    
    // First animate to full action position
    int targetOffset = direction == SwipeDirection::Right ? m_maxSwipeDistance : -m_maxSwipeDistance;
    
    QVariantAnimation* animOut = new QVariantAnimation(this);
    animOut->setDuration(AnimationConfig::BOUNCE_DURATION / 2);
    animOut->setStartValue(m_currentOffset);
    animOut->setEndValue(targetOffset);
    animOut->setEasingCurve(QEasingCurve::OutQuad);
    
    connect(animOut, &QVariantAnimation::valueChanged, [this](const QVariant& value) {
        m_currentOffset = value.toInt();
        emit swipeProgress(m_currentOffset);
    });
    
    // Then animate back to 0
    connect(animOut, &QVariantAnimation::finished, [this, animOut]() {
        animOut->deleteLater();
        animateBack();
    });
    
    animOut->start();
}
