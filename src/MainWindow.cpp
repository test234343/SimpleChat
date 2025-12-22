#include "MainWindow.h"
#include "ui_MainWindow.h"
#include "ContactItemDelegate.h"
#include "ProfileWindow.h"
#include "SettingsWindow.h"
#include <QStatusBar>
#include <QTextCursor>
#include <QListWidgetItem>
#include <QMenuBar>
#include <QInputDialog>
#include <QMessageBox>
#include <QDateTime>
#include <QDebug>
#include <QPainter>
#include <QPainterPath>
#include <QFontMetrics>
#include <QGraphicsDropShadowEffect>
#include <QPropertyAnimation>
#include <QGraphicsOpacityEffect>
#include <QDate>
#include <QPixmap>
#include <QIcon>
#include <QColor>
#include <QBrush>
#include <QPen>
#include <QTextCursor>
#include <QRegularExpression>
#include <QDialog>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QCheckBox>
#include <QGroupBox>
#include <QWidget>
#include <QSpacerItem>
#include <QScrollBar>
#include <QTextEdit>
#include <QFileInfo>
#include <QSequentialAnimationGroup>
#include <QKeyEvent>
#include <QFileDialog>
#include <QGridLayout>
#include <map>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

MainWindow::MainWindow(std::shared_ptr<ChatClient> client, QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , client_(client)
    , createGroupButton_(nullptr)
    , profileButton_(nullptr)
    , settingsButton_(nullptr)
    , profileWindow_(nullptr)
    , settingsWindow_(nullptr)
    , isDarkTheme_(true)
    , jumpToLatestButton_(nullptr)
    , typingIndicatorLabel_(nullptr)
    , typingAnimationTimer_(nullptr)
    , typingAnimationDots_(0)
    , isScrolledToBottom_(true)
{
    ui->setupUi(this);
    
    // Discord Dark Theme - Применяем стили
    applyDiscordDarkTheme();
    
    // Настройка современной панели контактов
    setupContactListPanel();
    
    // Настройка современной области ввода сообщений
    setupMessageInputArea();
    
    // Настройка области отображения сообщений
    setupMessageDisplayArea();
    
    // Улучшенный заголовок окна
    setWindowTitle(QString("Chat - %1").arg(QString::fromStdString(client_->getCurrentUser().name)));
    
    // Настройка размера окна
    resize(1000, 700);
    setMinimumSize(800, 500);

    // Setup Menu с иконками (используем Unicode символы)
    QMenu *chatMenu = menuBar()->addMenu("💬 Chat");
    QAction *createChatAction = chatMenu->addAction("➕ New Chat");
    connect(createChatAction, &QAction::triggered, this, &MainWindow::onCreateChat);
    
    QMenu *helpMenu = menuBar()->addMenu("ℹ️ Help");
    QAction *aboutAction = helpMenu->addAction("ℹ️ About");
    connect(aboutAction, &QAction::triggered, this, [this]() {
        QMessageBox::about(this, "About", 
            "<h2>Chat Application</h2>"
            "<p>Modern chat application built with Qt and C++</p>"
            "<p>Version 1.0</p>");
    });
    
    // Настройка статус бара
    statusBar()->showMessage("🟢 Connected", 0);
    
    // Настройка QTextBrowser для правильного отображения HTML
    ui->messageBrowser->setOpenExternalLinks(false);
    ui->messageBrowser->setOpenLinks(false);
    ui->messageBrowser->document()->setDefaultStyleSheet(
        "body { margin: 0; padding: 0; }"
    );
    
    // Typing indicator setup
    typingTimer_ = new QTimer(this);
    typingTimer_->setSingleShot(true);
    typingTimer_->setInterval(3000); // 3 seconds
    connect(typingTimer_, &QTimer::timeout, this, &MainWindow::onTypingTimeout);
    
    typingDisplayTimer_ = new QTimer(this);
    typingDisplayTimer_->setSingleShot(true);
    typingDisplayTimer_->setInterval(5000); // Hide typing indicator after 5 seconds
    
    // Voice recording setup
    isRecordingVoice_ = false;
    voiceRecordDuration_ = 0;
    voiceRecordTimer_ = new QTimer(this);
    connect(voiceRecordTimer_, &QTimer::timeout, this, [this]() {
        voiceRecordDuration_++;
        // Обновляем UI с длительностью записи
    });
    
    // Setup reconnection
    setupReconnection();
    
    // Subscribe to additional events
    client_->subscribe([this](const Event& event) {
        if (event.type == EventType::TYPING) {
            handleTypingEvent(event);
        } else if (event.type == EventType::USER_ONLINE || event.type == EventType::USER_OFFLINE) {
            handleUserStatusEvent(event);
        } else if (event.type == EventType::MESSAGE_EDITED) {
            handleMessageEdited(event);
        } else if (event.type == EventType::MESSAGE_DELETED) {
            handleMessageDeleted(event);
        }
    });

    loadChats();

    client_->subscribe([this](const Event& event) {
        qDebug() << "[MainWindow] Received event type:" << static_cast<int>(event.type);
        if (event.type == EventType::NEW_MESSAGE) {
            qDebug() << "[MainWindow] Processing NEW_MESSAGE event";
            try {
                json payload = json::parse(event.payload);
                std::string chatId = payload.value("chatId", "");
                qDebug() << "[MainWindow] NEW_MESSAGE chatId:" << QString::fromStdString(chatId) 
                         << "currentChatId:" << QString::fromStdString(currentChatId_);
                
                // Обновляем список чатов, чтобы показать последнее сообщение
                QMetaObject::invokeMethod(this, "loadChats", Qt::QueuedConnection);
                
                // Если сообщение для текущего чата, отображаем его сразу
                if (chatId == currentChatId_) {
                    QString senderId = QString::fromStdString(payload.value("senderId", ""));
                    QString senderName = QString::fromStdString(payload.value("senderName", "Unknown"));
                    QString text = QString::fromStdString(payload.value("text", ""));
                    qint64 timestamp = payload.value("timestamp", 0LL);
                    
                    qDebug() << "[MainWindow] Calling onNewMessage for current chat";
                    QMetaObject::invokeMethod(this, "onNewMessage", Qt::QueuedConnection, 
                                            Q_ARG(QString, senderId), 
                                            Q_ARG(QString, senderName), 
                                            Q_ARG(QString, text),
                                            Q_ARG(qint64, timestamp));
                } else {
                    qDebug() << "[MainWindow] Message is for different chat, not displaying";
                }
            } catch (const std::exception& e) {
                // Log error but don't crash the UI
                qWarning() << "Error parsing message event:" << e.what();
                qWarning() << "Payload was:" << QString::fromStdString(event.payload);
            } catch (...) {
                qWarning() << "Unknown error parsing message event";
            }
        } else if (event.type == EventType::NEW_CHAT) {
             QMetaObject::invokeMethod(this, "loadChats", Qt::QueuedConnection);
        }
    });
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::applyDiscordDarkTheme() {
    // Современный дизайн 2025 с новой цветовой палитрой
    setStyleSheet(
        "QMainWindow {"
        "background-color: #121212;"
        "}"
        "QMenuBar {"
        "background-color: #1A1A1A;"
        "color: #E0E0E0;"
        "border: none;"
        "border-bottom: 1px solid #2C2C2C;"
        "padding: 8px 12px;"
        "font-size: 14px;"
        "font-weight: 500;"
        "font-family: 'Inter', 'Roboto', 'Segoe UI', sans-serif;"
        "}"
        "QMenuBar::item {"
        "background-color: transparent;"
        "padding: 8px 16px;"
        "border-radius: 6px;"
        "margin: 0 2px;"
        "}"
        "QMenuBar::item:hover {"
        "background-color: #252525;"
        "}"
        "QMenuBar::item:selected {"
        "background-color: #6366F1;"
        "color: #ffffff;"
        "}"
        "QMenu {"
        "background-color: #1A1A1A;"
        "color: #E0E0E0;"
        "border: 1px solid #2C2C2C;"
        "border-radius: 8px;"
        "padding: 8px;"
        "}"
        "QMenu::item {"
        "padding: 10px 24px;"
        "border-radius: 6px;"
        "margin: 2px 0;"
        "font-size: 14px;"
        "}"
        "QMenu::item:hover {"
        "background-color: #6366F1;"
        "color: #ffffff;"
        "}"
        "QMenu::item:selected {"
        "background-color: #6366F1;"
        "color: #ffffff;"
        "}"
        "QMenu::separator {"
        "height: 1px;"
        "background-color: #2C2C2C;"
        "margin: 6px 12px;"
        "}"
        "QStatusBar {"
        "background-color: #1A1A1A;"
        "color: #9E9E9E;"
        "border: none;"
        "border-top: 1px solid #2C2C2C;"
        "padding: 6px 12px;"
        "font-size: 12px;"
        "font-family: 'Inter', 'Roboto', 'Segoe UI', sans-serif;"
        "}"
    );
    
    // Устанавливаем кастомный делегат для элементов списка
    contactDelegate_ = new ContactItemDelegate(this);
    ui->chatListWidget->setItemDelegate(contactDelegate_);
    
    // Устанавливаем размер иконок для списка чатов (не используется с делегатом, но оставляем для совместимости)
    ui->chatListWidget->setIconSize(QSize(48, 48));
    
    // Современный список чатов с новой дизайн-системой 2025
    ui->chatListWidget->setStyleSheet(
        "QListWidget {"
        "background-color: #1A1A1A;"
        "color: #E0E0E0;"
        "border: none;"
        "border-right: 1px solid #2C2C2C;"
        "outline: none;"
        "padding: 8px;"
        "font-family: 'Inter', 'Roboto', 'Segoe UI', sans-serif;"
        "}"
        "QListWidget::item {"
        "background-color: transparent;"
        "padding: 0px;"
        "border-radius: 0px;"
        "min-height: 72px;"
        "margin: 0px;"
        "border: none;"
        "}"
        "QListWidget::item:hover {"
        "background-color: transparent;"
        "}"
        "QListWidget::item:selected {"
        "background-color: transparent;"
        "color: #E0E0E0;"
        "}"
        "QScrollBar:vertical {"
        "background-color: #1A1A1A;"
        "width: 12px;"
        "border: none;"
        "margin: 0;"
        "border-radius: 6px;"
        "}"
        "QScrollBar::handle:vertical {"
        "background-color: #2C2C2C;"
        "border-radius: 6px;"
        "min-height: 30px;"
        "margin: 2px;"
        "}"
        "QScrollBar::handle:vertical:hover {"
        "background-color: #3C3C3C;"
        "}"
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {"
        "height: 0px;"
        "}"
    );
    
    // Современная область сообщений с новой дизайн-системой 2025
    ui->messageBrowser->setStyleSheet(
        "QTextBrowser {"
        "background-color: #121212;"
        "color: #E0E0E0;"
        "border: none;"
        "padding: 16px;"
        "font-family: 'Inter', 'Roboto', 'Segoe UI', sans-serif;"
        "font-size: 14px;"
        "line-height: 1.4;"
        "selection-background-color: #6366F1;"
        "selection-color: #ffffff;"
        "}"
        "QScrollBar:vertical {"
        "background-color: #121212;"
        "width: 12px;"
        "border: none;"
        "margin: 0;"
        "border-radius: 6px;"
        "}"
        "QScrollBar::handle:vertical {"
        "background-color: #2C2C2C;"
        "border-radius: 6px;"
        "min-height: 30px;"
        "margin: 2px;"
        "}"
        "QScrollBar::handle:vertical:hover {"
        "background-color: #3C3C3C;"
        "}"
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {"
        "height: 0px;"
        "}"
    );
    
    // Улучшенный CSS для HTML сообщений
    ui->messageBrowser->document()->setDefaultStyleSheet(
        "body { "
        "margin: 0; "
        "padding: 0; "
        "background-color: #121212; "
        "color: #E0E0E0; "
        "font-family: 'Inter', 'Roboto', 'Segoe UI', sans-serif; "
        "font-size: 14px; "
        "line-height: 1.4; "
        "}"
        "@keyframes fadeIn { "
        "from { opacity: 0; transform: translateY(10px); } "
        "to { opacity: 1; transform: translateY(0); } "
        "}"
        ".message-bubble { "
        "animation: fadeIn 150ms ease-out; "
        "}"
    );
    
    // Современное поле ввода сообщения с новой дизайн-системой 2025
    ui->messageEdit->setStyleSheet(
        "QLineEdit {"
        "background-color: #252525;"
        "color: #E0E0E0;"
        "border: 1px solid #2C2C2C;"
        "border-radius: 24px;"
        "padding: 12px 16px;"
        "font-size: 14px;"
        "font-family: 'Inter', 'Roboto', 'Segoe UI', sans-serif;"
        "selection-background-color: #6366F1;"
        "selection-color: #ffffff;"
        "}"
        "QLineEdit:focus {"
        "background-color: #252525;"
        "border: 1px solid #6366F1;"
        "}"
        "QLineEdit::placeholder {"
        "color: #9E9E9E;"
        "}"
    );
    
    // Современная кнопка отправки с новой дизайн-системой 2025
    ui->sendButton->setStyleSheet(
        "QPushButton {"
        "background-color: #6366F1;"
        "color: #ffffff;"
        "border: none;"
        "border-radius: 8px;"
        "padding: 12px 24px;"
        "font-weight: 500;"
        "font-size: 15px;"
        "font-family: 'Inter', 'Roboto', 'Segoe UI', sans-serif;"
        "min-width: 100px;"
        "min-height: 48px;"
        "}"
        "QPushButton:hover {"
        "background-color: #5558E3;"
        "}"
        "QPushButton:pressed {"
        "background-color: #4A4DD0;"
        "}"
        "QPushButton:disabled {"
        "background-color: #2C2C2C;"
        "color: #6E6E6E;"
        "opacity: 0.5;"
        "}"
    );
}

void MainWindow::setupContactListPanel()
{
    // Сначала удаляем chatListWidget из старого layout
    QLayout* mainLayout = ui->centralwidget->layout();
    if (mainLayout) {
        // Ищем chatListWidget в layout и удаляем его
        for (int i = 0; i < mainLayout->count(); ++i) {
            QLayoutItem* item = mainLayout->itemAt(i);
            if (item && item->widget() == ui->chatListWidget) {
                mainLayout->removeWidget(ui->chatListWidget);
                break;
            }
        }
    }
    
    // Создаем контейнер для панели контактов
    QWidget* contactPanel = new QWidget(this);
    contactPanel->setStyleSheet("background-color: #1A1A1A;");
    contactPanel->setMaximumWidth(280);
    contactPanel->setMinimumWidth(250);
    
    QVBoxLayout* panelLayout = new QVBoxLayout(contactPanel);
    panelLayout->setContentsMargins(0, 0, 0, 0);
    panelLayout->setSpacing(0);
    
    // Заголовок панели
    QWidget* headerWidget = new QWidget(contactPanel);
    headerWidget->setFixedHeight(56);
    headerWidget->setStyleSheet(
        "QWidget {"
        "background-color: #1A1A1A;"
        "border-bottom: 1px solid #2C2C2C;"
        "}"
    );
    
    QHBoxLayout* headerLayout = new QHBoxLayout(headerWidget);
    headerLayout->setContentsMargins(16, 0, 16, 0);
    headerLayout->setSpacing(16);
    
    QLabel* titleLabel = new QLabel("Messages", headerWidget);
    titleLabel->setStyleSheet(
        "font-size: 18px; "
        "font-weight: 600; "
        "color: #E0E0E0; "
        "font-family: 'Inter', 'Roboto', 'Segoe UI', sans-serif; "
        "background-color: transparent; "
        "border: none; "
        "padding: 0; "
        "margin: 0;"
    );
    
    // Profile button
    profileButton_ = new QPushButton("👤", headerWidget);
    profileButton_->setFixedSize(32, 32);
    profileButton_->setToolTip("Profile");
    profileButton_->setStyleSheet(
        "QPushButton {"
        "background-color: transparent;"
        "color: #9E9E9E;"
        "border: none;"
        "border-radius: 8px;"
        "font-size: 18px;"
        "}"
        "QPushButton:hover {"
        "background-color: #333333;"
        "color: #E0E0E0;"
        "}"
        "QPushButton:pressed {"
        "background-color: #2C2C2C;"
        "}"
    );
    connect(profileButton_, &QPushButton::clicked, this, &MainWindow::openProfileWindow);
    
    // Settings button
    settingsButton_ = new QPushButton("⚙️", headerWidget);
    settingsButton_->setFixedSize(32, 32);
    settingsButton_->setToolTip("Settings");
    settingsButton_->setStyleSheet(
        "QPushButton {"
        "background-color: transparent;"
        "color: #9E9E9E;"
        "border: none;"
        "border-radius: 8px;"
        "font-size: 18px;"
        "}"
        "QPushButton:hover {"
        "background-color: #333333;"
        "color: #E0E0E0;"
        "}"
        "QPushButton:pressed {"
        "background-color: #2C2C2C;"
        "}"
    );
    connect(settingsButton_, &QPushButton::clicked, this, &MainWindow::openSettingsWindow);
    
    // New Chat button
    newChatButton_ = new QPushButton("+", headerWidget);
    newChatButton_->setFixedSize(32, 32);
    newChatButton_->setToolTip("New Chat");
    newChatButton_->setStyleSheet(
        "QPushButton {"
        "background-color: #6366F1;"
        "color: #ffffff;"
        "border: none;"
        "border-radius: 8px;"
        "font-size: 20px;"
        "font-weight: 500;"
        "font-family: 'Inter', 'Roboto', 'Segoe UI', sans-serif;"
        "}"
        "QPushButton:hover {"
        "background-color: #5558E3;"
        "}"
        "QPushButton:pressed {"
        "background-color: #4A4DD0;"
        "}"
    );
    connect(newChatButton_, &QPushButton::clicked, this, &MainWindow::onCreateChat);
    
    headerLayout->addWidget(titleLabel);
    headerLayout->addStretch();
    headerLayout->addWidget(profileButton_);
    headerLayout->addWidget(settingsButton_);
    headerLayout->addWidget(newChatButton_);
    
    // Поиск
    QWidget* searchWidget = new QWidget(contactPanel);
    searchWidget->setFixedHeight(56);
    searchWidget->setStyleSheet(
        "QWidget {"
        "background-color: #1A1A1A;"
        "border-bottom: 1px solid #2C2C2C;"
        "}"
    );
    
    QHBoxLayout* searchLayout = new QHBoxLayout(searchWidget);
    searchLayout->setContentsMargins(12, 8, 12, 8);
    searchLayout->setSpacing(8);
    
    searchEdit_ = new QLineEdit(searchWidget);
    searchEdit_->setPlaceholderText("🔍 Search contacts...");
    searchEdit_->setStyleSheet(
        "QLineEdit {"
        "background-color: #252525;"
        "color: #E0E0E0;"
        "border: 1px solid #2C2C2C;"
        "border-radius: 8px;"
        "padding: 8px 12px;"
        "font-size: 14px;"
        "font-family: 'Inter', 'Roboto', 'Segoe UI', sans-serif;"
        "min-height: 40px;"
        "}"
        "QLineEdit:hover {"
        "background-color: #2A2A2A;"
        "border: 1px solid #3C3C3C;"
        "}"
        "QLineEdit:focus {"
        "background-color: #252525;"
        "border: 1px solid #6366F1;"
        "}"
        "QLineEdit::placeholder {"
        "color: #9E9E9E;"
        "}"
    );
    
    // Create Group button (below search)
    createGroupButton_ = new QPushButton("👥 Create Group", searchWidget);
    createGroupButton_->setToolTip("Create a new group chat");
    createGroupButton_->setStyleSheet(
        "QPushButton {"
        "background-color: #6366F1;"
        "color: #ffffff;"
        "border: none;"
        "border-radius: 8px;"
        "padding: 8px 16px;"
        "font-size: 13px;"
        "font-weight: 500;"
        "font-family: 'Inter', 'Roboto', 'Segoe UI', sans-serif;"
        "}"
        "QPushButton:hover {"
        "background-color: #5558E3;"
        "}"
        "QPushButton:pressed {"
        "background-color: #4A4DD0;"
        "}"
    );
    connect(createGroupButton_, &QPushButton::clicked, this, &MainWindow::onCreateGroupChat);
    createGroupButton_->hide(); // Show only when search is active
    
    searchLayout->addWidget(searchEdit_);
    searchLayout->addWidget(createGroupButton_);
    
    // Подключение поиска с улучшенной функциональностью
    connect(searchEdit_, &QLineEdit::textChanged, this, &MainWindow::onUserSearch);
    
    // Добавляем все виджеты в панель
    panelLayout->addWidget(headerWidget);
    panelLayout->addWidget(searchWidget);
    panelLayout->addWidget(ui->chatListWidget);
    
    // Убеждаемся, что chatListWidget видим
    ui->chatListWidget->show();
    ui->chatListWidget->setVisible(true);
    
    // Вставляем новую панель в главный layout на место chatListWidget
    if (mainLayout) {
        // Вставляем на первое место (где был chatListWidget)
        QHBoxLayout* hLayout = qobject_cast<QHBoxLayout*>(mainLayout);
        if (hLayout) {
            hLayout->insertWidget(0, contactPanel);
        } else {
            mainLayout->addWidget(contactPanel);
        }
    }
    
    // Убеждаемся, что панель видима
    contactPanel->show();
    contactPanel->setVisible(true);
    contactPanel->raise();
    
    qDebug() << "[MainWindow] Contact list panel setup completed";
    qDebug() << "[MainWindow] Profile button:" << (profileButton_ ? "created" : "NULL");
    qDebug() << "[MainWindow] Settings button:" << (settingsButton_ ? "created" : "NULL");
    qDebug() << "[MainWindow] Create group button:" << (createGroupButton_ ? "created" : "NULL");
}

void MainWindow::setupMessageInputArea()
{
    // Находим текущий layout с messageEdit и sendButton
    QLayout* mainLayout = ui->centralwidget->layout();
    QVBoxLayout* messageLayout = nullptr;
    
    // Ищем verticalLayout который содержит messageBrowser и horizontalLayout_2
    for (int i = 0; i < mainLayout->count(); ++i) {
        QLayoutItem* item = mainLayout->itemAt(i);
        if (item && item->layout()) {
            QVBoxLayout* vLayout = qobject_cast<QVBoxLayout*>(item->layout());
            if (vLayout) {
                // Проверяем, содержит ли он messageBrowser
                for (int j = 0; j < vLayout->count(); ++j) {
                    QLayoutItem* childItem = vLayout->itemAt(j);
                    if (childItem && childItem->widget() == ui->messageBrowser) {
                        messageLayout = vLayout;
                        break;
                    }
                }
                if (messageLayout) break;
            }
        }
    }
    
    if (!messageLayout) {
        qWarning() << "[MainWindow] Could not find message layout";
        return;
    }
    
    // Удаляем старый input layout и его виджеты
    for (int i = 0; i < messageLayout->count(); ++i) {
        QLayoutItem* item = messageLayout->itemAt(i);
        if (item && item->layout() == ui->horizontalLayout_2) {
            QLayout* oldLayout = item->layout();
            // Удаляем все виджеты из старого layout
            while (oldLayout->count() > 0) {
                QLayoutItem* childItem = oldLayout->takeAt(0);
                if (childItem && childItem->widget()) {
                    childItem->widget()->hide();
                    childItem->widget()->setParent(nullptr);
                }
                delete childItem;
            }
            // Удаляем сам layout
            messageLayout->takeAt(i);
            delete oldLayout;
            break;
        }
    }
    
    // Дополнительно скрываем старые элементы на всякий случай
    ui->messageEdit->hide();
    ui->messageEdit->setEnabled(false);
    ui->sendButton->hide();
    ui->sendButton->setEnabled(false);
    
    // Создаем новый контейнер для области ввода
    messageInputContainer_ = new QWidget(this);
    messageInputContainer_->setStyleSheet(
        "QWidget {"
        "background-color: #1A1A1A;"
        "border-top: 1px solid #2C2C2C;"
        "}"
    );
    messageInputContainer_->setMinimumHeight(56);
    messageInputContainer_->setMaximumHeight(100);
    
    QVBoxLayout* containerLayout = new QVBoxLayout(messageInputContainer_);
    containerLayout->setContentsMargins(12, 12, 12, 12);
    containerLayout->setSpacing(8);
    
    // Preview для attachments (скрыт по умолчанию)
    attachmentsPreview_ = new QWidget(messageInputContainer_);
    attachmentsPreview_->setStyleSheet(
        "QWidget {"
        "background-color: #252525;"
        "border-radius: 8px;"
        "padding: 8px;"
        "}"
    );
    attachmentsPreview_->hide();
    QHBoxLayout* attachmentsLayout = new QHBoxLayout(attachmentsPreview_);
    attachmentsLayout->setContentsMargins(8, 8, 8, 8);
    attachmentsLayout->setSpacing(8);
    
    // Mentions list (скрыт по умолчанию)
    mentionsList_ = new QWidget(messageInputContainer_);
    mentionsList_->setStyleSheet(
        "QWidget {"
        "background-color: #252525;"
        "border: 1px solid #2C2C2C;"
        "border-radius: 8px;"
        "max-height: 150px;"
        "}"
    );
    mentionsList_->hide();
    
    // Основной layout для input area
    QHBoxLayout* inputLayout = new QHBoxLayout();
    inputLayout->setContentsMargins(0, 0, 0, 0);
    inputLayout->setSpacing(12);
    
    // Левая группа: attach и emoji
    QHBoxLayout* leftButtonsLayout = new QHBoxLayout();
    leftButtonsLayout->setContentsMargins(0, 0, 0, 0);
    leftButtonsLayout->setSpacing(8);
    
    // Attach button (clip icon)
    attachButton_ = new QPushButton("📎", messageInputContainer_);
    attachButton_->setFixedSize(32, 32);
    attachButton_->setToolTip("Attach files");
    attachButton_->setStyleSheet(
        "QPushButton {"
        "background-color: transparent;"
        "color: #9E9E9E;"
        "border: none;"
        "border-radius: 8px;"
        "font-size: 20px;"
        "}"
        "QPushButton:hover {"
        "background-color: #333333;"
        "color: #E0E0E0;"
        "}"
        "QPushButton:pressed {"
        "background-color: #2C2C2C;"
        "}"
    );
    connect(attachButton_, &QPushButton::clicked, this, [this]() {
        QFileDialog dialog(this);
        dialog.setFileMode(QFileDialog::ExistingFiles);
        dialog.setViewMode(QFileDialog::Detail);
        dialog.setWindowTitle("Select files to attach");
        
        if (dialog.exec()) {
            QStringList files = dialog.selectedFiles();
            for (const QString& file : files) {
                if (!attachedFiles_.contains(file)) {
                    attachedFiles_.append(file);
                }
            }
            showAttachmentsPreview();
            updateSendButtonVisibility();
        }
    });
    
    // Emoji button
    emojiButton_ = new QPushButton("😊", messageInputContainer_);
    emojiButton_->setFixedSize(32, 32);
    emojiButton_->setToolTip("Insert emoji");
    emojiButton_->setStyleSheet(
        "QPushButton {"
        "background-color: transparent;"
        "color: #9E9E9E;"
        "border: none;"
        "border-radius: 8px;"
        "font-size: 20px;"
        "}"
        "QPushButton:hover {"
        "background-color: #333333;"
        "color: #E0E0E0;"
        "}"
        "QPushButton:pressed {"
        "background-color: #2C2C2C;"
        "}"
    );
    connect(emojiButton_, &QPushButton::clicked, this, [this]() {
        // Создаем popup с emoji
        QDialog* emojiDialog = new QDialog(this);
        emojiDialog->setWindowFlags(Qt::Popup | Qt::FramelessWindowHint);
        emojiDialog->setStyleSheet(
            "QDialog {"
            "background-color: #252525;"
            "border: 1px solid #2C2C2C;"
            "border-radius: 12px;"
            "}"
        );
        
        QVBoxLayout* emojiLayout = new QVBoxLayout(emojiDialog);
        emojiLayout->setContentsMargins(8, 8, 8, 8);
        emojiLayout->setSpacing(4);
        
        // Популярные emoji
        QStringList emojis = {"😊", "😂", "❤️", "👍", "🎉", "🔥", "😍", "🤔",
                              "😢", "😎", "🙏", "💯", "✨", "🎶", "😅", "🥳",
                              "👋", "🤝", "💪", "🙌", "👏", "🤣", "😘", "🥰",
                              "😭", "😤", "🤗", "😇", "🤩", "😋", "🤷", "💕"};
        
        // Grid layout для emoji
        QWidget* emojiGrid = new QWidget(emojiDialog);
        QGridLayout* gridLayout = new QGridLayout(emojiGrid);
        gridLayout->setSpacing(4);
        gridLayout->setContentsMargins(0, 0, 0, 0);
        
        int col = 0, row = 0;
        for (const QString& emoji : emojis) {
            QPushButton* emojiBtn = new QPushButton(emoji, emojiGrid);
            emojiBtn->setFixedSize(36, 36);
            emojiBtn->setStyleSheet(
                "QPushButton {"
                "background-color: transparent;"
                "border: none;"
                "border-radius: 6px;"
                "font-size: 20px;"
                "}"
                "QPushButton:hover {"
                "background-color: #333333;"
                "}"
            );
            connect(emojiBtn, &QPushButton::clicked, [this, emoji, emojiDialog]() {
                messageInputEdit_->insertPlainText(emoji);
                emojiDialog->close();
            });
            gridLayout->addWidget(emojiBtn, row, col);
            col++;
            if (col >= 8) {
                col = 0;
                row++;
            }
        }
        
        emojiLayout->addWidget(emojiGrid);
        
        // Позиционируем popup над кнопкой emoji
        QPoint pos = emojiButton_->mapToGlobal(QPoint(0, 0));
        emojiDialog->move(pos.x() - 100, pos.y() - emojiDialog->sizeHint().height() - 10);
        emojiDialog->exec();
        emojiDialog->deleteLater();
    });
    
    leftButtonsLayout->addWidget(attachButton_);
    leftButtonsLayout->addWidget(emojiButton_);
    
    // Input field (заменяем QLineEdit на QTextEdit для многострочности)
    messageInputEdit_ = new QTextEdit(messageInputContainer_);
    messageInputEdit_->setPlaceholderText("Type a message...");
    messageInputEdit_->setMaximumHeight(76); // 100px - padding
    messageInputEdit_->setMinimumHeight(32);
    messageInputEdit_->setStyleSheet(
        "QTextEdit {"
        "background-color: #252525;"
        "color: #E0E0E0;"
        "border: 1px solid #2C2C2C;"
        "border-radius: 24px;"
        "padding: 12px 16px;"
        "font-size: 14px;"
        "font-family: 'Inter', 'Roboto', 'Segoe UI', sans-serif;"
        "line-height: 1.4;"
        "selection-background-color: #6366F1;"
        "selection-color: #ffffff;"
        "}"
        "QTextEdit:focus {"
        "background-color: #252525;"
        "border: 1px solid #6366F1;"
        "}"
    );
    
    // Подключаем изменение размера при вводе текста
    connect(messageInputEdit_, &QTextEdit::textChanged, this, [this]() {
        QTextDocument* doc = messageInputEdit_->document();
        int docHeight = doc->size().height();
        int newHeight = qBound(32, docHeight + 4, 76); // Min 32px, max 76px
        
        QPropertyAnimation* anim = new QPropertyAnimation(messageInputEdit_, "minimumHeight");
        anim->setDuration(200);
        anim->setStartValue(messageInputEdit_->minimumHeight());
        anim->setEndValue(newHeight);
        anim->setEasingCurve(QEasingCurve::OutQuad);
        anim->start(QAbstractAnimation::DeleteWhenStopped);
        
        messageInputEdit_->setMaximumHeight(newHeight);
        
        // Обновляем видимость кнопки отправки
        updateSendButtonVisibility();
        
        // Проверяем mentions (@)
        QString text = messageInputEdit_->toPlainText();
        int atPos = text.lastIndexOf('@');
        if (atPos >= 0) {
            QString afterAt = text.mid(atPos + 1);
            if (!afterAt.contains(' ') && !afterAt.contains('\n')) {
                showMentionsList(afterAt);
            } else {
                hideMentionsList();
            }
        } else {
            hideMentionsList();
        }
        
        // Typing indicator
        onMessageEditTextChanged();
    });
    
    // Подключаем Ctrl+Enter для отправки
    class InputEventFilter : public QObject {
        MainWindow* mainWindow_;
    public:
        InputEventFilter(MainWindow* mw) : mainWindow_(mw) {}
        bool eventFilter(QObject* obj, QEvent* event) override {
            if (event->type() == QEvent::KeyPress) {
                QKeyEvent* keyEvent = static_cast<QKeyEvent*>(event);
                if (keyEvent->key() == Qt::Key_Return || keyEvent->key() == Qt::Key_Enter) {
                    if (keyEvent->modifiers() & Qt::ControlModifier) {
                        mainWindow_->on_sendButton_clicked();
                        return true;
                    }
                }
            }
            return QObject::eventFilter(obj, event);
        }
    };
    messageInputEdit_->installEventFilter(new InputEventFilter(this));
    
    // Правая группа: voice и send
    QHBoxLayout* rightButtonsLayout = new QHBoxLayout();
    rightButtonsLayout->setContentsMargins(0, 0, 0, 0);
    rightButtonsLayout->setSpacing(8);
    
    // Voice button
    voiceButton_ = new QPushButton("🎤", messageInputContainer_);
    voiceButton_->setFixedSize(32, 32);
    voiceButton_->setToolTip("Hold to record voice message");
    voiceButton_->setStyleSheet(
        "QPushButton {"
        "background-color: transparent;"
        "color: #9E9E9E;"
        "border: none;"
        "border-radius: 8px;"
        "font-size: 20px;"
        "}"
        "QPushButton:hover {"
        "background-color: #333333;"
        "color: #E0E0E0;"
        "}"
        "QPushButton:pressed {"
        "background-color: #2C2C2C;"
        "}"
    );
    connect(voiceButton_, &QPushButton::pressed, this, &MainWindow::startVoiceRecording);
    connect(voiceButton_, &QPushButton::released, this, &MainWindow::stopVoiceRecording);
    
    // Send button (новая версия - круглый)
    sendButtonNew_ = new QPushButton("➤", messageInputContainer_);
    sendButtonNew_->setFixedSize(40, 40);
    sendButtonNew_->setToolTip("Send message (Ctrl+Enter)");
    sendButtonNew_->setStyleSheet(
        "QPushButton {"
        "background-color: #6366F1;"
        "color: #ffffff;"
        "border: none;"
        "border-radius: 20px;"
        "font-size: 18px;"
        "font-weight: 500;"
        "}"
        "QPushButton:hover {"
        "background-color: #5558E3;"
        "}"
        "QPushButton:pressed {"
        "background-color: #4A4DD0;"
        "transform: scale(0.95);"
        "}"
        "QPushButton:disabled {"
        "background-color: #2C2C2C;"
        "color: #6E6E6E;"
        "opacity: 0.5;"
        "}"
    );
    sendButtonNew_->setEnabled(false);
    sendButtonNew_->hide(); // Скрыт по умолчанию
    connect(sendButtonNew_, &QPushButton::clicked, this, &MainWindow::on_sendButton_clicked);
    
    // Анимация появления кнопки отправки
    QGraphicsOpacityEffect* sendButtonOpacity = new QGraphicsOpacityEffect(sendButtonNew_);
    sendButtonNew_->setGraphicsEffect(sendButtonOpacity);
    sendButtonOpacity->setOpacity(0.0);
    
    rightButtonsLayout->addWidget(voiceButton_);
    rightButtonsLayout->addWidget(sendButtonNew_);
    
    // Собираем layout
    inputLayout->addLayout(leftButtonsLayout);
    inputLayout->addWidget(messageInputEdit_);
    inputLayout->addLayout(rightButtonsLayout);
    
    // Добавляем все в контейнер
    containerLayout->addWidget(attachmentsPreview_);
    containerLayout->addWidget(mentionsList_);
    containerLayout->addLayout(inputLayout);
    
    // Добавляем контейнер в message layout
    messageLayout->addWidget(messageInputContainer_);
    
    // Убеждаемся, что новый контейнер видим
    messageInputContainer_->show();
    messageInputContainer_->setVisible(true);
    messageInputContainer_->raise();
    
    // Инициализация
    attachedFiles_.clear();
    isRecordingVoice_ = false;
    
    qDebug() << "[MainWindow] Message input area setup completed";
}

void MainWindow::updateSendButtonVisibility()
{
    bool hasText = !messageInputEdit_->toPlainText().trimmed().isEmpty();
    bool hasAttachments = !attachedFiles_.isEmpty();
    bool shouldShow = hasText || hasAttachments;
    
    if (shouldShow && !sendButtonNew_->isVisible()) {
        sendButtonNew_->show();
        voiceButton_->hide();
        
        // Анимация появления
        QGraphicsOpacityEffect* effect = qobject_cast<QGraphicsOpacityEffect*>(sendButtonNew_->graphicsEffect());
        if (effect) {
            QPropertyAnimation* anim = new QPropertyAnimation(effect, "opacity");
            anim->setDuration(150);
            anim->setStartValue(0.0);
            anim->setEndValue(1.0);
            anim->setEasingCurve(QEasingCurve::OutQuad);
            anim->start(QAbstractAnimation::DeleteWhenStopped);
        }
        
        sendButtonNew_->setEnabled(true);
    } else if (!shouldShow && sendButtonNew_->isVisible()) {
        voiceButton_->show();
        
        // Анимация исчезновения
        QGraphicsOpacityEffect* effect = qobject_cast<QGraphicsOpacityEffect*>(sendButtonNew_->graphicsEffect());
        if (effect) {
            QPropertyAnimation* anim = new QPropertyAnimation(effect, "opacity");
            anim->setDuration(150);
            anim->setStartValue(1.0);
            anim->setEndValue(0.0);
            anim->setEasingCurve(QEasingCurve::OutQuad);
            connect(anim, &QPropertyAnimation::finished, [this]() {
                sendButtonNew_->hide();
            });
            anim->start(QAbstractAnimation::DeleteWhenStopped);
        }
        
        sendButtonNew_->setEnabled(false);
    }
}

void MainWindow::showAttachmentsPreview()
{
    if (attachedFiles_.isEmpty()) {
        hideAttachmentsPreview();
        return;
    }
    
    // Очищаем старые виджеты
    QLayout* layout = attachmentsPreview_->layout();
    QLayoutItem* item;
    while ((item = layout->takeAt(0)) != nullptr) {
        delete item->widget();
        delete item;
    }
    
    // Добавляем превью для каждого файла
    for (const QString& filePath : attachedFiles_) {
        QWidget* fileWidget = new QWidget(attachmentsPreview_);
        fileWidget->setStyleSheet(
            "QWidget {"
            "background-color: #2C2C2C;"
            "border-radius: 8px;"
            "}"
        );
        
        QHBoxLayout* fileLayout = new QHBoxLayout(fileWidget);
        fileLayout->setContentsMargins(8, 8, 8, 8);
        fileLayout->setSpacing(8);
        
        QFileInfo fileInfo(filePath);
        QString suffix = fileInfo.suffix().toLower();
        
        // Проверяем, является ли файл изображением
        QStringList imageExts = {"jpg", "jpeg", "png", "gif", "bmp", "webp"};
        if (imageExts.contains(suffix)) {
            // Thumbnail для изображений (64x64px)
            QLabel* thumbnailLabel = new QLabel(fileWidget);
            QPixmap pixmap(filePath);
            if (!pixmap.isNull()) {
                thumbnailLabel->setPixmap(pixmap.scaled(64, 64, Qt::KeepAspectRatio, Qt::SmoothTransformation));
            } else {
                thumbnailLabel->setText("🖼️");
                thumbnailLabel->setStyleSheet("font-size: 32px;");
            }
            thumbnailLabel->setFixedSize(64, 64);
            thumbnailLabel->setStyleSheet(
                "QLabel {"
                "background-color: #1A1A1A;"
                "border-radius: 4px;"
                "}"
            );
            thumbnailLabel->setAlignment(Qt::AlignCenter);
            fileLayout->addWidget(thumbnailLabel);
        } else {
            // Иконка для других файлов
            QString icon = "📄";
            if (suffix == "pdf") icon = "📕";
            else if (suffix == "doc" || suffix == "docx") icon = "📘";
            else if (suffix == "xls" || suffix == "xlsx") icon = "📗";
            else if (suffix == "zip" || suffix == "rar" || suffix == "7z") icon = "📦";
            else if (suffix == "mp3" || suffix == "wav" || suffix == "ogg") icon = "🎵";
            else if (suffix == "mp4" || suffix == "avi" || suffix == "mov") icon = "🎬";
            
            QLabel* iconLabel = new QLabel(icon, fileWidget);
            iconLabel->setFixedSize(48, 48);
            iconLabel->setStyleSheet("font-size: 32px;");
            iconLabel->setAlignment(Qt::AlignCenter);
            fileLayout->addWidget(iconLabel);
        }
        
        // Info column
        QVBoxLayout* infoLayout = new QVBoxLayout();
        infoLayout->setSpacing(2);
        
        // Имя файла
        QLabel* nameLabel = new QLabel(fileInfo.fileName(), fileWidget);
        nameLabel->setStyleSheet(
            "color: #E0E0E0;"
            "font-size: 13px;"
            "font-weight: 500;"
        );
        nameLabel->setMaximumWidth(200);
        
        // Размер файла
        qint64 size = fileInfo.size();
        QString sizeStr;
        if (size < 1024) sizeStr = QString("%1 B").arg(size);
        else if (size < 1024 * 1024) sizeStr = QString("%1 KB").arg(size / 1024);
        else sizeStr = QString("%1 MB").arg(size / (1024 * 1024));
        
        QLabel* sizeLabel = new QLabel(sizeStr, fileWidget);
        sizeLabel->setStyleSheet(
            "color: #9E9E9E;"
            "font-size: 11px;"
        );
        
        infoLayout->addWidget(nameLabel);
        infoLayout->addWidget(sizeLabel);
        fileLayout->addLayout(infoLayout);
        
        fileLayout->addStretch();
        
        // Кнопка удаления
        QPushButton* removeBtn = new QPushButton("✕", fileWidget);
        removeBtn->setFixedSize(24, 24);
        removeBtn->setStyleSheet(
            "QPushButton {"
            "background-color: transparent;"
            "color: #9E9E9E;"
            "border: none;"
            "border-radius: 12px;"
            "font-size: 14px;"
            "}"
            "QPushButton:hover {"
            "background-color: #F44336;"
            "color: #ffffff;"
            "}"
        );
        connect(removeBtn, &QPushButton::clicked, [this, filePath]() {
            attachedFiles_.removeAll(filePath);
            showAttachmentsPreview();
            updateSendButtonVisibility();
        });
        fileLayout->addWidget(removeBtn);
        
        layout->addWidget(fileWidget);
    }
    
    attachmentsPreview_->show();
    
    // Анимация появления
    QGraphicsOpacityEffect* effect = new QGraphicsOpacityEffect(attachmentsPreview_);
    attachmentsPreview_->setGraphicsEffect(effect);
    effect->setOpacity(0.0);
    
    QPropertyAnimation* anim = new QPropertyAnimation(effect, "opacity");
    anim->setDuration(200);
    anim->setStartValue(0.0);
    anim->setEndValue(1.0);
    anim->start(QAbstractAnimation::DeleteWhenStopped);
}

void MainWindow::hideAttachmentsPreview()
{
    if (attachedFiles_.isEmpty()) {
        attachmentsPreview_->hide();
    }
}

void MainWindow::showMentionsList(const QString& query)
{
    // Очищаем старый layout
    QLayout* oldLayout = mentionsList_->layout();
    if (oldLayout) {
        QLayoutItem* item;
        while ((item = oldLayout->takeAt(0)) != nullptr) {
            delete item->widget();
            delete item;
        }
        delete oldLayout;
    }
    
    QVBoxLayout* mentionsLayout = new QVBoxLayout(mentionsList_);
    mentionsLayout->setContentsMargins(8, 8, 8, 8);
    mentionsLayout->setSpacing(4);
    
    // Получаем список участников текущего чата
    QStringList matchingUsers;
    for (const auto& chat : availableChats_) {
        if (chat.id == currentChatId_) {
            for (const auto& participant : chat.participants) {
                QString name = QString::fromStdString(participant.name);
                if (query.isEmpty() || name.toLower().contains(query.toLower())) {
                    matchingUsers.append(name);
                }
            }
            break;
        }
    }
    
    if (matchingUsers.isEmpty()) {
        hideMentionsList();
        return;
    }
    
    // Ограничиваем до 5 suggestions
    int count = 0;
    for (const QString& userName : matchingUsers) {
        if (count >= 5) break;
        
        QPushButton* userBtn = new QPushButton(QString("@%1").arg(userName), mentionsList_);
        userBtn->setStyleSheet(
            "QPushButton {"
            "background-color: transparent;"
            "color: #E0E0E0;"
            "border: none;"
            "border-radius: 6px;"
            "padding: 8px 12px;"
            "text-align: left;"
            "font-size: 14px;"
            "}"
            "QPushButton:hover {"
            "background-color: #333333;"
            "}"
        );
        connect(userBtn, &QPushButton::clicked, [this, userName]() {
            // Заменяем @ на полный mention
            QString text = messageInputEdit_->toPlainText();
            int atPos = text.lastIndexOf('@');
            if (atPos >= 0) {
                QString newText = text.left(atPos) + "@" + userName + " ";
                messageInputEdit_->setPlainText(newText);
                QTextCursor cursor = messageInputEdit_->textCursor();
                cursor.movePosition(QTextCursor::End);
                messageInputEdit_->setTextCursor(cursor);
            }
            hideMentionsList();
        });
        mentionsLayout->addWidget(userBtn);
        count++;
    }
    
    mentionsList_->show();
}

void MainWindow::hideMentionsList()
{
    mentionsList_->hide();
}

void MainWindow::startVoiceRecording()
{
    isRecordingVoice_ = true;
    voiceRecordDuration_ = 0;
    
    // Создаем виджет записи вместо input area
    QWidget* recordingWidget = new QWidget(messageInputContainer_);
    recordingWidget->setObjectName("voiceRecordingWidget");
    recordingWidget->setStyleSheet(
        "QWidget#voiceRecordingWidget {"
        "background-color: #252525;"
        "border-radius: 24px;"
        "}"
    );
    
    QHBoxLayout* recordLayout = new QHBoxLayout(recordingWidget);
    recordLayout->setContentsMargins(16, 8, 16, 8);
    recordLayout->setSpacing(12);
    
    // Красный индикатор записи (pulsing)
    QLabel* recordIndicator = new QLabel("🔴", recordingWidget);
    recordIndicator->setStyleSheet("font-size: 16px;");
    recordIndicator->setObjectName("recordIndicator");
    
    // Duration counter
    QLabel* durationLabel = new QLabel("00:00", recordingWidget);
    durationLabel->setObjectName("durationLabel");
    durationLabel->setStyleSheet(
        "color: #E0E0E0;"
        "font-size: 14px;"
        "font-weight: 500;"
        "font-family: 'Inter', 'Roboto', 'Segoe UI', sans-serif;"
    );
    
    // Waveform placeholder
    QLabel* waveformLabel = new QLabel("▁▃▅▇▅▃▁▃▅▇▅▃▁", recordingWidget);
    waveformLabel->setStyleSheet(
        "color: #F44336;"
        "font-size: 18px;"
        "letter-spacing: 2px;"
    );
    
    // Cancel button
    QPushButton* cancelBtn = new QPushButton("✕", recordingWidget);
    cancelBtn->setFixedSize(32, 32);
    cancelBtn->setStyleSheet(
        "QPushButton {"
        "background-color: transparent;"
        "color: #9E9E9E;"
        "border: none;"
        "border-radius: 16px;"
        "font-size: 16px;"
        "}"
        "QPushButton:hover {"
        "background-color: #F44336;"
        "color: #ffffff;"
        "}"
    );
    connect(cancelBtn, &QPushButton::clicked, [this, recordingWidget]() {
        isRecordingVoice_ = false;
        voiceRecordTimer_->stop();
        voiceRecordDuration_ = 0;
        recordingWidget->deleteLater();
        messageInputEdit_->show();
        attachButton_->show();
        emojiButton_->show();
        voiceButton_->show();
        voiceButton_->setText("🎤");
        voiceButton_->setStyleSheet(
            "QPushButton {"
            "background-color: transparent;"
            "color: #9E9E9E;"
            "border: none;"
            "border-radius: 8px;"
            "font-size: 20px;"
            "}"
            "QPushButton:hover {"
            "background-color: #333333;"
            "color: #E0E0E0;"
            "}"
        );
    });
    
    recordLayout->addWidget(recordIndicator);
    recordLayout->addWidget(durationLabel);
    recordLayout->addWidget(waveformLabel);
    recordLayout->addStretch();
    recordLayout->addWidget(cancelBtn);
    
    // Скрываем input и показываем recording widget
    messageInputEdit_->hide();
    attachButton_->hide();
    emojiButton_->hide();
    
    // Вставляем recording widget в layout
    QHBoxLayout* inputLayoutH = qobject_cast<QHBoxLayout*>(messageInputEdit_->parentWidget()->layout());
    if (inputLayoutH) {
        // Находим позицию messageInputEdit_ и вставляем recording widget
        for (int i = 0; i < inputLayoutH->count(); ++i) {
            if (inputLayoutH->itemAt(i)->widget() == messageInputEdit_) {
                inputLayoutH->insertWidget(i, recordingWidget);
                break;
            }
        }
    }
    
    // Обновляем duration каждую секунду
    connect(voiceRecordTimer_, &QTimer::timeout, [durationLabel, this]() {
        voiceRecordDuration_++;
        int mins = voiceRecordDuration_ / 60;
        int secs = voiceRecordDuration_ % 60;
        durationLabel->setText(QString("%1:%2")
            .arg(mins, 2, 10, QChar('0'))
            .arg(secs, 2, 10, QChar('0')));
    });
    
    voiceRecordTimer_->start(1000); // Обновляем каждую секунду
    
    qDebug() << "[MainWindow] Voice recording started";
}

void MainWindow::stopVoiceRecording()
{
    if (!isRecordingVoice_) return;
    
    isRecordingVoice_ = false;
    voiceRecordTimer_->stop();
    
    // Находим и удаляем recording widget
    QWidget* recordingWidget = messageInputContainer_->findChild<QWidget*>("voiceRecordingWidget");
    if (recordingWidget) {
        recordingWidget->deleteLater();
    }
    
    // Восстанавливаем input area
    messageInputEdit_->show();
    attachButton_->show();
    emojiButton_->show();
    voiceButton_->show();
    
    // Восстанавливаем иконку
    voiceButton_->setText("🎤");
    voiceButton_->setStyleSheet(
        "QPushButton {"
        "background-color: transparent;"
        "color: #9E9E9E;"
        "border: none;"
        "border-radius: 8px;"
        "font-size: 20px;"
        "}"
        "QPushButton:hover {"
        "background-color: #333333;"
        "color: #E0E0E0;"
        "}"
    );
    
    // Если была запись больше 1 секунды, показываем диалог подтверждения
    if (voiceRecordDuration_ > 1) {
        QMessageBox::StandardButton reply = QMessageBox::question(
            this, 
            "Send Voice Message",
            QString("Send voice message (%1:%2)?")
                .arg(voiceRecordDuration_ / 60, 2, 10, QChar('0'))
                .arg(voiceRecordDuration_ % 60, 2, 10, QChar('0')),
            QMessageBox::Yes | QMessageBox::No
        );
        
        if (reply == QMessageBox::Yes) {
            sendVoiceMessage();
        }
    }
    
    voiceRecordDuration_ = 0;
    qDebug() << "[MainWindow] Voice recording stopped";
}

void MainWindow::sendVoiceMessage()
{
    // TODO: Отправить голосовое сообщение
    qDebug() << "[MainWindow] Sending voice message, duration:" << voiceRecordDuration_ << "seconds";
}

void MainWindow::setupMessageDisplayArea()
{
    isScrolledToBottom_ = true;
    typingAnimationDots_ = 0;
    
    // Находим layout с messageBrowser
    QLayout* mainLayout = ui->centralwidget->layout();
    QVBoxLayout* messageLayout = nullptr;
    
    for (int i = 0; i < mainLayout->count(); ++i) {
        QLayoutItem* item = mainLayout->itemAt(i);
        if (item && item->layout()) {
            QVBoxLayout* vLayout = qobject_cast<QVBoxLayout*>(item->layout());
            if (vLayout) {
                for (int j = 0; j < vLayout->count(); ++j) {
                    QLayoutItem* childItem = vLayout->itemAt(j);
                    if (childItem && childItem->widget() == ui->messageBrowser) {
                        messageLayout = vLayout;
                        break;
                    }
                }
                if (messageLayout) break;
            }
        }
    }
    
    if (!messageLayout) {
        qWarning() << "[MainWindow] Could not find message layout for display area setup";
        return;
    }
    
    // Создаем контейнер для области сообщений
    QWidget* messageAreaContainer = new QWidget(this);
    messageAreaContainer->setStyleSheet("background-color: transparent;");
    QVBoxLayout* containerLayout = new QVBoxLayout(messageAreaContainer);
    containerLayout->setContentsMargins(0, 0, 0, 0);
    containerLayout->setSpacing(0);
    
    // Typing indicator (над messageBrowser)
    typingIndicatorLabel_ = new QLabel(messageAreaContainer);
    typingIndicatorLabel_->setStyleSheet(
        "QLabel {"
        "color: #9E9E9E;"
        "font-size: 12px;"
        "font-family: 'Inter', 'Roboto', 'Segoe UI', sans-serif;"
        "font-style: italic;"
        "padding: 8px 16px;"
        "background-color: #1A1A1A;"
        "border-bottom: 1px solid #2C2C2C;"
        "}"
    );
    typingIndicatorLabel_->hide();
    
    // Typing animation timer
    typingAnimationTimer_ = new QTimer(this);
    typingAnimationTimer_->setInterval(333); // ~3 updates per second
    connect(typingAnimationTimer_, &QTimer::timeout, this, &MainWindow::updateTypingAnimation);
    
    // "Jump to latest" button
    jumpToLatestButton_ = new QPushButton("⬇ Jump to latest", messageAreaContainer);
    jumpToLatestButton_->setCursor(Qt::PointingHandCursor);
    jumpToLatestButton_->setStyleSheet(
        "QPushButton {"
        "background-color: #6366F1;"
        "color: #ffffff;"
        "border: none;"
        "border-radius: 16px;"
        "padding: 8px 16px;"
        "font-size: 12px;"
        "font-weight: 500;"
        "font-family: 'Inter', 'Roboto', 'Segoe UI', sans-serif;"
        "}"
        "QPushButton:hover {"
        "background-color: #5558E3;"
        "}"
    );
    jumpToLatestButton_->setFixedHeight(32);
    jumpToLatestButton_->hide();
    connect(jumpToLatestButton_, &QPushButton::clicked, this, &MainWindow::scrollToBottom);
    
    // Обнаруживаем прокрутку для показа/скрытия кнопки "Jump to latest"
    connect(ui->messageBrowser->verticalScrollBar(), &QScrollBar::valueChanged, [this](int value) {
        QScrollBar* scrollBar = ui->messageBrowser->verticalScrollBar();
        int maxValue = scrollBar->maximum();
        
        // Если прокрутили вверх больше чем на 100px от низа
        if (maxValue - value > 100) {
            isScrolledToBottom_ = false;
            showJumpToLatestButton();
        } else {
            isScrolledToBottom_ = true;
            hideJumpToLatestButton();
        }
    });
    
    // Находим позицию messageBrowser в layout и заменяем на контейнер
    int browserIndex = -1;
    for (int i = 0; i < messageLayout->count(); ++i) {
        QLayoutItem* item = messageLayout->itemAt(i);
        if (item && item->widget() == ui->messageBrowser) {
            browserIndex = i;
            break;
        }
    }
    
    if (browserIndex >= 0) {
        // Убираем messageBrowser из старого layout
        messageLayout->takeAt(browserIndex);
        
        // Добавляем в контейнер
        containerLayout->addWidget(typingIndicatorLabel_);
        containerLayout->addWidget(ui->messageBrowser);
        
        // Overlay для кнопки "Jump to latest"
        jumpToLatestButton_->setParent(ui->messageBrowser);
        jumpToLatestButton_->raise();
        
        // Позиционируем кнопку внизу по центру
        QTimer::singleShot(100, [this]() {
            int x = (ui->messageBrowser->width() - jumpToLatestButton_->width()) / 2;
            int y = ui->messageBrowser->height() - jumpToLatestButton_->height() - 16;
            jumpToLatestButton_->move(x, y);
        });
        
        // Пересчитываем позицию при изменении размера
        connect(ui->messageBrowser, &QTextBrowser::textChanged, [this]() {
            if (jumpToLatestButton_->isVisible()) {
                int x = (ui->messageBrowser->width() - jumpToLatestButton_->width()) / 2;
                int y = ui->messageBrowser->height() - jumpToLatestButton_->height() - 16;
                jumpToLatestButton_->move(x, y);
            }
        });
        
        // Вставляем контейнер обратно в layout
        messageLayout->insertWidget(browserIndex, messageAreaContainer);
    }
    
    // Context menu для сообщений
    ui->messageBrowser->setContextMenuPolicy(Qt::CustomContextMenu);
}

void MainWindow::showJumpToLatestButton()
{
    if (!jumpToLatestButton_->isVisible()) {
        jumpToLatestButton_->show();
        
        // Пересчитываем позицию
        int x = (ui->messageBrowser->width() - jumpToLatestButton_->width()) / 2;
        int y = ui->messageBrowser->height() - jumpToLatestButton_->height() - 16;
        jumpToLatestButton_->move(x, y);
        
        // Анимация появления
        QGraphicsOpacityEffect* effect = new QGraphicsOpacityEffect(jumpToLatestButton_);
        jumpToLatestButton_->setGraphicsEffect(effect);
        QPropertyAnimation* anim = new QPropertyAnimation(effect, "opacity");
        anim->setDuration(150);
        anim->setStartValue(0.0);
        anim->setEndValue(1.0);
        anim->start(QAbstractAnimation::DeleteWhenStopped);
    }
}

void MainWindow::hideJumpToLatestButton()
{
    if (jumpToLatestButton_->isVisible()) {
        QGraphicsOpacityEffect* effect = qobject_cast<QGraphicsOpacityEffect*>(jumpToLatestButton_->graphicsEffect());
        if (!effect) {
            effect = new QGraphicsOpacityEffect(jumpToLatestButton_);
            jumpToLatestButton_->setGraphicsEffect(effect);
        }
        
        QPropertyAnimation* anim = new QPropertyAnimation(effect, "opacity");
        anim->setDuration(150);
        anim->setStartValue(1.0);
        anim->setEndValue(0.0);
        connect(anim, &QPropertyAnimation::finished, [this]() {
            jumpToLatestButton_->hide();
        });
        anim->start(QAbstractAnimation::DeleteWhenStopped);
    }
}

void MainWindow::scrollToBottom()
{
    QScrollBar* scrollBar = ui->messageBrowser->verticalScrollBar();
    if (scrollBar) {
        QPropertyAnimation* anim = new QPropertyAnimation(scrollBar, QByteArray("value"));
        anim->setDuration(300);
        anim->setStartValue(scrollBar->value());
        anim->setEndValue(scrollBar->maximum());
        anim->setEasingCurve(QEasingCurve::OutQuad);
        anim->start(QAbstractAnimation::DeleteWhenStopped);
    }
    
    isScrolledToBottom_ = true;
    hideJumpToLatestButton();
}

void MainWindow::updateTypingAnimation()
{
    if (typingUsers_.isEmpty()) {
        typingIndicatorLabel_->hide();
        typingAnimationTimer_->stop();
        return;
    }
    
    typingAnimationDots_ = (typingAnimationDots_ + 1) % 4;
    QString dots;
    for (int i = 0; i < typingAnimationDots_; ++i) {
        dots += "●";
    }
    for (int i = typingAnimationDots_; i < 3; ++i) {
        dots += "○";
    }
    
    QString text;
    if (typingUsers_.size() == 1) {
        text = QString("%1 is typing %2").arg(typingUsers_[0], dots);
    } else if (typingUsers_.size() == 2) {
        text = QString("%1 and %2 are typing %3").arg(typingUsers_[0], typingUsers_[1], dots);
    } else {
        text = QString("%1 people are typing %2").arg(typingUsers_.size()).arg(dots);
    }
    
    typingIndicatorLabel_->setText(text);
}

// Функция для получения цвета аватара из строки
QString getAvatarColor(const std::string& colorStr) {
    // Преобразуем CSS класс цвета в hex
    static std::map<std::string, QString> colorMap = {
        {"bg-red-500", "#ef4444"}, {"bg-orange-500", "#f97316"},
        {"bg-amber-500", "#f59e0b"}, {"bg-green-500", "#22c55e"},
        {"bg-emerald-500", "#10b981"}, {"bg-teal-500", "#14b8a6"},
        {"bg-cyan-500", "#06b6d4"}, {"bg-sky-500", "#0ea5e9"},
        {"bg-blue-500", "#3b82f6"}, {"bg-indigo-500", "#6366f1"},
        {"bg-violet-500", "#8b5cf6"}, {"bg-purple-500", "#a855f7"},
        {"bg-fuchsia-500", "#d946ef"}, {"bg-pink-500", "#ec4899"},
        {"bg-rose-500", "#f43f5e"}
    };
    
    auto it = colorMap.find(colorStr);
    if (it != colorMap.end()) {
        return it->second;
    }
    return "#6366F1"; // Default color (Indigo 2025)
}

// Функция для создания современного HTML аватара с тенью
QString createAvatarHtml(const QString& name, const QString& color, int size = 32) {
    QString initial = name.isEmpty() ? "?" : name.left(1).toUpper();
    int fontSize = size / 2;
    return QString(
        "<div style='"
        "width: %1px; height: %1px; "
        "border-radius: 50%%; "
        "background: %2; "
        "color: white; "
        "display: inline-block; "
        "text-align: center; "
        "line-height: %1px; "
        "font-weight: 600; "
        "font-size: %3px; "
        "font-family: 'Inter', 'Roboto', 'Segoe UI', sans-serif; "
        "margin-right: 8px; "
        "vertical-align: middle; "
        "flex-shrink: 0;"
        "'>%4</div>"
    ).arg(size).arg(color).arg(fontSize).arg(initial);
}

// Функция для создания статуса доставки
QString createDeliveryStatusHtml(bool isRead) {
    if (isRead) {
        return QString(
            "<span style='color: #6366F1; font-size: 12px; margin-left: 4px;'>✓✓</span>"
        );
    } else {
        return QString(
            "<span style='color: #9E9E9E; font-size: 12px; margin-left: 4px;'>✓</span>"
        );
    }
}

// Функция для создания современного message bubble
QString createMessageBubbleHtml(
    const QString& text,
    const QString& senderName,
    const QString& avatarColor,
    const QString& time,
    bool isOwn,
    bool showAvatar,
    bool /*isGroupChat*/,
    const QString& replyContext = "",
    bool isRead = false
) {
    QString bubbleStyle;
    QString containerStyle;
    QString textColor;
    QString statusHtml = "";
    
    if (isOwn) {
        // Sent message (right aligned)
        bubbleStyle = QString(
            "background-color: #6366F1; "
            "color: #FFFFFF; "
            "padding: 12px 16px; "
            "border-radius: 16px 16px 4px 16px; "
            "font-size: 14px; "
            "font-family: 'Inter', 'Roboto', 'Segoe UI', sans-serif; "
            "line-height: 1.4; "
            "word-wrap: break-word; "
            "max-width: 60%%; "
            "min-width: 60px; "
            "min-height: 40px; "
            "display: inline-block; "
            "margin-left: auto; "
            "margin-right: 0; "
            "box-shadow: 0 2px 4px rgba(99, 102, 241, 0.2);"
        );
        textColor = "#FFFFFF";
        containerStyle = "margin-bottom: 8px; text-align: right; padding-right: 16px; padding-left: 20%;";
        statusHtml = createDeliveryStatusHtml(isRead);
    } else {
        // Received message (left aligned)
        bubbleStyle = QString(
            "background-color: #2C2C2C; "
            "color: #E0E0E0; "
            "padding: 12px 16px; "
            "border-radius: 16px 16px 16px 4px; "
            "font-size: 14px; "
            "font-family: 'Inter', 'Roboto', 'Segoe UI', sans-serif; "
            "line-height: 1.4; "
            "word-wrap: break-word; "
            "max-width: 60%%; "
            "min-width: 60px; "
            "min-height: 40px; "
            "display: inline-block; "
            "margin-right: auto; "
            "margin-left: 0; "
            "box-shadow: 0 1px 2px rgba(0, 0, 0, 0.2);"
        );
        textColor = "#E0E0E0";
        containerStyle = "margin-bottom: 8px; text-align: left; padding-left: 16px; padding-right: 20%;";
    }
    
    QString headerHtml = "";
    if (showAvatar && !isOwn) {
        headerHtml = QString(
            "<div style='margin-bottom: 6px;'>"
            "%1"  // Avatar
            "<span style='font-weight: 600; color: #E0E0E0; font-size: 14px; margin-right: 6px; vertical-align: middle; font-family: \"Inter\", \"Roboto\", \"Segoe UI\", sans-serif;'>%2</span>"
            "<span style='color: #9E9E9E; font-size: 11px; font-weight: 400;'>%3</span>"
            "</div>"
        ).arg(createAvatarHtml(senderName, avatarColor, 32))
         .arg(senderName.toHtmlEscaped())
         .arg(time);
    } else if (isOwn) {
        headerHtml = QString(
            "<div style='margin-bottom: 6px; text-align: right;'>"
            "<span style='color: #9E9E9E; font-size: 11px; font-weight: 400; margin-right: 4px;'>%1</span>"
            "</div>"
        ).arg(time);
    }
    
    QString replyHtml = "";
    if (!replyContext.isEmpty()) {
        replyHtml = QString(
            "<div style='"
            "border-left: 3px solid %1; "
            "padding-left: 10px; "
            "margin-bottom: 8px; "
            "font-size: 13px; "
            "color: %2; "
            "opacity: 0.85; "
            "font-weight: 500; "
            "font-family: \"Inter\", \"Roboto\", \"Segoe UI\", sans-serif; "
            "'>"
            "↩ %3"
            "</div>"
        ).arg(isOwn ? "rgba(255,255,255,0.6)" : "#6366F1")
         .arg(isOwn ? "#FFFFFF" : "#E0E0E0")
         .arg(replyContext.toHtmlEscaped());
    }
    
    // ВАЖНО: Сначала экранируем HTML, потом заменяем переносы на <br>
    // Это предотвращает превращение <br> в &lt;br&gt;
    QString processedText = text.toHtmlEscaped().replace("\n", "<br>").replace("<br>", "<br>");
    
    return QString(
        "<div style='%1' class='message-bubble'>"
        "%2"  // Header (avatar + name + time)
        "<div style='%3'>"
        "%4"  // Reply context
        "<span style='color: %5;'>%6</span>"  // Message text
        "</div>"
        "%7"  // Status
        "</div>"
    )     .arg(containerStyle)
     .arg(headerHtml)
     .arg(bubbleStyle)
     .arg(replyHtml)
     .arg(textColor)
     .arg(processedText)  // Уже экранированный и с правильными <br>
     .arg(statusHtml);
}

void MainWindow::loadChats()
{
    try {
    availableChats_ = client_->getChats();
    ui->chatListWidget->clear();
        
        if (availableChats_.empty()) {
            qDebug() << "[MainWindow] No chats found";
            // Показываем Empty State
            QListWidgetItem* emptyItem = new QListWidgetItem("No conversations yet\nStart a new conversation or add friends");
            emptyItem->setFlags(Qt::NoItemFlags); // Не выбираемый
            emptyItem->setTextAlignment(Qt::AlignCenter);
            ui->chatListWidget->addItem(emptyItem);
            return;
        }
        
        qDebug() << "[MainWindow] Loading" << availableChats_.size() << "chats";
    } catch (const std::exception& e) {
        qWarning() << "[MainWindow] Error loading chats:" << e.what();
        QMessageBox::warning(this, "Error", QString("Failed to load chats: %1").arg(e.what()));
        return;
    }
    
    for (const auto& chat : availableChats_) {
        QString name;
        QString avatarColor = "#5865F2";
        QString lastMessage = "";
        QString lastMessageTime = "";
        
        if (chat.type == ChatType::DIRECT) {
            // Для DIRECT чатов всегда используем имя собеседника
            std::string myId = client_->getCurrentUser().id;
            bool foundOther = false;
            for (const auto& p : chat.participants) {
                if (p.id != myId) {
                    name = QString::fromStdString(p.name);
                    avatarColor = getAvatarColor(p.avatarColor);
                    foundOther = true;
                    break;
                }
            }
            // Если не нашли собеседника (не должно происходить), используем имя из БД или fallback
            if (!foundOther) {
                name = chat.name.empty() ? "Direct Chat" : QString::fromStdString(chat.name);
            }
        } else {
            // Для GROUP чатов используем имя из базы данных
            name = chat.name.empty() ? "Group Chat" : QString::fromStdString(chat.name);
            if (!chat.participants.empty()) {
            // Для групповых чатов используем цвет первого участника
            avatarColor = getAvatarColor(chat.participants[0].avatarColor);
            }
        }
        
        // Получаем последнее сообщение для превью
        try {
            auto messages = client_->getMessages(chat.id, 1, 0);
            if (!messages.empty()) {
                const auto& lastMsg = messages[0];
                lastMessage = QString::fromStdString(lastMsg.text);
                if (lastMessage.length() > 40) {
                    lastMessage = lastMessage.left(37) + "...";
                }
                QDateTime msgTime = QDateTime::fromMSecsSinceEpoch(lastMsg.timestamp);
                if (msgTime.date() == QDate::currentDate()) {
                    lastMessageTime = msgTime.toString("HH:mm");
                } else {
                    lastMessageTime = msgTime.toString("MMM d");
                }
            }
        } catch (...) {
            // Игнорируем ошибки при загрузке сообщений
        }
        
        // Создаем текст для элемента списка (простой текст, так как QListWidget не поддерживает HTML напрямую)
        QString itemText = name;
        if (!lastMessage.isEmpty()) {
            itemText += "\n" + lastMessage;
        } else {
            itemText += "\nNo messages yet";
        }
        if (!lastMessageTime.isEmpty()) {
            itemText += " • " + lastMessageTime;
        }
        
        QListWidgetItem* item = new QListWidgetItem(itemText);
        item->setData(Qt::UserRole, QString::fromStdString(chat.id));
        
        // Дополнительные данные для кастомного делегата
        item->setData(Qt::UserRole + 1, avatarColor); // Avatar color
        item->setData(Qt::UserRole + 2, false); // Online status (будет обновляться при событиях)
        item->setData(Qt::UserRole + 3, 0); // Unread count (можно добавить позже)
        
        // Проверяем онлайн статус для участников чата
        bool hasOnlineUser = false;
        if (chat.type == ChatType::DIRECT) {
            std::string myId = client_->getCurrentUser().id;
            for (const auto& p : chat.participants) {
                if (p.id != myId) {
                    if (onlineUsers_.contains(QString::fromStdString(p.id))) {
                        hasOnlineUser = true;
                        break;
                    }
                }
            }
        } else {
            // Для групповых чатов проверяем всех участников
            for (const auto& p : chat.participants) {
                if (onlineUsers_.contains(QString::fromStdString(p.id))) {
                    hasOnlineUser = true;
                    break;
                }
            }
        }
        item->setData(Qt::UserRole + 2, hasOnlineUser);
        
        ui->chatListWidget->addItem(item);
    }
}

void MainWindow::loadMessages(const std::string& chatId)
{
    ui->messageBrowser->clear();
    
    if (chatId.empty()) {
        qDebug() << "[MainWindow] Cannot load messages: chatId is empty";
        return;
    }
    
    try {
    auto messages = client_->getMessages(chatId, 50, 0);
        qDebug() << "[MainWindow] Loaded" << messages.size() << "messages for chat" << QString::fromStdString(chatId);
        
        if (messages.empty()) {
            ui->messageBrowser->setHtml(
                "<div style='"
                "text-align: center; "
                "color: #72767d; "
                "padding: 40px 20px; "
                "font-size: 16px; "
                "font-family: \"Segoe UI\", \"Roboto\", \"Arial\", sans-serif; "
                "font-weight: 500; "
                "'>"
                "💬 No messages yet. Start the conversation!"
                "</div>"
            );
            return;
        }
    
    // Reverse to display chronological order
    std::reverse(messages.begin(), messages.end());
        
        // Store messages for context menu
        std::map<std::string, Message> messageMap;
        
        // Определяем тип чата (group или direct)
        bool isGroupChat = false;
        for (const auto& chat : availableChats_) {
            if (chat.id == chatId) {
                isGroupChat = (chat.type == ChatType::GROUP);
                break;
            }
        }
        
        // Накапливаем HTML для всех сообщений с группировкой
        QString allMessagesHtml;
        std::string lastSenderId = "";
        QDateTime lastMessageTime;
        QDate lastMessageDate;

    for (const auto& msg : messages) {
            messageMap[msg.id] = msg;
            
        std::string senderName = "Unknown";
        bool isSelf = (msg.senderId == client_->getCurrentUser().id);

        if (isSelf) {
            senderName = client_->getCurrentUser().name;
        } else {
            for (const auto& chat : availableChats_) {
                if (chat.id == chatId) {
                    for (const auto& p : chat.participants) {
                        if (p.id == msg.senderId) {
                            senderName = p.name;
                            break;
                        }
                    }
                    break;
                }
            }
        }

            QDateTime msgDateTime = QDateTime::fromMSecsSinceEpoch(msg.timestamp);
            QString time = msgDateTime.toString("HH:mm");
            QString text = QString::fromStdString(msg.text).trimmed();
            
            // Если текст пустой, используем заглушку
            if (text.isEmpty()) {
                text = "(empty message)";
            }
            
            // Переносы строк обрабатываются в createMessageBubbleHtml
        
        // Получаем цвет аватара отправителя
            QString avatarColor = "#6366F1";
        for (const auto& chat : availableChats_) {
            if (chat.id == chatId) {
                for (const auto& p : chat.participants) {
                    if (p.id == msg.senderId) {
                        avatarColor = getAvatarColor(p.avatarColor);
                        break;
                    }
                }
                break;
            }
        }
        
            // Проверяем, нужно ли показать разделитель даты
            if (lastMessageDate.isValid() && msgDateTime.date() != lastMessageDate) {
                QString dateStr = msgDateTime.toString("dd MMMM yyyy");
                allMessagesHtml += QString(
                    "<div style='text-align: center; margin: 24px 0;'>"
                    "<span style='background-color: #1A1A1A; color: #9E9E9E; padding: 6px 12px; border-radius: 12px; font-size: 12px; font-weight: 500;'>%1</span>"
                "</div>"
                ).arg(dateStr);
            }
            
            // Определяем, нужно ли показать аватар (первое сообщение от пользователя или прошло больше 5 минут)
            bool showAvatar = false;
            if (isSelf) {
                showAvatar = false; // Для своих сообщений не показываем аватар
        } else {
                if (lastSenderId.empty() || lastSenderId != msg.senderId) {
                    showAvatar = true;
                } else {
                    // Показываем аватар, если прошло больше 5 минут
                    qint64 timeDiff = msg.timestamp - lastMessageTime.toMSecsSinceEpoch();
                    showAvatar = (timeDiff > 5 * 60 * 1000); // 5 минут в миллисекундах
                }
            }
            
            // Создаем reply context
            QString replyContext = "";
            if (msg.replyTo && msg.replyTo->isValid()) {
                QString replyText = QString::fromStdString(msg.replyTo->text);
                if (replyText.length() > 30) {
                    replyText = replyText.left(27) + "...";
                }
                replyContext = QString("%1: %2")
                    .arg(QString::fromStdString(msg.replyTo->senderName).toHtmlEscaped())
                    .arg(replyText.toHtmlEscaped());
            }
            
            // Используем новую функцию для создания message bubble
            QString html = createMessageBubbleHtml(
                text,
                QString::fromStdString(senderName),
                avatarColor,
                time,
                isSelf,
                showAvatar,
                isGroupChat,
                replyContext,
                false // isRead - можно добавить позже
            );
            
            // Добавляем HTML сообщения к общему HTML
            allMessagesHtml += html;
            
            // Обновляем последние значения для группировки
            lastSenderId = msg.senderId;
            lastMessageTime = msgDateTime;
            lastMessageDate = msgDateTime.date();
        }
        
        // Устанавливаем весь HTML сразу
        ui->messageBrowser->setHtml(allMessagesHtml);
        
        // Автопрокрутка вниз с плавной анимацией
        QTimer::singleShot(50, [this]() {
            QScrollBar* scrollBar = ui->messageBrowser->verticalScrollBar();
            if (scrollBar) {
                QPropertyAnimation* anim = new QPropertyAnimation(scrollBar, QByteArray("value"));
                anim->setDuration(300);
                anim->setStartValue(scrollBar->value());
                anim->setEndValue(scrollBar->maximum());
                anim->setEasingCurve(QEasingCurve::OutQuad);
                anim->start(QAbstractAnimation::DeleteWhenStopped);
            } else {
        QTextCursor cursor = ui->messageBrowser->textCursor();
        cursor.movePosition(QTextCursor::End);
        ui->messageBrowser->setTextCursor(cursor);
            }
        });
        
        // Enable context menu for messages
        ui->messageBrowser->setContextMenuPolicy(Qt::CustomContextMenu);
        connect(ui->messageBrowser, &QTextBrowser::customContextMenuRequested, [this, chatId, messageMap](const QPoint& pos) {
            // Find message at click position
            QTextCursor cursor = ui->messageBrowser->cursorForPosition(pos);
            // This is a simplified version - in a real app, you'd need to track message positions
            // For now, we'll add a general context menu
        });
    } catch (const std::exception& e) {
        qWarning() << "[MainWindow] Error processing messages:" << e.what();
        ui->messageBrowser->setHtml(QString("<div style='color: #f04747; padding: 20px;'>Error processing messages: %1</div>").arg(e.what()));
    }
}

void MainWindow::on_sendButton_clicked()
{
    // Используем новое поле ввода, если оно доступно, иначе старое
    QString message;
    if (messageInputEdit_) {
        message = messageInputEdit_->toPlainText().trimmed();
    } else {
        message = ui->messageEdit->text().trimmed();
    }
    
    if (message.isEmpty() || currentChatId_.empty()) {
        return;
    }

    // Stop typing indicator
    typingTimer_->stop();
    client_->sendTyping(currentChatId_, false);
    
    // Send message with reply context if present
    if (!replyToMessageId_.isEmpty()) {
        client_->sendMessageWithReply(currentChatId_, message.toStdString(), replyToMessageId_.toStdString());
        clearReplyContext();
    } else {
        client_->sendMessage(currentChatId_, message.toStdString());
    }
    
    // Очищаем поле ввода
    if (messageInputEdit_) {
        messageInputEdit_->clear();
        messageInputEdit_->setMinimumHeight(32);
        messageInputEdit_->setMaximumHeight(32);
    } else {
    ui->messageEdit->clear();
    }
    
    // Очищаем attachments
    attachedFiles_.clear();
    hideAttachmentsPreview();
    updateSendButtonVisibility();
    
    // Анимация нажатия на кнопку отправки
    if (sendButtonNew_) {
        QPropertyAnimation* scaleAnim = new QPropertyAnimation(sendButtonNew_, "geometry");
        scaleAnim->setDuration(100);
        QRect original = sendButtonNew_->geometry();
        QRect scaled = QRect(
            original.x() + 2, original.y() + 2,
            original.width() - 4, original.height() - 4
        );
        scaleAnim->setStartValue(original);
        scaleAnim->setEndValue(scaled);
        scaleAnim->setEasingCurve(QEasingCurve::OutQuad);
        
        QPropertyAnimation* scaleBack = new QPropertyAnimation(sendButtonNew_, "geometry");
        scaleBack->setDuration(150);
        scaleBack->setStartValue(scaled);
        scaleBack->setEndValue(original);
        scaleBack->setEasingCurve(QEasingCurve::OutQuad);
        
        QSequentialAnimationGroup* group = new QSequentialAnimationGroup(this);
        group->addAnimation(scaleAnim);
        group->addAnimation(scaleBack);
        group->start(QAbstractAnimation::DeleteWhenStopped);
    }
}

void MainWindow::showReplyContext(const QString& replyToId, const QString& replyText, const QString& replySender) {
    replyToMessageId_ = replyToId;
    replyToText_ = replyText;
    replyToSender_ = replySender;
    
    // Show reply context in UI
    if (messageInputEdit_) {
        messageInputEdit_->setPlaceholderText(QString("Replying to %1: %2").arg(replySender, replyText.left(30)));
    } else {
    ui->messageEdit->setPlaceholderText(QString("Replying to %1: %2").arg(replySender, replyText.left(30)));
    }
}

void MainWindow::clearReplyContext() {
    replyToMessageId_.clear();
    replyToText_.clear();
    replyToSender_.clear();
    if (messageInputEdit_) {
        messageInputEdit_->setPlaceholderText("Type a message...");
    } else {
    ui->messageEdit->setPlaceholderText("Type a message...");
    }
}

void MainWindow::on_chatListWidget_currentItemChanged(QListWidgetItem *current, QListWidgetItem *previous)
{
    Q_UNUSED(previous);
    if (!current) return;
    
    QString itemType = current->data(Qt::UserRole + 1).toString();
    
    // If it's a user item (from search), create a direct chat
    if (itemType == "USER") {
        QString userId = current->data(Qt::UserRole).toString();
        
        // Create direct chat with this user
        Chat chat;
        chat.id = "";
        chat.type = ChatType::DIRECT;
        chat.participants.push_back(client_->getCurrentUser());
        
        // Find user
        std::vector<User> allUsers = client_->getAllUsers(true);
        auto it = std::find_if(allUsers.begin(), allUsers.end(), [&](const User& u) {
            return u.id == userId.toStdString();
        });
        
        if (it != allUsers.end()) {
            chat.participants.push_back(*it);
            chat.name = it->name;
            
            try {
                Chat created = client_->createChat(chat);
                loadChats();
                
                // Select the created chat
                for (int i = 0; i < ui->chatListWidget->count(); ++i) {
                    if (ui->chatListWidget->item(i)->data(Qt::UserRole).toString().toStdString() == created.id) {
                        ui->chatListWidget->setCurrentRow(i);
                        break;
                    }
                }
                
                // Clear search
                searchEdit_->clear();
            } catch (const std::exception& e) {
                QMessageBox::critical(this, "Error", QString("Failed to create chat: %1").arg(e.what()));
            }
        }
        return;
    }
    
    // Normal chat selection
    int index = ui->chatListWidget->row(current);
    if (index >= 0 && static_cast<size_t>(index) < availableChats_.size()) {
        std::string idFromItem = current->data(Qt::UserRole).toString().toStdString();
        // Ensure index matches (assuming order is preserved, which it should be if no race)
        // Better search by ID if unsure, but loadChats clears list
        if (static_cast<size_t>(index) < availableChats_.size() && availableChats_[index].id == idFromItem) {
             currentChatId_ = availableChats_[index].id;
             loadMessages(currentChatId_);
        }
    }
}

void MainWindow::onNewMessage(const QString& senderId, const QString& senderName, const QString& text, qint64 timestamp)
{
    // Проверяем, что это сообщение для текущего чата
    if (currentChatId_.empty() || senderId.isEmpty()) {
        return;
    }
    
    // Если текст пустой, используем заглушку
    QString trimmedText = text.trimmed();
    if (trimmedText.isEmpty()) {
        trimmedText = "(empty message)";
        qDebug() << "[MainWindow] Empty message from" << senderName << "- using placeholder";
    }
    
    QString time = QDateTime::fromMSecsSinceEpoch(timestamp).toString("HH:mm");
    // Переносы строк обрабатываются в createMessageBubbleHtml
    QString messageText = trimmedText;
    
    qDebug() << "[MainWindow] New message:" << messageText.left(50) << "from" << senderName;
    bool isSelf = (senderId.toStdString() == client_->getCurrentUser().id);
    
    // Получаем цвет аватара отправителя
    QString avatarColor = "#6366F1";
    for (const auto& chat : availableChats_) {
        if (chat.id == currentChatId_) {
            for (const auto& p : chat.participants) {
                if (p.id == senderId.toStdString()) {
                    avatarColor = getAvatarColor(p.avatarColor);
                    break;
                }
            }
            break;
        }
    }
    
    // Определяем тип чата
    bool isGroupChat = false;
    for (const auto& chat : availableChats_) {
        if (chat.id == currentChatId_) {
            isGroupChat = (chat.type == ChatType::GROUP);
            break;
        }
    }
    
    // Создаем reply context
    QString replyContext = "";
    if (!replyToMessageId_.isEmpty() && isSelf) {
        replyContext = QString("%1: %2")
            .arg(replyToSender_)
            .arg(replyToText_.left(30));
    }
    
    // Используем новую функцию для создания message bubble
    QString html = createMessageBubbleHtml(
        messageText,
        senderName,
        avatarColor,
        time,
        isSelf,
        !isSelf, // Показываем аватар для чужих сообщений
        isGroupChat,
        replyContext,
        false // isRead
    );
    
    // Используем insertHtml для правильного отображения HTML
    QTextCursor cursor = ui->messageBrowser->textCursor();
    cursor.movePosition(QTextCursor::End);
    cursor.insertHtml(html);
    ui->messageBrowser->setTextCursor(cursor);
    
    // Автопрокрутка вниз с плавной анимацией
    QTimer::singleShot(50, [this]() {
        QScrollBar* scrollBar = ui->messageBrowser->verticalScrollBar();
        if (scrollBar) {
            QPropertyAnimation* anim = new QPropertyAnimation(scrollBar, QByteArray("value"));
            anim->setDuration(300);
            anim->setStartValue(scrollBar->value());
            anim->setEndValue(scrollBar->maximum());
            anim->setEasingCurve(QEasingCurve::OutQuad);
            anim->start(QAbstractAnimation::DeleteWhenStopped);
        } else {
    QTextCursor cursor = ui->messageBrowser->textCursor();
    cursor.movePosition(QTextCursor::End);
    ui->messageBrowser->setTextCursor(cursor);
        }
    });
    
    // Обновляем список чатов для показа нового сообщения
    loadChats();
}

void MainWindow::onCreateChat()
{
    QDialog dialog(this);
    dialog.setWindowTitle("Create New Chat");
    dialog.setMinimumSize(400, 500);
    dialog.setStyleSheet(
        "QDialog { background-color: #36393f; }"
        "QLabel { color: #dcddde; }"
        "QLineEdit { background-color: #40444b; color: #dcddde; border: none; border-radius: 5px; padding: 8px; }"
        "QListWidget { background-color: #2f3136; color: #dcddde; border: none; border-radius: 5px; }"
        "QListWidget::item { padding: 8px; border-radius: 5px; }"
        "QListWidget::item:selected { background-color: #5865F2; }"
        "QPushButton { background-color: #5865F2; color: white; border: none; border-radius: 5px; padding: 8px; }"
        "QPushButton:hover { background-color: #4752C4; }"
        "QPushButton:disabled { background-color: #40444b; color: #72767d; }"
        "QCheckBox { color: #dcddde; }"
        "QGroupBox { color: #dcddde; border: 1px solid #40444b; border-radius: 5px; margin-top: 10px; padding-top: 10px; }"
    );
    
    QVBoxLayout* layout = new QVBoxLayout(&dialog);
    
    // Chat type selection
    QGroupBox* typeGroup = new QGroupBox("Chat Type", &dialog);
    QVBoxLayout* typeLayout = new QVBoxLayout(typeGroup);
    QCheckBox* directCheck = new QCheckBox("Direct Chat (1-on-1)", typeGroup);
    QCheckBox* groupCheck = new QCheckBox("Group Chat (multiple participants)", typeGroup);
    directCheck->setChecked(true);
    typeLayout->addWidget(directCheck);
    typeLayout->addWidget(groupCheck);
    layout->addWidget(typeGroup);
    
    // Search field
    QLabel* searchLabel = new QLabel("Search users by name:", &dialog);
    layout->addWidget(searchLabel);
    
    QLineEdit* searchEdit = new QLineEdit(&dialog);
    searchEdit->setPlaceholderText("Type username to search...");
    layout->addWidget(searchEdit);
    
    // Results list
    QListWidget* resultsList = new QListWidget(&dialog);
    resultsList->setSelectionMode(QAbstractItemView::MultiSelection);
    layout->addWidget(resultsList);
    
    // Group name (only for group chats)
    QLabel* nameLabel = new QLabel("Group name (optional):", &dialog);
    QLineEdit* nameEdit = new QLineEdit(&dialog);
    nameEdit->setPlaceholderText("Enter group name...");
    nameEdit->setEnabled(false);
    layout->addWidget(nameLabel);
    layout->addWidget(nameEdit);
    
    // Buttons
    QHBoxLayout* buttonLayout = new QHBoxLayout();
    QPushButton* createButton = new QPushButton("Create Chat", &dialog);
    QPushButton* cancelButton = new QPushButton("Cancel", &dialog);
    createButton->setEnabled(false);
    buttonLayout->addWidget(createButton);
    buttonLayout->addWidget(cancelButton);
    layout->addLayout(buttonLayout);
    
    // Load all users initially
    std::vector<User> allUsers = client_->getAllUsers(true);
    std::vector<User> filteredUsers = allUsers;
    
    auto updateCreateButton = [](QPushButton* btn, QCheckBox* /*direct*/, QCheckBox* group, QListWidget* list) {
        bool hasSelection = list->selectedItems().size() > 0;
        bool isGroup = group->isChecked();
        bool validGroup = isGroup ? (list->selectedItems().size() >= 1) : (list->selectedItems().size() == 1);
        btn->setEnabled(hasSelection && validGroup);
    };
    
    auto updateResults = [&]() {
        resultsList->clear();
        QString query = searchEdit->text().trimmed().toLower();
        
        filteredUsers.clear();
        if (query.isEmpty()) {
            filteredUsers = allUsers;
        } else {
            for (const auto& u : allUsers) {
                if (QString::fromStdString(u.name).toLower().contains(query)) {
                    filteredUsers.push_back(u);
                }
            }
        }
        
        for (const auto& u : filteredUsers) {
        QString name = QString::fromStdString(u.name);
        QString status = onlineUsers_.contains(QString::fromStdString(u.id)) ? "🟢" : "⚫";
            QListWidgetItem* item = new QListWidgetItem(QString("%1 %2").arg(status, name));
            item->setData(Qt::UserRole, QString::fromStdString(u.id));
            resultsList->addItem(item);
        }
        
        updateCreateButton(createButton, directCheck, groupCheck, resultsList);
    };
    
    connect(searchEdit, &QLineEdit::textChanged, [&]() { updateResults(); });
    connect(directCheck, &QCheckBox::toggled, [&](bool checked) {
        if (checked) {
            groupCheck->setChecked(false);
            nameEdit->setEnabled(false);
            resultsList->setSelectionMode(QAbstractItemView::SingleSelection);
        }
        updateCreateButton(createButton, directCheck, groupCheck, resultsList);
    });
    connect(groupCheck, &QCheckBox::toggled, [&](bool checked) {
        if (checked) {
            directCheck->setChecked(false);
            nameEdit->setEnabled(true);
            resultsList->setSelectionMode(QAbstractItemView::MultiSelection);
        }
        updateCreateButton(createButton, directCheck, groupCheck, resultsList);
    });
    connect(resultsList, &QListWidget::itemSelectionChanged, [&]() {
        updateCreateButton(createButton, directCheck, groupCheck, resultsList);
    });
    connect(createButton, &QPushButton::clicked, [&]() {
        auto selected = resultsList->selectedItems();
        if (selected.isEmpty()) return;
        
            Chat chat;
        chat.id = ""; // Will be generated on server
            chat.participants.push_back(client_->getCurrentUser());
        
        if (groupCheck->isChecked()) {
            chat.type = ChatType::GROUP;
            
            // Add selected participants
            QStringList participantNames;
            for (auto* item : selected) {
                QString userId = item->data(Qt::UserRole).toString();
                auto it = std::find_if(allUsers.begin(), allUsers.end(), [&](const User& u) {
                    return u.id == userId.toStdString();
                });
                if (it != allUsers.end()) {
            chat.participants.push_back(*it);
                    participantNames << QString::fromStdString(it->name);
                }
            }
            
            // Validate that we have at least one participant besides current user
            if (chat.participants.size() <= 1) {
                QMessageBox::warning(this, "Error", "Please select at least one user for the group chat.");
                return;
            }
            
            // Set group name
            QString groupName = nameEdit->text().trimmed();
            if (!groupName.isEmpty()) {
                chat.name = groupName.toStdString();
            } else {
                // Generate default name from participants
                if (participantNames.isEmpty()) {
                    chat.name = "Group Chat";
                } else if (participantNames.size() <= 3) {
                    chat.name = ("Group: " + participantNames.join(", ")).toStdString();
                } else {
                    chat.name = ("Group: " + participantNames.mid(0, 3).join(", ") + " and " + QString::number(participantNames.size() - 3) + " more").toStdString();
                }
            }
        } else {
            chat.type = ChatType::DIRECT;
            QString userId = selected[0]->data(Qt::UserRole).toString();
            auto it = std::find_if(allUsers.begin(), allUsers.end(), [&](const User& u) {
                return u.id == userId.toStdString();
            });
            if (it != allUsers.end()) {
                chat.participants.push_back(*it);
                // Устанавливаем имя DIRECT чата как имя собеседника
                chat.name = it->name;
            } else {
                QMessageBox::warning(this, "Error", "Selected user not found.");
                return;
            }
        }
            
            try {
                Chat created = client_->createChat(chat);
                loadChats();
                 for (int i = 0; i < ui->chatListWidget->count(); ++i) {
                    if (ui->chatListWidget->item(i)->data(Qt::UserRole).toString().toStdString() == created.id) {
                        ui->chatListWidget->setCurrentRow(i);
                        break;
                    }
                }
            dialog.accept();
            } catch (const std::exception& e) {
            QMessageBox::critical(&dialog, "Error", QString("Failed to create chat: %1").arg(e.what()));
        }
    });
    connect(cancelButton, &QPushButton::clicked, &dialog, &QDialog::reject);
    
    updateResults();
    
    if (dialog.exec() == QDialog::Accepted) {
        // Chat created successfully
    }
}

void MainWindow::onMessageEditTextChanged() {
    if (currentChatId_.empty()) return;
    
    // Используем новое поле ввода, если оно доступно
    QString text;
    if (messageInputEdit_) {
        text = messageInputEdit_->toPlainText();
    } else {
        text = ui->messageEdit->text();
    }
    
    if (!text.isEmpty()) {
        // Send typing indicator
        client_->sendTyping(currentChatId_, true);
        // Restart timer
        typingTimer_->stop();
        typingTimer_->start();
    } else {
        // Stop typing
        typingTimer_->stop();
        client_->sendTyping(currentChatId_, false);
    }
}

void MainWindow::onTypingTimeout() {
    if (!currentChatId_.empty()) {
        client_->sendTyping(currentChatId_, false);
    }
}

void MainWindow::handleTypingEvent(const Event& event) {
    try {
        json payload = json::parse(event.payload);
        std::string chatId = payload.value("chatId", "");
        std::string userId = payload.value("userId", "");
        bool isTyping = payload.value("isTyping", false);
        
        if (chatId != currentChatId_) return;
        if (userId == client_->getCurrentUser().id) return; // Don't show own typing
        
        // Get user name
        QString userName = "Someone";
        for (const auto& chat : availableChats_) {
            if (chat.id == chatId) {
                for (const auto& p : chat.participants) {
                    if (p.id == userId) {
                        userName = QString::fromStdString(p.name);
                        break;
                    }
                }
                break;
            }
        }
        
        if (isTyping) {
            if (!typingUsers_.contains(userName)) {
                typingUsers_.append(userName);
            }
            typingDisplayTimer_->stop();
            typingDisplayTimer_->start();
        } else {
            typingUsers_.removeAll(userName);
        }
        
        updateTypingIndicator();
    } catch (...) {
        // Ignore errors
    }
}

void MainWindow::updateTypingIndicator() {
    if (typingUsers_.isEmpty()) {
        if (typingIndicatorLabel_) {
            typingIndicatorLabel_->hide();
            typingAnimationTimer_->stop();
        }
        statusBar()->showMessage("🟢 Connected", 0);
        return;
    }
    
    // Show typing indicator label
    if (typingIndicatorLabel_) {
        typingIndicatorLabel_->show();
        if (!typingAnimationTimer_->isActive()) {
            typingAnimationDots_ = 0;
            typingAnimationTimer_->start();
        }
        updateTypingAnimation();
    }
    
    // Also update status bar
    QString typingText;
    if (typingUsers_.size() == 1) {
        typingText = QString("✍️ %1 is typing...").arg(typingUsers_.first());
    } else {
        typingText = QString("✍️ %1 are typing...").arg(typingUsers_.join(", "));
    }
    
    statusBar()->showMessage(typingText, 0);
}

void MainWindow::handleUserStatusEvent(const Event& event) {
    try {
        json payload = json::parse(event.payload);
        std::string userId = payload.value("userId", "");
        
        if (event.type == EventType::USER_ONLINE) {
            onlineUsers_.insert(QString::fromStdString(userId));
        } else if (event.type == EventType::USER_OFFLINE) {
            onlineUsers_.remove(QString::fromStdString(userId));
        }
        
        // Update chat list to show online status
        loadChats();
    } catch (...) {
        // Ignore errors
    }
}

void MainWindow::handleMessageEdited(const Event& event) {
    try {
        json payload = json::parse(event.payload);
        std::string chatId = payload.value("chatId", "");
        std::string messageId = payload.value("messageId", "");
        std::string newText = payload.value("newText", "");
        
        if (chatId == currentChatId_) {
            // Reload messages to show edited version
            loadMessages(currentChatId_);
        }
    } catch (...) {
        // Ignore errors
    }
}

void MainWindow::handleMessageDeleted(const Event& event) {
    try {
        json payload = json::parse(event.payload);
        std::string chatId = payload.value("chatId", "");
        std::string messageId = payload.value("messageId", "");
        
        if (chatId == currentChatId_) {
            // Reload messages to remove deleted message
            loadMessages(currentChatId_);
        }
    } catch (...) {
        // Ignore errors
    }
}

void MainWindow::setupReconnection() {
    reconnectTimer_ = new QTimer(this);
    reconnectTimer_->setInterval(5000); // Try to reconnect every 5 seconds
    connect(reconnectTimer_, &QTimer::timeout, this, &MainWindow::onReconnectTimer);
    isReconnecting_ = false;
    
    // Monitor connection status
    QTimer* connectionCheckTimer = new QTimer(this);
    connectionCheckTimer->setInterval(1000); // Check every second
    connect(connectionCheckTimer, &QTimer::timeout, [this]() {
        if (!client_->isConnected() && !isReconnecting_) {
            statusBar()->showMessage("🔴 Disconnected - Reconnecting...", 0);
            isReconnecting_ = true;
            reconnectTimer_->start();
        } else if (client_->isConnected() && isReconnecting_) {
            statusBar()->showMessage("🟢 Connected", 0);
            isReconnecting_ = false;
            reconnectTimer_->stop();
            loadChats(); // Reload data after reconnection
        }
    });
    connectionCheckTimer->start();
}

void MainWindow::onReconnectTimer() {
    if (!client_->isConnected()) {
        try {
            if (client_->connect()) {
                // Re-authenticate - in real app, store credentials securely
                statusBar()->showMessage("🟢 Reconnected - Please login again", 0);
            }
        } catch (...) {
            // Connection failed, will retry
        }
    }
}

void MainWindow::showChatSettings() {
    if (currentChatId_.empty()) {
        QMessageBox::information(this, "Chat Settings", "Please select a chat first.");
        return;
    }
    
    // Find current chat
    Chat* currentChat = nullptr;
    for (auto& chat : availableChats_) {
        if (chat.id == currentChatId_) {
            currentChat = &chat;
            break;
        }
    }
    
    if (!currentChat) return;
    
    QString info = QString("<h3>Chat Information</h3>");
    info += QString("<p><b>Type:</b> %1</p>").arg(currentChat->type == ChatType::DIRECT ? "Direct" : "Group");
    if (!currentChat->name.empty()) {
        info += QString("<p><b>Name:</b> %1</p>").arg(QString::fromStdString(currentChat->name));
    }
    info += QString("<p><b>Participants:</b> %1</p>").arg(currentChat->participants.size());
    info += "<ul>";
    for (const auto& p : currentChat->participants) {
        QString status = onlineUsers_.contains(QString::fromStdString(p.id)) ? "🟢 Online" : "⚫ Offline";
        info += QString("<li>%1 - %2</li>").arg(QString::fromStdString(p.name), status);
    }
    info += "</ul>";
    
    QMessageBox::information(this, "Chat Settings", info);
}

void MainWindow::addParticipantToGroup() {
    if (currentChatId_.empty()) {
        QMessageBox::information(this, "Add Participant", "Please select a chat first.");
        return;
    }
    
    // Find current chat
    Chat* currentChat = nullptr;
    for (auto& chat : availableChats_) {
        if (chat.id == currentChatId_) {
            currentChat = &chat;
            break;
        }
    }
    
    if (!currentChat || currentChat->type != ChatType::GROUP) {
        QMessageBox::information(this, "Add Participant", "Can only add participants to group chats.");
        return;
    }
    
    auto allUsers = client_->getAllUsers(true);
    if (allUsers.empty()) {
        QMessageBox::information(this, "Add Participant", "No users available.");
        return;
    }
    
    // Filter out existing participants
    QStringList items;
    for (const auto& u : allUsers) {
        bool isParticipant = false;
        for (const auto& p : currentChat->participants) {
            if (p.id == u.id) {
                isParticipant = true;
                break;
            }
        }
        if (!isParticipant) {
            QString name = QString::fromStdString(u.name);
            QString status = onlineUsers_.contains(QString::fromStdString(u.id)) ? "🟢" : "⚫";
            items << QString("%1 %2").arg(status, name);
        }
    }
    
    if (items.isEmpty()) {
        QMessageBox::information(this, "Add Participant", "All users are already participants.");
        return;
    }
    
    bool ok;
    QString item = QInputDialog::getItem(this, "Add Participant", "Select user to add:", items, 0, false, &ok);
    if (ok && !item.isEmpty()) {
        QString selectedName = item;
            selectedName.remove(QRegularExpression("[🟢⚫]\\s*"));
        
        auto it = std::find_if(allUsers.begin(), allUsers.end(), [&](const User& u) {
            return u.name == selectedName.toStdString();
        });
        
        if (it != allUsers.end()) {
            try {
                client_->addChatParticipant(currentChatId_, it->id);
                loadChats();
                loadMessages(currentChatId_);
                QMessageBox::information(this, "Success", QString("Added %1 to the chat.").arg(selectedName));
            } catch (const std::exception& e) {
                QMessageBox::critical(this, "Error", QString("Failed to add participant: %1").arg(e.what()));
            }
        }
    }
}

void MainWindow::removeParticipantFromGroup() {
    if (currentChatId_.empty()) {
        QMessageBox::information(this, "Remove Participant", "Please select a chat first.");
        return;
    }
    
    // Find current chat
    Chat* currentChat = nullptr;
    for (auto& chat : availableChats_) {
        if (chat.id == currentChatId_) {
            currentChat = &chat;
            break;
        }
    }
    
    if (!currentChat || currentChat->type != ChatType::GROUP) {
        QMessageBox::information(this, "Remove Participant", "Can only remove participants from group chats.");
        return;
    }
    
    if (currentChat->participants.size() <= 1) {
        QMessageBox::information(this, "Remove Participant", "Cannot remove the last participant.");
        return;
    }
    
    QStringList items;
    for (const auto& p : currentChat->participants) {
        if (p.id != client_->getCurrentUser().id) {
            QString name = QString::fromStdString(p.name);
            QString status = onlineUsers_.contains(QString::fromStdString(p.id)) ? "🟢" : "⚫";
            items << QString("%1 %2").arg(status, name);
        }
    }
    
    if (items.isEmpty()) {
        QMessageBox::information(this, "Remove Participant", "No other participants to remove.");
        return;
    }
    
    bool ok;
    QString item = QInputDialog::getItem(this, "Remove Participant", "Select user to remove:", items, 0, false, &ok);
    if (ok && !item.isEmpty()) {
        QString selectedName = item;
        selectedName.remove(QRegularExpression("[🟢⚫]\\s*"));
        
        std::string userIdToRemove;
        for (const auto& p : currentChat->participants) {
            if (p.name == selectedName.toStdString()) {
                userIdToRemove = p.id;
                break;
            }
        }
        
        if (!userIdToRemove.empty()) {
            try {
                client_->removeChatParticipant(currentChatId_, userIdToRemove);
                loadChats();
                loadMessages(currentChatId_);
                QMessageBox::information(this, "Success", QString("Removed %1 from the chat.").arg(selectedName));
            } catch (const std::exception& e) {
                QMessageBox::critical(this, "Error", QString("Failed to remove participant: %1").arg(e.what()));
            }
        }
    }
}

void MainWindow::onUserSearch(const QString& query)
{
    QString searchText = query.trimmed();
    
    if (searchText.isEmpty()) {
        // Show/hide create group button
        createGroupButton_->hide();
        
        // Reload chats to show all
        loadChats();
        return;
    }
    
    // Show create group button when searching
    createGroupButton_->show();
    
    // Search in chats first
    bool foundInChats = false;
    for (int i = 0; i < ui->chatListWidget->count(); ++i) {
        QListWidgetItem* item = ui->chatListWidget->item(i);
        QString itemType = item->data(Qt::UserRole + 1).toString();
        if (itemType == "USER") {
            // Skip user items when searching in chats
            continue;
        }
        bool matches = item->text().contains(searchText, Qt::CaseInsensitive);
        item->setHidden(!matches);
        if (matches) foundInChats = true;
    }
    
    // If no matches in chats, search users and show them
    if (!foundInChats) {
        try {
            std::vector<User> users = client_->searchUsers(searchText.toStdString());
            
            // Store current chat list state
            std::vector<QListWidgetItem*> chatItems;
            for (int i = 0; i < ui->chatListWidget->count(); ++i) {
                QListWidgetItem* item = ui->chatListWidget->item(i);
                QString itemType = item->data(Qt::UserRole + 1).toString();
                if (itemType != "USER") {
                    chatItems.push_back(item);
                }
            }
            
            // Hide chat items
            for (QListWidgetItem* item : chatItems) {
                item->setHidden(true);
            }
            
            // Add user results
            for (const auto& user : users) {
                QString name = QString::fromStdString(user.name);
                QString status = onlineUsers_.contains(QString::fromStdString(user.id)) ? "🟢" : "⚫";
                QListWidgetItem* item = new QListWidgetItem(QString("%1 %2").arg(status, name));
                item->setData(Qt::UserRole, QString::fromStdString(user.id));
                item->setData(Qt::UserRole + 1, "USER"); // Mark as user, not chat
                ui->chatListWidget->addItem(item);
            }
            
            // Handle double-click on user items (static connection, checked at runtime)
            // We'll handle this in on_chatListWidget_currentItemChanged instead
        } catch (const std::exception& e) {
            qWarning() << "[MainWindow] Error searching users:" << e.what();
        }
    }
}

void MainWindow::onCreateGroupChat()
{
    onCreateChat(); // Reuse existing dialog, but pre-select group option
    // TODO: Modify onCreateChat to accept a parameter for default type
}

void MainWindow::openProfileWindow()
{
    if (!profileWindow_) {
        profileWindow_ = new ProfileWindow(client_, this);
        connect(profileWindow_, &ProfileWindow::userNameChanged, this, [this](const QString& newName) {
            setWindowTitle(QString("Chat - %1").arg(newName));
            loadChats(); // Refresh to show new name
        });
    }
    profileWindow_->show();
    profileWindow_->raise();
    profileWindow_->activateWindow();
}

void MainWindow::openSettingsWindow()
{
    if (!settingsWindow_) {
        settingsWindow_ = new SettingsWindow(client_, this);
        connect(settingsWindow_, &SettingsWindow::themeChanged, this, &MainWindow::applyGlobalTheme);
    }
    settingsWindow_->show();
    settingsWindow_->raise();
    settingsWindow_->activateWindow();
}

void MainWindow::applyGlobalTheme(bool isDark)
{
    isDarkTheme_ = isDark;
    
    // Apply theme to main window
    QString bgColor = isDark ? "#121212" : "#FFFFFF";
    QString surfaceColor = isDark ? "#1A1A1A" : "#F5F5F5";
    QString textPrimary = isDark ? "#E0E0E0" : "#121212";
    QString textSecondary = isDark ? "#9E9E9E" : "#6E6E6E";
    QString borderColor = isDark ? "#2C2C2C" : "#E0E0E0";
    
    // Update main window stylesheet
    setStyleSheet(QString(
        "QMainWindow {"
        "background-color: %1;"
        "}"
        "QMenuBar {"
        "background-color: %2;"
        "color: %3;"
        "border-bottom: 1px solid %4;"
        "}"
    ).arg(bgColor, surfaceColor, textPrimary, borderColor));
    
    // Update message browser
    ui->messageBrowser->setStyleSheet(QString(
        "QTextBrowser {"
        "background-color: %1;"
        "color: %3;"
        "border: none;"
        "}"
    ).arg(bgColor, textPrimary));
    
    // Update contact list
    ui->chatListWidget->setStyleSheet(QString(
        "QListWidget {"
        "background-color: %2;"
        "color: %3;"
        "border-right: 1px solid %4;"
        "}"
    ).arg(bgColor, surfaceColor, textPrimary, borderColor));
    
    // Update message input container
    if (messageInputContainer_) {
        messageInputContainer_->setStyleSheet(QString(
            "QWidget {"
            "background-color: %2;"
            "border-top: 1px solid %4;"
            "}"
        ).arg(bgColor, surfaceColor, textPrimary, borderColor));
    }
    
    // Update message input field
    if (messageInputEdit_) {
        messageInputEdit_->setStyleSheet(QString(
            "QTextEdit {"
            "background-color: %5;"
            "color: %3;"
            "border: 1px solid %4;"
            "border-radius: 24px;"
            "padding: 12px 16px;"
            "}"
            "QTextEdit:focus {"
            "border: 1px solid #6366F1;"
            "}"
        ).arg(bgColor, surfaceColor, textPrimary, borderColor, isDark ? "#252525" : "#E8E8E8"));
    }
    
    // Reload messages to apply new theme
    if (!currentChatId_.empty()) {
        loadMessages(currentChatId_);
    }
}
