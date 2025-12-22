#include "ProfileWindow.h"
#include "ui_ProfileWindow.h"
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>
#include <QGraphicsDropShadowEffect>
#include <QPropertyAnimation>

ProfileWindow::ProfileWindow(std::shared_ptr<ChatClient> client, QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::ProfileWindow)
    , client_(client)
    , isDarkTheme_(true)
{
    ui->setupUi(this);
    
    // Get current user info
    const User& currentUser = client_->getCurrentUser();
    originalName_ = QString::fromStdString(currentUser.name);
    
    // Set initial values
    ui->nameEdit->setText(originalName_);
    ui->nameLabel->setText(originalName_);
    
    // Create avatar
    QString avatarColor = QString::fromStdString(currentUser.avatarColor);
    QString initial = originalName_.left(1).toUpper();
    
    // Create avatar label with color
    QPixmap avatarPixmap(80, 80);
    avatarPixmap.fill(Qt::transparent);
    QPainter painter(&avatarPixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    
    // Get color from avatarColor string (e.g., "bg-indigo-500" -> "#6366F1")
    QColor color = QColor("#6366F1"); // Default
    if (avatarColor.contains("red")) color = QColor("#ef4444");
    else if (avatarColor.contains("orange")) color = QColor("#f97316");
    else if (avatarColor.contains("amber")) color = QColor("#f59e0b");
    else if (avatarColor.contains("green")) color = QColor("#22c55e");
    else if (avatarColor.contains("emerald")) color = QColor("#10b981");
    else if (avatarColor.contains("teal")) color = QColor("#14b8a6");
    else if (avatarColor.contains("cyan")) color = QColor("#06b6d4");
    else if (avatarColor.contains("sky")) color = QColor("#0ea5e9");
    else if (avatarColor.contains("blue")) color = QColor("#3b82f6");
    else if (avatarColor.contains("indigo")) color = QColor("#6366F1");
    else if (avatarColor.contains("violet")) color = QColor("#8b5cf6");
    else if (avatarColor.contains("purple")) color = QColor("#a855f7");
    else if (avatarColor.contains("fuchsia")) color = QColor("#d946ef");
    else if (avatarColor.contains("pink")) color = QColor("#ec4899");
    else if (avatarColor.contains("rose")) color = QColor("#f43f5e");
    
    QPainterPath path;
    path.addEllipse(0, 0, 80, 80);
    painter.fillPath(path, color);
    
    painter.setPen(Qt::white);
    painter.setFont(QFont("Inter", 32, QFont::Bold));
    painter.drawText(avatarPixmap.rect(), Qt::AlignCenter, initial);
    
    ui->avatarLabel->setPixmap(avatarPixmap);
    
    // Apply theme
    applyTheme(true);
    
    // Set window properties
    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);
    setModal(true);
    resize(400, 500);
}

ProfileWindow::~ProfileWindow()
{
    delete ui;
}

void ProfileWindow::applyTheme(bool isDark)
{
    isDarkTheme_ = isDark;
    
    QString bgColor = isDark ? "#121212" : "#FFFFFF";
    QString surfaceColor = isDark ? "#1E1E1E" : "#F5F5F5";
    QString textPrimary = isDark ? "#E0E0E0" : "#121212";
    QString textSecondary = isDark ? "#9E9E9E" : "#6E6E6E";
    QString borderColor = isDark ? "#2C2C2C" : "#E0E0E0";
    QString accentColor = "#6366F1";
    QString accentHover = "#5558E3";
    QString accentPressed = "#4A4DD0";
    
    setStyleSheet(QString(
        "QDialog#ProfileWindow {"
        "background-color: %1;"
        "}"
        "QLabel {"
        "color: %2;"
        "font-family: 'Inter', 'Roboto', 'Segoe UI', sans-serif;"
        "}"
        "QLabel#nameLabel {"
        "font-size: 20px;"
        "font-weight: 600;"
        "color: %2;"
        "margin-top: 8px;"
        "}"
        "QLabel#nameTitleLabel {"
        "font-size: 12px;"
        "font-weight: 500;"
        "color: %3;"
        "margin-bottom: 4px;"
        "}"
        "QLineEdit {"
        "background-color: %4;"
        "color: %2;"
        "border: 1px solid %5;"
        "border-radius: 8px;"
        "padding: 12px 16px;"
        "font-size: 14px;"
        "font-family: 'Inter', 'Roboto', 'Segoe UI', sans-serif;"
        "min-height: 48px;"
        "}"
        "QLineEdit:hover {"
        "border: 1px solid %6;"
        "background-color: %7;"
        "}"
        "QLineEdit:focus {"
        "border: 1px solid %8;"
        "background-color: %4;"
        "}"
        "QLineEdit::placeholder {"
        "color: %3;"
        "}"
        "QPushButton {"
        "background-color: %8;"
        "color: #FFFFFF;"
        "border: none;"
        "border-radius: 8px;"
        "padding: 12px 24px;"
        "font-size: 15px;"
        "font-weight: 500;"
        "font-family: 'Inter', 'Roboto', 'Segoe UI', sans-serif;"
        "min-height: 48px;"
        "}"
        "QPushButton:hover {"
        "background-color: %9;"
        "}"
        "QPushButton:pressed {"
        "background-color: %10;"
        "}"
        "QPushButton#cancelButton {"
        "background-color: transparent;"
        "color: %2;"
        "border: 1px solid %5;"
        "}"
        "QPushButton#cancelButton:hover {"
        "background-color: %4;"
        "border: 1px solid %6;"
        "}"
        "QWidget#headerWidget {"
        "background-color: %4;"
        "border-bottom: 1px solid %5;"
        "padding: 24px;"
        "}"
        "QWidget#contentWidget {"
        "background-color: %1;"
        "padding: 24px;"
        "}"
    ).arg(bgColor, textPrimary, textSecondary, surfaceColor, borderColor, 
          isDark ? "#3C3C3C" : "#D0D0D0", isDark ? "#262626" : "#EEEEEE",
          accentColor, accentHover, accentPressed));
}

void ProfileWindow::on_changeNameButton_clicked()
{
    QString newName = ui->nameEdit->text().trimmed();
    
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
    
    // TODO: Implement updateUser API call when server supports it
    // For now, just emit signal and show success message
    emit userNameChanged(newName);
    
    QMessageBox::information(this, "Success", 
        QString("Name changed to: %1\n\nNote: Server-side update will be implemented soon.").arg(newName));
    
    accept();
}

void ProfileWindow::on_cancelButton_clicked()
{
    reject();
}

