#include "LoginWindow.h"
#include "ui_LoginWindow.h"
#include "StyleEngine.h"
#include "ThemeManager.h"
#include <QGraphicsDropShadowEffect>
#include <memory>
#include <QPropertyAnimation>
#include <QSequentialAnimationGroup>
#include <QParallelAnimationGroup>
#include <QApplication>
#include <QThread>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSpacerItem>
#include <QGraphicsEffect>
#include <QPainter>
#include <QPainterPath>
#include <QEvent>
#include <QMouseEvent>
#include <QTimer>

// ============================================================================
// Button Event Filter для hover shadow effect (с поддержкой тем)
// ============================================================================
class LoginButtonShadowFilter : public QObject {
    QGraphicsDropShadowEffect* shadow_;
    bool isPrimary_;
    bool* isDarkTheme_;
public:
    LoginButtonShadowFilter(QGraphicsDropShadowEffect* shadow, bool isPrimary, bool* isDark, QObject* parent = nullptr) 
        : QObject(parent), shadow_(shadow), isPrimary_(isPrimary), isDarkTheme_(isDark) {}
    
    bool eventFilter(QObject* obj, QEvent* event) override {
        if (event->type() == QEvent::Enter && shadow_) {
            QPropertyAnimation* anim = new QPropertyAnimation(shadow_, "color");
            anim->setDuration(200);
            anim->setStartValue(QColor(99, 102, 241, 0));
            // В светлой теме тень чуть плотнее для контраста у основной кнопки
            int alpha = isPrimary_ ? (*isDarkTheme_ ? 76 : 100) : 25;
            anim->setEndValue(QColor(99, 102, 241, alpha));
            anim->start(QAbstractAnimation::DeleteWhenStopped);
            
            QPropertyAnimation* blurAnim = new QPropertyAnimation(shadow_, "blurRadius");
            blurAnim->setDuration(200);
            blurAnim->setStartValue(0);
            blurAnim->setEndValue(isPrimary_ ? 12 : 8);
            blurAnim->start(QAbstractAnimation::DeleteWhenStopped);
        } else if (event->type() == QEvent::Leave && shadow_) {
            QPropertyAnimation* anim = new QPropertyAnimation(shadow_, "color");
            anim->setDuration(200);
            anim->setStartValue(shadow_->color());
            anim->setEndValue(QColor(99, 102, 241, 0));
            anim->start(QAbstractAnimation::DeleteWhenStopped);
            
            QPropertyAnimation* blurAnim = new QPropertyAnimation(shadow_, "blurRadius");
            blurAnim->setDuration(200);
            blurAnim->setStartValue(shadow_->blurRadius());
            blurAnim->setEndValue(0);
            blurAnim->start(QAbstractAnimation::DeleteWhenStopped);
        }
        return QObject::eventFilter(obj, event);
    }
};

// ============================================================================
// Focus Event Filter для Input Fields с Floating Label эффектом (с поддержкой тем)
// ============================================================================
class LoginInputFocusFilter : public QObject {
    QLabel* label_;
    QLineEdit* edit_;
    QWidget* container_;
    bool* isDarkTheme_;
    bool isFloating_;
    
public:
    LoginInputFocusFilter(QLabel* label, QLineEdit* edit, QWidget* container, bool* isDark, QObject* parent = nullptr) 
        : QObject(parent), label_(label), edit_(edit), container_(container), isDarkTheme_(isDark), isFloating_(false) {}
    
    bool eventFilter(QObject* obj, QEvent* event) override {
        if (event->type() == QEvent::FocusIn) {
            isFloating_ = true;
            updateStyles(true);
        } else if (event->type() == QEvent::FocusOut) {
            if (edit_->text().isEmpty()) {
                isFloating_ = false;
            }
            updateStyles(false);
        }
        return QObject::eventFilter(obj, event);
    }

