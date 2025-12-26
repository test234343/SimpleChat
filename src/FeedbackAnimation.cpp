#include "FeedbackAnimation.h"
#include "StyleEngine.h"
#include <QPainter>
#include <QPainterPath>
#include <QGraphicsOpacityEffect>
#include <QDebug>

FeedbackAnimation::FeedbackAnimation(QWidget* parent)
    : QWidget(parent)
    , m_type(FeedbackType::Success)
    , m_isDarkTheme(true)
    , m_isAnimating(false)
    , m_scale(1.0)
    , m_rotation(0.0)
    , m_opacity(1.0)
    , m_bounceAnimation(nullptr)
    , m_shakeAnimation(nullptr)
    , m_pulseAnimation(nullptr)
{
    setFixedSize(32, 32);
    setAttribute(Qt::WA_TranslucentBackground);
    setupAnimations();
}

FeedbackAnimation::~FeedbackAnimation()
{
    stop();
}

void FeedbackAnimation::setupAnimations()
{
    // Success bounce animation (CP3.1-CP3.2)
    // Scale: 0 → 1.2 → 1 (bounce effect)
    m_bounceAnimation = new QSequentialAnimationGroup(this);
    
    QPropertyAnimation* scaleUp = new QPropertyAnimation(this, "scale");
    scaleUp->setDuration(AnimationConfig::SUCCESS_BOUNCE * 2 / 3);
    scaleUp->setStartValue(0.0);
    scaleUp->setEndValue(1.2);
    scaleUp->setEasingCurve(QEasingCurve::OutQuad);
    
    QPropertyAnimation* scaleDown = new QPropertyAnimation(this, "scale");
    scaleDown->setDuration(AnimationConfig::SUCCESS_BOUNCE / 3);
    scaleDown->setStartValue(1.2);
    scaleDown->setEndValue(1.0);
    scaleDown->setEasingCurve(QEasingCurve::InQuad);
    
    m_bounceAnimation->addAnimation(scaleUp);
    m_bounceAnimation->addAnimation(scaleDown);
    
    connect(m_bounceAnimation, &QSequentialAnimationGroup::finished, [this]() {
        m_isAnimating = false;
        emit animationFinished();
    });
    
    // Error shake animation (CP3.3-CP3.4)
    // Rotation: 0 → -3 → 3 → -3 → 3 → 0
    m_shakeAnimation = new QSequentialAnimationGroup(this);
    
    int shakeDuration = AnimationConfig::ERROR_SHAKE / 6;
    
    for (int i = 0; i < 3; ++i) {
        QPropertyAnimation* shakeLeft = new QPropertyAnimation(this, "rotation");
        shakeLeft->setDuration(shakeDuration);
        shakeLeft->setStartValue(i == 0 ? 0.0 : 3.0);
        shakeLeft->setEndValue(-3.0);
        shakeLeft->setEasingCurve(QEasingCurve::InOutQuad);
        
        QPropertyAnimation* shakeRight = new QPropertyAnimation(this, "rotation");
        shakeRight->setDuration(shakeDuration);
        shakeRight->setStartValue(-3.0);
        shakeRight->setEndValue(i == 2 ? 0.0 : 3.0);
        shakeRight->setEasingCurve(QEasingCurve::InOutQuad);
        
        m_shakeAnimation->addAnimation(shakeLeft);
        m_shakeAnimation->addAnimation(shakeRight);
    }
    
    connect(m_shakeAnimation, &QSequentialAnimationGroup::finished, [this]() {
        m_isAnimating = false;
        m_rotation = 0.0;
        emit animationFinished();
    });
    
    // Warning pulse animation (CP3.5-CP3.6)
    // Opacity: 0.7 ↔ 1, infinite
    m_pulseAnimation = new QPropertyAnimation(this, "opacity", this);
    m_pulseAnimation->setDuration(500);
    m_pulseAnimation->setStartValue(0.7);
    m_pulseAnimation->setEndValue(1.0);
    m_pulseAnimation->setEasingCurve(QEasingCurve::InOutQuad);
    
    connect(m_pulseAnimation, &QPropertyAnimation::finished, [this]() {
        if (m_isAnimating && m_type == FeedbackType::Warning) {
            // Reverse direction for continuous pulse
            qreal start = m_pulseAnimation->startValue().toReal();
            qreal end = m_pulseAnimation->endValue().toReal();
            m_pulseAnimation->setStartValue(end);
            m_pulseAnimation->setEndValue(start);
            m_pulseAnimation->start();
        }
    });
}

