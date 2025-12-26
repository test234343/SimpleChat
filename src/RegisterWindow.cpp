    #include "RegisterWindow.h"
#include "ui_RegisterWindow.h"
#include "StyleEngine.h"
#include "ThemeManager.h"
#include <QGraphicsDropShadowEffect>
#include <QPropertyAnimation>
#include <QSequentialAnimationGroup>
#include <QApplication>
#include <QThread>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QProgressBar>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QTimer>
#include <QEvent>
#include <QGraphicsOpacityEffect>
#include <QScrollBar>

// ============================================================================
// Button Shadow Filter для hover эффектов (с поддержкой тем)
// ============================================================================
class RegisterButtonShadowFilter : public QObject {
    QGraphicsDropShadowEffect* shadow_;
    bool* isDarkTheme_;
public:
    RegisterButtonShadowFilter(QGraphicsDropShadowEffect* shadow, bool* isDark, QObject* parent = nullptr) 
        : QObject(parent), shadow_(shadow), isDarkTheme_(isDark) {}
    
    bool eventFilter(QObject* obj, QEvent* event) override {
        if (event->type() == QEvent::Enter && shadow_) {
            QPropertyAnimation* anim = new QPropertyAnimation(shadow_, "color");
            anim->setDuration(200);
            anim->setStartValue(QColor(99, 102, 241, 0));
            anim->setEndValue(QColor(99, 102, 241, *isDarkTheme_ ? 76 : 100));
            anim->start(QAbstractAnimation::DeleteWhenStopped);
            
            QPropertyAnimation* blurAnim = new QPropertyAnimation(shadow_, "blurRadius");
            blurAnim->setDuration(200);
            blurAnim->setStartValue(0);
            blurAnim->setEndValue(12);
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
// Focus Event Filter для Floating Label эффекта (с поддержкой тем)
// ============================================================================
class RegisterInputFocusFilter : public QObject {
    QLabel* label_;
    QLineEdit* edit_;
    QWidget* container_;
    bool* isDarkTheme_;
    bool isFloating_;
    
public:
    RegisterInputFocusFilter(QLabel* label, QLineEdit* edit, QWidget* container, bool* isDark, QObject* parent = nullptr) 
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
// RegisterWindow Implementation
// ============================================================================
RegisterWindow::RegisterWindow(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::RegisterWindow),
    client_(nullptr),
    isDarkTheme_(true)
{
    ui->setupUi(this);
    
    // Присваиваем имя объекту для точного обращения в QSS
    setObjectName("RegisterWindow");
    
    // Современный дизайн 2025 - Matching LoginWindow (Requirement 7.3)
    setWindowTitle("Create Account");
    setFixedSize(440, 760);
    
    // Smooth fade-in animation (Requirement 7.6)
    setWindowOpacity(0);
    QPropertyAnimation* fadeIn = new QPropertyAnimation(this, "windowOpacity");
    fadeIn->setDuration(AnimationConfig::THEME_TRANSITION_DURATION);
    fadeIn->setStartValue(0.0);
    fadeIn->setEndValue(1.0);
    fadeIn->setEasingCurve(QEasingCurve::OutCubic);
    fadeIn->start(QAbstractAnimation::DeleteWhenStopped);
    
    if (layout()) {
        QLayout* oldLayout = layout();
        QLayoutItem* item;
        while ((item = oldLayout->takeAt(0)) != nullptr) {
            delete item;
        }
        delete oldLayout;
    }
    
    // Outer layout для центрирования карточки
    QVBoxLayout* outerLayout = new QVBoxLayout(this);
    outerLayout->setSpacing(0);
    outerLayout->setContentsMargins(24, 24, 24, 24);
    
    // Центрированная карточка с 24px border-radius и shadow (matching LoginWindow)
    registerCard_ = new QWidget(this);
    registerCard_->setObjectName("registerCard");
    
    // Добавляем тень для карточки
    cardShadow_ = new QGraphicsDropShadowEffect(this);
    cardShadow_->setBlurRadius(32);
    cardShadow_->setColor(QColor(0, 0, 0, 60));
    cardShadow_->setOffset(0, 8);
    registerCard_->setGraphicsEffect(cardShadow_);
    
    QVBoxLayout* mainLayout = new QVBoxLayout(registerCard_);
    mainLayout->setSpacing(0);
    mainLayout->setContentsMargins(32, 24, 32, 28);
    
    QHBoxLayout* topBar = new QHBoxLayout();
    topBar->addStretch();
    
    themeToggleBtn_ = new QPushButton("🌙", registerCard_);
    themeToggleBtn_->setFixedSize(48, 28);
    themeToggleBtn_->setCursor(Qt::PointingHandCursor);
    topBar->addWidget(themeToggleBtn_);
    mainLayout->addLayout(topBar);
    mainLayout->addSpacing(8);
    
    iconLabel_ = new QLabel("💬", registerCard_);
    iconLabel_->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(iconLabel_);
    mainLayout->addSpacing(12);
    
    titleLabel_ = new QLabel("Create Account", registerCard_);
    titleLabel_->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(titleLabel_);
    mainLayout->addSpacing(8);
    
    descLabel_ = new QLabel("Sign up to get started with Chat", registerCard_);
    descLabel_->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(descLabel_);
    mainLayout->addSpacing(24);
    
    // Email
    emailLabel_ = new QLabel("Email", registerCard_);
    emailContainer_ = new QWidget(registerCard_);
    emailContainer_->setObjectName("inputContainer");
    emailContainer_->setMinimumHeight(52);
    QHBoxLayout* emailLayout = new QHBoxLayout(emailContainer_);
    emailLayout->setContentsMargins(16, 0, 16, 0);
    QLabel* emailValidIcon = new QLabel("", emailContainer_);
    emailValidIcon->setObjectName("emailValidIcon");
    emailValidIcon->setFixedSize(20, 20);
    emailLayout->addWidget(ui->emailEdit);
    emailLayout->addWidget(emailValidIcon);
    mainLayout->addWidget(emailLabel_);
    mainLayout->addSpacing(6);
    mainLayout->addWidget(emailContainer_);
    mainLayout->addSpacing(14);
    
    // Username
    usernameLabel_ = new QLabel("Username", registerCard_);
    usernameContainer_ = new QWidget(registerCard_);
    usernameContainer_->setObjectName("inputContainer");
    usernameContainer_->setMinimumHeight(52);
    QHBoxLayout* usernameLayout = new QHBoxLayout(usernameContainer_);
    usernameLayout->setContentsMargins(16, 0, 16, 0);
    QLabel* usernameValidIcon = new QLabel("", usernameContainer_);
    usernameValidIcon->setObjectName("usernameValidIcon");
    usernameValidIcon->setFixedSize(20, 20);
    usernameLayout->addWidget(ui->usernameEdit);
    usernameLayout->addWidget(usernameValidIcon);
    mainLayout->addWidget(usernameLabel_);
    mainLayout->addSpacing(6);
    mainLayout->addWidget(usernameContainer_);
    mainLayout->addSpacing(14);
    
    // Password
    passwordLabel_ = new QLabel("Password", registerCard_);
    passwordContainer_ = new QWidget(registerCard_);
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
    mainLayout->addSpacing(6);
    
    strengthWidget_ = new QWidget(registerCard_);
    strengthWidget_->setObjectName("strengthWidget");
    QHBoxLayout* strengthLayout = new QHBoxLayout(strengthWidget_);
    strengthLayout->setContentsMargins(0, 0, 0, 0);
    QProgressBar* passwordStrengthBar = new QProgressBar(registerCard_);
    passwordStrengthBar->setObjectName("passwordStrengthBar");
    passwordStrengthBar->setRange(0, 100);
    passwordStrengthBar->setValue(0);
    passwordStrengthBar->setTextVisible(false);
    passwordStrengthBar->setFixedHeight(4);
    QLabel* passwordStrengthLabel = new QLabel("", registerCard_);
    passwordStrengthLabel->setObjectName("passwordStrengthLabel");
    strengthLayout->addWidget(passwordStrengthBar, 1);
    strengthLayout->addWidget(passwordStrengthLabel);
    mainLayout->addWidget(strengthWidget_);
    mainLayout->addSpacing(14);
    
    // Confirm Password
    confirmPasswordLabel_ = new QLabel("Confirm Password", registerCard_);
    confirmContainer_ = new QWidget(registerCard_);
    confirmContainer_->setObjectName("inputContainer");
    confirmContainer_->setMinimumHeight(52);
    QHBoxLayout* confirmLayout = new QHBoxLayout(confirmContainer_);
    confirmLayout->setContentsMargins(16, 0, 16, 0);
    QLabel* passwordMatchIcon = new QLabel("", confirmContainer_);
    passwordMatchIcon->setObjectName("passwordMatchIcon");
    passwordMatchIcon->setFixedSize(20, 20);
    QPushButton* toggleConfirmPassword = new QPushButton("👁", confirmContainer_);
    toggleConfirmPassword->setObjectName("toggleConfirmPassword");
    toggleConfirmPassword->setFixedSize(24, 24);
    toggleConfirmPassword->setCursor(Qt::PointingHandCursor);
    confirmLayout->addWidget(ui->confirmPasswordEdit);
    confirmLayout->addWidget(passwordMatchIcon);
    confirmLayout->addWidget(toggleConfirmPassword);
    mainLayout->addWidget(confirmPasswordLabel_);
    mainLayout->addSpacing(6);
    mainLayout->addWidget(confirmContainer_);
    mainLayout->addSpacing(18);
    
    mainLayout->addWidget(ui->agreeCheckBox);
    mainLayout->addSpacing(22);
    
    ui->signUpButton->setCursor(Qt::PointingHandCursor);
    ui->signUpButton->setMinimumHeight(52);
    ui->signUpButton->setObjectName("primaryButton");
    QGraphicsDropShadowEffect* signUpShadow = new QGraphicsDropShadowEffect(this);
    signUpShadow->setBlurRadius(0);
    signUpShadow->setColor(QColor(99, 102, 241, 0));
    signUpShadow->setOffset(0, 4);
    ui->signUpButton->setGraphicsEffect(signUpShadow);
    ui->signUpButton->installEventFilter(new RegisterButtonShadowFilter(signUpShadow, &isDarkTheme_, this));
    mainLayout->addWidget(ui->signUpButton);
    mainLayout->addSpacing(18);
    
    loginLinkLabel_ = new QLabel(registerCard_);
    loginLinkLabel_->setAlignment(Qt::AlignCenter);
    loginLinkLabel_->setOpenExternalLinks(false);
    loginLinkLabel_->setCursor(Qt::PointingHandCursor);
    mainLayout->addWidget(loginLinkLabel_);
    mainLayout->addSpacing(14);
    
    ui->errorLabel->setWordWrap(true);
    ui->errorLabel->setAlignment(Qt::AlignCenter);
    ui->errorLabel->hide();
    mainLayout->addWidget(ui->errorLabel);
    mainLayout->addStretch();
    
    outerLayout->addWidget(registerCard_);
    
    usernameCheckTimer_ = new QTimer(this);
    usernameCheckTimer_->setSingleShot(true);
    usernameCheckTimer_->setInterval(500);
    passwordStrengthTimer_ = new QTimer(this);
    passwordStrengthTimer_->setSingleShot(true);
    passwordStrengthTimer_->setInterval(300);
    
    connect(ui->emailEdit, &QLineEdit::textChanged, this, &RegisterWindow::on_emailEdit_textChanged);
    connect(ui->usernameEdit, &QLineEdit::textChanged, this, &RegisterWindow::on_usernameEdit_textChanged);
    connect(ui->passwordEdit, &QLineEdit::textChanged, this, &RegisterWindow::on_passwordEdit_textChanged);
    connect(ui->confirmPasswordEdit, &QLineEdit::textChanged, this, &RegisterWindow::on_confirmPasswordEdit_textChanged);
    connect(usernameCheckTimer_, &QTimer::timeout, this, &RegisterWindow::checkUsernameAvailability);
    connect(passwordStrengthTimer_, &QTimer::timeout, this, &RegisterWindow::updatePasswordStrength);
    connect(ui->agreeCheckBox, &QCheckBox::checkStateChanged, [this]() { validateForm(); });
    connect(themeToggleBtn_, &QPushButton::clicked, this, &RegisterWindow::toggleTheme);
    connect(loginLinkLabel_, &QLabel::linkActivated, [this]() { 
        // Smooth transition to login (Requirement 7.6)
        QPropertyAnimation* fadeOut = new QPropertyAnimation(this, "windowOpacity");
        fadeOut->setDuration(AnimationConfig::HOVER_DURATION);
        fadeOut->setStartValue(1.0);
        fadeOut->setEndValue(0.0);
        fadeOut->setEasingCurve(QEasingCurve::InCubic);
        connect(fadeOut, &QPropertyAnimation::finished, this, [this]() {
            emit showLoginRequested();
        });
        fadeOut->start(QAbstractAnimation::DeleteWhenStopped);
    });
    
    connect(togglePassword, &QPushButton::clicked, [this, togglePassword]() {
        bool isPass = ui->passwordEdit->echoMode() == QLineEdit::Password;
        ui->passwordEdit->setEchoMode(isPass ? QLineEdit::Normal : QLineEdit::Password);
        togglePassword->setText(isPass ? "🙈" : "👁");
    });
    
    connect(toggleConfirmPassword, &QPushButton::clicked, [this, toggleConfirmPassword]() {
        bool isPass = ui->confirmPasswordEdit->echoMode() == QLineEdit::Password;
        ui->confirmPasswordEdit->setEchoMode(isPass ? QLineEdit::Normal : QLineEdit::Password);
        toggleConfirmPassword->setText(isPass ? "🙈" : "👁");
    });
    
    ui->emailEdit->installEventFilter(new RegisterInputFocusFilter(emailLabel_, ui->emailEdit, emailContainer_, &isDarkTheme_, this));
    ui->usernameEdit->installEventFilter(new RegisterInputFocusFilter(usernameLabel_, ui->usernameEdit, usernameContainer_, &isDarkTheme_, this));
    ui->passwordEdit->installEventFilter(new RegisterInputFocusFilter(passwordLabel_, ui->passwordEdit, passwordContainer_, &isDarkTheme_, this));
    ui->confirmPasswordEdit->installEventFilter(new RegisterInputFocusFilter(confirmPasswordLabel_, ui->confirmPasswordEdit, confirmContainer_, &isDarkTheme_, this));
    
    ui->label->hide();
    applyTheme(true);
    ui->signUpButton->setEnabled(false);
}

RegisterWindow::~RegisterWindow() { delete ui; }

void RegisterWindow::toggleTheme() {
    isDarkTheme_ = !isDarkTheme_;
    applyTheme(isDarkTheme_);
}

void RegisterWindow::applyTheme(bool isDark) {
    // Using StyleEngine for Telegram-style theming - Matching LoginWindow
    QString bgWindow = StyleEngine::primaryBackground(isDark);
    QString bgCard = StyleEngine::secondaryBackground(isDark);
    QString bgContainer = StyleEngine::surfaceColor(isDark);
    QString borderColor = StyleEngine::borderColor(isDark);
    QString textPrimary = StyleEngine::primaryText(isDark);
    QString textSecondary = StyleEngine::secondaryText(isDark);
    
    // Глобальная очистка фонов для этого окна
    setStyleSheet(QString(
        "QDialog#RegisterWindow { background-color: %1; border: none; }"
        "QWidget { background-color: transparent; border: none; }"
        "QLabel { color: %2; font-family: %3; background: transparent; }"
    ).arg(bgWindow, textPrimary, Typography::FONT_FAMILY));
    
    // Карточка - Telegram style (clean, minimal shadow)
    registerCard_->setStyleSheet(QString(
        "QWidget#registerCard {"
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
    emailLabel_->setStyleSheet(labelStyle);
    usernameLabel_->setStyleSheet(labelStyle);
    passwordLabel_->setStyleSheet(labelStyle);
    confirmPasswordLabel_->setStyleSheet(labelStyle);
    
    // Telegram-style input containers (rounded, clean)
    auto containerStyle = QString(
        "QWidget#inputContainer {"
        "background-color: %1;"
        "border: none;"
        "border-radius: 10px;"
        "}"
    );
    emailContainer_->setStyleSheet(containerStyle.arg(bgContainer));
    usernameContainer_->setStyleSheet(containerStyle.arg(bgContainer));
    passwordContainer_->setStyleSheet(containerStyle.arg(bgContainer));
    confirmContainer_->setStyleSheet(containerStyle.arg(bgContainer));
    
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
    ui->emailEdit->setStyleSheet(editStyle);
    ui->usernameEdit->setStyleSheet(editStyle);
    ui->passwordEdit->setStyleSheet(editStyle);
    ui->confirmPasswordEdit->setStyleSheet(editStyle);
    
    auto eyeBtnStyle = QString(
        "QPushButton { background-color: transparent; border: none; font-size: 14px; color: %1; }"
        "QPushButton:hover { color: %2; }"
    ).arg(textSecondary, textPrimary);
    for(auto* btn : {findChild<QPushButton*>("togglePassword"), findChild<QPushButton*>("toggleConfirmPassword")})
        if(btn) btn->setStyleSheet(eyeBtnStyle);
    
    QProgressBar* pb = findChild<QProgressBar*>("passwordStrengthBar");
    if (pb) pb->setStyleSheet(QString(
        "QProgressBar { background-color: %1; border: none; border-radius: 2px; }"
        "QProgressBar::chunk { background-color: %2; border-radius: 2px; }"
    ).arg(borderColor, ThemePalette::ACCENT_PRIMARY));
    
    QLabel* sl = findChild<QLabel*>("passwordStrengthLabel");
    if (sl) sl->setStyleSheet(QString("font-size: %1px; font-weight: %2; color: %3;")
        .arg(Typography::FONT_SIZE_XS).arg(Typography::FONT_WEIGHT_SEMIBOLD).arg(textSecondary));
    
    ui->agreeCheckBox->setStyleSheet(QString(
        "QCheckBox { color: %1; font-size: %2px; spacing: 8px; }"
        "QCheckBox::indicator { width: 18px; height: 18px; border: 2px solid %3; border-radius: 4px; background-color: transparent; }"
        "QCheckBox::indicator:checked { background-color: %4; border: 2px solid %4; }"
        "QCheckBox::indicator:hover { border-color: %4; }"
    ).arg(textPrimary).arg(Typography::FONT_SIZE_SM).arg(borderColor).arg(ThemePalette::ACCENT_PRIMARY));
    
    loginLinkLabel_->setText(QString(
        "<a href='#' style='color: %1; text-decoration: none; font-size: %2px;'>Already have an account? <b>Sign in</b></a>"
    ).arg(ThemePalette::ACCENT_PRIMARY).arg(Typography::FONT_SIZE_SM));
    
    // Primary button - Telegram blue
    ui->signUpButton->setStyleSheet(QString(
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

void RegisterWindow::on_emailEdit_textChanged(const QString& text) {
    QLabel* validIcon = findChild<QLabel*>("emailValidIcon");
    if (!validIcon) return;
    if (text.isEmpty()) validIcon->hide();
    else {
        bool valid = isValidEmail(text);
        validIcon->setText(valid ? "✓" : "✕");
        validIcon->setStyleSheet(QString("color: %1;").arg(valid ? "#4CAF50" : "#F44336"));
        validIcon->show();
    }
    validateForm();
}

void RegisterWindow::on_usernameEdit_textChanged(const QString& text) {
    QLabel* validIcon = findChild<QLabel*>("usernameValidIcon");
    if (!validIcon) return;
    if (text.isEmpty()) validIcon->hide();
    else {
        validIcon->setText("⏳");
        validIcon->show();
        usernameCheckTimer_->stop();
        usernameCheckTimer_->start();
    }
    validateForm();
}

void RegisterWindow::on_passwordEdit_textChanged(const QString& text) {
    Q_UNUSED(text);
    passwordStrengthTimer_->stop();
    passwordStrengthTimer_->start();
    if (!ui->confirmPasswordEdit->text().isEmpty())
        updateConfirmPasswordMatch(ui->passwordEdit->text() == ui->confirmPasswordEdit->text());
    validateForm();
}

void RegisterWindow::on_confirmPasswordEdit_textChanged(const QString& text) {
    if (text.isEmpty()) {
        if (auto* icon = findChild<QLabel*>("passwordMatchIcon")) icon->hide();
    } else updateConfirmPasswordMatch(text == ui->passwordEdit->text());
    validateForm();
}

void RegisterWindow::checkUsernameAvailability() {
    QString username = ui->usernameEdit->text().trimmed();
    QLabel* validIcon = findChild<QLabel*>("usernameValidIcon");
    if (!validIcon || username.isEmpty()) return;
    bool valid = QRegularExpression("^[a-zA-Z0-9_]{3,20}$").match(username).hasMatch();
    validIcon->setText(valid ? "✓" : "✕");
    validIcon->setStyleSheet(QString("color: %1;").arg(valid ? "#4CAF50" : "#F44336"));
}

void RegisterWindow::updatePasswordStrength() {
    updatePasswordStrengthIndicator(calculatePasswordStrength(ui->passwordEdit->text()));
}

RegisterWindow::PasswordStrength RegisterWindow::calculatePasswordStrength(const QString& password) {
    if (password.length() < 4) return Weak;
    int score = 0;
    if (password.length() >= 8) score++;
    if (password.contains(QRegularExpression("[a-z]"))) score++;
    if (password.contains(QRegularExpression("[A-Z]"))) score++;
    if (password.contains(QRegularExpression("[0-9]"))) score++;
    if (password.contains(QRegularExpression("[^a-zA-Z0-9]"))) score++;
    if (score <= 2) return Weak;
    if (score <= 4) return Medium;
    return Strong;
}

void RegisterWindow::updatePasswordStrengthIndicator(PasswordStrength strength) {
    QProgressBar* pb = findChild<QProgressBar*>("passwordStrengthBar");
    QLabel* sl = findChild<QLabel*>("passwordStrengthLabel");
    if (!pb || !sl) return;
    QString text, color; int val;
    if (strength == Weak) { text = "Weak"; color = "#F44336"; val = 33; }
    else if (strength == Medium) { text = "Medium"; color = "#FFC107"; val = 66; }
    else { text = "Strong"; color = "#4CAF50"; val = 100; }
    pb->setValue(val);
    pb->setStyleSheet(QString("QProgressBar { background-color: %1; border: none; border-radius: 2px; } QProgressBar::chunk { background-color: %2; border-radius: 2px; }").arg(isDarkTheme_ ? "#2C2C2C" : "#E0E0E0", color));
    sl->setText(text);
    sl->setStyleSheet(QString("font-size: 11px; font-weight: 600; color: %1;").arg(color));
}

void RegisterWindow::updateConfirmPasswordMatch(bool matches) {
    QLabel* icon = findChild<QLabel*>("passwordMatchIcon");
    if (!icon) return;
    icon->setText(matches ? "✓" : "✕");
    icon->setStyleSheet(QString("font-size: 16px; color: %1;").arg(matches ? "#4CAF50" : "#F44336"));
    icon->show();
}

bool RegisterWindow::isValidEmail(const QString& email) {
    return QRegularExpression(R"(^[a-zA-Z0-9._%+-]+@[a-zA-Z0-9.-]+\.[a-zA-Z]{2,}$)").match(email).hasMatch();
}

void RegisterWindow::validateForm() {
    bool valid = isValidEmail(ui->emailEdit->text()) && 
                 QRegularExpression("^[a-zA-Z0-9_]{3,20}$").match(ui->usernameEdit->text().trimmed()).hasMatch() &&
                 ui->passwordEdit->text().length() >= 4 &&
                 ui->passwordEdit->text() == ui->confirmPasswordEdit->text() &&
                 ui->agreeCheckBox->isChecked();
    ui->signUpButton->setEnabled(valid);
}

void RegisterWindow::on_signUpButton_clicked() {
    ui->signUpButton->setText("⏳ Registering...");
    ui->signUpButton->setEnabled(false);
    QApplication::processEvents();
    if (!client_ || !client_->isConnected()) {
        client_ = std::make_shared<ChatClient>("localhost", 8080);
        if (!client_->connect()) {
            showErrorWithShake("❌ Failed to connect to server");
            resetFormState();
            return;
        }
    }
    try {
        client_->registerUser(ui->usernameEdit->text().toStdString(), ui->passwordEdit->text().toStdString());
        ui->signUpButton->setText("✅ Success!");
        QApplication::processEvents();
        QThread::msleep(300);
        emit registerSuccessful(client_);
        accept();
    } catch (const std::exception& e) {
        showErrorWithShake(QString("❌ %1").arg(e.what()));
        resetFormState();
    }
}

void RegisterWindow::showErrorWithShake(const QString& message)
{
    // Shake animation для ошибок (matching LoginWindow)
    ui->errorLabel->setText(message);
    ui->errorLabel->show();
    
    // Создаем shake animation для карточки
    QPropertyAnimation* shakeAnim = new QPropertyAnimation(registerCard_, "pos");
    shakeAnim->setDuration(AnimationConfig::STATE_CHANGE_DURATION * 2);
    
    QPoint startPos = registerCard_->pos();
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

void RegisterWindow::resetFormState() {
    ui->signUpButton->setText("Sign Up");
    validateForm();
}