    void updateStyles(bool hasFocus) {
        QString borderCol = hasFocus ? "#6366F1" : (*isDarkTheme_ ? "#2C2C2C" : "#D0D0D0");
        QString bgCol = *isDarkTheme_ ? "#1E1E1E" : "#FFFFFF";
        
        container_->setStyleSheet(QString(
            "QWidget#inputContainer {"
            "background-color: %1;"
            "border: 1px solid %2;"
            "border-radius: 8px;"
            "}"
        ).arg(bgCol, borderCol));

        QString labelCol = hasFocus ? "#6366F1" : (*isDarkTheme_ ? "#9E9E9E" : "#666666");
        int fontSize = isFloating_ ? 11 : 12;
        
        label_->setStyleSheet(QString(
            "font-size: %1px; "
            "font-weight: 500; "
            "color: %2; "
            "font-family: 'Inter', 'Roboto', 'Segoe UI', sans-serif; "
            "background-color: transparent; "
            "border: none;"
        ).arg(fontSize).arg(labelCol));
    }
};

// ============================================================================
// LoginWindow Implementation
// ============================================================================
LoginWindow::LoginWindow(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::LoginWindow),
    isDarkTheme_(true)
{
    ui->setupUi(this);
    
    setObjectName("LoginWindow");
    
    // Современный дизайн 2025 - Requirements 7.1, 7.5
    setWindowTitle("Chat Login");
    setFixedSize(440, 680);
    
    // Анимация появления окна с fade-in эффектом
    setWindowOpacity(0);
    QPropertyAnimation* fadeIn = new QPropertyAnimation(this, "windowOpacity");
    fadeIn->setDuration(AnimationConfig::THEME_TRANSITION_DURATION);
    fadeIn->setStartValue(0.0);
    fadeIn->setEndValue(1.0);
    fadeIn->setEasingCurve(QEasingCurve::OutCubic);
    fadeIn->start(QAbstractAnimation::DeleteWhenStopped);
    
    // Скрываем старые лейблы
    ui->label_2->hide();
    ui->label_3->hide();
    
    if (layout()) {
        QLayout* oldLayout = layout();
        QLayoutItem* item;
        while ((item = oldLayout->takeAt(0)) != nullptr) {
            delete item;
        }
        delete oldLayout;
    }
    
    // ========================================================================
    // Создаем новый layout с центрированной карточкой (Requirement 7.1)
    // ========================================================================
    QVBoxLayout* outerLayout = new QVBoxLayout(this);
    outerLayout->setSpacing(0);
    outerLayout->setContentsMargins(24, 24, 24, 24);
    
    // Центрированная карточка с 24px border-radius и shadow (Requirement 7.1)
    loginCard_ = new QWidget(this);
    loginCard_->setObjectName("loginCard");
    
    // Добавляем тень для карточки
    cardShadow_ = new QGraphicsDropShadowEffect(this);
    cardShadow_->setBlurRadius(32);
    cardShadow_->setColor(QColor(0, 0, 0, 60));
    cardShadow_->setOffset(0, 8);
    loginCard_->setGraphicsEffect(cardShadow_);
    
    QVBoxLayout* mainLayout = new QVBoxLayout(loginCard_);
    mainLayout->setSpacing(0);
    mainLayout->setContentsMargins(32, 28, 32, 32);
    
    // Theme toggle
    QHBoxLayout* topBar = new QHBoxLayout();
    topBar->addStretch();
    
    themeToggleBtn_ = new QPushButton("🌙", loginCard_);
    themeToggleBtn_->setFixedSize(48, 28);
    themeToggleBtn_->setCursor(Qt::PointingHandCursor);
    topBar->addWidget(themeToggleBtn_);
    mainLayout->addLayout(topBar);
    mainLayout->addSpacing(12);
    
    // Иконка приложения (Requirement 7.5)
    iconLabel_ = new QLabel("💬", loginCard_);
    iconLabel_->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(iconLabel_);
    mainLayout->addSpacing(16);
    
    // Заголовок с современной типографикой (Requirement 7.5)
    titleLabel_ = new QLabel("Welcome to Chat", loginCard_);
    titleLabel_->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(titleLabel_);
    mainLayout->addSpacing(8);
    
    // Описание
    descLabel_ = new QLabel("Sign in to continue to your conversations", loginCard_);
    descLabel_->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(descLabel_);
    mainLayout->addSpacing(32);
    
    // Username Input
    usernameLabel_ = new QLabel("Username", loginCard_);
    usernameContainer_ = new QWidget(loginCard_);
    usernameContainer_->setObjectName("inputContainer");
    usernameContainer_->setMinimumHeight(52);
    QHBoxLayout* usernameLayout = new QHBoxLayout(usernameContainer_);
    usernameLayout->setContentsMargins(16, 0, 16, 0);
    usernameLayout->addWidget(ui->usernameEdit);
    mainLayout->addWidget(usernameLabel_);
    mainLayout->addSpacing(6);
    mainLayout->addWidget(usernameContainer_);
    mainLayout->addSpacing(18);
    
    // Password Input
    passwordLabel_ = new QLabel("Password", loginCard_);
    passwordContainer_ = new QWidget(loginCard_);
    passwordContainer_->setObjectName("inputContainer");
    passwordContainer_->setMinimumHeight(52);
    QHBoxLayout* passwordLayout = new QHBoxLayout(passwordContainer_);
    passwordLayout->setContentsMargins(16, 0, 16, 0);
    QPushButton* togglePassword = new QPushButton("👁", passwordContainer_);
    togglePassword->setObjectName("togglePassword");
    togglePassword->setFixedSize(24, 24);
    togglePassword->setCursor(Qt::PointingHandCursor);
    passwordLayout->addWidget(ui->passwordEdit);
    passwordLayout->addWidget(togglePassword);
    mainLayout->addWidget(passwordLabel_);
    mainLayout->addSpacing(6);
    mainLayout->addWidget(passwordContainer_);
    mainLayout->addSpacing(28);
    
    // Buttons с gradient accent (Requirement 7.2)
    ui->loginButton->setCursor(Qt::PointingHandCursor);
    ui->loginButton->setMinimumHeight(52);
    ui->loginButton->setObjectName("primaryButton");
    QGraphicsDropShadowEffect* loginShadow = new QGraphicsDropShadowEffect(this);
    loginShadow->setBlurRadius(0);
    loginShadow->setColor(QColor(99, 102, 241, 0));
    loginShadow->setOffset(0, 4);
    ui->loginButton->setGraphicsEffect(loginShadow);
    ui->loginButton->installEventFilter(new LoginButtonShadowFilter(loginShadow, true, &isDarkTheme_, this));
    
    ui->registerButton->setCursor(Qt::PointingHandCursor);
    ui->registerButton->setMinimumHeight(52);
    ui->registerButton->setObjectName("secondaryButton");
    QGraphicsDropShadowEffect* registerShadow = new QGraphicsDropShadowEffect(this);
    registerShadow->setBlurRadius(0);
    registerShadow->setColor(QColor(99, 102, 241, 0));
    registerShadow->setOffset(0, 2);
    ui->registerButton->setGraphicsEffect(registerShadow);
    ui->registerButton->installEventFilter(new LoginButtonShadowFilter(registerShadow, false, &isDarkTheme_, this));
    
    QHBoxLayout* buttonLayout = new QHBoxLayout();
    buttonLayout->setSpacing(12);
    buttonLayout->addWidget(ui->loginButton);
    buttonLayout->addWidget(ui->registerButton);
    mainLayout->addLayout(buttonLayout);
    mainLayout->addSpacing(18);
    
    // Forgot Password
    forgotPasswordLinkLabel_ = new QLabel(loginCard_);
    forgotPasswordLinkLabel_->setAlignment(Qt::AlignCenter);
    forgotPasswordLinkLabel_->setCursor(Qt::PointingHandCursor);
    mainLayout->addWidget(forgotPasswordLinkLabel_);
    mainLayout->addSpacing(18);
    
    // Error Label (Requirement 7.4)
    ui->errorLabel->setWordWrap(true);
    ui->errorLabel->setAlignment(Qt::AlignCenter);
    ui->errorLabel->hide();
    mainLayout->addWidget(ui->errorLabel);
    mainLayout->addStretch();
    
    outerLayout->addWidget(loginCard_);
    
    // Connections
    connect(themeToggleBtn_, &QPushButton::clicked, this, &LoginWindow::toggleTheme);
    connect(ui->usernameEdit, &QLineEdit::returnPressed, this, &LoginWindow::on_loginButton_clicked);
    connect(ui->passwordEdit, &QLineEdit::returnPressed, this, &LoginWindow::on_loginButton_clicked);
    connect(ui->registerButton, &QPushButton::clicked, [this]() { emit showRegisterRequested(); });
    
    connect(togglePassword, &QPushButton::clicked, [this, togglePassword]() {
        bool isPass = ui->passwordEdit->echoMode() == QLineEdit::Password;
        ui->passwordEdit->setEchoMode(isPass ? QLineEdit::Normal : QLineEdit::Password);
        togglePassword->setText(isPass ? "🙈" : "👁");
    });

    connect(forgotPasswordLinkLabel_, &QLabel::linkActivated, [this]() {
        ui->errorLabel->setText("Password reset feature coming soon!");
        ui->errorLabel->show();
    });
    
    // Event Filters
    ui->usernameEdit->installEventFilter(new LoginInputFocusFilter(usernameLabel_, ui->usernameEdit, usernameContainer_, &isDarkTheme_, this));
    ui->passwordEdit->installEventFilter(new LoginInputFocusFilter(passwordLabel_, ui->passwordEdit, passwordContainer_, &isDarkTheme_, this));
    
    ui->label->hide();
    applyTheme(true);
}

