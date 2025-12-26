#include "ToastManager.h"
#include "ThemeManager.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QApplication>
#include <QScreen>
#include <QDebug>
#include <QPainter>
#include <QPainterPath>

// Initialize static instance
ToastManager* ToastManager::instance_ = nullptr;

// ============================================================================
// ToastWidget Implementation
// ============================================================================

ToastWidget::ToastWidget(const QString& message, ToastType type,
                         const QString& actionText, QWidget* parent)
    : QWidget(parent)
    , type_(type)
    , message_(message)
    , actionText_(actionText)
    , messageLabel_(nullptr)
    , actionButton_(nullptr)
    , closeButton_(nullptr)
    , autoHideTimer_(nullptr)
    , slideAnimation_(nullptr)
    , opacityEffect_(nullptr)
    , isDark_(false)
    , isClosing_(false)
{
    // Get theme from ThemeManager
    isDark_ = (ThemeManager::instance()->currentTheme() == ThemeManager::Dark);
    
    setupUI();
    applyStyle();
    
    // Setup auto-hide timer (NT1.5 - 4s visible duration)
    autoHideTimer_ = new QTimer(this);
    autoHideTimer_->setSingleShot(true);
    autoHideTimer_->setInterval(AnimationConfig::TOAST_VISIBLE); // 4000ms
    connect(autoHideTimer_, &QTimer::timeout, this, &ToastWidget::onAutoHide);
    
    // Setup opacity effect for fade animations
    opacityEffect_ = new QGraphicsOpacityEffect(this);
    opacityEffect_->setOpacity(0.0);
    setGraphicsEffect(opacityEffect_);
    
    // Setup slide animation
    slideAnimation_ = new QPropertyAnimation(this, "pos", this);
    slideAnimation_->setDuration(AnimationConfig::TOAST_ENTRY); // 300ms
    slideAnimation_->setEasingCurve(QEasingCurve::OutCubic);
    connect(slideAnimation_, &QPropertyAnimation::finished, 
            this, &ToastWidget::onAnimationFinished);
}

ToastWidget::~ToastWidget()
{
    if (autoHideTimer_) {
        autoHideTimer_->stop();
    }
}

void ToastWidget::setupUI()
{
    setWindowFlags(Qt::FramelessWindowHint | Qt::Tool | Qt::WindowStaysOnTopHint);
    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_ShowWithoutActivating);
    
    // Main layout
    QHBoxLayout* mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(16, 12, 12, 12);
    mainLayout->setSpacing(12);
    
    // Message label
    messageLabel_ = new QLabel(message_, this);
    messageLabel_->setWordWrap(true);
    messageLabel_->setMinimumWidth(200);
    messageLabel_->setMaximumWidth(350);
    mainLayout->addWidget(messageLabel_, 1);
    
    // Action button (optional)
    if (!actionText_.isEmpty()) {
        actionButton_ = new QPushButton(actionText_, this);
        actionButton_->setCursor(Qt::PointingHandCursor);
        connect(actionButton_, &QPushButton::clicked, this, &ToastWidget::onActionClicked);
        mainLayout->addWidget(actionButton_);
    }
    
    // Close button
    closeButton_ = new QPushButton("×", this);
    closeButton_->setFixedSize(24, 24);
    closeButton_->setCursor(Qt::PointingHandCursor);
    connect(closeButton_, &QPushButton::clicked, this, &ToastWidget::onAutoHide);
    mainLayout->addWidget(closeButton_);
    
    // Set size constraints
    setMinimumWidth(280);
    setMaximumWidth(400);
    adjustSize();
}