void FeedbackAnimation::showSuccess(int duration)
{
    stop();
    m_type = FeedbackType::Success;
    m_isAnimating = true;
    m_scale = 0.0;
    
    // Adjust animation duration if different from default
    if (duration != AnimationConfig::SUCCESS_BOUNCE) {
        auto* scaleUp = qobject_cast<QPropertyAnimation*>(m_bounceAnimation->animationAt(0));
        auto* scaleDown = qobject_cast<QPropertyAnimation*>(m_bounceAnimation->animationAt(1));
        if (scaleUp && scaleDown) {
            scaleUp->setDuration(duration * 2 / 3);
            scaleDown->setDuration(duration / 3);
        }
    }
    
    show();
    m_bounceAnimation->start();
}

void FeedbackAnimation::showError(int duration)
{
    stop();
    m_type = FeedbackType::Error;
    m_isAnimating = true;
    m_scale = 1.0;
    m_rotation = 0.0;
    
    // Adjust animation duration if different from default
    if (duration != AnimationConfig::ERROR_SHAKE) {
        int shakeDuration = duration / 6;
        for (int i = 0; i < m_shakeAnimation->animationCount(); ++i) {
            auto* anim = qobject_cast<QPropertyAnimation*>(m_shakeAnimation->animationAt(i));
            if (anim) {
                anim->setDuration(shakeDuration);
            }
        }
    }
    
    show();
    m_shakeAnimation->start();
}

void FeedbackAnimation::showWarning()
{
    stop();
    m_type = FeedbackType::Warning;
    m_isAnimating = true;
    m_scale = 1.0;
    m_opacity = 1.0;
    
    show();
    m_pulseAnimation->setStartValue(0.7);
    m_pulseAnimation->setEndValue(1.0);
    m_pulseAnimation->start();
}

void FeedbackAnimation::stop()
{
    m_isAnimating = false;
    
    if (m_bounceAnimation->state() == QAbstractAnimation::Running) {
        m_bounceAnimation->stop();
    }
    if (m_shakeAnimation->state() == QAbstractAnimation::Running) {
        m_shakeAnimation->stop();
    }
    if (m_pulseAnimation->state() == QAbstractAnimation::Running) {
        m_pulseAnimation->stop();
    }
    
    m_scale = 1.0;
    m_rotation = 0.0;
    m_opacity = 1.0;
    update();
}

void FeedbackAnimation::setDarkTheme(bool isDark)
{
    m_isDarkTheme = isDark;
    update();
}

void FeedbackAnimation::setType(FeedbackType type)
{
    m_type = type;
    update();
}

void FeedbackAnimation::setScale(qreal scale)
{
    if (!qFuzzyCompare(m_scale, scale)) {
        m_scale = scale;
        update();
    }
}

void FeedbackAnimation::setRotation(qreal rotation)
{
    if (!qFuzzyCompare(m_rotation, rotation)) {
        m_rotation = rotation;
        update();
    }
}

void FeedbackAnimation::setOpacity(qreal opacity)
{
    if (!qFuzzyCompare(m_opacity, opacity)) {
        m_opacity = opacity;
        update();
    }
}

QSize FeedbackAnimation::sizeHint() const
{
    return QSize(32, 32);
}