LoginWindow::~LoginWindow()
{
    delete ui;
}

void LoginWindow::toggleTheme()
{
    isDarkTheme_ = !isDarkTheme_;
    applyTheme(isDarkTheme_);
}

void LoginWindow::applyTheme(bool isDark)
{
    // Using StyleEngine for Telegram-style theming
    QString bgWindow = StyleEngine::primaryBackground(isDark);
    QString bgCard = StyleEngine::secondaryBackground(isDark);
    QString bgContainer = StyleEngine::surfaceColor(isDark);
    QString borderColor = StyleEngine::borderColor(isDark);
    QString textPrimary = StyleEngine::primaryText(isDark);
    QString textSecondary = StyleEngine::secondaryText(isDark);
    
    // Глобальная очистка фонов для этого окна
    setStyleSheet(QString(
        "QDialog#LoginWindow { background-color: %1; border: none; }"
        "QWidget { background-color: transparent; border: none; }"
        "QLabel { color: %2; font-family: %3; background: transparent; }"
    ).arg(bgWindow, textPrimary, Typography::FONT_FAMILY));
    
    // Карточка - Telegram style (clean, minimal shadow)
    loginCard_->setStyleSheet(QString(
        "QWidget#loginCard {"
        "background-color: %1;"
        "border-radius: 12px;"
        "}"
    ).arg(bgCard));
    
    // Обновляем тень карточки - Telegram style (subtle)
    if (cardShadow_) {
        cardShadow_->setColor(isDark ? QColor(0, 0, 0, 50) : QColor(0, 0, 0, 25));
        cardShadow_->setBlurRadius(isDark ? 24 : 16);
    }
    
    themeToggleBtn_->setText(isDark ? "D" : "L");
    themeToggleBtn_->setStyleSheet(QString(
        "QPushButton { background-color: %1; border: none; border-radius: 14px; font-size: 12px; font-weight: 600; color: %2; }"
        "QPushButton:hover { background-color: %3; }"
    ).arg(bgContainer, textPrimary, StyleEngine::hoverColor(isDark)));
    
    iconLabel_->setStyleSheet(QString("font-size: 48px; background: transparent; border: none; color: %1;").arg(ThemePalette::ACCENT_PRIMARY));
    
    // Telegram-style typography
    titleLabel_->setStyleSheet(QString(
        "font-size: %1px; font-weight: %2; color: %3;"
    ).arg(Typography::FONT_SIZE_TITLE).arg(Typography::FONT_WEIGHT_SEMIBOLD).arg(textPrimary));
    
    descLabel_->setStyleSheet(QString(
        "font-size: %1px; color: %2;"
    ).arg(Typography::FONT_SIZE_BASE).arg(textSecondary));
    
    auto labelStyle = QString("font-size: %1px; font-weight: %2; color: %3;")
        .arg(Typography::FONT_SIZE_SM).arg(Typography::FONT_WEIGHT_MEDIUM).arg(textSecondary);
    usernameLabel_->setStyleSheet(labelStyle);
    passwordLabel_->setStyleSheet(labelStyle);
    
    // Telegram-style input containers (rounded, clean)
    auto containerStyle = QString(
        "QWidget#inputContainer {"
        "background-color: %1;"
        "border: none;"
        "border-radius: 10px;"
        "}"
    );
    usernameContainer_->setStyleSheet(containerStyle.arg(bgContainer));
    passwordContainer_->setStyleSheet(containerStyle.arg(bgContainer));
    
    auto editStyle = QString(
        "QLineEdit {"
        "background-color: transparent;"
        "color: %1;"
        "border: none;"
        "font-size: %2px;"
        "padding: 0;"
        "}"
        "QLineEdit::placeholder { color: %3; }"
    ).arg(textPrimary).arg(Typography::FONT_SIZE_BASE).arg(textSecondary);
    ui->usernameEdit->setStyleSheet(editStyle);
    ui->passwordEdit->setStyleSheet(editStyle);
    
    auto eyeBtnStyle = QString(
        "QPushButton { background-color: transparent; border: none; font-size: 14px; color: %1; }"
        "QPushButton:hover { color: %2; }"
    ).arg(textSecondary, textPrimary);
    QPushButton* tp = findChild<QPushButton*>("togglePassword");
    if (tp) tp->setStyleSheet(eyeBtnStyle);
    
    forgotPasswordLinkLabel_->setText(QString(
        "<a href='#' style='color: %1; text-decoration: none; font-size: %2px;'>Forgot password?</a>"
    ).arg(ThemePalette::ACCENT_PRIMARY).arg(Typography::FONT_SIZE_SM));
    
    // Primary button - Telegram blue
    ui->loginButton->setStyleSheet(QString(
        "QPushButton#primaryButton {"
        "background-color: %1;"
        "color: #ffffff;"
        "border: none;"
        "border-radius: 10px;"
        "font-weight: %2;"
        "font-size: %3px;"
        "}"
        "QPushButton#primaryButton:hover { background-color: %4; }"
        "QPushButton#primaryButton:pressed { background-color: %5; }"
        "QPushButton#primaryButton:disabled {"
        "background-color: %6;"
        "color: %7;"
        "}"
    ).arg(ThemePalette::ACCENT_PRIMARY)
     .arg(Typography::FONT_WEIGHT_MEDIUM).arg(Typography::FONT_SIZE_BASE)
     .arg(ThemePalette::ACCENT_HOVER, ThemePalette::ACCENT_PRESSED)
     .arg(borderColor, textSecondary));

    // Secondary button - Telegram style (outline)
    ui->registerButton->setStyleSheet(QString(
        "QPushButton#secondaryButton {"
        "background-color: transparent;"
        "color: %1;"
        "border: 2px solid %1;"
        "border-radius: 10px;"
        "font-weight: %2;"
        "font-size: %3px;"
        "}"
        "QPushButton#secondaryButton:hover {"
        "background-color: rgba(42, 171, 238, 0.1);"
        "}"
        "QPushButton#secondaryButton:disabled {"
        "border-color: %4;"
        "color: %5;"
        "}"
    ).arg(ThemePalette::ACCENT_PRIMARY)
     .arg(Typography::FONT_WEIGHT_MEDIUM).arg(Typography::FONT_SIZE_BASE)
     .arg(borderColor, textSecondary));

    // Error label - Telegram style
    ui->errorLabel->setStyleSheet(QString(
        "QLabel {"
        "color: %1;"
        "font-size: %2px;"
        "padding: 10px 14px;"
        "background-color: rgba(229, 57, 53, 0.1);"
        "border-radius: 8px;"
        "}"
    ).arg(ThemePalette::ERROR_COLOR).arg(Typography::FONT_SIZE_SM));
}

