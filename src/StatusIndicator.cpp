#include "StatusIndicator.h"
#include "StyleEngine.h"
#include <QPainter>
#include <QPainterPath>
#include <QDebug>

StatusIndicator::StatusIndicator(QWidget* parent)
    : QWidget(parent)
    , m_status(UserStatus::Offline)
    , m_isDarkTheme(true)
    , m_pulseEnabled(true)
    , m_isTyping(false)
    , m_currentColor(QColor(StatusColors::OFFLINE_DARK))
    , m_scale(1.0)
    , m_pulseOpacity(1.0)
    , m_colorAnimation(nullptr)
    , m_pulseAnimation(nullptr)
    , m_typingPulseAnimation(nullptr)
    , m_pulseTimer(nullptr)
{
    // Set fixed size per CP2.5 (8px indicator)
    setFixedSize(StatusColors::INDICATOR_SIZE, StatusColors::INDICATOR_SIZE);
    
    // Enable transparency
    setAttribute(Qt::WA_TranslucentBackground);
    
    setupAnimations();
}

StatusIndicator::~StatusIndicator()
{
    stopPulseAnimation();
    stopTypingPulse();
}

void StatusIndicator::setupAnimations()
{
    // Color transition animation (MI4.1)
    // Duration: 300ms for status color change
    m_colorAnimation = new QPropertyAnimation(this, "currentColor", this);
    m_colorAnimation->setDuration(AnimationConfig::STATUS_TRANSITION);
    m_colorAnimation->setEasingCurve(QEasingCurve::OutQuad);
    
    connect(m_colorAnimation, &QPropertyAnimation::finished, [this]() {
        // Start pulse animation if online and pulse enabled
        if (m_status == UserStatus::Online && m_pulseEnabled) {
            startPulseAnimation();
        }
    });
    
    // Pulse animation for online status (MI4.2)
    // Scale: 1 → 1.15 → 1
    m_pulseAnimation = new QSequentialAnimationGroup(this);
    
    QPropertyAnimation* scaleUp = new QPropertyAnimation(this, "scale");
    scaleUp->setDuration(AnimationConfig::STATUS_TRANSITION / 2);
    scaleUp->setStartValue(1.0);
    scaleUp->setEndValue(1.15);
    scaleUp->setEasingCurve(QEasingCurve::OutQuad);
    
    QPropertyAnimation* scaleDown = new QPropertyAnimation(this, "scale");
    scaleDown->setDuration(AnimationConfig::STATUS_TRANSITION / 2);
    scaleDown->setStartValue(1.15);
    scaleDown->setEndValue(1.0);
    scaleDown->setEasingCurve(QEasingCurve::InQuad);
    
    m_pulseAnimation->addAnimation(scaleUp);
    m_pulseAnimation->addAnimation(scaleDown);
    
    // Typing pulse animation (MI4.3)
    // Opacity: 0.7 → 1 over 500ms, infinite
    m_typingPulseAnimation = new QPropertyAnimation(this, "pulseOpacity", this);
    m_typingPulseAnimation->setDuration(AnimationConfig::TYPING_PULSE);
    m_typingPulseAnimation->setStartValue(0.7);
    m_typingPulseAnimation->setEndValue(1.0);
    m_typingPulseAnimation->setEasingCurve(QEasingCurve::InOutQuad);
    
    // Loop typing pulse
    connect(m_typingPulseAnimation, &QPropertyAnimation::finished, [this]() {
        if (m_isTyping) {
            // Reverse direction
            qreal start = m_typingPulseAnimation->startValue().toReal();
            qreal end = m_typingPulseAnimation->endValue().toReal();
            m_typingPulseAnimation->setStartValue(end);
            m_typingPulseAnimation->setEndValue(start);
            m_typingPulseAnimation->start();
        }
    });
    
    // Timer for periodic pulse (optional continuous pulse)
    m_pulseTimer = new QTimer(this);
    m_pulseTimer->setInterval(2000);  // Pulse every 2 seconds
    connect(m_pulseTimer, &QTimer::timeout, [this]() {
        if (m_status == UserStatus::Online && m_pulseEnabled && !m_isTyping) {
            startPulseAnimation();
        }
    });
}

void StatusIndicator::setStatus(UserStatus status, bool animate)
{
    if (m_status == status) return;
    
    // UserStatus oldStatus = m_status;  // Reserved for future use
    m_status = status;
    
    // Stop any ongoing animations
    stopPulseAnimation();
    stopTypingPulse();
    
    // Get target color
    QColor targetColor = getStatusColor(status);
    
    if (animate) {
        // Animate color transition (MI4.1)
        startColorTransition(targetColor);
    } else {
        // Immediate change
        m_currentColor = targetColor;
        update();
        
        // Start pulse if online
        if (status == UserStatus::Online && m_pulseEnabled) {
            startPulseAnimation();
        }
    }
    
    emit statusChanged(status);
}

