#include "GlassWidget.h"
#include <QPainter>
#include <QPainterPath>
#include <QScreen>
#include <QApplication>
#include <QGraphicsBlurEffect>
#include <QGraphicsScene>
#include <QGraphicsPixmapItem>

GlassWidget::GlassWidget(QWidget* parent)
    : QWidget(parent)
    , m_blurEnabled(true)
    , m_blurRadius(10)
    , m_backgroundColor(255, 255, 255, 240)  // Semi-transparent white
    , m_borderRadius(0)
    , m_borderColor(200, 200, 200, 100)
    , m_borderWidth(1)
    , m_needsUpdate(true)
{
    // Enable transparency
    setAttribute(Qt::WA_TranslucentBackground);
    setAutoFillBackground(false);
    
    // Timer for throttled background updates
    m_updateTimer = new QTimer(this);
    m_updateTimer->setSingleShot(true);
    m_updateTimer->setInterval(50);  // 50ms throttle
    connect(m_updateTimer, &QTimer::timeout, this, &GlassWidget::onUpdateTimer);
}

GlassWidget::~GlassWidget()
{
}

void GlassWidget::setBlurEnabled(bool enabled)
{
    if (m_blurEnabled != enabled) {
        m_blurEnabled = enabled;
        m_needsUpdate = true;
        update();
    }
}

void GlassWidget::setBlurRadius(int radius)
{
    radius = qBound(1, radius, 50);
    if (m_blurRadius != radius) {
        m_blurRadius = radius;
        m_needsUpdate = true;
        update();
    }
}

void GlassWidget::setBackgroundColor(const QColor& color)
{
    if (m_backgroundColor != color) {
        m_backgroundColor = color;
        update();
    }
}

void GlassWidget::setBorderRadius(int radius)
{
    if (m_borderRadius != radius) {
        m_borderRadius = radius;
        update();
    }
}

void GlassWidget::setBorderColor(const QColor& color)
{
    if (m_borderColor != color) {
        m_borderColor = color;
        update();
    }
}

void GlassWidget::setBorderWidth(int width)
{
    if (m_borderWidth != width) {
        m_borderWidth = width;
        update();
    }
}

void GlassWidget::updateBlurredBackground()
{
    m_needsUpdate = true;
    if (!m_updateTimer->isActive()) {
        m_updateTimer->start();
    }
}

void GlassWidget::onUpdateTimer()
{
    if (m_needsUpdate && isVisible() && m_blurEnabled) {
        captureBackground();
        update();
    }
}

void GlassWidget::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event);
    
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    
    // Create rounded rect path
    QPainterPath path;
    if (m_borderRadius > 0) {
        path.addRoundedRect(rect(), m_borderRadius, m_borderRadius);
    } else {
        path.addRect(rect());
    }
    
    // Clip to rounded rect
    painter.setClipPath(path);
    
    if (m_blurEnabled && !m_blurredBackground.isNull()) {
        // Draw blurred background
        painter.drawPixmap(0, 0, m_blurredBackground);
        
        // Draw semi-transparent overlay
        painter.fillPath(path, m_backgroundColor);
    } else {
        // Fallback: solid semi-transparent background
        painter.fillPath(path, m_backgroundColor);
    }
    
    // Draw border
    if (m_borderWidth > 0 && m_borderColor.alpha() > 0) {
        painter.setClipping(false);
        QPen borderPen(m_borderColor, m_borderWidth);
        painter.setPen(borderPen);
        painter.setBrush(Qt::NoBrush);
        
        if (m_borderRadius > 0) {
            painter.drawRoundedRect(rect().adjusted(
                m_borderWidth / 2, m_borderWidth / 2,
                -m_borderWidth / 2, -m_borderWidth / 2
            ), m_borderRadius, m_borderRadius);
        } else {
            painter.drawRect(rect().adjusted(
                m_borderWidth / 2, m_borderWidth / 2,
                -m_borderWidth / 2, -m_borderWidth / 2
            ));
        }
    }
}

void GlassWidget::showEvent(QShowEvent* event)
{
    QWidget::showEvent(event);
    if (m_blurEnabled) {
        updateBlurredBackground();
    }
}

void GlassWidget::moveEvent(QMoveEvent* event)
{
    QWidget::moveEvent(event);
    if (m_blurEnabled) {
        updateBlurredBackground();
    }
}

void GlassWidget::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    if (m_blurEnabled) {
        updateBlurredBackground();
    }
}

void GlassWidget::captureBackground()
{
    if (!parentWidget() || width() <= 0 || height() <= 0) {
        m_blurredBackground = QPixmap();
        return;
    }
    
    // Get the position in parent coordinates
    QPoint posInParent = mapToParent(QPoint(0, 0));
    
    // Capture the area behind this widget from the parent
    QPixmap parentPixmap(parentWidget()->size());
    
    // Temporarily hide this widget to capture what's behind it
    bool wasVisible = isVisible();
    if (wasVisible) {
        hide();
    }
    
    // Render parent to pixmap
    parentWidget()->render(&parentPixmap);
    
    // Show widget again
    if (wasVisible) {
        show();
    }
    
    // Extract the region behind this widget
    QRect captureRect(posInParent, size());
    captureRect = captureRect.intersected(parentPixmap.rect());
    
    if (captureRect.isEmpty()) {
        m_blurredBackground = QPixmap();
        return;
    }
    
    QPixmap backgroundRegion = parentPixmap.copy(captureRect);
    
    // Apply blur effect
    m_blurredBackground = applyBlur(backgroundRegion, m_blurRadius);
    m_needsUpdate = false;
}

QPixmap GlassWidget::applyBlur(const QPixmap& source, int radius)
{
    if (source.isNull() || radius <= 0) {
        return source;
    }
    
    // Use QGraphicsBlurEffect via QGraphicsScene
    QGraphicsScene scene;
    QGraphicsPixmapItem* item = scene.addPixmap(source);
    
    QGraphicsBlurEffect* blur = new QGraphicsBlurEffect();
    blur->setBlurRadius(radius);
    blur->setBlurHints(QGraphicsBlurEffect::QualityHint);
    item->setGraphicsEffect(blur);
    
    // Render the blurred result
    QPixmap result(source.size());
    result.fill(Qt::transparent);
    
    QPainter painter(&result);
    scene.render(&painter, QRectF(), QRectF(0, 0, source.width(), source.height()));
    painter.end();
    
    return result;
}