void ToastWidget::applyStyle()
{
    // Text color based on theme
    QString textColor = isDark_ ? "#FFFFFF" : "#1A1A1A";
    
    // Main widget - transparent background (painted in paintEvent)
    setStyleSheet("ToastWidget { background: transparent; }");
    
    // Message label style
    if (messageLabel_) {
        messageLabel_->setStyleSheet(QString(
            "QLabel {"
            "  color: %1;"
            "  font-family: %2;"
            "  font-size: %3px;"
            "  background: transparent;"
            "  border: none;"
            "}"
        ).arg(textColor)
         .arg(Typography::FONT_FAMILY)
         .arg(Typography::FONT_SIZE_BASE));
    }
    
    // Action button style (NT2.1-NT2.4)
    if (actionButton_) {
        QString buttonColor = isDark_ ? "#5DADE2" : "#1D88E5";
        actionButton_->setStyleSheet(QString(
            "QPushButton {"
            "  background: transparent;"
            "  color: %1;"
            "  border: none;"
            "  font-size: %2px;"
            "  font-weight: 600;"
            "  padding: 4px 8px;"
            "}"
            "QPushButton:hover {"
            "  color: %3;"
            "}"
        ).arg(buttonColor)
         .arg(Typography::FONT_SIZE_BASE)
         .arg(isDark_ ? "#7EC8E3" : "#1565C0"));
    }
    
    // Close button style
    if (closeButton_) {
        QString closeColor = isDark_ ? "rgba(255, 255, 255, 0.6)" : "rgba(0, 0, 0, 0.5)";
        QString closeHoverColor = isDark_ ? "rgba(255, 255, 255, 0.9)" : "rgba(0, 0, 0, 0.8)";
        closeButton_->setStyleSheet(QString(
            "QPushButton {"
            "  background: transparent;"
            "  color: %1;"
            "  border: none;"
            "  font-size: 18px;"
            "  font-weight: bold;"
            "}"
            "QPushButton:hover {"
            "  color: %2;"
            "}"
        ).arg(closeColor).arg(closeHoverColor));
    }
}

void ToastWidget::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event);
    
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    
    // Create rounded rectangle path
    QPainterPath path;
    path.addRoundedRect(rect(), 12, 12);
    
    // Glassmorphism background
    QColor bgColor;
    if (isDark_) {
        bgColor = QColor(30, 30, 30, 235);  // Semi-transparent dark
    } else {
        bgColor = QColor(255, 255, 255, 235);  // Semi-transparent light
    }
    
    // Draw shadow for depth effect
    QPainterPath shadowPath;
    shadowPath.addRoundedRect(rect().adjusted(2, 2, 2, 2), 12, 12);
    painter.fillPath(shadowPath, QColor(0, 0, 0, isDark_ ? 60 : 30));
    
    // Draw main background
    painter.fillPath(path, bgColor);
    
    // Draw subtle border
    QPen borderPen(isDark_ ? QColor(255, 255, 255, 25) : QColor(0, 0, 0, 20));
    borderPen.setWidth(1);
    painter.setPen(borderPen);
    painter.drawPath(path);
    
    // Draw colored left border indicator based on type
    QColor borderColor;
    switch (type_) {
        case ToastType::Success:
            borderColor = QColor("#66BB6A");
            break;
        case ToastType::Error:
            borderColor = QColor("#EF5350");
            break;
        case ToastType::Warning:
            borderColor = QColor("#FFD54F");
            break;
        case ToastType::Info:
        default:
            borderColor = QColor("#5DADE2");
            break;
    }
    
    // Draw left border indicator
    QPainterPath leftBorderPath;
    leftBorderPath.moveTo(4, 12);
    leftBorderPath.lineTo(4, height() - 12);
    QPen leftBorderPen(borderColor);
    leftBorderPen.setWidth(4);
    leftBorderPen.setCapStyle(Qt::RoundCap);
    painter.setPen(leftBorderPen);
    painter.drawPath(leftBorderPath);
}

void ToastWidget::show()
{
    QWidget::show();
    startEntryAnimation();
    autoHideTimer_->start();
}

void ToastWidget::hide()
{
    if (!isClosing_) {
        isClosing_ = true;
        autoHideTimer_->stop();
        startExitAnimation();
    }
}

void ToastWidget::startEntryAnimation()
{
    // Slide in from right + fade in (NT1.4)
    QPoint startPos = pos() + QPoint(100, 0);
    QPoint endPos = pos();
    
    slideAnimation_->setStartValue(startPos);
    slideAnimation_->setEndValue(endPos);
    slideAnimation_->setDuration(AnimationConfig::TOAST_ENTRY);
    
    // Fade in
    QPropertyAnimation* fadeIn = new QPropertyAnimation(opacityEffect_, "opacity", this);
    fadeIn->setStartValue(0.0);
    fadeIn->setEndValue(1.0);
    fadeIn->setDuration(AnimationConfig::TOAST_ENTRY);
    fadeIn->setEasingCurve(QEasingCurve::OutCubic);
    
    move(startPos);
    slideAnimation_->start();
    fadeIn->start(QAbstractAnimation::DeleteWhenStopped);
}