void StatusIndicator::setDarkTheme(bool isDark)
{
    if (m_isDarkTheme == isDark) return;
    
    m_isDarkTheme = isDark;
    
    // Update current color for new theme
    m_currentColor = getStatusColor(m_status);
    update();
}

void StatusIndicator::setPulseEnabled(bool enabled)
{
    m_pulseEnabled = enabled;
    
    if (!enabled) {
        stopPulseAnimation();
    } else if (m_status == UserStatus::Online) {
        startPulseAnimation();
    }
}

void StatusIndicator::startTypingPulse()
{
    if (m_isTyping) return;
    
    m_isTyping = true;
    stopPulseAnimation();
    
    // Start typing pulse animation (MI4.3)
    m_typingPulseAnimation->setStartValue(0.7);
    m_typingPulseAnimation->setEndValue(1.0);
    m_typingPulseAnimation->start();
}

void StatusIndicator::stopTypingPulse()
{
    m_isTyping = false;
    
    if (m_typingPulseAnimation->state() == QAbstractAnimation::Running) {
        m_typingPulseAnimation->stop();
    }
    
    m_pulseOpacity = 1.0;
    update();
}

void StatusIndicator::setCurrentColor(const QColor& color)
{
    if (m_currentColor != color) {
        m_currentColor = color;
        update();
    }
}

void StatusIndicator::setScale(qreal scale)
{
    if (!qFuzzyCompare(m_scale, scale)) {
        m_scale = scale;
        update();
    }
}

void StatusIndicator::setPulseOpacity(qreal opacity)
{
    if (!qFuzzyCompare(m_pulseOpacity, opacity)) {
        m_pulseOpacity = opacity;
        update();
    }
}

QSize StatusIndicator::sizeHint() const
{
    // CP2.5: 8px indicator size
    return QSize(StatusColors::INDICATOR_SIZE, StatusColors::INDICATOR_SIZE);
}

void StatusIndicator::paintEvent(QPaintEvent* /*event*/)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    
    // Calculate scaled size
    int baseSize = StatusColors::INDICATOR_SIZE;
    qreal scaledSize = baseSize * m_scale;
    qreal offset = (baseSize - scaledSize) / 2.0;
    
    QRectF indicatorRect(offset, offset, scaledSize, scaledSize);
    
    // Apply opacity for typing pulse
    painter.setOpacity(m_pulseOpacity);
    
    // Draw indicator circle
    painter.setPen(Qt::NoPen);
    
    // Create gradient for depth effect
    QRadialGradient gradient(indicatorRect.center(), scaledSize / 2);
    gradient.setColorAt(0, m_currentColor.lighter(120));
    gradient.setColorAt(1, m_currentColor);
    
    painter.setBrush(gradient);
    painter.drawEllipse(indicatorRect);
    
    // Draw Do Not Disturb symbol if needed
    if (m_status == UserStatus::DoNotDisturb) {
        painter.setPen(QPen(Qt::white, 1.5));
        qreal lineY = indicatorRect.center().y();
        qreal lineMargin = scaledSize * 0.25;
        painter.drawLine(
            QPointF(indicatorRect.left() + lineMargin, lineY),
            QPointF(indicatorRect.right() - lineMargin, lineY)
        );
    }
}

void StatusIndicator::startColorTransition(const QColor& targetColor)
{
    m_colorAnimation->stop();
    m_colorAnimation->setStartValue(m_currentColor);
    m_colorAnimation->setEndValue(targetColor);
    m_colorAnimation->start();
}

void StatusIndicator::startPulseAnimation()
{
    if (m_pulseAnimation->state() == QAbstractAnimation::Running) {
        return;
    }
    
    // Reset scale
    m_scale = 1.0;
    
    // Start pulse animation (MI4.2)
    m_pulseAnimation->start();
    
    // Start periodic pulse timer
    if (!m_pulseTimer->isActive()) {
        m_pulseTimer->start();
    }
}

void StatusIndicator::stopPulseAnimation()
{
    if (m_pulseAnimation->state() == QAbstractAnimation::Running) {
        m_pulseAnimation->stop();
    }
    
    if (m_pulseTimer->isActive()) {
        m_pulseTimer->stop();
    }
    
    m_scale = 1.0;
    update();
}

QColor StatusIndicator::getStatusColor(UserStatus status) const
{
    switch (status) {
        case UserStatus::Online:
            return QColor(m_isDarkTheme ? StatusColors::ONLINE_DARK : StatusColors::ONLINE_LIGHT);
        case UserStatus::Away:
            return QColor(m_isDarkTheme ? StatusColors::AWAY_DARK : StatusColors::AWAY_LIGHT);
        case UserStatus::Offline:
            return QColor(m_isDarkTheme ? StatusColors::OFFLINE_DARK : StatusColors::OFFLINE_LIGHT);
        case UserStatus::DoNotDisturb:
            return QColor(m_isDarkTheme ? StatusColors::DND_DARK : StatusColors::DND_LIGHT);
        default:
            return QColor(m_isDarkTheme ? StatusColors::OFFLINE_DARK : StatusColors::OFFLINE_LIGHT);
    }
}