void FeedbackAnimation::paintEvent(QPaintEvent* /*event*/)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    
    // Apply transformations
    painter.setOpacity(m_opacity);
    
    QRectF rect = this->rect();
    QPointF center = rect.center();
    
    // Apply scale and rotation
    painter.translate(center);
    painter.scale(m_scale, m_scale);
    painter.rotate(m_rotation);
    painter.translate(-center);
    
    // Get color based on type and theme
    QColor color = getColor();
    
    // Draw background circle
    painter.setBrush(color);
    painter.setPen(Qt::NoPen);
    painter.drawEllipse(rect.adjusted(2, 2, -2, -2));
    
    // Draw icon
    painter.setPen(QPen(Qt::white, 2.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.setBrush(Qt::NoBrush);
    
    QRectF iconRect = rect.adjusted(8, 8, -8, -8);
    
    switch (m_type) {
        case FeedbackType::Success:
            drawCheckmark(painter, iconRect);
            break;
        case FeedbackType::Error:
            drawCross(painter, iconRect);
            break;
        case FeedbackType::Warning:
            drawExclamation(painter, iconRect);
            break;
    }
}

void FeedbackAnimation::drawCheckmark(QPainter& painter, const QRectF& rect)
{
    QPainterPath path;
    path.moveTo(rect.left(), rect.center().y());
    path.lineTo(rect.left() + rect.width() * 0.35, rect.bottom());
    path.lineTo(rect.right(), rect.top());
    painter.drawPath(path);
}

void FeedbackAnimation::drawCross(QPainter& painter, const QRectF& rect)
{
    painter.drawLine(rect.topLeft(), rect.bottomRight());
    painter.drawLine(rect.topRight(), rect.bottomLeft());
}

void FeedbackAnimation::drawExclamation(QPainter& painter, const QRectF& rect)
{
    // Draw exclamation mark
    qreal centerX = rect.center().x();
    
    // Line part
    painter.drawLine(QPointF(centerX, rect.top()), 
                     QPointF(centerX, rect.bottom() - rect.height() * 0.35));
    
    // Dot part
    painter.setBrush(Qt::white);
    qreal dotY = rect.bottom() - rect.height() * 0.1;
    painter.drawEllipse(QPointF(centerX, dotY), 2, 2);
}

QColor FeedbackAnimation::getColor() const
{
    switch (m_type) {
        case FeedbackType::Success:
            return QColor(m_isDarkTheme ? FeedbackColors::SUCCESS_DARK : FeedbackColors::SUCCESS_LIGHT);
        case FeedbackType::Error:
            return QColor(m_isDarkTheme ? FeedbackColors::ERROR_DARK : FeedbackColors::ERROR_LIGHT);
        case FeedbackType::Warning:
            return QColor(m_isDarkTheme ? FeedbackColors::WARNING_DARK : FeedbackColors::WARNING_LIGHT);
        default:
            return QColor(m_isDarkTheme ? FeedbackColors::SUCCESS_DARK : FeedbackColors::SUCCESS_LIGHT);
    }
}

// ============================================================================
// Helper functions for applying animations to any widget
// ============================================================================

void applyShakeAnimation(QWidget* widget, int duration)
{
    if (!widget) return;
    
    QSequentialAnimationGroup* shakeGroup = new QSequentialAnimationGroup(widget);
    
    QPoint originalPos = widget->pos();
    int shakeDuration = duration / 6;
    int shakeAmount = 5;
    
    for (int i = 0; i < 3; ++i) {
        QPropertyAnimation* shakeLeft = new QPropertyAnimation(widget, "pos");
        shakeLeft->setDuration(shakeDuration);
        shakeLeft->setStartValue(i == 0 ? originalPos : QPoint(originalPos.x() + shakeAmount, originalPos.y()));
        shakeLeft->setEndValue(QPoint(originalPos.x() - shakeAmount, originalPos.y()));
        shakeLeft->setEasingCurve(QEasingCurve::InOutQuad);
        
        QPropertyAnimation* shakeRight = new QPropertyAnimation(widget, "pos");
        shakeRight->setDuration(shakeDuration);
        shakeRight->setStartValue(QPoint(originalPos.x() - shakeAmount, originalPos.y()));
        shakeRight->setEndValue(i == 2 ? originalPos : QPoint(originalPos.x() + shakeAmount, originalPos.y()));
        shakeRight->setEasingCurve(QEasingCurve::InOutQuad);
        
        shakeGroup->addAnimation(shakeLeft);
        shakeGroup->addAnimation(shakeRight);
    }
    
    shakeGroup->start(QAbstractAnimation::DeleteWhenStopped);
}

void applyBounceAnimation(QWidget* widget, int duration)
{
    if (!widget) return;
    
    QSequentialAnimationGroup* bounceGroup = new QSequentialAnimationGroup(widget);
    
    QSize originalSize = widget->size();
    QPoint originalPos = widget->pos();
    
    // Scale up
    QParallelAnimationGroup* scaleUp = new QParallelAnimationGroup();
    
    QPropertyAnimation* sizeUp = new QPropertyAnimation(widget, "size");
    sizeUp->setDuration(duration * 2 / 3);
    sizeUp->setStartValue(originalSize);
    sizeUp->setEndValue(QSize(originalSize.width() * 1.2, originalSize.height() * 1.2));
    sizeUp->setEasingCurve(QEasingCurve::OutQuad);
    
    QPropertyAnimation* posUp = new QPropertyAnimation(widget, "pos");
    posUp->setDuration(duration * 2 / 3);
    posUp->setStartValue(originalPos);
    posUp->setEndValue(QPoint(originalPos.x() - originalSize.width() * 0.1, 
                              originalPos.y() - originalSize.height() * 0.1));
    posUp->setEasingCurve(QEasingCurve::OutQuad);
    
    scaleUp->addAnimation(sizeUp);
    scaleUp->addAnimation(posUp);
    
    // Scale down
    QParallelAnimationGroup* scaleDown = new QParallelAnimationGroup();
    
    QPropertyAnimation* sizeDown = new QPropertyAnimation(widget, "size");
    sizeDown->setDuration(duration / 3);
    sizeDown->setStartValue(QSize(originalSize.width() * 1.2, originalSize.height() * 1.2));
    sizeDown->setEndValue(originalSize);
    sizeDown->setEasingCurve(QEasingCurve::InQuad);
    
    QPropertyAnimation* posDown = new QPropertyAnimation(widget, "pos");
    posDown->setDuration(duration / 3);
    posDown->setStartValue(QPoint(originalPos.x() - originalSize.width() * 0.1, 
                                  originalPos.y() - originalSize.height() * 0.1));
    posDown->setEndValue(originalPos);
    posDown->setEasingCurve(QEasingCurve::InQuad);
    
    scaleDown->addAnimation(sizeDown);
    scaleDown->addAnimation(posDown);
    
    bounceGroup->addAnimation(scaleUp);
    bounceGroup->addAnimation(scaleDown);
    
    bounceGroup->start(QAbstractAnimation::DeleteWhenStopped);
}

void applyPulseAnimation(QWidget* widget)
{
    if (!widget) return;
    
    QGraphicsOpacityEffect* effect = new QGraphicsOpacityEffect(widget);
    widget->setGraphicsEffect(effect);
    
    QPropertyAnimation* pulseAnim = new QPropertyAnimation(effect, "opacity", widget);
    pulseAnim->setDuration(500);
    pulseAnim->setStartValue(0.7);
    pulseAnim->setEndValue(1.0);
    pulseAnim->setEasingCurve(QEasingCurve::InOutQuad);
    pulseAnim->setLoopCount(-1);  // Infinite loop
    
    // Reverse direction on each loop
    QObject::connect(pulseAnim, &QPropertyAnimation::currentLoopChanged, [pulseAnim]() {
        qreal start = pulseAnim->startValue().toReal();
        qreal end = pulseAnim->endValue().toReal();
        pulseAnim->setStartValue(end);
        pulseAnim->setEndValue(start);
    });
    
    pulseAnim->start();
}
