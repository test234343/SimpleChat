// SettingsWindow.cpp - Modern Telegram-style Settings UI
#include "SettingsWindow.h"
#include "StyleEngine.h"
#include "ThemeManager.h"
#include <QPainter>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSettings>

SettingsWindow::SettingsWindow(std::shared_ptr<ChatClient> client, QWidget *parent)
    : QDialog(parent), client_(client), isDarkTheme_(ThemeManager::instance()->currentTheme() == ThemeManager::Dark)
{
    setupModernUI();
    loadSettings();
    connect(ThemeManager::instance(), &ThemeManager::themeChanged, this, &SettingsWindow::onThemeChanged);
    applyTheme(isDarkTheme_);
    setWindowTitle("Settings");
    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);
    setModal(true);
    setMinimumSize(420, 820);
    setMaximumSize(520, 950);
}

SettingsWindow::~SettingsWindow() { saveSettings(); }

void SettingsWindow::setupModernUI()
{
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(28, 28, 28, 28);
    mainLayout->setSpacing(20);

    // === HEADER ===
    QHBoxLayout* headerLayout = new QHBoxLayout();
    headerLayout->setSpacing(16);
    headerIcon_ = new QLabel(this);
    headerIcon_->setFixedSize(48, 48);
    headerLayout->addWidget(headerIcon_);
    
    QVBoxLayout* titleLayout = new QVBoxLayout();
    titleLayout->setSpacing(4);
    titleLabel_ = new QLabel("Settings", this);
    subtitleLabel_ = new QLabel("Customize your experience", this);
    titleLayout->addWidget(titleLabel_);
    titleLayout->addWidget(subtitleLabel_);
    headerLayout->addLayout(titleLayout);
    headerLayout->addStretch();
    mainLayout->addLayout(headerLayout);

    // === APPEARANCE SECTION ===
    appearanceSectionLabel_ = new QLabel("APPEARANCE", this);
    mainLayout->addWidget(appearanceSectionLabel_);

    QWidget* themeCard = new QWidget(this);
    themeCard->setObjectName("card");
    QVBoxLayout* themeCardLayout = new QVBoxLayout(themeCard);
    themeCardLayout->setContentsMargins(20, 18, 20, 18);
    themeCardLayout->setSpacing(14);

    // === Theme row ===
    QHBoxLayout* themeRow = new QHBoxLayout();
    themeRow->setContentsMargins(0, 0, 0, 0);
    themeRow->setSpacing(12);
    
    // Left side - labels
    QVBoxLayout* themeLabelLayout = new QVBoxLayout();
    themeLabelLayout->setContentsMargins(0, 0, 0, 0);
    themeLabelLayout->setSpacing(4);
    
    themeLabel_ = new QLabel("Theme", this);
    themeDescLabel_ = new QLabel("Switch between dark and light mode", this);
    
    themeLabelLayout->addWidget(themeLabel_);
    themeLabelLayout->addWidget(themeDescLabel_);
    
    themeRow->addLayout(themeLabelLayout, 1);
    
    // Right side - Dark/Light toggle
    QWidget* toggleContainer = new QWidget(this);
    toggleContainer->setObjectName("toggleContainer");
    toggleContainer->setFixedSize(120, 36);
    QHBoxLayout* toggleLayout = new QHBoxLayout(toggleContainer);
    toggleLayout->setContentsMargins(3, 3, 3, 3);
    toggleLayout->setSpacing(0);
    
    darkThemeBtn_ = new QPushButton("Dark", this);
    darkThemeBtn_->setObjectName("toggleBtn");
    darkThemeBtn_->setCheckable(true);
    darkThemeBtn_->setChecked(isDarkTheme_);
    darkThemeBtn_->setCursor(Qt::PointingHandCursor);
    darkThemeBtn_->setFixedHeight(30);
    
    lightThemeBtn_ = new QPushButton("Light", this);
    lightThemeBtn_->setObjectName("toggleBtn");
    lightThemeBtn_->setCheckable(true);
    lightThemeBtn_->setChecked(!isDarkTheme_);
    lightThemeBtn_->setCursor(Qt::PointingHandCursor);
    lightThemeBtn_->setFixedHeight(30);
    
    toggleLayout->addWidget(darkThemeBtn_);
    toggleLayout->addWidget(lightThemeBtn_);
    themeRow->addWidget(toggleContainer, 0, Qt::AlignVCenter);
    
    themeCardLayout->addLayout(themeRow);

    // === Preview section ===
    previewLabel_ = new QLabel("Preview", this);
    themeCardLayout->addWidget(previewLabel_);
    
    // Chat preview - use surfaceColor, not primaryBg
    chatPreviewWidget_ = new QWidget(this);
    chatPreviewWidget_->setObjectName("chatPreviewBox");
    chatPreviewWidget_->setMinimumHeight(110);
    QVBoxLayout* chatPreviewLayout = new QVBoxLayout(chatPreviewWidget_);
    chatPreviewLayout->setContentsMargins(14, 12, 14, 12);
    chatPreviewLayout->setSpacing(10);
    
    // Incoming message
    QHBoxLayout* incomingLayout = new QHBoxLayout();
    incomingLayout->setContentsMargins(0, 0, 0, 0);
    incomingBubble_ = new QLabel("Hello! How are you?", this);
    incomingBubble_->setObjectName("incomingBubble");
    incomingLayout->addWidget(incomingBubble_);
    incomingLayout->addStretch();
    chatPreviewLayout->addLayout(incomingLayout);
    
    // Outgoing message
    QHBoxLayout* outgoingLayout = new QHBoxLayout();
    outgoingLayout->setContentsMargins(0, 0, 0, 0);
    outgoingLayout->addStretch();
    outgoingBubble_ = new QLabel("I'm doing great, thanks!", this);
    outgoingBubble_->setObjectName("outgoingBubble");
    outgoingLayout->addWidget(outgoingBubble_);
    chatPreviewLayout->addLayout(outgoingLayout);
    
    themeCardLayout->addWidget(chatPreviewWidget_);
    mainLayout->addWidget(themeCard);

    // === NOTIFICATIONS SECTION ===
    notificationsSectionLabel_ = new QLabel("NOTIFICATIONS", this);
    mainLayout->addWidget(notificationsSectionLabel_);
    
    QWidget* notifCard = new QWidget(this);
    notifCard->setObjectName("card");
    QVBoxLayout* notifCardLayout = new QVBoxLayout(notifCard);
    notifCardLayout->setContentsMargins(20, 6, 20, 6);
    notifCardLayout->setSpacing(0);
    
    QWidget* soundRow = createSettingRow("Notification sounds", "Play sound for new messages", soundToggle_, false);
    notifCardLayout->addWidget(soundRow);
    
    QWidget* desktopRow = createSettingRow("Desktop notifications", "Show popup notifications", desktopNotifToggle_, true);
    notifCardLayout->addWidget(desktopRow);
    
    mainLayout->addWidget(notifCard);

    // === CHAT SECTION ===
    chatSectionLabel_ = new QLabel("CHAT", this);
    mainLayout->addWidget(chatSectionLabel_);
    
    QWidget* chatCard = new QWidget(this);
    chatCard->setObjectName("card");
    QVBoxLayout* chatCardLayout = new QVBoxLayout(chatCard);
    chatCardLayout->setContentsMargins(20, 6, 20, 6);
    chatCardLayout->setSpacing(0);
    
    QWidget* enterRow = createSettingRow("Enter to send", "Press Enter to send messages", enterToSendToggle_, false);
    chatCardLayout->addWidget(enterRow);
    
    QWidget* timestampRow = createSettingRow("Show timestamps", "Display message timestamps", showTimestampsToggle_, true);
    chatCardLayout->addWidget(timestampRow);
    
    mainLayout->addWidget(chatCard);

    // === SPACER AND BUTTON ===
    mainLayout->addStretch();
    
    QHBoxLayout* buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch();
    closeButton_ = new QPushButton("Done", this);
    closeButton_->setObjectName("primaryBtn");
    closeButton_->setFixedSize(120, 44);
    closeButton_->setCursor(Qt::PointingHandCursor);
    buttonLayout->addWidget(closeButton_);
    mainLayout->addLayout(buttonLayout);

    // === CONNECTIONS ===
    connect(darkThemeBtn_, &QPushButton::clicked, this, &SettingsWindow::onDarkThemeClicked);
    connect(lightThemeBtn_, &QPushButton::clicked, this, &SettingsWindow::onLightThemeClicked);
    connect(closeButton_, &QPushButton::clicked, this, &QDialog::accept);
    connect(soundToggle_, &QPushButton::clicked, this, [this]() { saveSettings(); updateToggleSwitches(); });
    connect(desktopNotifToggle_, &QPushButton::clicked, this, [this]() { saveSettings(); updateToggleSwitches(); });
    connect(enterToSendToggle_, &QPushButton::clicked, this, [this]() { saveSettings(); updateToggleSwitches(); });
    connect(showTimestampsToggle_, &QPushButton::clicked, this, [this]() { saveSettings(); updateToggleSwitches(); });
}

