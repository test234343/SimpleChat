#include "Tooltip.h"
#include "StyleEngine.h"
#include <QPainter>
#include <QPainterPath>
#include <QApplication>
#include <QScreen>
#include <QEvent>
#include <QEnterEvent>

Tooltip::Tooltip(QWidget* parent)
    : QWidget(parent, Qt::ToolTip | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint)
    , m_label(new QLabel(this))
    , m_appearTimer(new QTimer(this))
    , m_fadeAnimation(nullptr)
    , m_opacityEffect(new QGraphicsOpacityEffect(this))
    , m_appearDelay(AnimationConfig::TOOLTIP_APPEAR)  // 300ms per CM2.5
    , m_fadeDuration(AnimationConfig::TOOLTIP_FADE)   // 150ms per CM2.6
    , m_opacity(0.0)
    , m_isVisible(false)
    , m_pendingIsDark(true)
{
    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_ShowWithoutActivating);
    setWindowFlags(windowFlags() | Qt::BypassWindowManagerHint);
    
    // Setup label
    m_label->setAlignment(Qt::AlignCenter);
    m_label->setWordWrap(true);
    m_label->setMaximumWidth(300);
    
    // Setup opacity effect
    setGraphicsEffect(m_opacityEffect);
    m_opacityEffect->setOpacity(0.0);
    
    // Setup appear timer (CM2.5 - 300ms delay)
    m_appearTimer->setSingleShot(true);
    connect(m_appearTimer, &QTimer::timeout, this, &Tooltip::onAppearDelayTimeout);
    
    // Setup fade animation (CM2.6 - 150ms fade)
    m_fadeAnimation = new QPropertyAnimation(this, "opacity", this);
    m_fadeAnimation->setDuration(m_fadeDuration);
    m_fadeAnimation->setEasingCurve(QEasingCurve::OutQuad);
    
    hide();
}

Tooltip::~Tooltip()
{
}

void Tooltip::showTooltip(const QString& text, const QPoint& globalPos, bool isDark)
{
    // Store pending values for delayed show
    m_pendingText = text;
    m_pendingPos = globalPos;
    m_pendingIsDark = isDark;
    
    // Start appear delay timer (CM2.5)
    m_appearTimer->start(m_appearDelay);
}

void Tooltip::hideTooltip()
{
    m_appearTimer->stop();
    
    if (!m_isVisible) {
        return;
    }
    
    // Fade out animation (CM2.6)
    m_fadeAnimation->stop();
    m_fadeAnimation->setStartValue(m_opacity);
    m_fadeAnimation->setEndValue(0.0);
    
    connect(m_fadeAnimation, &QPropertyAnimation::finished, this, [this]() {
        hide();
        m_isVisible = false;
        emit hidden();
    }, Qt::UniqueConnection);
    
    m_fadeAnimation->start();
}

void Tooltip::setAppearDelay(int delay)
{
    m_appearDelay = delay;
}

void Tooltip::setFadeDuration(int duration)
{
    m_fadeDuration = duration;
    m_fadeAnimation->setDuration(duration);
}

void Tooltip::setOpacity(qreal opacity)
{
    if (qFuzzyCompare(m_opacity, opacity)) return;
    
    m_opacity = opacity;
    m_opacityEffect->setOpacity(opacity);
    emit opacityChanged(opacity);
}

void Tooltip::install(QWidget* widget, const QString& text, bool isDark)
{
    // Create tooltip instance as child of widget
    Tooltip* tooltip = new Tooltip(widget->window());
    
    // Install event filter
    widget->installEventFilter(tooltip);
    widget->setProperty("_tooltip_text", text);
    widget->setProperty("_tooltip_dark", isDark);
    widget->setProperty("_tooltip_instance", QVariant::fromValue(static_cast<QObject*>(tooltip)));
}

