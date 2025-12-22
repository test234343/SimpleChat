#include "LoginWindow.h"
#include "RegisterWindow.h"
#include "MainWindow.h"
#include <QApplication>
#include <QPropertyAnimation>
#include <QParallelAnimationGroup>
#include <QStackedWidget>
#include <QEasingCurve>
#include <QPoint>
#include <QVBoxLayout>
#include <memory>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    // Modern Flat 2.0 Design System - 2025
    a.setStyleSheet(R"(
        /* ================================================================
           GLOBAL RESET & BASE STYLES
           ================================================================ */
        * {
            font-family: 'Inter', 'Segoe UI', 'Roboto', sans-serif;
            outline: none;
        }
        
        QWidget {
            background-color: #121212;
            color: #E0E0E0;
        }
        
        /* ================================================================
           MAIN WINDOW
           ================================================================ */
        QMainWindow {
            background-color: #121212;
        }
        QMainWindow::separator {
            background-color: #2C2C2C;
            width: 1px;
            height: 1px;
        }
        
        /* ================================================================
           MENU BAR
           ================================================================ */
        QMenuBar {
            background-color: #1A1A1A;
            color: #E0E0E0;
            border-bottom: 1px solid #2C2C2C;
            padding: 4px 8px;
            font-size: 13px;
        }
        QMenuBar::item {
            background-color: transparent;
            padding: 8px 14px;
            border-radius: 6px;
        }
        QMenuBar::item:selected {
            background-color: #252525;
        }
        QMenuBar::item:pressed {
            background-color: #6366F1;
            color: white;
        }
        QMenu {
            background-color: #1A1A1A;
            color: #E0E0E0;
            border: 1px solid #2C2C2C;
            border-radius: 8px;
            padding: 6px;
        }
        QMenu::item {
            padding: 10px 24px 10px 16px;
            border-radius: 6px;
            margin: 2px 4px;
        }
        QMenu::item:selected {
            background-color: #6366F1;
            color: white;
        }
        
        /* ================================================================
           INPUT FIELDS
           ================================================================ */
        QLineEdit, QTextEdit {
            background-color: #1E1E1E;
            color: #E0E0E0;
            border: 1px solid #2C2C2C;
            border-radius: 8px;
            padding: 10px 15px;
            selection-background-color: #6366F1;
            selection-color: white;
            font-size: 14px;
        }
        QLineEdit:hover, QTextEdit:hover {
            border: 1px solid #3C3C3C;
            background-color: #252525;
        }
        QLineEdit:focus, QTextEdit:focus {
            border: 1px solid #6366F1;
            background-color: #1E1E1E;
        }
        QLineEdit::placeholder {
            color: #9E9E9E;
        }
        
        /* ================================================================
           BUTTONS
           ================================================================ */
        QPushButton {
            background-color: #6366F1;
            color: white;
            border: none;
            border-radius: 8px;
            font-weight: 600;
            font-size: 14px;
            padding: 10px 20px;
            min-height: 20px;
        }
        QPushButton:hover {
            background-color: #5558E3;
        }
        QPushButton:pressed {
            background-color: #4A4DD0;
        }
        QPushButton:disabled {
            background-color: #2C2C2C;
            color: #6E6E6E;
        }
        
        /* ================================================================
           CHAT LIST (QListWidget)
           ================================================================ */
        QListWidget {
            background-color: #1A1A1A;
            border: none;
            border-right: 1px solid #2C2C2C;
            outline: none;
            padding: 8px;
        }
        QListWidget::item {
            padding: 12px;
            border-radius: 10px;
            margin: 2px 4px;
            min-height: 56px;
        }
        QListWidget::item:selected {
            background-color: rgba(99, 102, 241, 0.15);
            border-left: 4px solid #6366F1;
        }
        QListWidget::item:hover:!selected {
            background-color: #252525;
        }
        
            padding: 16px;
            font-size: 14px;
            selection-background-color: #6366F1;
        }
        
        /* ================================================================
           SCROLLBARS
           ================================================================ */
        QScrollBar:vertical {
            border: none;
            background: transparent;
            width: 8px;
            margin: 4px 2px;
        }
        QScrollBar::handle:vertical {
            background: #2C2C2C;
            border-radius: 4px;
            min-height: 30px;
        }
        QScrollBar::handle:vertical:hover {
            background: #3C3C3C;
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
            height: 0px;
        }
        QScrollBar:horizontal {
            border: none;
            background: transparent;
            height: 8px;
            margin: 2px 4px;
        }
        QScrollBar::handle:horizontal {
            background: #2C2C2C;
            border-radius: 4px;
            min-width: 30px;
        }
        QScrollBar::handle:horizontal:hover {
            background: #3C3C3C;
        }
        QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal {
            width: 0px;
        }
        
        /* ================================================================
           DIALOGS
           ================================================================ */
        QDialog {
            background-color: #121212;
            border-radius: 12px;
        }
        
        QLabel {
            color: #E0E0E0;
            background-color: transparent;
        }
        
        /* ================================================================
           CHECKBOX
           ================================================================ */
        QCheckBox {
            color: #E0E0E0;
            spacing: 8px;
        }
        QCheckBox::indicator {
            width: 18px;
            height: 18px;
            border: 1px solid #2C2C2C;
            border-radius: 4px;
            background-color: #1E1E1E;
        }
        QCheckBox::indicator:hover {
            border: 1px solid #6366F1;
        }
        QCheckBox::indicator:checked {
            background-color: #6366F1;
            border: 1px solid #6366F1;
        }
        
        /* ================================================================
           PROGRESS BAR
           ================================================================ */
        QProgressBar {
            background-color: #2C2C2C;
            border: none;
            border-radius: 2px;
            height: 4px;
        }
        QProgressBar::chunk {
            background-color: #6366F1;
            border-radius: 2px;
        }
        
        /* ================================================================
           STATUS BAR
           ================================================================ */
        /* Status Bar */
        QStatusBar {
            background-color: #007acc;
            color: white;
            border-top: 1px solid #005a9e;
            padding: 4px;
        }
        
        /* Input Dialog */
        QInputDialog {
            background-color: #2d2d30;
        }
        
        /* Message Box */
        QMessageBox {
            background-color: #2d2d30;
        }
        QMessageBox QLabel {
            color: #e0e0e0;
            min-width: 300px;
        }
        QMessageBox QPushButton {
            min-width: 80px;
            padding: 8px 20px;
        }
    )");

    // Создаем контейнер для переключения между Login и Register
    QDialog container;
    container.setWindowTitle("Chat");
    container.setFixedSize(400, 720);
    container.setStyleSheet("QDialog { background-color: #121212; }");
    
    QStackedWidget* stack = new QStackedWidget(&container);
    stack->setContentsMargins(0, 0, 0, 0);
    
    LoginWindow* loginWindow = new LoginWindow(stack);
    RegisterWindow* registerWindow = new RegisterWindow(stack);
    
    stack->addWidget(loginWindow);
    stack->addWidget(registerWindow);
    stack->setCurrentWidget(loginWindow);
    
    QVBoxLayout* containerLayout = new QVBoxLayout(&container);
    containerLayout->setContentsMargins(0, 0, 0, 0);
    containerLayout->addWidget(stack);
    
    MainWindow* mainWindow = nullptr;
    
    // Подключения для Login
    QObject::connect(loginWindow, &LoginWindow::loginSuccessful, 
        [&](std::shared_ptr<ChatClient> client) {
            mainWindow = new MainWindow(client);
            mainWindow->show();
            container.accept();
    });
    
    // Подключения для Register
    QObject::connect(registerWindow, &RegisterWindow::registerSuccessful, 
        [&](std::shared_ptr<ChatClient> client) {
            mainWindow = new MainWindow(client);
            mainWindow->show();
            container.accept();
    });
    
    // Переход от Login к Register
    QObject::connect(loginWindow, &LoginWindow::showRegisterRequested, [=]() {
        // Анимация горизонтального сдвига
        QPropertyAnimation* slideOut = new QPropertyAnimation(loginWindow, "pos");
        slideOut->setDuration(300);
        slideOut->setStartValue(QPoint(0, 0));
        slideOut->setEndValue(QPoint(-400, 0));
        slideOut->setEasingCurve(QEasingCurve::InOutQuad);
        
        registerWindow->move(400, 0);
        QPropertyAnimation* slideIn = new QPropertyAnimation(registerWindow, "pos");
        slideIn->setDuration(300);
        slideIn->setStartValue(QPoint(400, 0));
        slideIn->setEndValue(QPoint(0, 0));
        slideIn->setEasingCurve(QEasingCurve::InOutQuad);
        
        QParallelAnimationGroup* group = new QParallelAnimationGroup;
        group->addAnimation(slideOut);
        group->addAnimation(slideIn);
        
        QObject::connect(group, &QParallelAnimationGroup::finished, [=]() {
            stack->setCurrentWidget(registerWindow);
            loginWindow->move(0, 0);
        });
        
        group->start(QAbstractAnimation::DeleteWhenStopped);
    });
    
    // Переход от Register к Login
    QObject::connect(registerWindow, &RegisterWindow::showLoginRequested, [=]() {
        // Анимация горизонтального сдвига
        QPropertyAnimation* slideOut = new QPropertyAnimation(registerWindow, "pos");
        slideOut->setDuration(300);
        slideOut->setStartValue(QPoint(0, 0));
        slideOut->setEndValue(QPoint(400, 0));
        slideOut->setEasingCurve(QEasingCurve::InOutQuad);
        
        loginWindow->move(-400, 0);
        QPropertyAnimation* slideIn = new QPropertyAnimation(loginWindow, "pos");
        slideIn->setDuration(300);
        slideIn->setStartValue(QPoint(-400, 0));
        slideIn->setEndValue(QPoint(0, 0));
        slideIn->setEasingCurve(QEasingCurve::InOutQuad);
        
        QParallelAnimationGroup* group = new QParallelAnimationGroup;
        group->addAnimation(slideOut);
        group->addAnimation(slideIn);
        
        QObject::connect(group, &QParallelAnimationGroup::finished, [=]() {
            stack->setCurrentWidget(loginWindow);
            registerWindow->move(0, 0);
        });
        
        group->start(QAbstractAnimation::DeleteWhenStopped);
    });

    if (container.exec() == QDialog::Accepted && mainWindow) {
        return a.exec();
    }

    return 0;
}