QWidget* SettingsWindow::createSettingRow(const QString& title, const QString& description, QPushButton*& toggle, bool isLast)
{
    QWidget* row = new QWidget(this);
    row->setObjectName(isLast ? "settingRowLast" : "settingRow");
    row->setFixedHeight(56);
    
    QHBoxLayout* rowLayout = new QHBoxLayout(row);
    rowLayout->setContentsMargins(0, 10, 0, 10);
    rowLayout->setSpacing(12);
    
    QVBoxLayout* textLayout = new QVBoxLayout();
    textLayout->setContentsMargins(0, 0, 0, 0);
    textLayout->setSpacing(2);
    
    QLabel* titleLabel = new QLabel(title, this);
    titleLabel->setObjectName("settingTitle");
    
    QLabel* descLabel = new QLabel(description, this);
    descLabel->setObjectName("settingDesc");
    
    textLayout->addStretch();
    textLayout->addWidget(titleLabel);
    textLayout->addWidget(descLabel);
    textLayout->addStretch();
    
    rowLayout->addLayout(textLayout, 1);
    
    toggle = new QPushButton(this);
    toggle->setObjectName("toggleSwitch");
    toggle->setCheckable(true);
    toggle->setChecked(true);
    toggle->setFixedSize(46, 26);
    toggle->setCursor(Qt::PointingHandCursor);
    
    rowLayout->addWidget(toggle, 0, Qt::AlignVCenter);
    
    return row;
}