void Tooltip::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event);
    
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    
    // Draw rounded rectangle background
    QPainterPath path;
    path.addRoundedRect(rect(), TooltipStyle::BORDER_RADIUS, TooltipStyle::BORDER_RADIUS);
    
    // Background color is set via stylesheet, just draw the path
    painter.fillPath(path, m_label->palette().window());
}

bool Tooltip::eventFilter(QObject* watched, QEvent* event)
{
    QWidget* widget = qobject_cast<QWidget*>(watched);
    if (!widget) {
        return QWidget::eventFilter(watched, event);
    }
    
    switch (event->type()) {
        case QEvent::Enter: {
            QString text = widget->property("_tooltip_text").toString();
            bool isDark = widget->property("_tooltip_dark").toBool();
            if (!text.isEmpty()) {
                QPoint globalPos = widget->mapToGlobal(widget->rect().center());
                globalPos.setY(globalPos.y() + widget->height() / 2 + 8);
                showTooltip(text, globalPos, isDark);
            }
            break;
        }
        case QEvent::Leave:
        case QEvent::MouseButtonPress:
            hideTooltip();
            break;
        default:
            break;
    }
    
    return QWidget::eventFilter(watched, event);
}

void Tooltip::onAppearDelayTimeout()
{
    // Apply style based on theme
    applyStyle(m_pendingIsDark);
    
    // Set text
    m_label->setText(m_pendingText);
    m_label->adjustSize();
    
    // Resize tooltip to fit label with padding (CM2.3-CM2.4)
    int paddingH = TooltipStyle::PADDING_H;  // 12px
    int paddingV = TooltipStyle::PADDING_V;  // 8px
    setFixedSize(m_label->width() + paddingH * 2, m_label->height() + paddingV * 2);
    m_label->setGeometry(paddingH, paddingV, m_label->width(), m_label->height());
    
    // Position tooltip
    positionTooltip(m_pendingPos);
    
    // Show and fade in
    show();
    raise();
    m_isVisible = true;
    
    m_fadeAnimation->stop();
    m_fadeAnimation->setStartValue(0.0);
    m_fadeAnimation->setEndValue(1.0);
    m_fadeAnimation->start();
    
    emit shown();
}

void Tooltip::applyStyle(bool isDark)
{
    // Get tooltip style from StyleEngine (CM2.1-CM2.4)
    QString bgColor = isDark ? TooltipStyle::BG_DARK : TooltipStyle::BG_LIGHT;
    QString textColor = isDark ? TooltipStyle::TEXT_DARK : TooltipStyle::TEXT_LIGHT;
    int borderRadius = TooltipStyle::BORDER_RADIUS;
    
    // Apply style to label
    m_label->setStyleSheet(QString(
        "QLabel {"
        "  background-color: %1;"
        "  color: %2;"
        "  border-radius: %3px;"
        "  font-size: %4px;"
        "  font-family: %5;"
        "}"
    ).arg(bgColor, textColor)
     .arg(borderRadius)
     .arg(Typography::FONT_SIZE_SM)
     .arg(Typography::FONT_FAMILY));
    
    // Set background for paint event
    QPalette pal = m_label->palette();
    pal.setColor(QPalette::Window, QColor(bgColor));
    m_label->setPalette(pal);
}

void Tooltip::positionTooltip(const QPoint& globalPos)
{
    // Get screen geometry
    QScreen* screen = QApplication::screenAt(globalPos);
    if (!screen) {
        screen = QApplication::primaryScreen();
    }
    QRect screenGeom = screen->availableGeometry();
    
    // Calculate position (centered below the target point)
    int x = globalPos.x() - width() / 2;
    int y = globalPos.y();
    
    // Ensure tooltip stays within screen bounds
    if (x < screenGeom.left()) {
        x = screenGeom.left();
    } else if (x + width() > screenGeom.right()) {
        x = screenGeom.right() - width();
    }
    
    if (y + height() > screenGeom.bottom()) {
        // Show above the target point instead
        y = globalPos.y() - height() - 16;
    }
    
    move(x, y);
}
