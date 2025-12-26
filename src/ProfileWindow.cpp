#include "ProfileWindow.h"
#include "ui_ProfileWindow.h"
#include "StyleEngine.h"
#include "ThemeManager.h"
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>
#include <QGraphicsDropShadowEffect>
#include <QGraphicsOpacityEffect>
#include <QPropertyAnimation>
#include <QAbstractAnimation>
#include <QVBoxLayout>
#include <QHBoxLayout>

/**
 * @file ProfileWindow.cpp
 * @brief Modern profile window with Telegram-style design (matching Create Chat dialog)
 */

ProfileWindow::ProfileWindow(std::shared_ptr<ChatClient> client, QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::ProfileWindow)
    , client_(client)
    , isDarkTheme_(ThemeManager::instance()->currentTheme() == ThemeManager::Dark)
{
    ui->setupUi(this);
    
    // Get current user info
    const User& currentUser = client_->getCurrentUser();
    originalName_ = QString::fromStdString(currentUser.name);
    avatarColor_ = QString::fromStdString(currentUser.avatarColor);
    
    // Setup modern UI programmatically (like Create Chat dialog)
    setupModernUI();
    
    // Connect to ThemeManager for dynamic theme changes
    connect(ThemeManager::instance(), &ThemeManager::themeChanged,
            this, &ProfileWindow::onThemeChanged);
    
    // Apply initial theme
    applyTheme(isDarkTheme_);
    
    // Set window properties
    setWindowTitle("Edit Profile");
    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);
    setModal(true);
    setMinimumSize(380, 420);
    setMaximumSize(450, 500);
}

ProfileWindow::~ProfileWindow()
{
    delete ui;
}

void ProfileWindow::setupModernUI()
{
    // Clear existing layout
    if (layout()) {
        QLayoutItem* item;
        while ((item = layout()->takeAt(0)) != nullptr) {
            delete item->widget();
            delete item;
        }
        delete layout();
    }
    
    // Create new modern layout
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(28, 28, 28, 28);
    mainLayout->setSpacing(20);
    
    // Header with icon and title
    QHBoxLayout* headerLayout = new QHBoxLayout();
    headerLayout->setSpacing(16);
    
    // Profile icon (user silhouette)
    headerIcon_ = new QLabel(this);
    headerIcon_->setFixedSize(48, 48);
    headerLayout->addWidget(headerIcon_);
    
    QVBoxLayout* titleLayout = new QVBoxLayout();
    titleLayout->setSpacing(4);
    
    titleLabel_ = new QLabel("Edit Profile", this);
    subtitleLabel_ = new QLabel("Change your display name", this);
    
    titleLayout->addWidget(titleLabel_);
    titleLayout->addWidget(subtitleLabel_);
    headerLayout->addLayout(titleLayout);
    headerLayout->addStretch();
    mainLayout->addLayout(headerLayout);
    
    mainLayout->addSpacing(8);
    
    // Avatar section (centered)
    QHBoxLayout* avatarLayout = new QHBoxLayout();
    avatarLayout->addStretch();
    
    avatarLabel_ = new QLabel(this);
    avatarLabel_->setFixedSize(80, 80);
    avatarLabel_->setAlignment(Qt::AlignCenter);
    createAvatar(originalName_, avatarColor_);
    avatarLayout->addWidget(avatarLabel_);
    
    avatarLayout->addStretch();
    mainLayout->addLayout(avatarLayout);
    
    // Current name display
    currentNameLabel_ = new QLabel(originalName_, this);
    currentNameLabel_->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(currentNameLabel_);
    
    mainLayout->addSpacing(8);
    
    // Name input section
    nameFieldLabel_ = new QLabel("Display Name", this);
    mainLayout->addWidget(nameFieldLabel_);
    
    nameEdit_ = new QLineEdit(this);
    nameEdit_->setPlaceholderText("Enter your name...");
    nameEdit_->setText(originalName_);
    nameEdit_->setMinimumHeight(48);
    mainLayout->addWidget(nameEdit_);
    
    // Hint label
    hintLabel_ = new QLabel("This is how others will see you in chats", this);
    mainLayout->addWidget(hintLabel_);
    
    mainLayout->addStretch();
    
    // Buttons
    QHBoxLayout* buttonLayout = new QHBoxLayout();
    buttonLayout->setSpacing(12);
    
    cancelButton_ = new QPushButton("Cancel", this);
    cancelButton_->setObjectName("secondaryBtn");
    cancelButton_->setMinimumHeight(48);
    cancelButton_->setCursor(Qt::PointingHandCursor);
    
    saveButton_ = new QPushButton("Save Changes", this);
    saveButton_->setObjectName("primaryBtn");
    saveButton_->setMinimumHeight(48);
    saveButton_->setCursor(Qt::PointingHandCursor);
    
    buttonLayout->addWidget(cancelButton_);
    buttonLayout->addWidget(saveButton_);
    mainLayout->addLayout(buttonLayout);
    
    // Connect buttons
    connect(cancelButton_, &QPushButton::clicked, this, &QDialog::reject);
    connect(saveButton_, &QPushButton::clicked, this, &ProfileWindow::onSaveClicked);
    connect(nameEdit_, &QLineEdit::returnPressed, this, &ProfileWindow::onSaveClicked);
}