QWidget* SettingsWindow::createToggleRow(const QString& title, const QString& description, QPushButton*& toggle)
{
    return createSettingRow(title, description, toggle, false);
}


void SettingsWindow::createHeaderIcon()
{
    QPixmap icon(48, 48);
    icon.fill(Qt::transparent);
    QPainter painter(&icon);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(QColor(ThemePalette::ACCENT_PRIMARY), 2.5));
    painter.setBrush(Qt::NoBrush);
    painter.drawEllipse(12, 12, 24, 24);
    painter.drawLine(24, 6, 24, 12);
    painter.drawLine(24, 36, 24, 42);
    painter.drawLine(6, 24, 12, 24);
    painter.drawLine(36, 24, 42, 24);
    painter.end();
    headerIcon_->setPixmap(icon);
}

void SettingsWindow::loadSettings()
{
    QSettings settings;
    soundToggle_->setChecked(settings.value("notifications/sound", true).toBool());
    desktopNotifToggle_->setChecked(settings.value("notifications/desktop", true).toBool());
    enterToSendToggle_->setChecked(settings.value("chat/enterToSend", true).toBool());
    showTimestampsToggle_->setChecked(settings.value("chat/showTimestamps", true).toBool());
}

void SettingsWindow::saveSettings()
{
    QSettings settings;
    settings.setValue("notifications/sound", soundToggle_->isChecked());
    settings.setValue("notifications/desktop", desktopNotifToggle_->isChecked());
    settings.setValue("chat/enterToSend", enterToSendToggle_->isChecked());
    settings.setValue("chat/showTimestamps", showTimestampsToggle_->isChecked());
}

void SettingsWindow::onDarkThemeClicked()
{
    darkThemeBtn_->setChecked(true);
    lightThemeBtn_->setChecked(false);
    ThemeManager::instance()->setTheme(ThemeManager::Dark);
}

void SettingsWindow::onLightThemeClicked()
{
    lightThemeBtn_->setChecked(true);
    darkThemeBtn_->setChecked(false);
    ThemeManager::instance()->setTheme(ThemeManager::Light);
}

void SettingsWindow::onThemeChanged(ThemeManager::Theme newTheme)
{
    isDarkTheme_ = (newTheme == ThemeManager::Dark);
    darkThemeBtn_->setChecked(isDarkTheme_);
    lightThemeBtn_->setChecked(!isDarkTheme_);
    applyTheme(isDarkTheme_);
    emit themeChanged(isDarkTheme_);
}