void LoginWindow::on_loginButton_clicked()
{
    QString username = ui->usernameEdit->text().trimmed();
    QString password = ui->passwordEdit->text();

    ui->errorLabel->clear();
    ui->errorLabel->hide();
    
    if (username.isEmpty() || password.isEmpty()) {
        showErrorWithShake("⚠️ Username and password cannot be empty.");
        return;
    }

    ui->loginButton->setText("⏳ Connecting...");
    ui->loginButton->setEnabled(false);
    ui->registerButton->setEnabled(false);
    ui->usernameEdit->setEnabled(false);
    ui->passwordEdit->setEnabled(false);
    
    QApplication::processEvents();

    if (!client_ || !client_->isConnected()) {
        client_ = std::make_shared<ChatClient>("localhost", 8080);
        if (!client_->connect()) {
            showErrorWithShake("❌ Failed to connect to server");
            applyTheme(isDarkTheme_); // Reset button states
            ui->loginButton->setText("Sign In");
            ui->loginButton->setEnabled(true);
            ui->registerButton->setEnabled(true);
            ui->usernameEdit->setEnabled(true);
            ui->passwordEdit->setEnabled(true);
            return;
        }
    }

    try {
        ui->loginButton->setText("⏳ Authenticating...");
        QApplication::processEvents();
        client_->authenticate(username.toStdString(), password.toStdString());
        ui->loginButton->setText("✅ Success!");
        QApplication::processEvents();
        QThread::msleep(300);
        emit loginSuccessful(client_);
        accept();
    } catch (const std::exception& e) {
        showErrorWithShake(QString("❌ %1").arg(e.what()));
        ui->loginButton->setText("Sign In");
        ui->loginButton->setEnabled(true);
        ui->registerButton->setEnabled(true);
        ui->usernameEdit->setEnabled(true);
        ui->passwordEdit->setEnabled(true);
    }
}

