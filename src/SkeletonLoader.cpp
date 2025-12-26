#include "SkeletonLoader.h"
#include <QPainter>
#include <QPainterPath>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPropertyAnimation>

// ============================================================================
// SkeletonLoader Implementation
// ============================================================================

SkeletonLoader::SkeletonLoader(QWidget* parent)
    : QWidget(parent)
    , shape_(Shape::RoundedRect)
    , borderRadius_(4)
    , isDark_(false)
    , isAnimating_(false)
    , shimmerPosition_(0.0)
    , animationTimer_(nullptr)
{
    init();
}

SkeletonLoader::SkeletonLoader(int width, int height, QWidget* parent)
    : QWidget(parent)
    , shape_(Shape::RoundedRect)
    , borderRadius_(4)
    , isDark_(false)
    , isAnimating_(false)
    , shimmerPosition_(0.0)
    , animationTimer_(nullptr)
{
    setFixedSize(width, height);
    init();
}

SkeletonLoader::~SkeletonLoader()
{
    stopAnimation();
}

void SkeletonLoader::init()
{
    setAttribute(Qt::WA_TranslucentBackground);
    updateColors();
    
    // Setup animation timer for shimmer effect (MI3.2-MI3.3)
    // Duration: 1.5s infinite (AnimationConfig::SKELETON_DURATION)
    animationTimer_ = new QTimer(this);
    animationTimer_->setInterval(16); // ~60fps
    connect(animationTimer_, &QTimer::timeout, this, [this]() {
        // Increment shimmer position
        qreal step = 16.0 / AnimationConfig::SKELETON_DURATION; // 1500ms cycle
        shimmerPosition_ += step;
        if (shimmerPosition_ > 1.0) {
            shimmerPosition_ = 0.0;
        }
        update();
    });
}

void SkeletonLoader::updateColors()
{
    if (isDark_) {
        // Dark theme colors
        baseColor_ = QColor(40, 40, 45);
        highlightColor_ = QColor(60, 60, 70);
    } else {
        // Light theme colors
        baseColor_ = QColor(230, 230, 235);
        highlightColor_ = QColor(245, 245, 250);
    }
}

void SkeletonLoader::setShape(Shape shape)
{
    shape_ = shape;
    if (shape_ == Shape::Circle) {
        // Make it square for circle
        int size = qMin(width(), height());
        setFixedSize(size, size);
    }
    update();
}

void SkeletonLoader::setBorderRadius(int radius)
{
    borderRadius_ = radius;
    update();
}

void SkeletonLoader::setDarkTheme(bool isDark)
{
    isDark_ = isDark;
    updateColors();
    update();
}

void SkeletonLoader::startAnimation()
{
    if (!isAnimating_) {
        isAnimating_ = true;
        shimmerPosition_ = 0.0;
        animationTimer_->start();
    }
}

void SkeletonLoader::stopAnimation()
{
    if (isAnimating_) {
        isAnimating_ = false;
        animationTimer_->stop();
    }
}

void SkeletonLoader::setShimmerPosition(qreal position)
{
    shimmerPosition_ = position;
    update();
}

void SkeletonLoader::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event);
    
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    
    // Create shape path
    QPainterPath path;
    QRectF rect = this->rect();
    
    switch (shape_) {
        case Shape::Circle:
            path.addEllipse(rect);
            break;
        case Shape::Rectangle:
            path.addRect(rect);
            break;
        case Shape::RoundedRect:
        default:
            path.addRoundedRect(rect, borderRadius_, borderRadius_);
            break;
    }
    
    // Create shimmer gradient (MI3.2 - gradient moving left-to-right)
    QLinearGradient gradient(0, 0, width(), 0);
    
    // Calculate shimmer position
    qreal shimmerWidth = 0.3; // Width of shimmer highlight
    qreal shimmerStart = shimmerPosition_ - shimmerWidth;
    qreal shimmerEnd = shimmerPosition_ + shimmerWidth;
    
    // Clamp values
    shimmerStart = qMax(0.0, shimmerStart);
    shimmerEnd = qMin(1.0, shimmerEnd);
    
    // Set gradient stops
    gradient.setColorAt(0.0, baseColor_);
    if (shimmerStart > 0.0) {
        gradient.setColorAt(shimmerStart, baseColor_);
    }
    gradient.setColorAt(shimmerPosition_, highlightColor_);
    if (shimmerEnd < 1.0) {
        gradient.setColorAt(shimmerEnd, baseColor_);
    }
    gradient.setColorAt(1.0, baseColor_);
    
    // Draw the skeleton
    painter.fillPath(path, gradient);
}

void SkeletonLoader::showEvent(QShowEvent* event)
{
    QWidget::showEvent(event);
    startAnimation();
}

void SkeletonLoader::hideEvent(QHideEvent* event)
{
    QWidget::hideEvent(event);
    stopAnimation();
}

