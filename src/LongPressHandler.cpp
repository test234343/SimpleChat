#include "LongPressHandler.h"
#include "StyleEngine.h"
#include <QMouseEvent>
#include <QDebug>
#include <cmath>

LongPressHandler::LongPressHandler(QWidget* target, QObject* parent)
    : QObject(parent)
    , m_target(target)
    , m_timer(new QTimer(this))
    , m_scaleAnimation(nullptr)
    , m_shadowEffect(nullptr)
    , m_duration(AnimationConfig::LONG_PRESS)  // 500ms per GT3.1
    , m_moveThreshold(10)  // 10px movement tolerance
    , m_scale(1.0)
    , m_enabled(true)
    , m_visualFeedbackEnabled(true)
    , m_isPressed(false)
    , m_longPressTriggered(false)
{
    if (m_target) {
        m_target->installEventFilter(this);
    }
    
    // Setup timer for long press detection
    m_timer->setSingleShot(true);
    connect(m_timer, &QTimer::timeout, this, &LongPressHandler::onLongPressTimeout);
    
    // Setup scale animation for visual feedback (GT3.2)
    m_scaleAnimation = new QPropertyAnimation(this, "scale", this);
    m_scaleAnimation->setDuration(AnimationConfig::TOUCH_FEEDBACK);  // 200ms
    m_scaleAnimation->setEasingCurve(QEasingCurve::OutBack);  // Spring effect
}

LongPressHandler::~LongPressHandler()
{
    if (m_target) {
        m_target->removeEventFilter(this);
        // Remove shadow effect if we created it
        if (m_shadowEffect && m_target->graphicsEffect() == m_shadowEffect) {
            m_target->setGraphicsEffect(nullptr);
        }
    }
}

void LongPressHandler::setDuration(int duration)
{
    m_duration = duration;
}

void LongPressHandler::setEnabled(bool enabled)
{
    m_enabled = enabled;
    if (!enabled && m_isPressed) {
        cancelPress();
    }
}

void LongPressHandler::setVisualFeedbackEnabled(bool enabled)
{
    m_visualFeedbackEnabled = enabled;
}

void LongPressHandler::setScale(qreal scale)
{
    if (qFuzzyCompare(m_scale, scale)) return;
    
    m_scale = scale;
    applyScale(scale);
    emit scaleChanged(scale);
}

bool LongPressHandler::eventFilter(QObject* watched, QEvent* event)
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
            if (m_isPressed) {
                QMouseEvent* mouseEvent = static_cast<QMouseEvent*>(event);
                handleMouseMove(mouseEvent->pos());
            }
            break;
        }
        case QEvent::MouseButtonRelease: {
            if (m_isPressed) {
                handleMouseRelease();
            }
            break;
        }
        default:
            break;
    }
    
    return QObject::eventFilter(watched, event);
}

void LongPressHandler::handleMousePress(const QPoint& pos)
{
    m_pressPos = pos;
    m_isPressed = true;
    m_longPressTriggered = false;
    
    // Start long press timer (GT3.1 - 500ms)
    m_timer->start(m_duration);
    
    // Start visual feedback
    if (m_visualFeedbackEnabled) {
        startVisualFeedback();
    }
    
    emit pressStarted(pos);
}

void LongPressHandler::handleMouseMove(const QPoint& pos)
{
    if (!m_isPressed) return;
    
    // Calculate distance from press position
    int deltaX = pos.x() - m_pressPos.x();
    int deltaY = pos.y() - m_pressPos.y();
    double distance = std::sqrt(deltaX * deltaX + deltaY * deltaY);
    
    // Cancel if moved too far
    if (distance > m_moveThreshold) {
        cancelPress();
    }
}

void LongPressHandler::handleMouseRelease()
{
    if (!m_isPressed) return;
    
    // Stop timer if still running
    m_timer->stop();
    
    // Stop visual feedback
    if (m_visualFeedbackEnabled) {
        stopVisualFeedback();
    }
    
    // If long press wasn't triggered, emit cancelled
    if (!m_longPressTriggered) {
        emit pressCancelled();
    }
    
    m_isPressed = false;
}

void LongPressHandler::cancelPress()
{
    if (!m_isPressed) return;
    
    m_timer->stop();
    m_isPressed = false;
    
    if (m_visualFeedbackEnabled) {
        stopVisualFeedback();
    }
    
    emit pressCancelled();
}

void LongPressHandler::onLongPressTimeout()
{
    if (!m_isPressed) return;
    
    m_longPressTriggered = true;
    
    // Emit long press signal (GT3.3)
    emit longPressDetected(m_pressPos);
    
    // Keep visual feedback until release
}

void LongPressHandler::startVisualFeedback()
{
    // Animate scale to 1.05 (GT3.2)
    m_scaleAnimation->stop();
    m_scaleAnimation->setStartValue(m_scale);
    m_scaleAnimation->setEndValue(1.05);
    m_scaleAnimation->start();
    
    // Apply shadow elevation (GT3.2)
    applyShadowElevation(true);
}

void LongPressHandler::stopVisualFeedback()
{
    // Animate scale back to 1.0
    m_scaleAnimation->stop();
    m_scaleAnimation->setStartValue(m_scale);
    m_scaleAnimation->setEndValue(1.0);
    m_scaleAnimation->start();
    
    // Remove shadow elevation
    applyShadowElevation(false);
}

void LongPressHandler::applyScale(qreal scale)
{
    if (!m_target) return;
    
    // Apply scale transform to widget
    QTransform transform;
    transform.scale(scale, scale);
    
    // For QWidget, we need to use a different approach
    // The scale effect is achieved through the shadow and visual cues
    // Actual geometry changes are not applied to avoid layout issues
    Q_UNUSED(scale);
    
    m_target->update();
}

void LongPressHandler::applyShadowElevation(bool elevated)
{
    if (!m_target) return;
    
    if (elevated) {
        // Create or update shadow effect (GT3.2)
        if (!m_shadowEffect) {
            m_shadowEffect = new QGraphicsDropShadowEffect(m_target);
        }
        
        m_shadowEffect->setBlurRadius(16);
        m_shadowEffect->setOffset(0, 4);
        m_shadowEffect->setColor(QColor(0, 0, 0, 60));
        
        m_target->setGraphicsEffect(m_shadowEffect);
    } else {
        // Remove shadow effect
        if (m_target->graphicsEffect() == m_shadowEffect) {
            m_target->setGraphicsEffect(nullptr);
        }
    }
}