void ToastWidget::startExitAnimation()
{
    // Slide out to right + fade out (NT1.6)
    QPoint startPos = pos();
    QPoint endPos = pos() + QPoint(100, 0);
    
    slideAnimation_->setStartValue(startPos);
    slideAnimation_->setEndValue(endPos);
    slideAnimation_->setDuration(AnimationConfig::TOAST_EXIT);
    
    // Fade out
    QPropertyAnimation* fadeOut = new QPropertyAnimation(opacityEffect_, "opacity", this);
    fadeOut->setStartValue(1.0);
    fadeOut->setEndValue(0.0);
    fadeOut->setDuration(AnimationConfig::TOAST_EXIT);
    fadeOut->setEasingCurve(QEasingCurve::InCubic);
    
    slideAnimation_->start();
    fadeOut->start(QAbstractAnimation::DeleteWhenStopped);
}

void ToastWidget::onActionClicked()
{
    emit actionClicked();
    hide();
}

void ToastWidget::onAutoHide()
{
    hide();
}

void ToastWidget::onAnimationFinished()
{
    if (isClosing_) {
        emit closed();
        deleteLater();
    }
}

void ToastWidget::setDarkTheme(bool isDark)
{
    if (isDark_ != isDark) {
        isDark_ = isDark;
        applyStyle();
        update();  // Trigger repaint for glassmorphism background
    }
}


// ============================================================================
// ToastManager Implementation
// ============================================================================

ToastManager* ToastManager::instance()
{
    if (!instance_) {
        instance_ = new ToastManager();
    }
    return instance_;
}

ToastManager::ToastManager(QObject* parent)
    : QObject(parent)
    , parentWidget_(nullptr)
    , isDark_(ThemeManager::instance()->currentTheme() == ThemeManager::Dark)
{
    // Connect to theme changes
    connect(ThemeManager::instance(), &ThemeManager::themeChanged, this, [this](ThemeManager::Theme newTheme) {
        isDark_ = (newTheme == ThemeManager::Theme::Dark);
        // Update all active toasts
        for (ToastWidget* toast : activeToasts_) {
            if (toast) {
                toast->setDarkTheme(isDark_);
                toast->update();
            }
        }
    });
}

ToastManager::~ToastManager()
{
    hideAll();
}

void ToastManager::showToast(const QString& message, ToastType type,
                             const QString& actionText, QWidget* parent)
{
    // Use provided parent or find main window
    QWidget* toastParent = parent;
    if (!toastParent) {
        toastParent = parentWidget_;
    }
    if (!toastParent) {
        // Find active window
        toastParent = QApplication::activeWindow();
    }
    
    // Create toast widget
    ToastWidget* toast = new ToastWidget(message, type, actionText, nullptr);
    toast->setDarkTheme(isDark_);  // Apply current theme
    
    // Connect signals
    connect(toast, &ToastWidget::closed, this, &ToastManager::onToastClosed);
    connect(toast, &ToastWidget::actionClicked, this, [this, type]() {
        emit toastActionClicked(type);
    });
    
    // Add to active toasts
    activeToasts_.append(toast);
    
    // Position toast in bottom-right corner, above input field
    const int MARGIN_FROM_BOTTOM = 70;  // Distance from bottom of window (above input field)
    const int MARGIN_FROM_RIGHT = 16;   // Margin from right edge
    const int TOAST_SPACING = 8;        // Gap between stacked toasts
    
    int toastX, toastY;
    if (toastParent) {
        // Get parent window's geometry in screen coordinates
        QRect windowRect = toastParent->frameGeometry();
        QPoint contentTopLeft = toastParent->mapToGlobal(QPoint(0, 0));
        
        // Calculate toast position relative to the window's content area
        // Position at bottom-right, with margin from bottom for input field
        toastX = contentTopLeft.x() + toastParent->width() - toast->width() - MARGIN_FROM_RIGHT;
        toastY = contentTopLeft.y() + toastParent->height() - toast->height() - MARGIN_FROM_BOTTOM;
        
        // Stack multiple toasts (going upward from bottom)
        for (int i = 0; i < activeToasts_.size() - 1; ++i) {
            if (activeToasts_[i]) {
                toastY -= (activeToasts_[i]->height() + TOAST_SPACING);
            }
        }
    } else {
        // Use screen geometry as fallback
        QScreen* screen = QApplication::primaryScreen();
        QRect screenRect = screen->availableGeometry();
        toastX = screenRect.right() - toast->width() - MARGIN_FROM_RIGHT;
        toastY = screenRect.bottom() - toast->height() - MARGIN_FROM_BOTTOM;
        
        // Stack multiple toasts
        for (int i = 0; i < activeToasts_.size() - 1; ++i) {
            if (activeToasts_[i]) {
                toastY -= (activeToasts_[i]->height() + TOAST_SPACING);
            }
        }
    }
    
    toast->move(toastX, toastY);
    toast->show();
    
    qDebug() << "[ToastManager] Showing toast:" << message << "at" << toastX << toastY;
}

