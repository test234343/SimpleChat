#include "SettingsWindow.h"
#include "ui_SettingsWindow.h"
#include <QGraphicsDropShadowEffect>
#include <QPropertyAnimation>

SettingsWindow::SettingsWindow(std::shared_ptr<ChatClient> client, QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::SettingsWindow)
    , client_(client)
    , isDarkTheme_(true)
{
    ui->setupUi(this);
    
    // Set initial theme state
    ui->themeToggle->setChecked(false); // false = Dark, true = Light
    ui->themeToggle->setText("Dark");
    
    // Apply theme
    applyTheme(true);
    
    // Set window properties
    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);
    setModal(true);
    resize(450, 400);
}

SettingsWindow::~SettingsWindow()
{
    delete ui;
}

void SettingsWindow::applyTheme(bool isDark)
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
        "QDialog#SettingsWindow {"
        "background-color: %1;"
        "}"
        "QLabel {"
        "color: %2;"
        "font-family: 'Inter', 'Roboto', 'Segoe UI', sans-serif;"
        "}"
        "QLabel#titleLabel {"
        "font-size: 24px;"
        "font-weight: 600;"
        "color: %2;"
        "padding: 24px;"
        "}"
        "QGroupBox {"
        "background-color: %3;"
        "border: 1px solid %4;"
        "border-radius: 12px;"
        "padding: 20px;"
        "margin: 16px;"
        "font-size: 16px;"
        "font-weight: 600;"
        "color: %2;"
        "font-family: 'Inter', 'Roboto', 'Segoe UI', sans-serif;"
        "}"
        "QGroupBox::title {"
        "subcontrol-origin: margin;"
        "subcontrol-position: top left;"
        "padding: 0 8px;"
        "color: %2;"
        "}"
        "QLabel#themeLabel {"
        "font-size: 14px;"
        "font-weight: 400;"
        "color: %2;"
        "}"
        "QPushButton {"
        "background-color: %5;"
        "color: #FFFFFF;"
        "border: none;"
        "border-radius: 8px;"
        "padding: 12px 24px;"
        "font-size: 15px;"
        "font-weight: 500;"
        "font-family: 'Inter', 'Roboto', 'Segoe UI', sans-serif;"
        "min-height: 48px;"
        "min-width: 120px;"
        "}"
        "QPushButton:hover {"
        "background-color: %6;"
        "}"
        "QPushButton:pressed {"
        "background-color: %7;"
        "}"
        "QPushButton#themeToggle {"
        "background-color: %5;"
        "color: #FFFFFF;"
        "}"
        "QPushButton#themeToggle:hover {"
        "background-color: %6;"
        "}"
        "QPushButton#closeButton {"
        "background-color: %5;"
        "color: #FFFFFF;"
        "}"
    ).arg(bgColor, textPrimary, surfaceColor, borderColor, accentColor, accentHover, accentPressed));
}

void SettingsWindow::on_themeToggle_clicked()
{
    bool isLight = ui->themeToggle->isChecked();
    isDarkTheme_ = !isLight;
    
    ui->themeToggle->setText(isLight ? "Light" : "Dark");
    
    // Apply theme to this window
    applyTheme(!isLight);
    
    // Emit signal to change global theme
    emit themeChanged(!isLight);
}

void SettingsWindow::on_closeButton_clicked()
{
    accept();
}