// ============================================================================
// SkeletonGroup Implementation
// ============================================================================

SkeletonGroup::SkeletonGroup(Pattern pattern, QWidget* parent)
    : QWidget(parent)
    , pattern_(pattern)
    , isDark_(false)
{
    switch (pattern) {
        case Pattern::MessageBubble:
            createMessageBubblePattern();
            break;
        case Pattern::ContactItem:
            createContactItemPattern();
            break;
        case Pattern::TextBlock:
            createTextBlockPattern();
            break;
        case Pattern::Card:
            createCardPattern();
            break;
    }
}

SkeletonGroup::~SkeletonGroup()
{
    stopAnimation();
}

void SkeletonGroup::setDarkTheme(bool isDark)
{
    isDark_ = isDark;
    for (SkeletonLoader* skeleton : skeletons_) {
        skeleton->setDarkTheme(isDark);
    }
}

void SkeletonGroup::startAnimation()
{
    for (SkeletonLoader* skeleton : skeletons_) {
        skeleton->startAnimation();
    }
}

void SkeletonGroup::stopAnimation()
{
    for (SkeletonLoader* skeleton : skeletons_) {
        skeleton->stopAnimation();
    }
}

void SkeletonGroup::createMessageBubblePattern()
{
    QHBoxLayout* layout = new QHBoxLayout(this);
    layout->setContentsMargins(8, 8, 8, 8);
    layout->setSpacing(12);
    
    // Avatar (circle)
    SkeletonLoader* avatar = new SkeletonLoader(40, 40, this);
    avatar->setShape(SkeletonLoader::Shape::Circle);
    skeletons_.append(avatar);
    layout->addWidget(avatar);
    
    // Text lines container
    QVBoxLayout* textLayout = new QVBoxLayout();
    textLayout->setSpacing(8);
    
    // Name line (shorter)
    SkeletonLoader* nameLine = new SkeletonLoader(120, 14, this);
    nameLine->setBorderRadius(4);
    skeletons_.append(nameLine);
    textLayout->addWidget(nameLine);
    
    // Message line 1 (full width)
    SkeletonLoader* msgLine1 = new SkeletonLoader(200, 12, this);
    msgLine1->setBorderRadius(4);
    skeletons_.append(msgLine1);
    textLayout->addWidget(msgLine1);
    
    // Message line 2 (partial width)
    SkeletonLoader* msgLine2 = new SkeletonLoader(150, 12, this);
    msgLine2->setBorderRadius(4);
    skeletons_.append(msgLine2);
    textLayout->addWidget(msgLine2);
    
    layout->addLayout(textLayout);
    layout->addStretch();
}

void SkeletonGroup::createContactItemPattern()
{
    QHBoxLayout* layout = new QHBoxLayout(this);
    layout->setContentsMargins(12, 8, 12, 8);
    layout->setSpacing(12);
    
    // Avatar (circle)
    SkeletonLoader* avatar = new SkeletonLoader(48, 48, this);
    avatar->setShape(SkeletonLoader::Shape::Circle);
    skeletons_.append(avatar);
    layout->addWidget(avatar);
    
    // Text container
    QVBoxLayout* textLayout = new QVBoxLayout();
    textLayout->setSpacing(6);
    
    // Name line
    SkeletonLoader* nameLine = new SkeletonLoader(140, 16, this);
    nameLine->setBorderRadius(4);
    skeletons_.append(nameLine);
    textLayout->addWidget(nameLine);
    
    // Status line (shorter)
    SkeletonLoader* statusLine = new SkeletonLoader(80, 12, this);
    statusLine->setBorderRadius(4);
    skeletons_.append(statusLine);
    textLayout->addWidget(statusLine);
    
    layout->addLayout(textLayout);
    layout->addStretch();
}

void SkeletonGroup::createTextBlockPattern()
{
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);
    
    // Create 4 text lines with varying widths
    int widths[] = {200, 180, 220, 140};
    for (int i = 0; i < 4; ++i) {
        SkeletonLoader* line = new SkeletonLoader(widths[i], 14, this);
        line->setBorderRadius(4);
        skeletons_.append(line);
        layout->addWidget(line);
    }
}

void SkeletonGroup::createCardPattern()
{
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(12);
    
    // Title line
    SkeletonLoader* title = new SkeletonLoader(180, 20, this);
    title->setBorderRadius(4);
    skeletons_.append(title);
    layout->addWidget(title);
    
    // Content lines
    for (int i = 0; i < 3; ++i) {
        int width = 250 - (i * 30);
        SkeletonLoader* line = new SkeletonLoader(width, 14, this);
        line->setBorderRadius(4);
        skeletons_.append(line);
        layout->addWidget(line);
    }
    
    // Action button placeholder
    SkeletonLoader* button = new SkeletonLoader(100, 32, this);
    button->setBorderRadius(16);
    skeletons_.append(button);
    layout->addWidget(button, 0, Qt::AlignRight);
}
