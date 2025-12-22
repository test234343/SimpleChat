#include "LoginWindow.h"
#include "ui_LoginWindow.h"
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
    
    // Современный дизайн 2025
    setWindowTitle("Chat Login");
    setFixedSize(400, 640);
    
    // Анимация появления окна
    setWindowOpacity(0);
    QPropertyAnimation* fadeIn = new QPropertyAnimation(this, "windowOpacity");
    fadeIn->setDuration(400);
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
    // Создаем новый layout
    // ========================================================================
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(0);
    mainLayout->setContentsMargins(32, 24, 32, 32);
    
    // Theme toggle
    QHBoxLayout* topBar = new QHBoxLayout();
    topBar->addStretch();
    
    themeToggleBtn_ = new QPushButton("🌙", this);
    themeToggleBtn_->setFixedSize(48, 28);
    themeToggleBtn_->setCursor(Qt::PointingHandCursor);
    topBar->addWidget(themeToggleBtn_);
    mainLayout->addLayout(topBar);
    mainLayout->addSpacing(8);
    
    // Иконка
    iconLabel_ = new QLabel("💬", this);
    iconLabel_->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(iconLabel_);
    mainLayout->addSpacing(16);
    
    // Заголовок
    titleLabel_ = new QLabel("Welcome to Chat", this);
    titleLabel_->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(titleLabel_);
    mainLayout->addSpacing(8);
    
    // Описание
    descLabel_ = new QLabel("Sign in to continue to your conversations", this);
    descLabel_->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(descLabel_);
    mainLayout->addSpacing(32);
    
    // Username Input
    usernameLabel_ = new QLabel("Username", this);
    usernameContainer_ = new QWidget(this);
    usernameContainer_->setObjectName("inputContainer");
    usernameContainer_->setMinimumHeight(48);
    QHBoxLayout* usernameLayout = new QHBoxLayout(usernameContainer_);
    usernameLayout->setContentsMargins(16, 0, 16, 0);
    usernameLayout->addWidget(ui->usernameEdit);
    mainLayout->addWidget(usernameLabel_);
    mainLayout->addSpacing(4);
    mainLayout->addWidget(usernameContainer_);
    mainLayout->addSpacing(16);
    
    // Password Input
    passwordLabel_ = new QLabel("Password", this);
    passwordContainer_ = new QWidget(this);
    passwordContainer_->setObjectName("inputContainer");
    passwordContainer_->setMinimumHeight(48);
    QHBoxLayout* passwordLayout = new QHBoxLayout(passwordContainer_);
    passwordLayout->setContentsMargins(16, 0, 16, 0);
    QPushButton* togglePassword = new QPushButton("👁", passwordContainer_);
    togglePassword->setObjectName("togglePassword");
    togglePassword->setFixedSize(24, 24);
    togglePassword->setCursor(Qt::PointingHandCursor);
    passwordLayout->addWidget(ui->passwordEdit);
    passwordLayout->addWidget(togglePassword);
    mainLayout->addWidget(passwordLabel_);
    mainLayout->addSpacing(4);
    mainLayout->addWidget(passwordContainer_);
    mainLayout->addSpacing(24);
    
    // Buttons
    ui->loginButton->setCursor(Qt::PointingHandCursor);
    ui->loginButton->setMinimumHeight(48);
    QGraphicsDropShadowEffect* loginShadow = new QGraphicsDropShadowEffect(this);
    loginShadow->setBlurRadius(0);
    loginShadow->setColor(QColor(99, 102, 241, 0));
    loginShadow->setOffset(0, 4);
    ui->loginButton->setGraphicsEffect(loginShadow);
    ui->loginButton->installEventFilter(new LoginButtonShadowFilter(loginShadow, true, &isDarkTheme_, this));
    
    ui->registerButton->setCursor(Qt::PointingHandCursor);
    ui->registerButton->setMinimumHeight(48);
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
    mainLayout->addSpacing(16);
    
    // Forgot Password
    forgotPasswordLinkLabel_ = new QLabel(this);
    forgotPasswordLinkLabel_->setAlignment(Qt::AlignCenter);
    forgotPasswordLinkLabel_->setCursor(Qt::PointingHandCursor);
    mainLayout->addWidget(forgotPasswordLinkLabel_);
    mainLayout->addSpacing(16);
    
    // Error Label
    ui->errorLabel->setWordWrap(true);
    ui->errorLabel->setAlignment(Qt::AlignCenter);
    ui->errorLabel->hide();
    mainLayout->addWidget(ui->errorLabel);
    mainLayout->addStretch();
    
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
    QString bgWindow = isDark ? "#121212" : "#F5F7FA";
    QString bgContainer = isDark ? "#1E1E1E" : "#FFFFFF";
    QString borderColor = isDark ? "#2C2C2C" : "#D0D0D0";
    QString textPrimary = isDark ? "#E0E0E0" : "#2D3436";
    QString textSecondary = isDark ? "#9E9E9E" : "#636E72";
    QString accent = "#6366F1";
    
    // Глобальная очистка фонов для этого окна
    setStyleSheet(QString(
        "QDialog#LoginWindow { background-color: %1; border: none; }"
        "QWidget { background-color: transparent; border: none; }"
        "QLabel { color: %2; font-family: 'Inter', 'Roboto', 'Segoe UI', sans-serif; background: transparent; }"
    ).arg(bgWindow, textPrimary));
    
    themeToggleBtn_->setText(isDark ? "🌙" : "☀️");
    themeToggleBtn_->setStyleSheet(QString(
        "QPushButton { background-color: %1; border: 1px solid %2; border-radius: 14px; font-size: 14px; color: %3; }"
        "QPushButton:hover { background-color: %4; }"
    ).arg(isDark ? "#2C2C2C" : "#FFFFFF", borderColor, textPrimary, isDark ? "#3C3C3C" : "#E8ECEF"));
    
    iconLabel_->setStyleSheet("font-size: 48px; background: transparent; border: none;");
    titleLabel_->setStyleSheet(QString("font-size: 28px; font-weight: 600; color: %1;").arg(textPrimary));
    descLabel_->setStyleSheet(QString("font-size: 14px; color: %1;").arg(textSecondary));
    
    auto labelStyle = QString("font-size: 12px; font-weight: 500; color: %1;");
    usernameLabel_->setStyleSheet(labelStyle.arg(textSecondary));
    passwordLabel_->setStyleSheet(labelStyle.arg(textSecondary));
    
    auto containerStyle = QString("QWidget#inputContainer { background-color: %1; border: 1px solid %2; border-radius: 8px; }");
    usernameContainer_->setStyleSheet(containerStyle.arg(bgContainer, borderColor));
    passwordContainer_->setStyleSheet(containerStyle.arg(bgContainer, borderColor));
    
    auto editStyle = QString("QLineEdit { background-color: transparent; color: %1; border: none; font-size: 14px; padding: 0; } QLineEdit::placeholder { color: %2; }");
    ui->usernameEdit->setStyleSheet(editStyle.arg(textPrimary, textSecondary));
    ui->passwordEdit->setStyleSheet(editStyle.arg(textPrimary, textSecondary));
    
    auto eyeBtnStyle = QString("QPushButton { background-color: transparent; border: none; font-size: 16px; color: %1; } QPushButton:hover { color: %2; }");
    QPushButton* tp = findChild<QPushButton*>("togglePassword");
    if (tp) tp->setStyleSheet(eyeBtnStyle.arg(textSecondary, textPrimary));
    
    forgotPasswordLinkLabel_->setText(QString("<a href='#' style='color: %1; text-decoration: none; font-size: 12px;'>Forgot password?</a>").arg(textSecondary));
    
    ui->loginButton->setStyleSheet(QString(
        "QPushButton { background-color: %1; color: #ffffff; border: none; border-radius: 8px; font-weight: 600; font-size: 15px; }"
        "QPushButton:hover { background-color: #5558E3; }"
        "QPushButton:disabled { background-color: %2; color: %3; }"
    ).arg(accent, isDark ? "#2C2C2C" : "#E0E0E0", isDark ? "#6E6E6E" : "#9E9E9E"));

    ui->registerButton->setStyleSheet(QString(
        "QPushButton { background-color: transparent; color: %1; border: 1px solid %1; border-radius: 8px; font-weight: 600; font-size: 15px; }"
        "QPushButton:hover { background-color: rgba(99, 102, 241, 0.1); }"
        "QPushButton:disabled { border-color: %2; color: %3; }"
    ).arg(accent, isDark ? "#2C2C2C" : "#E0E0E0", isDark ? "#6E6E6E" : "#9E9E9E"));

    ui->errorLabel->setStyleSheet(QString(
        "QLabel {"
        "color: #F44336;"
        "font-size: 12px;"
        "padding: 10px 14px;"
        "background-color: rgba(244, 67, 54, 0.1);"
        "border-radius: 8px;"
        "border: 1px solid rgba(244, 67, 54, 0.3);"
        "}"
    ));
}

void LoginWindow::on_loginButton_clicked()
{
    QString username = ui->usernameEdit->text().trimmed();
    QString password = ui->passwordEdit->text();

    ui->errorLabel->clear();
    ui->errorLabel->hide();
    
    if (username.isEmpty() || password.isEmpty()) {
        ui->errorLabel->setText("⚠️ Username and password cannot be empty.");
        ui->errorLabel->show();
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
            ui->errorLabel->setText("❌ Failed to connect to server");
            ui->errorLabel->show();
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
        ui->errorLabel->setText(QString("❌ %1").arg(e.what()));
        ui->errorLabel->show();
        ui->loginButton->setText("Sign In");
        ui->loginButton->setEnabled(true);
        ui->registerButton->setEnabled(true);
        ui->usernameEdit->setEnabled(true);
        ui->passwordEdit->setEnabled(true);
    }
}

void LoginWindow::on_registerButton_clicked()
{
    // This is handled by emitting showRegisterRequested
}