QColor ProfileWindow::getAvatarColor(const QString& avatarColorName)
{
    if (avatarColorName.contains("red")) return QColor("#ef4444");
    if (avatarColorName.contains("orange")) return QColor("#f97316");
    if (avatarColorName.contains("amber")) return QColor("#f59e0b");
    if (avatarColorName.contains("green")) return QColor(ThemePalette::SUCCESS);
    if (avatarColorName.contains("emerald")) return QColor("#10b981");
    if (avatarColorName.contains("teal")) return QColor("#14b8a6");
    if (avatarColorName.contains("cyan")) return QColor("#06b6d4");
    if (avatarColorName.contains("sky")) return QColor("#0ea5e9");
    if (avatarColorName.contains("blue")) return QColor(ThemePalette::ACCENT_PRIMARY);
    if (avatarColorName.contains("indigo")) return QColor("#6366F1");
    if (avatarColorName.contains("violet")) return QColor("#8b5cf6");
    if (avatarColorName.contains("purple")) return QColor("#a855f7");
    if (avatarColorName.contains("fuchsia")) return QColor("#d946ef");
    if (avatarColorName.contains("pink")) return QColor("#ec4899");
    if (avatarColorName.contains("rose")) return QColor("#f43f5e");
    return QColor(ThemePalette::ACCENT_PRIMARY);
}

void ProfileWindow::createAvatar(const QString& name, const QString& avatarColor)
{
    const int size = 80;
    QPixmap pixmap(size, size);
    pixmap.fill(Qt::transparent);
    
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);
    
    QColor bgColor = getAvatarColor(avatarColor);
    QString initial = name.isEmpty() ? "?" : name.left(1).toUpper();
    
    // Draw circle
    painter.setPen(Qt::NoPen);
    painter.setBrush(bgColor);
    painter.drawEllipse(0, 0, size, size);
    
    // Draw initial
    painter.setPen(Qt::white);
    painter.setFont(QFont(Typography::FONT_FAMILY, 28, QFont::Bold));
    painter.drawText(pixmap.rect(), Qt::AlignCenter, initial);
    
    painter.end();
    avatarLabel_->setPixmap(pixmap);
}

void ProfileWindow::createHeaderIcon()
{
    QPixmap icon(48, 48);
    icon.fill(Qt::transparent);
    
    QPainter painter(&icon);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(QColor(ThemePalette::ACCENT_PRIMARY), 2.5));
    painter.setBrush(Qt::NoBrush);
    
    // User silhouette icon
    painter.drawEllipse(14, 6, 20, 20);  // Head
    painter.drawArc(8, 28, 32, 20, 0, 180*16);  // Body
    
    painter.end();
    headerIcon_->setPixmap(icon);
}

void ProfileWindow::onThemeChanged(ThemeManager::Theme newTheme)
{
    isDarkTheme_ = (newTheme == ThemeManager::Dark);
    applyTheme(isDarkTheme_);
}