void LoginWindow::showErrorWithShake(const QString& message)
{
    // Requirement 7.4: Shake animation для ошибок валидации
    ui->errorLabel->setText(message);
    ui->errorLabel->show();
    
    // Создаем shake animation для карточки
    QPropertyAnimation* shakeAnim = new QPropertyAnimation(loginCard_, "pos");
    shakeAnim->setDuration(AnimationConfig::STATE_CHANGE_DURATION * 2);
    
    QPoint startPos = loginCard_->pos();
    shakeAnim->setKeyValueAt(0, startPos);
    shakeAnim->setKeyValueAt(0.1, startPos + QPoint(-8, 0));
    shakeAnim->setKeyValueAt(0.2, startPos + QPoint(8, 0));
    shakeAnim->setKeyValueAt(0.3, startPos + QPoint(-6, 0));
    shakeAnim->setKeyValueAt(0.4, startPos + QPoint(6, 0));
    shakeAnim->setKeyValueAt(0.5, startPos + QPoint(-4, 0));
    shakeAnim->setKeyValueAt(0.6, startPos + QPoint(4, 0));
    shakeAnim->setKeyValueAt(0.7, startPos + QPoint(-2, 0));
    shakeAnim->setKeyValueAt(0.8, startPos + QPoint(2, 0));
    shakeAnim->setKeyValueAt(1, startPos);
    
    shakeAnim->setEasingCurve(QEasingCurve::OutQuad);
    shakeAnim->start(QAbstractAnimation::DeleteWhenStopped);
}

void LoginWindow::on_registerButton_clicked()
{
    // This is handled by emitting showRegisterRequested
}
