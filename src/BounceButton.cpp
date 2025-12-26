#include "BounceButton.h"
#include "RippleEffect.h"
#include <QPainter>
#include <QMouseEvent>
#include <QStyleOptionButton>
#include <QStyle>

BounceButton::BounceButton(QWidget* parent)
    : QPushButton(parent)
    , bounceEnabled_(true)
    , rippleEnabled_(true)
    , isDark_(false)
    , bounceScale_(DEFAULT_BOUNCE_SCALE)
    , bounceDuration_(AnimationConfig::BOUNCE_DURATION)  // 200ms (MI1.6)
    , currentScale_(1.0)
    , bounceAnimation_(nullptr)
{
    init();
}

BounceButton::BounceButton(const QString& text, QWidget* parent)
    : QPushButton(text, parent)
    , bounceEnabled_(true)
    , rippleEnabled_(true)
    , isDark_(false)
    , bounceScale_(DEFAULT_BOUNCE_SCALE)
    , bounceDuration_(AnimationConfig::BOUNCE_DURATION)  // 200ms (MI1.6)
    , currentScale_(1.0)
    , bounceAnimation_(nullptr)
{
    init();
}

BounceButton::BounceButton(const QIcon& icon, const QString& text, QWidget* parent)
    : QPushButton(icon, text, parent)
    , bounceEnabled_(true)
    , rippleEnabled_(true)
    , isDark_(false)
    , bounceScale_(DEFAULT_BOUNCE_SCALE)
    , bounceDuration_(AnimationConfig::BOUNCE_DURATION)  // 200ms (MI1.6)
    , currentScale_(1.0)
    , bounceAnimation_(nullptr)
{
    init();
}

BounceButton::~BounceButton()
{
    if (bounceAnimation_) {
        bounceAnimation_->stop();
    }
}

void BounceButton::init()
{
    // Setup bounce animation
    bounceAnimation_ = new QPropertyAnimation(this, "scale", this);
    bounceAnimation_->setDuration(bounceDuration_);
    
    // Use spring easing for bounce effect
    bounceAnimation_->setEasingCurve(QEasingCurve::OutBack);
    
    // Enable mouse tracking for hover events
    setMouseTracking(true);
    
    // Install ripple effect if enabled
    if (rippleEnabled_) {
        RippleEffect::install(this, isDark_);
    }
}

void BounceButton::setBounceEnabled(bool enabled)
{
    bounceEnabled_ = enabled;
    if (!enabled && bounceAnimation_->state() == QAbstractAnimation::Running) {
        bounceAnimation_->stop();
        setScale(1.0);
    }
}

void BounceButton::setRippleEnabled(bool enabled)
{
    rippleEnabled_ = enabled;
    // Note: Ripple effect is managed separately
}

void BounceButton::setDarkTheme(bool isDark)
{
    isDark_ = isDark;
    // Update ripple effect theme if it exists
    RippleEffect* ripple = findChild<RippleEffect*>();
    if (ripple) {
        ripple->setDarkTheme(isDark);
    }
}

void BounceButton::setBounceScale(qreal scale)
{
    bounceScale_ = scale;
}

void BounceButton::setBounceDuration(int duration)
{
    bounceDuration_ = duration;
    bounceAnimation_->setDuration(duration);
}

void BounceButton::setScale(qreal scale)
{
    currentScale_ = scale;
    update();
}

void BounceButton::startBounceIn()
{
    if (!bounceEnabled_) {
        return;
    }
    
    bounceAnimation_->stop();
    bounceAnimation_->setStartValue(currentScale_);
    bounceAnimation_->setEndValue(bounceScale_);  // Scale to 1.05 (MI1.5)
    bounceAnimation_->setEasingCurve(QEasingCurve::OutBack);
    bounceAnimation_->start();
}

void BounceButton::startBounceOut()
{
    if (!bounceEnabled_) {
        return;
    }
    
    bounceAnimation_->stop();
    bounceAnimation_->setStartValue(currentScale_);
    bounceAnimation_->setEndValue(1.0);  // Scale back to 1.0 (MI1.5)
    bounceAnimation_->setEasingCurve(QEasingCurve::OutQuad);
    bounceAnimation_->start();
}

void BounceButton::enterEvent(QEnterEvent* event)
{
    QPushButton::enterEvent(event);
    startBounceIn();
}

void BounceButton::leaveEvent(QEvent* event)
{
    QPushButton::leaveEvent(event);
    startBounceOut();
}

void BounceButton::mousePressEvent(QMouseEvent* event)
{
    QPushButton::mousePressEvent(event);
    
    // Trigger ripple effect at click position
    if (rippleEnabled_) {
        RippleEffect* ripple = findChild<RippleEffect*>();
        if (ripple) {
            ripple->startRipple(event->pos());
        }
    }
}

void BounceButton::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event);
    
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    
    // Apply scale transformation centered on button
    QPointF center = rect().center();
    painter.translate(center);
    painter.scale(currentScale_, currentScale_);
    painter.translate(-center);
    
    // Draw the button using the default style
    QStyleOptionButton option;
    initStyleOption(&option);
    
    // Adjust the rect for the scaled size
    style()->drawControl(QStyle::CE_PushButton, &option, &painter, this);
}
