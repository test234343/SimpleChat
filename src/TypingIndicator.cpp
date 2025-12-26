#include "TypingIndicator.h"
#include <QPainter>
#include <QPainterPath>

TypingIndicator::TypingIndicator(QWidget* parent)
    : QWidget(parent)
    , isAnimating_(false)
    , isDark_(false)
    , pulseEnabled_(true)
    , dotSize_(8)
    , spacing_(4)
    , pulseOpacity_(1.0)
    , animationTimer_(nullptr)
    , pulseAnimation_(nullptr)
    , animationPhase_(0)
{
    init();
}

TypingIndicator::~TypingIndicator()
{
    stop();
}

void TypingIndicator::init()
{
    setAttribute(Qt::WA_TranslucentBackground);
    updateColors();
    
    // Setup animation timer
    // Delay between dots: 200ms (AnimationConfig::TYPING_DOT_DELAY)
    // Total cycle: 6 phases * 100ms = 600ms
    animationTimer_ = new QTimer(this);
    animationTimer_->setInterval(ANIMATION_INTERVAL);
    connect(animationTimer_, &QTimer::timeout, this, &TypingIndicator::updateAnimation);
    
    // Setup pulse animation (MI4.3)
    // Opacity: 0.7 → 1 over 500ms
    pulseAnimation_ = new QPropertyAnimation(this, "pulseOpacity", this);
    pulseAnimation_->setDuration(AnimationConfig::TYPING_PULSE);
    pulseAnimation_->setStartValue(0.7);
    pulseAnimation_->setEndValue(1.0);
    pulseAnimation_->setEasingCurve(QEasingCurve::InOutQuad);
    
    // Loop pulse animation
    connect(pulseAnimation_, &QPropertyAnimation::finished, [this]() {
        if (isAnimating_ && pulseEnabled_) {
            // Reverse direction for continuous pulse
            qreal start = pulseAnimation_->startValue().toReal();
            qreal end = pulseAnimation_->endValue().toReal();
            pulseAnimation_->setStartValue(end);
            pulseAnimation_->setEndValue(start);
            pulseAnimation_->start();
        }
    });
    
    // Set size based on dots
    updateGeometry();
}

void TypingIndicator::updateColors()
{
    if (isDark_) {
        dotColor_ = QColor(ThemePalette::ACCENT_LIGHT);
    } else {
        dotColor_ = QColor(ThemePalette::ACCENT_PRIMARY);
    }
}

void TypingIndicator::start()
{
    if (!isAnimating_) {
        isAnimating_ = true;
        animationPhase_ = 0;
        animationTimer_->start();
        
        // Start pulse animation if enabled (MI4.3)
        if (pulseEnabled_) {
            startPulseAnimation();
        }
        
        update();
    }
}

void TypingIndicator::stop()
{
    if (isAnimating_) {
        isAnimating_ = false;
        animationTimer_->stop();
        stopPulseAnimation();
        animationPhase_ = 0;
        pulseOpacity_ = 1.0;
        update();
    }
}

void TypingIndicator::setDarkTheme(bool isDark)
{
    isDark_ = isDark;
    updateColors();
    update();
}

void TypingIndicator::setDotColor(const QColor& color)
{
    dotColor_ = color;
    update();
}

void TypingIndicator::setDotSize(int size)
{
    dotSize_ = size;
    updateGeometry();
    update();
}

void TypingIndicator::setSpacing(int spacing)
{
    spacing_ = spacing;
    updateGeometry();
    update();
}

void TypingIndicator::setPulseEnabled(bool enabled)
{
    pulseEnabled_ = enabled;
    
    if (isAnimating_) {
        if (enabled) {
            startPulseAnimation();
        } else {
            stopPulseAnimation();
        }
    }
}

void TypingIndicator::setPulseOpacity(qreal opacity)
{
    if (!qFuzzyCompare(pulseOpacity_, opacity)) {
        pulseOpacity_ = opacity;
        update();
    }
}

void TypingIndicator::startPulseAnimation()
{
    if (pulseAnimation_->state() != QAbstractAnimation::Running) {
        pulseAnimation_->setStartValue(0.7);
        pulseAnimation_->setEndValue(1.0);
        pulseAnimation_->start();
    }
}

void TypingIndicator::stopPulseAnimation()
{
    if (pulseAnimation_->state() == QAbstractAnimation::Running) {
        pulseAnimation_->stop();
    }
    pulseOpacity_ = 1.0;
}

QSize TypingIndicator::sizeHint() const
{
    int width = DOT_COUNT * dotSize_ + (DOT_COUNT - 1) * spacing_ + 8;  // +8 for padding
    int height = static_cast<int>(dotSize_ * MAX_SCALE) + 8;  // +8 for padding
    return QSize(width, height);
}

QSize TypingIndicator::minimumSizeHint() const
{
    return sizeHint();
}

void TypingIndicator::updateAnimation()
{
    // Advance animation phase (0-5 for wave effect)
    animationPhase_ = (animationPhase_ + 1) % 6;
    update();
}

qreal TypingIndicator::calculateDotScale(int dotIndex) const
{
    if (!isAnimating_) {
        return MIN_SCALE;
    }
    
    // Wave animation: each dot has a phase offset
    // Phase 0-1: dot 0 scales up/down
    // Phase 2-3: dot 1 scales up/down
    // Phase 4-5: dot 2 scales up/down
    
    int dotPhase = animationPhase_ - (dotIndex * 2);
    
    // Wrap around for continuous wave
    if (dotPhase < 0) {
        dotPhase += 6;
    }
    
    // Scale calculation based on phase
    // Phase 0: scaling up
    // Phase 1: scaling down
    // Other phases: at minimum scale
    
    if (dotPhase == 0) {
        return MAX_SCALE;  // At peak
    } else if (dotPhase == 1) {
        return (MIN_SCALE + MAX_SCALE) / 2;  // Coming down
    } else if (dotPhase == 5) {
        return (MIN_SCALE + MAX_SCALE) / 2;  // Going up
    }
    
    return MIN_SCALE;
}

void TypingIndicator::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event);
    
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    
    // Apply pulse opacity (MI4.3)
    painter.setOpacity(pulseOpacity_);
    
    // Calculate starting position to center dots
    int totalWidth = DOT_COUNT * dotSize_ + (DOT_COUNT - 1) * spacing_;
    int startX = (width() - totalWidth) / 2;
    int centerY = height() / 2;
    
    // Draw each dot with its current scale
    for (int i = 0; i < DOT_COUNT; ++i) {
        qreal scale = calculateDotScale(i);
        qreal scaledSize = dotSize_ * scale;
        
        // Calculate position (centered)
        qreal x = startX + i * (dotSize_ + spacing_) + (dotSize_ - scaledSize) / 2;
        qreal y = centerY - scaledSize / 2;
        
        // Draw dot
        painter.setBrush(dotColor_);
        painter.setPen(Qt::NoPen);
        painter.drawEllipse(QRectF(x, y, scaledSize, scaledSize));
    }
}