void ToastManager::showSuccess(const QString& message, QWidget* parent)
{
    showToast(message, ToastType::Success, QString(), parent);
}

void ToastManager::showError(const QString& message, QWidget* parent)
{
    showToast(message, ToastType::Error, QString(), parent);
}

void ToastManager::showWarning(const QString& message, QWidget* parent)
{
    showToast(message, ToastType::Warning, QString(), parent);
}

void ToastManager::showInfo(const QString& message, QWidget* parent)
{
    showToast(message, ToastType::Info, QString(), parent);
}

void ToastManager::hideAll()
{
    for (ToastWidget* toast : activeToasts_) {
        if (toast) {
            toast->hide();
        }
    }
}

void ToastManager::setDarkTheme(bool isDark)
{
    isDark_ = isDark;
}

void ToastManager::onToastClosed()
{
    ToastWidget* toast = qobject_cast<ToastWidget*>(sender());
    if (toast) {
        activeToasts_.removeOne(toast);
        repositionToasts();
    }
}

void ToastManager::repositionToasts()
{
    // Reposition remaining toasts after one is closed
    if (activeToasts_.isEmpty()) return;
    
    QWidget* parent = parentWidget_;
    if (!parent) {
        parent = QApplication::activeWindow();
    }
    
    const int MARGIN_FROM_BOTTOM = 70;  // Match showToast offset
    const int MARGIN_FROM_RIGHT = 16;
    const int TOAST_SPACING = 8;
    int baseY;
    int baseX;
    
    if (parent) {
        QPoint contentTopLeft = parent->mapToGlobal(QPoint(0, 0));
        baseX = contentTopLeft.x() + parent->width() - MARGIN_FROM_RIGHT;
        baseY = contentTopLeft.y() + parent->height() - MARGIN_FROM_BOTTOM;
    } else {
        QScreen* screen = QApplication::primaryScreen();
        QRect screenRect = screen->availableGeometry();
        baseX = screenRect.right() - MARGIN_FROM_RIGHT;
        baseY = screenRect.bottom() - MARGIN_FROM_BOTTOM;
    }
    
    int currentY = baseY;
    for (int i = activeToasts_.size() - 1; i >= 0; --i) {
        ToastWidget* toast = activeToasts_[i];
        if (toast) {
            currentY -= toast->height();
            
            // Animate to new position
            QPropertyAnimation* moveAnim = new QPropertyAnimation(toast, "pos", toast);
            moveAnim->setDuration(200);
            moveAnim->setEndValue(QPoint(baseX - toast->width(), currentY));
            moveAnim->setEasingCurve(QEasingCurve::OutCubic);
            moveAnim->start(QAbstractAnimation::DeleteWhenStopped);
            
            currentY -= TOAST_SPACING; // Gap between toasts
        }
    }
}

int ToastManager::calculateToastY(int index) const
{
    QScreen* screen = QApplication::primaryScreen();
    QRect screenRect = screen->availableGeometry();
    
    int baseY = screenRect.bottom() - ToastStyle::POSITION_OFFSET;
    
    // Stack toasts from bottom
    int offset = 0;
    for (int i = 0; i < index && i < activeToasts_.size(); ++i) {
        if (activeToasts_[i]) {
            offset += activeToasts_[i]->height() + 8;
        }
    }
    
    return baseY - offset - 60; // 60 is approximate toast height
}