void SettingsWindow::applyTheme(bool isDark)
{
    QString primaryBg = StyleEngine::primaryBackground(isDark);
    QString surfaceColor = StyleEngine::surfaceColor(isDark);
    QString borderColor = StyleEngine::borderColor(isDark);
    QString textPrimary = StyleEngine::primaryText(isDark);
    QString textSecondary = StyleEngine::secondaryText(isDark);
    QString hoverColor = StyleEngine::hoverColor(isDark);
    QString surfaceInputColor = StyleEngine::surfaceInputColor(isDark);
    QString outgoingMsg = StyleEngine::outgoingMessageColor(isDark);
    QString incomingMsg = StyleEngine::incomingMessageColor(isDark);
    
    // Toggle container uses surfaceInputColor for light theme (gray background)
    // Requirements L5.2: Input fields SHALL have background #F0F0F0
    QString toggleBgColor = isDark ? borderColor : surfaceInputColor;
    
    setStyleSheet(QString(
        "QDialog { background-color: %1; }"
        "QLabel { color: %2; font-family: %3; background: transparent; }"
        "QWidget#card { background-color: %4; border-radius: 12px; }"
        "QWidget#toggleContainer { background-color: %5; border-radius: 18px; }"
        "QPushButton#toggleBtn { background-color: transparent; color: %6; border: none; border-radius: 15px; padding: 4px 10px; font-size: 13px; font-weight: 500; }"
        "QPushButton#toggleBtn:checked { background-color: %7; color: #FFFFFF; }"
        "QPushButton#toggleBtn:hover:!checked { background-color: %8; }"
        "QPushButton#toggleSwitch { background-color: %5; border: none; border-radius: 13px; }"
        "QPushButton#toggleSwitch:checked { background-color: %7; }"
        "QWidget#settingRow { background: transparent; border-bottom: 1px solid %9; }"
        "QWidget#settingRowLast { background: transparent; border: none; }"
        "QLabel#settingTitle { font-size: 14px; font-weight: 500; color: %2; background: transparent; }"
        "QLabel#settingDesc { font-size: 12px; color: %6; background: transparent; }"
        "QWidget#chatPreviewBox { background-color: %10; border: 1px solid %9; border-radius: 8px; }"
        "QPushButton#primaryBtn { background-color: %7; color: #FFFFFF; border: none; border-radius: 12px; font-size: 14px; font-weight: 500; }"
        "QPushButton#primaryBtn:hover { background-color: %11; }"
        "QPushButton#primaryBtn:pressed { background-color: %12; }"
    ).arg(primaryBg, textPrimary, Typography::FONT_FAMILY, surfaceColor, toggleBgColor)
     .arg(textSecondary, ThemePalette::ACCENT_PRIMARY, hoverColor, borderColor)
     .arg(surfaceColor, ThemePalette::ACCENT_HOVER, ThemePalette::ACCENT_PRESSED));
    
    titleLabel_->setStyleSheet(QString("font-size: 20px; font-weight: 600; color: %1;").arg(textPrimary));
    subtitleLabel_->setStyleSheet(QString("font-size: 13px; color: %1;").arg(textSecondary));
    
    QString sectionStyle = QString("font-size: 12px; font-weight: 600; color: %1; letter-spacing: 0.5px;").arg(textSecondary);
    appearanceSectionLabel_->setStyleSheet(sectionStyle);
    notificationsSectionLabel_->setStyleSheet(sectionStyle);
    chatSectionLabel_->setStyleSheet(sectionStyle);
    
    // Style outgoing bubble - green background with dark text for light theme
    // Requirements L3.1: Outgoing messages SHALL have green background #DCFFC8 (like Telegram)
    QString outgoingTextColor = isDark ? "#FFFFFF" : ThemePalette::LIGHT_TEXT_PRIMARY;
    outgoingBubble_->setStyleSheet(QString(
        "QLabel#outgoingBubble { background-color: %1; color: %2; padding: 8px 12px; border-radius: 14px; font-size: 13px; }"
    ).arg(outgoingMsg, outgoingTextColor));
    
    // Style incoming bubble - white with shadow for light theme
    // Requirements L3.2: Incoming messages SHALL have white background #FFFFFF with shadow
    if (isDark) {
        incomingBubble_->setStyleSheet(QString(
            "QLabel#incomingBubble { background-color: %1; color: %2; padding: 8px 12px; border-radius: 14px; font-size: 13px; }"
        ).arg(incomingMsg, textPrimary));
    } else {
        // Light theme: white background with subtle shadow effect using border
        incomingBubble_->setStyleSheet(QString(
            "QLabel#incomingBubble { background-color: %1; color: %2; padding: 8px 12px; border-radius: 14px; font-size: 13px; border: 1px solid %3; }"
        ).arg(incomingMsg, textPrimary, ThemePalette::LIGHT_BORDER));
    }
    
    themeLabel_->setStyleSheet(QString("font-size: 14px; font-weight: 500; color: %1;").arg(textPrimary));
    themeDescLabel_->setStyleSheet(QString("font-size: 12px; color: %1;").arg(textSecondary));
    previewLabel_->setStyleSheet(QString("font-size: 12px; color: %1; font-weight: 500;").arg(textSecondary));
    
    createHeaderIcon();
    updateToggleSwitches();
}

void SettingsWindow::updateToggleSwitches()
{
    auto updateToggle = [this](QPushButton* toggle) {
        // Use LIGHT_SURFACE_INPUT for unchecked state in light theme
        QString bgColor = toggle->isChecked() ? ThemePalette::ACCENT_PRIMARY : 
                         (isDarkTheme_ ? "#3D4D5C" : ThemePalette::LIGHT_BORDER);
        toggle->setStyleSheet(QString("QPushButton#toggleSwitch { background-color: %1; border: none; border-radius: 13px; }").arg(bgColor));
    };
    updateToggle(soundToggle_);
    updateToggle(desktopNotifToggle_);
    updateToggle(enterToSendToggle_);
    updateToggle(showTimestampsToggle_);
}

void SettingsWindow::on_closeButton_clicked() { accept(); }