void ProfileWindow::applyTheme(bool isDark)
{
    isDarkTheme_ = isDark;
    
    QString primaryBg = StyleEngine::primaryBackground(isDark);
    QString secondaryBg = StyleEngine::secondaryBackground(isDark);
    QString surfaceColor = StyleEngine::surfaceColor(isDark);
    QString borderColor = StyleEngine::borderColor(isDark);
    QString textPrimary = StyleEngine::primaryText(isDark);
    QString textSecondary = StyleEngine::secondaryText(isDark);
    QString hoverColor = StyleEngine::hoverColor(isDark);
    
    // Main dialog style - matching Create Chat dialog exactly
    setStyleSheet(QString(
        "QDialog { background-color: %1; }"
        "QLabel { color: %2; font-family: %3; background: transparent; }"
        "QLineEdit {"
        "  background-color: %4;"
        "  color: %2;"
        "  border: none;"
        "  border-radius: 12px;"
        "  padding: 12px 16px;"
        "  font-size: %5px;"
        "  font-family: %3;"
        "}"
        "QLineEdit:focus { border: 2px solid %6; }"
        "QLineEdit::placeholder { color: %7; }"
        "QPushButton#primaryBtn {"
        "  background-color: %6;"
        "  color: #FFFFFF;"
        "  border: none;"
        "  border-radius: 12px;"
        "  padding: 12px 24px;"
        "  font-size: %5px;"
        "  font-weight: 500;"
        "  font-family: %3;"
        "}"
        "QPushButton#primaryBtn:hover { background-color: %8; }"
        "QPushButton#primaryBtn:pressed { background-color: %9; }"
        "QPushButton#secondaryBtn {"
        "  background-color: transparent;"
        "  color: %6;"
        "  border: 2px solid %6;"
        "  border-radius: 12px;"
        "  padding: 12px 24px;"
        "  font-size: %5px;"
        "  font-weight: 500;"
        "  font-family: %3;"
        "}"
        "QPushButton#secondaryBtn:hover { background-color: rgba(42, 171, 238, 0.1); }"
    ).arg(primaryBg, textPrimary, Typography::FONT_FAMILY, surfaceColor)
     .arg(Typography::FONT_SIZE_BASE)
     .arg(ThemePalette::ACCENT_PRIMARY, textSecondary)
     .arg(ThemePalette::ACCENT_HOVER, ThemePalette::ACCENT_PRESSED));
    
    // Title styling
    titleLabel_->setStyleSheet(QString("font-size: %1px; font-weight: 600; color: %2;")
        .arg(Typography::FONT_SIZE_XL).arg(textPrimary));
    
    // Subtitle styling
    subtitleLabel_->setStyleSheet(QString("font-size: %1px; color: %2;")
        .arg(Typography::FONT_SIZE_SM).arg(textSecondary));
    
    // Current name label
    currentNameLabel_->setStyleSheet(QString("font-size: %1px; font-weight: 600; color: %2;")
        .arg(Typography::FONT_SIZE_LG).arg(textPrimary));
    
    // Field label
    nameFieldLabel_->setStyleSheet(QString("font-size: %1px; font-weight: 500; color: %2;")
        .arg(Typography::FONT_SIZE_SM).arg(textSecondary));
    
    // Hint label
    hintLabel_->setStyleSheet(QString("font-size: %1px; color: %2;")
        .arg(Typography::FONT_SIZE_XS).arg(textSecondary));
    
    // Update header icon
    createHeaderIcon();
}

void ProfileWindow::onSaveClicked()
{
    QString newName = nameEdit_->text().trimmed();
    
    if (newName.isEmpty()) {
        QMessageBox::warning(this, "Error", "Name cannot be empty.");
        return;
    }
    
    if (newName.length() < 3) {
        QMessageBox::warning(this, "Error", "Name must be at least 3 characters long.");
        return;
    }
    
    if (newName.length() > 50) {
        QMessageBox::warning(this, "Error", "Name must be no more than 50 characters long.");
        return;
    }
    
    emit userNameChanged(newName);
    
    QMessageBox::information(this, "Success", 
        QString("Name changed to: %1\n\nNote: Server-side update will be implemented soon.").arg(newName));
    
    accept();
}

// Legacy slots for UI file compatibility
void ProfileWindow::on_changeNameButton_clicked()
{
    onSaveClicked();
}

void ProfileWindow::on_cancelButton_clicked()
{
    reject();
}
