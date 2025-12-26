#include "RippleEffect.h"
#include <QPainter>
#include <QPainterPath>
#include <QMouseEvent>
#include <QtMath>

RippleEffect::RippleEffect(QWidget* parent)
    : QWidget(parent)
    , isDark_(false)
    , duration_(AnimationConfig::RIPPLE_DURATION)  // 600ms (MI1.2)
    , animationTimer_(nullptr)
{
    init();
}

RippleEffect::~RippleEffect()
{
    if (animationTimer_) {
        animationTimer_->stop();
    }
}

void RippleEffect::init()
{
    // Make widget transparent and pass through mouse events
    setAttribute(Qt::WA_TransparentForMouseEvents, false);
    setAttribute(Qt::WA_TranslucentBackground);
    setMouseTracking(true);
    
    // Update colors based on theme
    updateColors();
    
    // Setup animation timer
    animationTimer_ = new QTimer(this);
    animationTimer_->setInterval(ANIMATION_INTERVAL);
    connect(animationTimer_, &QTimer::timeout, this, &RippleEffect::updateAnimation);
    
    // Resize to match parent
    if (parentWidget()) {
        resize(parentWidget()->size());
        parentWidget()->installEventFilter(this);
    }
}

void RippleEffect::updateColors()
{
    // Theme-aware ripple colors (MI1.3-MI1.4)
    if (isDark_) {
        rippleColor_ = QColor(RippleColors::RIPPLE_DARK);  // rgba(93, 173, 226, 0.4)
    } else {
        rippleColor_ = QColor(RippleColors::RIPPLE_LIGHT); // rgba(29, 136, 229, 0.3)
    }
}

void RippleEffect::startRipple(const QPoint& pos)
{
    // Calculate maximum radius (diagonal of widget)
    qreal maxRadius = qSqrt(qPow(width(), 2) + qPow(height(), 2));
    
    // Create new ripple
    Ripple ripple;
    ripple.center = pos;
    ripple.progress = 0.0;
    ripple.maxRadius = maxRadius;
    ripple.finished = false;
    
    ripples_.append(ripple);
    
    // Start animation if not already running
    if (!animationTimer_->isActive()) {
        animationTimer_->start();
    }
    
    update();
}

void RippleEffect::setDarkTheme(bool isDark)
{
    isDark_ = isDark;
    updateColors();
    update();
}

void RippleEffect::setRippleColor(const QColor& color)
{
    rippleColor_ = color;
    update();
}

void RippleEffect::setDuration(int duration)
{
    duration_ = duration;
}

RippleEffect* RippleEffect::install(QWidget* widget, bool isDark)
{
    if (!widget) {
        return nullptr;
    }
    
    RippleEffect* effect = new RippleEffect(widget);
    effect->setDarkTheme(isDark);
    effect->resize(widget->size());
    effect->lower();  // Put behind widget content but still visible
    effect->show();
    
    return effect;
}

bool RippleEffect::eventFilter(QObject* obj, QEvent* event)
{
    if (obj == parentWidget()) {
        switch (event->type()) {
            case QEvent::Resize:
                // Resize to match parent
                resize(parentWidget()->size());
                break;
                
            case QEvent::MouseButtonPress: {
                // Start ripple at mouse position
                QMouseEvent* mouseEvent = static_cast<QMouseEvent*>(event);
                startRipple(mouseEvent->pos());
                break;
            }
                
            default:
                break;
        }
    }
    
    return QWidget::eventFilter(obj, event);
}

void RippleEffect::updateAnimation()
{
    // Calculate progress step based on duration
    qreal step = static_cast<qreal>(ANIMATION_INTERVAL) / duration_;
    
    bool hasActiveRipples = false;
    
    // Update all ripples
    for (int i = 0; i < ripples_.size(); ++i) {
        if (!ripples_[i].finished) {
            ripples_[i].progress += step;
            
            if (ripples_[i].progress >= 1.0) {
                ripples_[i].progress = 1.0;
                ripples_[i].finished = true;
            } else {
                hasActiveRipples = true;
            }
        }
    }
    
    // Stop timer if no active ripples
    if (!hasActiveRipples) {
        animationTimer_->stop();
        // Schedule cleanup
        QTimer::singleShot(100, this, &RippleEffect::cleanupFinishedRipples);
    }
    
    update();
}

void RippleEffect::cleanupFinishedRipples()
{
    // Remove finished ripples
    ripples_.erase(
        std::remove_if(ripples_.begin(), ripples_.end(),
            [](const Ripple& r) { return r.finished; }),
        ripples_.end()
    );
}

qreal RippleEffect::easeOut(qreal t) const
{
    // Ease-out function: 1 - (1 - t)^3 (MI1.2)
    return 1.0 - qPow(1.0 - t, 3);
}

void RippleEffect::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event);
    
    if (ripples_.isEmpty()) {
        return;
    }
    
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    
    // Clip to parent widget bounds
    QPainterPath clipPath;
    clipPath.addRect(rect());
    painter.setClipPath(clipPath);
    
    // Draw each ripple
    for (const Ripple& ripple : ripples_) {
        // Calculate current radius with ease-out (MI1.2)
        qreal easedProgress = easeOut(ripple.progress);
        qreal currentRadius = ripple.maxRadius * easedProgress;
        
        // Calculate opacity (fade out as ripple expands)
        qreal opacity = 1.0 - easedProgress;
        
        // Create radial gradient from cursor position (MI1.1)
        QRadialGradient gradient(ripple.center, currentRadius);
        
        QColor centerColor = rippleColor_;
        centerColor.setAlphaF(centerColor.alphaF() * opacity);
        
        QColor edgeColor = rippleColor_;
        edgeColor.setAlphaF(0);
        
        gradient.setColorAt(0.0, centerColor);
        gradient.setColorAt(0.7, centerColor);
        gradient.setColorAt(1.0, edgeColor);
        
        // Draw ripple circle
        painter.setBrush(gradient);
        painter.setPen(Qt::NoPen);
        painter.drawEllipse(ripple.center, static_cast<int>(currentRadius), static_cast<int>(currentRadius));
    }
}
