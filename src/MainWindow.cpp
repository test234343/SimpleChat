// Define _USE_MATH_DEFINES before cmath for M_PI on Windows
#define _USE_MATH_DEFINES
#include <cmath>

#include "MainWindow.h"
#include "ui_MainWindow.h"
#include "ContactItemDelegate.h"
#include "ProfileWindow.h"
#include "SettingsWindow.h"
#include "ThemeManager.h"
#include "StyleEngine.h"
#include "MessageAnimation.h"
#include "TypingIndicator.h"
#include "ToastManager.h"
#include "GlassWidget.h"
#include "VoiceRecorder.h"
#include "VoicePlayer.h"
#include "HttpClient.h"
#include "AudioCache.h"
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
#include <QDir>
#include <QSequentialAnimationGroup>
#include <QKeyEvent>
#include <QFileDialog>
#include <QGridLayout>
#include <QFrame>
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
      , titleBar_(nullptr)
      , titleLabel_(nullptr)
      , menuTriggerBtn_(nullptr)
      , floatingMenu_(nullptr)
      , menuNewChatBtn_(nullptr)
      , menuGroupBtn_(nullptr)
      , menuProfileBtn_(nullptr)
      , menuSettingsBtn_(nullptr)
      , menuAboutBtn_(nullptr)
      , isMenuExpanded_(false)
      , menuExpandedHeight_(0)
      , floatingHub_(nullptr)
      , hubNewChatBtn_(nullptr)
      , hubGroupBtn_(nullptr)
      , hubProfileBtn_(nullptr)
      , hubSettingsBtn_(nullptr)
      , hubAboutBtn_(nullptr)
      , jumpToLatestButton_(nullptr)
      , typingIndicator_(nullptr)
      , typingIndicatorLabel_(nullptr)
      , typingAnimationTimer_(nullptr)
      , typingAnimationDots_(0)
      , isScrolledToBottom_(true)
      , messageListWidget_(nullptr)
      , messageDelegate_(nullptr)
      , messageModel_(nullptr)
      , lastDisplayedSenderId_()
      , lastDisplayedTimestamp_(0) {
    ui->setupUi(this);

    // Initialize theme from ThemeManager (Requirement 1.1, 1.4)
    isDarkTheme_ = (ThemeManager::instance()->currentTheme() == ThemeManager::Dark);

    // Connect ThemeManager signal to apply theme changes (Requirement 1.3)
    connect(ThemeManager::instance(), &ThemeManager::themeChanged, this, [this](ThemeManager::Theme theme) {
        applyGlobalTheme(theme == ThemeManager::Dark);
    });

    // Apply initial theme using StyleEngine
    applyDiscordDarkTheme();

    // Настройка современной панели контактов
    setupContactListPanel();

    // Настройка современной области ввода сообщений
    setupMessageInputArea();

    // Настройка области отображения сообщений
    setupMessageDisplayArea();

    // Setup message list widget with custom delegate (Requirements MS9.4, MS10.1-MS10.7)
    setupMessageListWidget();

    // Улучшенный заголовок окна
    setWindowTitle(QString("SimpleChat - %1").arg(QString::fromStdString(client_->getCurrentUser().name)));

    // Настройка размера окна
    resize(1000, 700);
    setMinimumSize(800, 500);

    // Скрываем стандартное меню - используем floating hub вместо него
    menuBar()->hide();

    // Создаем floating action hub (всплывающий хаб с кнопками)
    setupFloatingActionHub();

    // Скрываем статус бар - информация о подключении будет в другом месте
    statusBar()->hide();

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

    // Initialize real voice recorder
    voiceRecorder_ = new VoiceRecorder(this);
    connect(voiceRecorder_, &VoiceRecorder::recordingChanged, this, [this](bool recording) {
        isRecordingVoice_ = recording;
        qDebug() << "[MainWindow] Voice recording state changed:" << recording;
    });
    connect(voiceRecorder_, &VoiceRecorder::durationChanged, this, [this](int seconds) {
        voiceRecordDuration_ = seconds;
        int mins = seconds / 60;
        int secs = seconds % 60;
        if (messageInputEdit_) {
            messageInputEdit_->setPlaceholderText(QString("Recording... %1:%2")
                .arg(mins, 2, 10, QChar('0'))
                .arg(secs, 2, 10, QChar('0')));
        }
    });
    connect(voiceRecorder_, &VoiceRecorder::recordingFinished, this, [this](const QString &filePath, int durationSecs) {
        qDebug() << "[MainWindow] Voice recording finished:" << filePath << "duration:" << durationSecs;

        // Show "Sending..." status while uploading (Telegram-style)
        if (messageInputEdit_) {
            messageInputEdit_->setPlaceholderText("Sending voice message...");
            // Keep input disabled during upload
        }

        // Auto-send without confirmation (Telegram-style behavior)
        if (durationSecs > 0) {
            sendVoiceMessage();
        } else {
            // Too short recording - restore UI
            if (messageInputEdit_) {
                messageInputEdit_->setPlaceholderText("Write a message...");
                messageInputEdit_->setEnabled(true);
            }
            restoreVoiceButtonIcon();
            voiceRecorder_->cancelRecording();
        }
    });
    connect(voiceRecorder_, &VoiceRecorder::errorOccurred, this, [this](const QString &error) {
        qWarning() << "[MainWindow] Voice recording error:" << error;
        ToastManager::instance()->showToast(QString("Recording error: %1").arg(error), ToastType::Error, QString(),
                                            this);

        // Restore UI
        if (messageInputEdit_) {
            messageInputEdit_->setPlaceholderText("Write a message...");
            messageInputEdit_->setEnabled(true);
        }
        restoreVoiceButtonIcon();
    });

    // Initialize voice player (hidden by default, shown when playing)
    voicePlayer_ = new VoicePlayer(this);
    voicePlayer_->setDarkTheme(isDarkTheme_);
    voicePlayer_->hide();
    connect(voicePlayer_, &VoicePlayer::finished, this, [this]() {
        voicePlayer_->hide();
        // Also handle inline playback finish
        onVoicePlayerFinished();
    });
    
    // Auto-play when loading completes (for inline playback)
    connect(voicePlayer_, &VoicePlayer::loadingComplete, this, [this]() {
        if (currentPlayingVoiceIndex_.isValid()) {
            voicePlayer_->play();
        }
    });

    // Initialize HTTP client for audio upload/download
    // Use the same host as WebSocket but with HTTP port (typically 8081)
    QString httpBaseUrl = QString("http://%1:8081").arg(
        QString::fromStdString(client_->getCurrentUser().id.empty() ? "localhost" : "localhost"));
    httpClient_ = new HttpClient(httpBaseUrl, this);
    
    // Set auth token for HTTP API (use userId as simple token)
    QString userId = QString::fromStdString(client_->getCurrentUser().id);
    if (!userId.isEmpty()) {
        httpClient_->setAuthToken(userId);
        qDebug() << "[MainWindow] HTTP auth token set for user:" << userId;
    }
    
    pendingVoiceDuration_ = 0;
    failedUploadPath_.clear();
    hasFailedUpload_ = false;

    // Connect HttpClient signals
    connect(httpClient_, &HttpClient::uploadComplete, this, &MainWindow::onVoiceUploadComplete);
    connect(httpClient_, &HttpClient::uploadFailed, this, &MainWindow::onVoiceUploadFailed);
    connect(httpClient_, &HttpClient::uploadProgress, this, &MainWindow::onVoiceUploadProgress);

    // Connect ToastManager action signal for retry functionality (Requirements 8.1, 8.2)
    connect(ToastManager::instance(), &ToastManager::toastActionClicked, this, [this](ToastType type) {
        if (type == ToastType::Error && hasFailedUpload_) {
            retryFailedVoiceUpload();
        }
    });

    // Set HttpClient for VoicePlayer
    voicePlayer_->setHttpClient(httpClient_);

    // Setup reconnection
    setupReconnection();

    // Subscribe to additional events
    // IMPORTANT: These callbacks are called from io_context thread, so we must use
    // QMetaObject::invokeMethod to safely update UI from the main thread
    client_->subscribe([this](const Event &event) {
        if (event.type == EventType::TYPING) {
            // Copy event data for thread-safe access
            std::string payload = event.payload;
            QMetaObject::invokeMethod(this, [this, payload]() {
                Event e;
                e.type = EventType::TYPING;
                e.payload = payload;
                handleTypingEvent(e);
            }, Qt::QueuedConnection);
        } else if (event.type == EventType::USER_ONLINE || event.type == EventType::USER_OFFLINE) {
            EventType type = event.type;
            std::string payload = event.payload;
            QMetaObject::invokeMethod(this, [this, type, payload]() {
                Event e;
                e.type = type;
                e.payload = payload;
                handleUserStatusEvent(e);
            }, Qt::QueuedConnection);
        } else if (event.type == EventType::MESSAGE_EDITED) {
            std::string payload = event.payload;
            QMetaObject::invokeMethod(this, [this, payload]() {
                Event e;
                e.type = EventType::MESSAGE_EDITED;
                e.payload = payload;
                handleMessageEdited(e);
            }, Qt::QueuedConnection);
        } else if (event.type == EventType::MESSAGE_DELETED) {
            std::string payload = event.payload;
            QMetaObject::invokeMethod(this, [this, payload]() {
                Event e;
                e.type = EventType::MESSAGE_DELETED;
                e.payload = payload;
                handleMessageDeleted(e);
            }, Qt::QueuedConnection);
        }
    });

    loadChats();

    client_->subscribe([this](const Event &event) {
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

                    // Check for voice message metadata
                    QString voiceFileId;
                    QString voiceMimeType;
                    int voiceDuration = 0;

                    if (payload.contains("voiceData") && !payload["voiceData"].is_null()) {
                        auto voiceData = payload["voiceData"];
                        voiceFileId = QString::fromStdString(voiceData.value("fileId", ""));
                        voiceMimeType = QString::fromStdString(voiceData.value("mimeType", "audio/wav"));
                        voiceDuration = voiceData.value("durationSecs", 0);

                        // Create display text for voice message
                        int mins = voiceDuration / 60;
                        int secs = voiceDuration % 60;
                        text = QString("🎤 Voice message (%1:%2)")
                                .arg(mins, 2, 10, QChar('0'))
                                .arg(secs, 2, 10, QChar('0'));

                        qDebug() << "[MainWindow] Voice message received, fileId:" << voiceFileId << "duration:" <<
                                voiceDuration;
                        
                        // Skip own voice messages - they are already added via optimistic update
                        // This prevents duplicate voice messages when sending
                        std::string currentUserId = client_->getCurrentUser().id;
                        if (payload.value("senderId", "") == currentUserId) {
                            qDebug() << "[MainWindow] Skipping own voice message (already added via optimistic update)";
                            return;
                        }
                    }

                    qDebug() << "[MainWindow] Calling onNewMessage for current chat";

                    // For voice messages, we need to pass additional data
                    // Use a lambda to capture voice metadata
                    QMetaObject::invokeMethod(
                        this, [this, senderId, senderName, text, timestamp, voiceFileId, voiceMimeType, voiceDuration
                        ]() {
                            onNewMessageWithVoice(senderId, senderName, text, timestamp, voiceFileId, voiceMimeType,
                                                  voiceDuration);
                        }, Qt::QueuedConnection);
                } else {
                    qDebug() << "[MainWindow] Message is for different chat, not displaying";
                }
            } catch (const std::exception &e) {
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

MainWindow::~MainWindow() {
    delete ui;
}

void MainWindow::applyDiscordDarkTheme() {
    // Apply Telegram-style theme
    bool isDark = isDarkTheme_;

    // Get colors from StyleEngine (Telegram palette)
    QString primaryBg = StyleEngine::primaryBackground(isDark);
    QString secondaryBg = StyleEngine::secondaryBackground(isDark);
    QString surfaceColor = StyleEngine::surfaceColor(isDark);
    QString borderColor = StyleEngine::borderColor(isDark);
    QString textPrimary = StyleEngine::primaryText(isDark);
    QString textSecondary = StyleEngine::secondaryText(isDark);
    QString hoverColor = StyleEngine::hoverColor(isDark);
    QString selectedColor = StyleEngine::selectedColor(isDark);

    // Main window - Telegram style (clean, minimal)
    // Apply glassmorphism style to QMenu (Requirements CM1.1-CM1.9)
    QString contextMenuStyle = StyleEngine::contextMenuStyle(isDark);
    QString contextMenuItemStyle = StyleEngine::contextMenuItemStyle(isDark);

    setStyleSheet(QString(
                      "QMainWindow { background-color: %1; }"
                      "QMenuBar {"
                      "  background-color: %2;"
                      "  color: %3;"
                      "  border: none;"
                      "  padding: 4px 8px;"
                      "  font-size: %4px;"
                      "  font-family: %5;"
                      "}"
                      "QMenuBar::item {"
                      "  background-color: transparent;"
                      "  padding: 6px 12px;"
                      "  border-radius: 4px;"
                      "}"
                      "QMenuBar::item:hover { background-color: %6; }"
                      "QMenuBar::item:selected { background-color: %7; color: #FFFFFF; }"
                      "QStatusBar {"
                      "  background-color: %2;"
                      "  color: %8;"
                      "  border: none;"
                      "  font-size: %9px;"
                      "}"
                  ).arg(primaryBg, secondaryBg, textPrimary)
                  .arg(Typography::FONT_SIZE_BASE)
                  .arg(Typography::FONT_FAMILY)
                  .arg(hoverColor, ThemePalette::ACCENT_PRIMARY, textSecondary)
                  .arg(Typography::FONT_SIZE_SM)
                  + contextMenuStyle + contextMenuItemStyle);

    // Setup custom delegate for contact list
    contactDelegate_ = new ContactItemDelegate(this);
    contactDelegate_->setIsDarkTheme(isDark);
    ui->chatListWidget->setItemDelegate(contactDelegate_);
    ui->chatListWidget->setIconSize(QSize(52, 52));

    // Chat list - Telegram style (no borders on items, clean hover)
    ui->chatListWidget->setStyleSheet(QString(
        "QListWidget {"
        "  background-color: %1;"
        "  border: none;"
        "  outline: none;"
        "  padding: 0px;"
        "}"
        "QListWidget::item {"
        "  background-color: transparent;"
        "  padding: 0px;"
        "  border: none;"
        "  min-height: 62px;"
        "}"
        "QListWidget::item:hover { background-color: %2; }"
        "QListWidget::item:selected { background-color: %3; }"
        + StyleEngine::scrollBarStyle(isDark)
    ).arg(secondaryBg, hoverColor, selectedColor));

    // Message area - Telegram style (clean background)
    ui->messageBrowser->setStyleSheet(QString(
            "QTextBrowser {"
            "  background-color: %1;"
            "  color: %2;"
            "  border: none;"
            "  padding: 12px;"
            "  font-family: %3;"
            "  font-size: %4px;"
            "  selection-background-color: %5;"
            "}"
            + StyleEngine::scrollBarStyle(isDark)
        ).arg(primaryBg, textPrimary, Typography::FONT_FAMILY)
        .arg(Typography::FONT_SIZE_BASE)
        .arg(ThemePalette::ACCENT_PRIMARY));

    // HTML stylesheet for message bubbles
    QString outgoingBg = StyleEngine::outgoingMessageColor(isDark);
    QString incomingBg = StyleEngine::incomingMessageColor(isDark);
    ui->messageBrowser->document()->setDefaultStyleSheet(QString(
        "body { margin: 0; padding: 0; background-color: %1; color: %2; "
        "       font-family: %3; font-size: %4px; }"
    ).arg(primaryBg, textPrimary, Typography::FONT_FAMILY).arg(Typography::FONT_SIZE_BASE));

    // Message input - Telegram style (rounded, clean)
    ui->messageEdit->setStyleSheet(QString(
            "QLineEdit {"
            "  background-color: %1;"
            "  color: %2;"
            "  border: none;"
            "  border-radius: 18px;"
            "  padding: 10px 14px;"
            "  font-size: %3px;"
            "  font-family: %4;"
            "}"
            "QLineEdit:focus { background-color: %1; }"
            "QLineEdit::placeholder { color: %5; }"
        ).arg(surfaceColor, textPrimary)
        .arg(Typography::FONT_SIZE_BASE)
        .arg(Typography::FONT_FAMILY)
        .arg(textSecondary));

    // Send button - Telegram blue circle
    ui->sendButton->setStyleSheet(QString(
            "QPushButton {"
            "  background-color: %1;"
            "  color: #FFFFFF;"
            "  border: none;"
            "  border-radius: 20px;"
            "  padding: 10px 20px;"
            "  font-weight: 500;"
            "  font-size: %2px;"
            "}"
            "QPushButton:hover { background-color: %3; }"
            "QPushButton:pressed { background-color: %4; }"
            "QPushButton:disabled { background-color: %5; color: %6; }"
        ).arg(ThemePalette::ACCENT_PRIMARY)
        .arg(Typography::FONT_SIZE_BASE)
        .arg(ThemePalette::ACCENT_HOVER, ThemePalette::ACCENT_PRESSED)
        .arg(borderColor, textSecondary));
}

void MainWindow::setupFloatingActionHub() {
    // Создаем верхнюю панель с названием (floating)
    setupTitleBar();

    // Создаем всплывающее меню с кнопками
    setupFloatingMenu();
}

void MainWindow::setupTitleBar() {
    // Title bar как floating widget сверху окна
    titleBar_ = new QWidget(this);
    titleBar_->setObjectName("titleBar");
    titleBar_->setFixedHeight(48);

    QString primaryBg = StyleEngine::primaryBackground(isDarkTheme_);
    QString borderColor = StyleEngine::borderColor(isDarkTheme_);

    // Убираем нижнюю границу для плавного перехода
    titleBar_->setStyleSheet(QString(
        "QWidget#titleBar {"
        "background-color: %1;"
        "border: none;"
        "}"
    ).arg(primaryBg));

    QHBoxLayout *titleLayout = new QHBoxLayout(titleBar_);
    titleLayout->setContentsMargins(16, 0, 16, 0);
    titleLayout->setSpacing(10);

    // Иконка приложения - стилизованный чат-пузырь
    QLabel *iconLabel = new QLabel(titleBar_);
    iconLabel->setFixedSize(32, 32);
    QPixmap iconPixmap(32, 32);
    iconPixmap.fill(Qt::transparent);
    QPainter iconPainter(&iconPixmap);
    iconPainter.setRenderHint(QPainter::Antialiasing);

    // Рисуем градиентный чат-пузырь
    QLinearGradient gradient(0, 0, 32, 32);
    gradient.setColorAt(0, QColor(ThemePalette::ACCENT_PRIMARY));
    gradient.setColorAt(1, QColor(ThemePalette::ACCENT_LIGHT));
    iconPainter.setBrush(gradient);
    iconPainter.setPen(Qt::NoPen);

    // Основной пузырь
    QPainterPath bubblePath;
    bubblePath.addRoundedRect(2, 2, 26, 22, 8, 8);
    // Хвостик пузыря
    bubblePath.moveTo(6, 22);
    bubblePath.lineTo(2, 30);
    bubblePath.lineTo(14, 22);
    iconPainter.drawPath(bubblePath);

    // Три точки внутри пузыря
    iconPainter.setBrush(Qt::white);
    iconPainter.drawEllipse(8, 10, 4, 4);
    iconPainter.drawEllipse(14, 10, 4, 4);
    iconPainter.drawEllipse(20, 10, 4, 4);

    iconLabel->setPixmap(iconPixmap);

    titleLabel_ = new QLabel("SimpleChat", titleBar_);
    titleLabel_->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);

    // Красивый заголовок с градиентным эффектом через CSS
    QString titleStyle = QString(
        "QLabel {"
        "font-size: %1px;"
        "font-weight: 700;"
        "color: %2;"
        "font-family: %3;"
        "background-color: transparent;"
        "border: none;"
        "letter-spacing: 0.5px;"
        "}"
    ).arg(Typography::FONT_SIZE_TITLE).arg(ThemePalette::ACCENT_PRIMARY).arg(Typography::FONT_FAMILY);
    titleLabel_->setStyleSheet(titleStyle);

    titleLayout->addWidget(iconLabel);
    titleLayout->addWidget(titleLabel_);
    titleLayout->addStretch();

    // Позиционируем title bar сверху
    titleBar_->setGeometry(0, 0, width(), 48);
    titleBar_->raise();
    titleBar_->show();

    // Добавляем отступ сверху для central widget чтобы title bar не перекрывал контент
    ui->centralwidget->setContentsMargins(0, 48, 0, 0);
}

void MainWindow::setupFloatingMenu() {
    isMenuExpanded_ = false;

    // Theme-aware colors for floating menu (Requirements L6.1-L6.4)
    // Light theme: white background with gray border, accent icons
    // Dark theme: dark semi-transparent background with accent border, white icons
    QString triggerBgColor = isDarkTheme_ ? "#0a0f14" : "#FFFFFF";
    QString triggerBorderColor = isDarkTheme_ ? "transparent" : ThemePalette::LIGHT_BORDER;
    QString menuBgColor = isDarkTheme_ ? "rgba(14, 22, 33, 0.95)" : "#FFFFFF";
    QString menuBorderColor = isDarkTheme_ ? "rgba(42, 171, 238, 0.4)" : ThemePalette::LIGHT_BORDER;
    QString menuBtnBgColor = isDarkTheme_ ? "rgba(43, 82, 120, 0.6)" : "transparent";
    QString menuBtnHoverColor = isDarkTheme_ ? "rgba(43, 82, 120, 0.9)" : "rgba(42, 171, 238, 0.15)";
    QString menuBtnPressedColor = isDarkTheme_ ? "rgba(42, 171, 238, 0.7)" : "rgba(42, 171, 238, 0.25)";
    QColor iconColor = isDarkTheme_ ? QColor("#FFFFFF") : QColor(ThemePalette::ACCENT_PRIMARY);

    // Кнопка-триггер - квадратная с закругленными углами
    menuTriggerBtn_ = new QWidget(this);
    menuTriggerBtn_->setObjectName("menuTrigger");
    menuTriggerBtn_->setFixedSize(44, 44);
    menuTriggerBtn_->setCursor(Qt::PointingHandCursor);

    // Theme-aware trigger button style (Requirement L6.3)
    menuTriggerBtn_->setStyleSheet(QString(
        "QWidget#menuTrigger {"
        "background-color: %1;"
        "border-radius: 8px;"
        "border: 1px solid %2;"
        "}"
    ).arg(triggerBgColor, triggerBorderColor));

    // Стрелочка на кнопке - по центру
    QLabel *arrowLabel = new QLabel(menuTriggerBtn_);
    arrowLabel->setFixedSize(44, 44);
    arrowLabel->setAlignment(Qt::AlignCenter);

    // Иконка стрелки влево (шеврон) - theme-aware color (Requirement L6.3)
    QPixmap arrowIcon(24, 24);
    arrowIcon.fill(Qt::transparent);
    QPainter arrowPainter(&arrowIcon);
    arrowPainter.setRenderHint(QPainter::Antialiasing);
    arrowPainter.setPen(QPen(iconColor, 2.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    arrowPainter.drawLine(15, 4, 8, 12);
    arrowPainter.drawLine(8, 12, 15, 20);
    arrowLabel->setPixmap(arrowIcon);

    // Обработка клика
    QPushButton *triggerClickArea = new QPushButton(menuTriggerBtn_);
    triggerClickArea->setFixedSize(44, 44);
    triggerClickArea->setStyleSheet("QPushButton { background: transparent; border: none; }");
    triggerClickArea->setCursor(Qt::PointingHandCursor);
    connect(triggerClickArea, &QPushButton::clicked, this, &MainWindow::toggleFloatingMenu);

    // Всплывающее меню - вертикальное с закругленным фоном и рамкой
    // Using GlassWidget for real glassmorphism blur effect (Requirements VE1.1-VE1.2)
    GlassWidget *glassMenu = new GlassWidget(this);
    glassMenu->setObjectName("floatingMenu");
    glassMenu->setFixedWidth(64);
    glassMenu->hide();

    // Configure glassmorphism effect
    glassMenu->setBlurEnabled(true); // Can be disabled for performance
    glassMenu->setBlurRadius(15);
    glassMenu->setBorderRadius(32);

    // Theme-aware colors for glassmorphism
    if (isDarkTheme_) {
        glassMenu->setBackgroundColor(QColor(14, 22, 33, 230)); // Dark semi-transparent
        glassMenu->setBorderColor(QColor(42, 171, 238, 100)); // Accent border
    } else {
        glassMenu->setBackgroundColor(QColor(255, 255, 255, 240)); // Light semi-transparent
        glassMenu->setBorderColor(QColor(200, 200, 200, 150)); // Gray border
    }
    glassMenu->setBorderWidth(1);

    floatingMenu_ = glassMenu;

    // Note: Shadow effect removed - GlassWidget handles its own visual effects
    // and QGraphicsEffect conflicts with the blur implementation

    QVBoxLayout *menuLayout = new QVBoxLayout(floatingMenu_);
    menuLayout->setContentsMargins(8, 12, 8, 12);
    menuLayout->setSpacing(8);
    menuLayout->setAlignment(Qt::AlignHCenter); // Выравнивание по центру

    // Theme-aware button style (Requirements L6.3-L6.4)
    QString menuBtnStyle = QString(
        "QPushButton {"
        "background-color: %1;"
        "border: none;"
        "border-radius: 22px;"
        "}"
        "QPushButton:hover {"
        "background-color: %2;"
        "}"
        "QPushButton:pressed {"
        "background-color: %3;"
        "}"
    ).arg(menuBtnBgColor, menuBtnHoverColor, menuBtnPressedColor);

    // Кнопка New Chat (+) - теперь создаёт групповой чат
    menuNewChatBtn_ = new QPushButton(floatingMenu_);
    menuNewChatBtn_->setFixedSize(44, 44);
    menuNewChatBtn_->setToolTip("Create Group Chat");
    menuNewChatBtn_->setStyleSheet(menuBtnStyle);
    QPixmap plusIcon(32, 32);
    plusIcon.fill(Qt::transparent);
    QPainter plusPainter(&plusIcon);
    plusPainter.setRenderHint(QPainter::Antialiasing);
    plusPainter.setPen(QPen(iconColor, 2.5));
    plusPainter.drawLine(16, 6, 16, 26);
    plusPainter.drawLine(6, 16, 26, 16);
    menuNewChatBtn_->setIcon(QIcon(plusIcon));
    menuNewChatBtn_->setIconSize(QSize(28, 28));
    connect(menuNewChatBtn_, &QPushButton::clicked, this, &MainWindow::onCreateChat);

    // Кнопка Group убрана - личные чаты создаются через поиск пользователей
    menuGroupBtn_ = nullptr;

    // Кнопка Profile (человечек)
    menuProfileBtn_ = new QPushButton(floatingMenu_);
    menuProfileBtn_->setFixedSize(44, 44);
    menuProfileBtn_->setToolTip("Profile");
    menuProfileBtn_->setStyleSheet(menuBtnStyle);
    QPixmap profileIcon(32, 32);
    profileIcon.fill(Qt::transparent);
    QPainter profilePainter(&profileIcon);
    profilePainter.setRenderHint(QPainter::Antialiasing);
    profilePainter.setPen(QPen(iconColor, 2.0));
    profilePainter.setBrush(Qt::NoBrush);
    profilePainter.drawEllipse(11, 5, 10, 10);
    profilePainter.drawArc(6, 17, 20, 12, 0, 180 * 16);
    menuProfileBtn_->setIcon(QIcon(profileIcon));
    menuProfileBtn_->setIconSize(QSize(28, 28));
    connect(menuProfileBtn_, &QPushButton::clicked, this, &MainWindow::openProfileWindow);

    // Кнопка Settings (солнышко/шестеренка)
    menuSettingsBtn_ = new QPushButton(floatingMenu_);
    menuSettingsBtn_->setFixedSize(44, 44);
    menuSettingsBtn_->setToolTip("Settings");
    menuSettingsBtn_->setStyleSheet(menuBtnStyle);
    QPixmap settingsIcon(32, 32);
    settingsIcon.fill(Qt::transparent);
    QPainter settingsPainter(&settingsIcon);
    settingsPainter.setRenderHint(QPainter::Antialiasing);
    settingsPainter.setPen(QPen(iconColor, 2.0));
    settingsPainter.setBrush(Qt::NoBrush);
    // Центральный круг
    settingsPainter.drawEllipse(11, 11, 10, 10);
    // Лучи (как солнце на скриншоте)
    for (int i = 0; i < 8; i++) {
        double angle = i * 45 * M_PI / 180;
        int x1 = 16 + 8 * cos(angle);
        int y1 = 16 + 8 * sin(angle);
        int x2 = 16 + 12 * cos(angle);
        int y2 = 16 + 12 * sin(angle);
        settingsPainter.drawLine(x1, y1, x2, y2);
    }
    menuSettingsBtn_->setIcon(QIcon(settingsIcon));
    menuSettingsBtn_->setIconSize(QSize(28, 28));
    connect(menuSettingsBtn_, &QPushButton::clicked, this, &MainWindow::openSettingsWindow);

    // Кнопка About (i в круге)
    menuAboutBtn_ = new QPushButton(floatingMenu_);
    menuAboutBtn_->setFixedSize(44, 44);
    menuAboutBtn_->setToolTip("About (Long press for test messages)");
    menuAboutBtn_->setStyleSheet(menuBtnStyle);
    QPixmap aboutIcon(32, 32);
    aboutIcon.fill(Qt::transparent);
    QPainter aboutPainter(&aboutIcon);
    aboutPainter.setRenderHint(QPainter::Antialiasing);
    aboutPainter.setPen(QPen(iconColor, 2.0));
    aboutPainter.setBrush(Qt::NoBrush);
    aboutPainter.drawEllipse(6, 6, 20, 20);
    aboutPainter.setFont(QFont("Arial", 12, QFont::Bold));
    aboutPainter.drawText(QRect(6, 6, 20, 20), Qt::AlignCenter, "i");
    menuAboutBtn_->setIcon(QIcon(aboutIcon));
    menuAboutBtn_->setIconSize(QSize(28, 28));
    connect(menuAboutBtn_, &QPushButton::clicked, this, [this]() {
        // Create a dialog with About info and Test Messages button
        QDialog aboutDialog(this);
        aboutDialog.setWindowTitle("About SimpleChat");
        aboutDialog.setMinimumSize(320, 260);

        QString primaryBg = StyleEngine::primaryBackground(isDarkTheme_);
        QString textPrimary = StyleEngine::primaryText(isDarkTheme_);
        QString textSecondary = StyleEngine::secondaryText(isDarkTheme_);
        QString borderColor = StyleEngine::borderColor(isDarkTheme_);

        aboutDialog.setStyleSheet(QString(
            "QDialog { background-color: %1; }"
            "QLabel { color: %2; background: transparent; }"
            "QPushButton {"
            "  background-color: %3;"
            "  color: #FFFFFF;"
            "  border: none;"
            "  border-radius: 8px;"
            "  padding: 10px 20px;"
            "  font-weight: 500;"
            "}"
            "QPushButton:hover { background-color: %4; }"
            "QPushButton#secondaryBtn {"
            "  background-color: transparent;"
            "  color: %3;"
            "  border: 1px solid %5;"
            "}"
            "QPushButton#secondaryBtn:hover { background-color: rgba(42, 171, 238, 0.1); }"
        ).arg(primaryBg, textPrimary, ThemePalette::ACCENT_PRIMARY, ThemePalette::ACCENT_HOVER, borderColor));

        QVBoxLayout *layout = new QVBoxLayout(&aboutDialog);
        layout->setContentsMargins(24, 24, 24, 24);
        layout->setSpacing(12);

        QLabel *titleLabel = new QLabel("<h2 style='color: #2AABEE;'>SimpleChat</h2>", &aboutDialog);
        titleLabel->setAlignment(Qt::AlignCenter);
        layout->addWidget(titleLabel);

        QLabel *descLabel = new QLabel("Modern chat application built with Qt and C++", &aboutDialog);
        descLabel->setAlignment(Qt::AlignCenter);
        layout->addWidget(descLabel);

        QLabel *versionLabel = new QLabel(QString("<span style='color: %1;'>Version 1.0</span>").arg(textSecondary),
                                          &aboutDialog);
        versionLabel->setAlignment(Qt::AlignCenter);
        layout->addWidget(versionLabel);

        layout->addStretch();

        // Test Messages button for verification (Requirements MS11.1-MS11.4)
        QPushButton *testMsgBtn = new QPushButton("Show Styled Messages Demo", &aboutDialog);
        testMsgBtn->setCursor(Qt::PointingHandCursor);
        connect(testMsgBtn, &QPushButton::clicked, [this, &aboutDialog]() {
            addTestMessages();
            aboutDialog.accept();
        });
        layout->addWidget(testMsgBtn);

        // Return to normal mode button
        QPushButton *normalModeBtn = new QPushButton("Return to Normal Chat", &aboutDialog);
        normalModeBtn->setObjectName("secondaryBtn");
        normalModeBtn->setCursor(Qt::PointingHandCursor);
        connect(normalModeBtn, &QPushButton::clicked, [this, &aboutDialog]() {
            // Hide styled message list and show normal messageBrowser
            if (messageListWidget_) {
                messageListWidget_->hide();
                messageListWidget_->clear();
            }
            ui->messageBrowser->show();
            aboutDialog.accept();
        });
        layout->addWidget(normalModeBtn);

        QPushButton *closeBtn = new QPushButton("Close", &aboutDialog);
        closeBtn->setCursor(Qt::PointingHandCursor);
        connect(closeBtn, &QPushButton::clicked, &aboutDialog, &QDialog::accept);
        layout->addWidget(closeBtn);

        aboutDialog.exec();
    });

    // Добавляем кнопки в меню с выравниванием по центру
    menuLayout->addWidget(menuNewChatBtn_, 0, Qt::AlignHCenter);
    // menuGroupBtn_ убрана - личные чаты создаются через поиск
    menuLayout->addWidget(menuProfileBtn_, 0, Qt::AlignHCenter);
    menuLayout->addWidget(menuSettingsBtn_, 0, Qt::AlignHCenter);
    menuLayout->addWidget(menuAboutBtn_, 0, Qt::AlignHCenter);

    floatingMenu_->adjustSize();

    // Сохраняем начальную высоту меню
    menuExpandedHeight_ = floatingMenu_->height();

    // Позиционируем элементы
    positionFloatingMenu();

    // Скрываем старый floating hub
    floatingHub_ = nullptr;
    hubNewChatBtn_ = nullptr;
    hubGroupBtn_ = nullptr;
    hubProfileBtn_ = nullptr;
    hubSettingsBtn_ = nullptr;
    hubAboutBtn_ = nullptr;
}

void MainWindow::toggleFloatingMenu() {
    if (!floatingMenu_ || !menuTriggerBtn_) return;

    if (isMenuExpanded_) {
        // Скрываем меню
        floatingMenu_->hide();
        isMenuExpanded_ = false;
    } else {
        // Показываем меню
        positionFloatingMenu();
        floatingMenu_->setFixedHeight(menuExpandedHeight_);
        floatingMenu_->show();
        floatingMenu_->raise();
        isMenuExpanded_ = true;
    }
}

void MainWindow::positionFloatingHub() {
    positionFloatingMenu();
}

void MainWindow::positionFloatingMenu() {
    if (!menuTriggerBtn_ || !floatingMenu_) return;

    // Обновляем позицию title bar
    if (titleBar_) {
        titleBar_->setGeometry(0, 0, width(), 40);
        titleBar_->raise();
    }

    // Кнопка-триггер справа по центру окна
    int triggerX = width() - menuTriggerBtn_->width() - 10;
    int triggerY = (height() - menuTriggerBtn_->height()) / 2;
    menuTriggerBtn_->move(triggerX, triggerY);
    menuTriggerBtn_->raise();

    // Меню слева от кнопки-триггера, по центру относительно неё
    int menuX = triggerX - floatingMenu_->width() - 8;
    int menuY = triggerY + (menuTriggerBtn_->height() - floatingMenu_->height()) / 2;
    floatingMenu_->move(menuX, menuY);
    if (isMenuExpanded_) {
        floatingMenu_->raise();
    }
}

void MainWindow::resizeEvent(QResizeEvent *event) {
    QMainWindow::resizeEvent(event);
    positionFloatingMenu();
}

bool MainWindow::eventFilter(QObject *obj, QEvent *event) {
    // Handle clicks on voice play button in message list
    if (messageListWidget_ && obj == messageListWidget_->viewport() && 
        event->type() == QEvent::MouseButtonRelease) {
        QMouseEvent* mouseEvent = static_cast<QMouseEvent*>(event);
        
        // Get item at click position
        QModelIndex index = messageListWidget_->indexAt(mouseEvent->pos());
        if (index.isValid()) {
            QVariant data = index.data(Qt::UserRole);
            if (data.canConvert<MessageData>()) {
                MessageData message = data.value<MessageData>();
                
                if (message.isVoiceMessage()) {
                    // Get item rect
                    QRect itemRect = messageListWidget_->visualRect(index);
                    
                    // Calculate bubble rect
                    QRect bubbleRect = messageDelegate_->calculateBubbleRect(itemRect, message);
                    
                    // Calculate play button rect (same as in drawVoiceMessage)
                    const int playButtonSize = 36;
                    const int playButtonMargin = 4;
                    
                    QRect textRect(
                        bubbleRect.left() + MessageLayout::BUBBLE_PADDING_H,
                        bubbleRect.top() + MessageLayout::BUBBLE_PADDING_V,
                        bubbleRect.width() - (2 * MessageLayout::BUBBLE_PADDING_H),
                        bubbleRect.height() - (2 * MessageLayout::BUBBLE_PADDING_V)
                    );
                    
                    QRect playButtonRect(
                        textRect.left() + playButtonMargin,
                        textRect.top() + (textRect.height() - playButtonSize) / 2,
                        playButtonSize,
                        playButtonSize
                    );
                    
                    // Check if click is within play button
                    if (playButtonRect.contains(mouseEvent->pos())) {
                        onVoicePlayButtonClicked(index);
                        return true;  // Event handled
                    }
                }
            }
        }
    }
    
    return QMainWindow::eventFilter(obj, event);
}

void MainWindow::setupContactListPanel() {
    // Get theme colors from StyleEngine (Requirements 3.1-3.5)
    QString secondaryBg = StyleEngine::secondaryBackground(isDarkTheme_);
    QString surfaceInputColor = StyleEngine::surfaceInputColor(isDarkTheme_);
    QString borderColor = StyleEngine::borderColor(isDarkTheme_);
    QString textPrimary = StyleEngine::primaryText(isDarkTheme_);
    QString textSecondary = StyleEngine::secondaryText(isDarkTheme_);
    QString hoverColor = StyleEngine::hoverColor(isDarkTheme_);

    // Сначала удаляем chatListWidget из старого layout
    QLayout *mainLayout = ui->centralwidget->layout();
    if (mainLayout) {
        for (int i = 0; i < mainLayout->count(); ++i) {
            QLayoutItem *item = mainLayout->itemAt(i);
            if (item && item->widget() == ui->chatListWidget) {
                mainLayout->removeWidget(ui->chatListWidget);
                break;
            }
        }
    }

    // Создаем контейнер для панели контактов
    QWidget *contactPanel = new QWidget(this);
    contactPanel->setStyleSheet(QString("background-color: %1;").arg(secondaryBg));
    contactPanel->setMaximumWidth(280);
    contactPanel->setMinimumWidth(250);

    QVBoxLayout *panelLayout = new QVBoxLayout(contactPanel);
    panelLayout->setContentsMargins(0, 0, 0, 0);
    panelLayout->setSpacing(0);

    // Поиск - компактный стиль (Requirement 3.5)
    QWidget *searchWidget = new QWidget(contactPanel);
    searchWidget->setFixedHeight(52);
    searchWidget->setStyleSheet(QString(
        "QWidget {"
        "background-color: %1;"
        "border-bottom: 1px solid %2;"
        "}"
    ).arg(secondaryBg, borderColor));

    QHBoxLayout *searchLayout = new QHBoxLayout(searchWidget);
    searchLayout->setContentsMargins(10, 8, 10, 8);
    searchLayout->setSpacing(8);

    searchEdit_ = new QLineEdit(searchWidget);
    searchEdit_->setPlaceholderText("Search users...");
    // Light theme: bg=#F0F0F0 (LIGHT_SURFACE_INPUT), rounded corners 18px
    searchEdit_->setStyleSheet(QString(
            "QLineEdit {"
            "background-color: %1;"
            "color: %2;"
            "border: none;"
            "border-radius: 18px;"
            "padding: 8px 14px;"
            "font-size: %3px;"
            "font-family: %4;"
            "}"
            "QLineEdit:focus { background-color: %1; }"
            "QLineEdit::placeholder { color: %5; }"
        ).arg(surfaceInputColor, textPrimary).arg(Typography::FONT_SIZE_BASE).arg(Typography::FONT_FAMILY).
        arg(textSecondary));

    searchLayout->addWidget(searchEdit_);

    connect(searchEdit_, &QLineEdit::textChanged, this, &MainWindow::onUserSearch);

    // Инициализируем указатели на кнопки как nullptr (они больше не нужны в панели контактов)
    profileButton_ = nullptr;
    settingsButton_ = nullptr;
    newChatButton_ = nullptr;
    createGroupButton_ = nullptr;

    // Добавляем виджеты в панель
    panelLayout->addWidget(searchWidget);
    panelLayout->addWidget(ui->chatListWidget);

    // Убеждаемся, что chatListWidget видим
    ui->chatListWidget->show();
    ui->chatListWidget->setVisible(true);

    // Вставляем новую панель в главный layout на место chatListWidget
    if (mainLayout) {
        QHBoxLayout *hLayout = qobject_cast<QHBoxLayout *>(mainLayout);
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
}

void MainWindow::setupMessageInputArea() {
    // Находим текущий layout с messageEdit и sendButton
    QLayout *mainLayout = ui->centralwidget->layout();
    QVBoxLayout *messageLayout = nullptr;

    // Ищем verticalLayout который содержит messageBrowser и horizontalLayout_2
    for (int i = 0; i < mainLayout->count(); ++i) {
        QLayoutItem *item = mainLayout->itemAt(i);
        if (item && item->layout()) {
            QVBoxLayout *vLayout = qobject_cast<QVBoxLayout *>(item->layout());
            if (vLayout) {
                // Проверяем, содержит ли он messageBrowser
                for (int j = 0; j < vLayout->count(); ++j) {
                    QLayoutItem *childItem = vLayout->itemAt(j);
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
        QLayoutItem *item = messageLayout->itemAt(i);
        if (item && item->layout() == ui->horizontalLayout_2) {
            QLayout *oldLayout = item->layout();
            while (oldLayout->count() > 0) {
                QLayoutItem *childItem = oldLayout->takeAt(0);
                if (childItem && childItem->widget()) {
                    childItem->widget()->hide();
                    childItem->widget()->setParent(nullptr);
                }
                delete childItem;
            }
            messageLayout->takeAt(i);
            delete oldLayout;
            break;
        }
    }

    // Скрываем старые элементы
    ui->messageEdit->hide();
    ui->messageEdit->setEnabled(false);
    ui->sendButton->hide();
    ui->sendButton->setEnabled(false);

    // Get theme colors
    QString primaryBg = StyleEngine::primaryBackground(isDarkTheme_);

    // Контейнер для области ввода
    messageInputContainer_ = new QWidget(this);
    messageInputContainer_->setObjectName("inputAreaContainer");
    messageInputContainer_->setStyleSheet(QString(
        "QWidget#inputAreaContainer { background-color: %1; }"
    ).arg(primaryBg));
    messageInputContainer_->setMinimumHeight(64);
    messageInputContainer_->setMaximumHeight(140);

    QVBoxLayout *containerLayout = new QVBoxLayout(messageInputContainer_);
    containerLayout->setContentsMargins(16, 8, 16, 10);
    containerLayout->setSpacing(6);

    // Attachments preview (скрыт) - над полем ввода
    attachmentsPreview_ = new QWidget(messageInputContainer_);
    attachmentsPreview_->hide();
    attachmentsPreview_->setFixedHeight(40);
    QHBoxLayout *attachmentsLayout = new QHBoxLayout(attachmentsPreview_);
    attachmentsLayout->setContentsMargins(0, 0, 0, 0);
    attachmentsLayout->setSpacing(8);

    // Mentions list (скрыт)
    mentionsList_ = new QWidget(messageInputContainer_);
    mentionsList_->hide();

    // Контейнер для поля ввода - очень закруглённый (pill shape)
    // Dark theme: DARK_SURFACE (#1F2936), Light theme: semi-transparent (Requirements D5.2)
    QWidget *inputFieldContainer = new QWidget(messageInputContainer_);
    inputFieldContainer->setObjectName("inputFieldContainer");
    QString inputBgColor = isDarkTheme_ ? ThemePalette::DARK_SURFACE : "rgba(0, 0, 0, 0.06)";
    inputFieldContainer->setStyleSheet(QString(
        "QWidget#inputFieldContainer {"
        "background-color: %1;"
        "border-radius: 26px;"
        "}"
    ).arg(inputBgColor));
    inputFieldContainer->setFixedHeight(52);

    QHBoxLayout *inputFieldLayout = new QHBoxLayout(inputFieldContainer);
    inputFieldLayout->setContentsMargins(6, 6, 6, 6);
    inputFieldLayout->setSpacing(4);

    // Стиль для круглых кнопок внутри поля (Requirements D5.5)
    // Dark theme: DARK_TEXT_SECONDARY (#6C7883), Light theme: #707579
    QString iconBtnStyle = QString(
        "QPushButton {"
        "background-color: transparent;"
        "border: none;"
        "border-radius: 20px;"
        "}"
        "QPushButton:hover {"
        "background-color: rgba(255, 255, 255, 0.1);"
        "}"
        "QPushButton:pressed {"
        "background-color: rgba(255, 255, 255, 0.15);"
        "}"
    );
    QColor iconColor = isDarkTheme_ ? QColor(ThemePalette::DARK_TEXT_SECONDARY) : QColor("#707579");

    // Кнопка прикрепления файлов (иконка файла)
    attachButton_ = new QPushButton(inputFieldContainer);
    attachButton_->setFixedSize(40, 40);
    attachButton_->setToolTip("Attach file");
    attachButton_->setStyleSheet(iconBtnStyle);
    // Иконка файла 28x28 (как у других кнопок)
    QPixmap attachIcon(28, 28);
    attachIcon.fill(Qt::transparent);
    QPainter attachPainter(&attachIcon);
    attachPainter.setRenderHint(QPainter::Antialiasing);
    attachPainter.setPen(QPen(iconColor, 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    attachPainter.setBrush(Qt::NoBrush);
    // Файл с загнутым уголком - центрирован в 28x28
    attachPainter.drawLine(6, 3, 6, 25); // левая сторона
    attachPainter.drawLine(6, 25, 22, 25); // низ
    attachPainter.drawLine(22, 25, 22, 9); // правая сторона
    attachPainter.drawLine(22, 9, 16, 3); // диагональ уголка
    attachPainter.drawLine(16, 3, 6, 3); // верх
    // Загнутый уголок
    attachPainter.drawLine(16, 3, 16, 9);
    attachPainter.drawLine(16, 9, 22, 9);
    attachButton_->setIcon(QIcon(attachIcon));
    attachButton_->setIconSize(QSize(24, 24));
    connect(attachButton_, &QPushButton::clicked, this, [this]() {
        QFileDialog dialog(this);
        dialog.setFileMode(QFileDialog::ExistingFiles);
        dialog.setWindowTitle("Select files to attach");
        if (dialog.exec()) {
            QStringList files = dialog.selectedFiles();
            for (const QString &file: files) {
                if (!attachedFiles_.contains(file)) {
                    attachedFiles_.append(file);
                }
            }
            showAttachmentsPreview();
            updateSendButtonVisibility();
        }
    });

    // Кнопка эмодзи (смайлик)
    emojiButton_ = new QPushButton(inputFieldContainer);
    emojiButton_->setFixedSize(40, 40);
    emojiButton_->setToolTip("Insert emoji");
    emojiButton_->setStyleSheet(iconBtnStyle);
    QPixmap emojiIcon(28, 28);
    emojiIcon.fill(Qt::transparent);
    QPainter emojiPainter(&emojiIcon);
    emojiPainter.setRenderHint(QPainter::Antialiasing);
    emojiPainter.setPen(QPen(iconColor, 2.0));
    emojiPainter.setBrush(Qt::NoBrush);
    emojiPainter.drawEllipse(4, 4, 20, 20);
    emojiPainter.setBrush(iconColor);
    emojiPainter.drawEllipse(9, 9, 3, 3);
    emojiPainter.drawEllipse(16, 9, 3, 3);
    emojiPainter.setBrush(Qt::NoBrush);
    emojiPainter.drawArc(8, 12, 12, 8, -30 * 16, -120 * 16);
    emojiButton_->setIcon(QIcon(emojiIcon));
    emojiButton_->setIconSize(QSize(24, 24));
    connect(emojiButton_, &QPushButton::clicked, this, [this]() {
        // Popup с текстовыми эмодзи
        QDialog *emojiDialog = new QDialog(this);
        emojiDialog->setWindowFlags(Qt::Popup | Qt::FramelessWindowHint);
        emojiDialog->setStyleSheet(QString(
            "QDialog {"
            "background-color: rgba(20, 30, 45, 0.95);"
            "border: 1px solid rgba(42, 171, 238, 0.3);"
            "border-radius: 12px;"
            "}"
        ));
        QVBoxLayout *emojiLayout = new QVBoxLayout(emojiDialog);
        emojiLayout->setContentsMargins(8, 8, 8, 8);
        QStringList emojis = {
            ":-)", ":-(", ";-)", ":-D", ":-P", ":-O", "<3", ":-*",
            ":'(", "B-)", ":-/", ":-|", ":^)", "O:-)", ">:-(", "XD"
        };
        QWidget *grid = new QWidget(emojiDialog);
        QGridLayout *gridLayout = new QGridLayout(grid);
        gridLayout->setSpacing(4);
        int col = 0, row = 0;
        for (const QString &emoji: emojis) {
            QPushButton *btn = new QPushButton(emoji, grid);
            btn->setFixedSize(48, 32);
            btn->setStyleSheet(
                "QPushButton { background: transparent; border: none; border-radius: 6px; "
                "font-size: 13px; font-family: monospace; color: #C8D2DC; }"
                "QPushButton:hover { background: rgba(42, 171, 238, 0.2); }"
            );
            connect(btn, &QPushButton::clicked, [this, emoji, emojiDialog]() {
                messageInputEdit_->insertPlainText(emoji);
                emojiDialog->close();
            });
            gridLayout->addWidget(btn, row, col);
            if (++col >= 4) {
                col = 0;
                row++;
            }
        }
        emojiLayout->addWidget(grid);
        QPoint pos = emojiButton_->mapToGlobal(QPoint(0, 0));
        emojiDialog->move(pos.x() - 60, pos.y() - emojiDialog->sizeHint().height() - 8);
        emojiDialog->exec();
        emojiDialog->deleteLater();
    });

    // Текстовое поле - прозрачное (Requirements D5.3)
    // Dark theme: DARK_TEXT_PRIMARY (#FFFFFF), Light theme: LIGHT_TEXT_PRIMARY
    QString textColor = isDarkTheme_ ? ThemePalette::DARK_TEXT_PRIMARY : ThemePalette::LIGHT_TEXT_PRIMARY;
    messageInputEdit_ = new QTextEdit(inputFieldContainer);
    messageInputEdit_->setObjectName("messageInputEdit");
    messageInputEdit_->setPlaceholderText("Write a message...");
    messageInputEdit_->setFixedHeight(40);
    messageInputEdit_->setStyleSheet(QString(
        "QTextEdit#messageInputEdit {"
        "background-color: transparent;"
        "color: %1;"
        "border: none;"
        "padding: 8px 4px;"
        "font-size: %2px;"
        "font-family: %3;"
        "}"
        "QScrollBar { background: transparent; width: 0px; }"
    ).arg(textColor).arg(Typography::FONT_SIZE_BASE).arg(Typography::FONT_FAMILY));
    messageInputEdit_->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    messageInputEdit_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    // Обработка изменения текста
    connect(messageInputEdit_, &QTextEdit::textChanged, this, [this]() {
        updateSendButtonVisibility();
        onMessageEditTextChanged();
    });

    // Ctrl+Enter для отправки
    class InputEventFilter : public QObject {
        MainWindow *mainWindow_;

    public:
        InputEventFilter(MainWindow *mw) : mainWindow_(mw) {
        }

        bool eventFilter(QObject *obj, QEvent *event) override {
            if (event->type() == QEvent::KeyPress) {
                QKeyEvent *keyEvent = static_cast<QKeyEvent *>(event);
                if ((keyEvent->key() == Qt::Key_Return || keyEvent->key() == Qt::Key_Enter) &&
                    (keyEvent->modifiers() & Qt::ControlModifier)) {
                    mainWindow_->on_sendButton_clicked();
                    return true;
                }
            }
            return QObject::eventFilter(obj, event);
        }
    };
    messageInputEdit_->installEventFilter(new InputEventFilter(this));

    // Кнопка записи голоса (микрофон)
    voiceButton_ = new QPushButton(inputFieldContainer);
    voiceButton_->setFixedSize(40, 40);
    voiceButton_->setToolTip("Record voice message");
    voiceButton_->setStyleSheet(iconBtnStyle);
    QPixmap micIcon(28, 28);
    micIcon.fill(Qt::transparent);
    QPainter micPainter(&micIcon);
    micPainter.setRenderHint(QPainter::Antialiasing);
    micPainter.setPen(QPen(iconColor, 2.0));
    micPainter.setBrush(Qt::NoBrush);
    micPainter.drawRoundedRect(10, 4, 8, 12, 4, 4);
    micPainter.drawArc(6, 10, 16, 10, 0, -180 * 16);
    micPainter.drawLine(14, 20, 14, 24);
    micPainter.drawLine(9, 24, 19, 24);
    voiceButton_->setIcon(QIcon(micIcon));
    voiceButton_->setIconSize(QSize(24, 24));
    connect(voiceButton_, &QPushButton::clicked, this, &MainWindow::toggleVoiceRecording);

    // Кнопка отправки - акцентная круглая
    sendButtonNew_ = new QPushButton(inputFieldContainer);
    sendButtonNew_->setObjectName("sendButton");
    sendButtonNew_->setFixedSize(40, 40);
    sendButtonNew_->setToolTip("Send message (Ctrl+Enter)");
    sendButtonNew_->setStyleSheet(QString(
        "QPushButton#sendButton {"
        "background-color: %1;"
        "border: none;"
        "border-radius: 20px;"
        "}"
        "QPushButton#sendButton:hover {"
        "background-color: %2;"
        "}"
        "QPushButton#sendButton:pressed {"
        "background-color: %3;"
        "}"
    ).arg(ThemePalette::ACCENT_PRIMARY, ThemePalette::ACCENT_HOVER, ThemePalette::ACCENT_PRESSED));
    // Иконка стрелки вверх - центрированная
    QPixmap sendIcon(40, 40);
    sendIcon.fill(Qt::transparent);
    QPainter sendPainter(&sendIcon);
    sendPainter.setRenderHint(QPainter::Antialiasing);
    sendPainter.setPen(QPen(Qt::white, 2.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    // Стрелка по центру иконки 40x40
    sendPainter.drawLine(20, 28, 20, 12); // вертикальная линия
    sendPainter.drawLine(12, 20, 20, 12); // левая часть стрелки
    sendPainter.drawLine(28, 20, 20, 12); // правая часть стрелки
    sendButtonNew_->setIcon(QIcon(sendIcon));
    sendButtonNew_->setIconSize(QSize(40, 40));
    connect(sendButtonNew_, &QPushButton::clicked, this, &MainWindow::on_sendButton_clicked);

    // Собираем layout: [attach] [emoji] [text field] [voice] [send]
    inputFieldLayout->addWidget(attachButton_, 0, Qt::AlignVCenter);
    inputFieldLayout->addWidget(emojiButton_, 0, Qt::AlignVCenter);
    inputFieldLayout->addWidget(messageInputEdit_, 1);
    inputFieldLayout->addWidget(voiceButton_, 0, Qt::AlignVCenter);
    inputFieldLayout->addWidget(sendButtonNew_, 0, Qt::AlignVCenter);

    // Добавляем в контейнер
    containerLayout->addWidget(attachmentsPreview_);
    containerLayout->addWidget(mentionsList_);
    containerLayout->addWidget(inputFieldContainer);

    // Добавляем в message layout
    messageLayout->addWidget(messageInputContainer_);

    messageInputContainer_->show();

    // Инициализация
    attachedFiles_.clear();
    isRecordingVoice_ = false;

    qDebug() << "[MainWindow] Message input areta seup completed";
}

void MainWindow::updateSendButtonVisibility() {
    if (!messageInputEdit_ || !sendButtonNew_) return;

    bool hasText = !messageInputEdit_->toPlainText().trimmed().isEmpty();
    bool hasAttachments = !attachedFiles_.isEmpty();
    bool shouldShow = hasText || hasAttachments;

    if (shouldShow && !sendButtonNew_->isVisible()) {
        sendButtonNew_->show();
        if (voiceButton_) voiceButton_->hide();
        sendButtonNew_->setEnabled(true);
    } else if (!shouldShow && sendButtonNew_->isVisible()) {
        if (voiceButton_) voiceButton_->show();
        sendButtonNew_->hide();
        sendButtonNew_->setEnabled(false);
    }
}

void MainWindow::showAttachmentsPreview() {
    if (attachedFiles_.isEmpty()) {
        hideAttachmentsPreview();
        return;
    }

    // Очищаем старые виджеты
    QLayout *layout = attachmentsPreview_->layout();
    QLayoutItem *item;
    while ((item = layout->takeAt(0)) != nullptr) {
        delete item->widget();
        delete item;
    }

    // Telegram-style чипы для файлов
    for (const QString &filePath: attachedFiles_) {
        QFileInfo fileInfo(filePath);
        QString suffix = fileInfo.suffix().toLower();

        // Чип файла - полупрозрачный с закруглёнными краями
        QWidget *fileChip = new QWidget(attachmentsPreview_);
        fileChip->setStyleSheet(
            "QWidget {"
            "background-color: rgba(42, 171, 238, 0.15);"
            "border-radius: 14px;"
            "}"
        );
        fileChip->setFixedHeight(28);

        QHBoxLayout *chipLayout = new QHBoxLayout(fileChip);
        chipLayout->setContentsMargins(10, 5, 8, 5);
        chipLayout->setSpacing(8);

        // Иконка типа файла - уникальная для каждого типа
        QLabel *iconLabel = new QLabel(fileChip);
        QPixmap fileIcon(18, 18);
        fileIcon.fill(Qt::transparent);
        QPainter p(&fileIcon);
        p.setRenderHint(QPainter::Antialiasing);

        // Определяем тип и рисуем соответствующую иконку
        QStringList imageExts = {"jpg", "jpeg", "png", "gif", "bmp", "webp", "svg"};
        QStringList videoExts = {"mp4", "avi", "mov", "mkv", "wmv", "flv"};
        QStringList audioExts = {"mp3", "wav", "ogg", "flac", "aac", "m4a"};
        QStringList docExts = {"doc", "docx", "odt", "rtf"};
        QStringList pdfExts = {"pdf"};
        QStringList excelExts = {"xls", "xlsx", "csv"};
        QStringList archiveExts = {"zip", "rar", "7z", "tar", "gz"};
        QStringList codeExts = {"cpp", "h", "py", "js", "ts", "java", "cs", "html", "css"};
        QStringList exeExts = {"exe", "msi", "bat", "sh"};

        if (imageExts.contains(suffix)) {
            // Иконка изображения - горы и солнце
            p.setPen(QPen(QColor("#4CAF50"), 1.5));
            p.drawRect(2, 3, 14, 12);
            p.setBrush(QColor("#4CAF50"));
            p.drawEllipse(11, 5, 4, 4); // солнце
            p.setBrush(Qt::NoBrush);
            // горы
            p.drawLine(3, 13, 7, 8);
            p.drawLine(7, 8, 10, 11);
            p.drawLine(10, 11, 14, 6);
        } else if (videoExts.contains(suffix)) {
            // Иконка видео - кнопка play
            p.setPen(QPen(QColor("#E91E63"), 1.5));
            p.drawRoundedRect(2, 3, 14, 12, 2, 2);
            p.setBrush(QColor("#E91E63"));
            QPolygon triangle;
            triangle << QPoint(7, 6) << QPoint(7, 12) << QPoint(13, 9);
            p.drawPolygon(triangle);
        } else if (audioExts.contains(suffix)) {
            // Иконка аудио - ноты
            p.setPen(QPen(QColor("#9C27B0"), 1.8));
            p.setBrush(QColor("#9C27B0"));
            p.drawEllipse(3, 11, 4, 4);
            p.drawEllipse(11, 9, 4, 4);
            p.setBrush(Qt::NoBrush);
            p.drawLine(7, 13, 7, 4);
            p.drawLine(15, 11, 15, 2);
            p.drawLine(7, 4, 15, 2);
        } else if (pdfExts.contains(suffix)) {
            // Иконка PDF - красный документ с "PDF"
            p.setPen(QPen(QColor("#F44336"), 1.5));
            p.drawRect(3, 2, 12, 14);
            p.setFont(QFont("Arial", 5, QFont::Bold));
            p.drawText(QRect(3, 6, 12, 8), Qt::AlignCenter, "PDF");
        } else if (docExts.contains(suffix)) {
            // Иконка Word - синий документ с линиями
            p.setPen(QPen(QColor("#2196F3"), 1.5));
            p.drawRect(3, 2, 12, 14);
            p.drawLine(5, 6, 13, 6);
            p.drawLine(5, 9, 13, 9);
            p.drawLine(5, 12, 10, 12);
        } else if (excelExts.contains(suffix)) {
            // Иконка Excel - зелёная таблица
            p.setPen(QPen(QColor("#4CAF50"), 1.5));
            p.drawRect(2, 2, 14, 14);
            p.drawLine(2, 7, 16, 7);
            p.drawLine(2, 12, 16, 12);
            p.drawLine(9, 2, 9, 16);
        } else if (archiveExts.contains(suffix)) {
            // Иконка архива - коробка с молнией
            p.setPen(QPen(QColor("#FF9800"), 1.5));
            p.drawRect(2, 4, 14, 12);
            p.drawLine(2, 8, 16, 8);
            // молния
            p.drawLine(9, 4, 7, 8);
            p.drawLine(7, 8, 10, 8);
            p.drawLine(10, 8, 8, 12);
        } else if (codeExts.contains(suffix)) {
            // Иконка кода - скобки < >
            p.setPen(QPen(QColor("#00BCD4"), 2.0));
            p.drawLine(5, 5, 2, 9);
            p.drawLine(2, 9, 5, 13);
            p.drawLine(13, 5, 16, 9);
            p.drawLine(16, 9, 13, 13);
        } else if (exeExts.contains(suffix)) {
            // Иконка exe - шестерёнка
            p.setPen(QPen(QColor("#607D8B"), 1.5));
            p.drawEllipse(5, 5, 8, 8);
            for (int i = 0; i < 8; i++) {
                double angle = i * 45 * M_PI / 180;
                int x1 = 9 + 5 * cos(angle);
                int y1 = 9 + 5 * sin(angle);
                int x2 = 9 + 7 * cos(angle);
                int y2 = 9 + 7 * sin(angle);
                p.drawLine(x1, y1, x2, y2);
            }
        } else {
            // Иконка по умолчанию - документ
            p.setPen(QPen(QColor("#2AABEE"), 1.5));
            p.drawLine(3, 2, 3, 16);
            p.drawLine(3, 16, 15, 16);
            p.drawLine(15, 16, 15, 6);
            p.drawLine(15, 6, 11, 2);
            p.drawLine(11, 2, 3, 2);
            p.drawLine(11, 2, 11, 6);
            p.drawLine(11, 6, 15, 6);
        }

        iconLabel->setPixmap(fileIcon);
        iconLabel->setFixedSize(18, 18);

        // Имя файла (обрезаем если длинное)
        QString displayName = fileInfo.fileName();
        if (displayName.length() > 18) {
            displayName = displayName.left(15) + "...";
        }
        QLabel *nameLabel = new QLabel(displayName, fileChip);
        nameLabel->setStyleSheet(
            "color: #C8D2DC;"
            "font-size: 11px;"
            "background: transparent;"
        );

        // Кнопка удаления - компактная
        QPushButton *removeBtn = new QPushButton(fileChip);
        removeBtn->setFixedSize(20, 20);
        removeBtn->setCursor(Qt::PointingHandCursor);
        removeBtn->setStyleSheet(
            "QPushButton {"
            "background-color: transparent;"
            "border: none;"
            "border-radius: 10px;"
            "}"
            "QPushButton:hover {"
            "background-color: rgba(244, 67, 54, 0.4);"
            "}"
        );
        QPixmap closeIcon(14, 14);
        closeIcon.fill(Qt::transparent);
        QPainter closePainter(&closeIcon);
        closePainter.setRenderHint(QPainter::Antialiasing);
        closePainter.setPen(QPen(QColor("#8A9BAD"), 1.5));
        closePainter.drawLine(3, 3, 11, 11);
        closePainter.drawLine(11, 3, 3, 11);
        removeBtn->setIcon(QIcon(closeIcon));
        removeBtn->setIconSize(QSize(14, 14));

        connect(removeBtn, &QPushButton::clicked, [this, filePath]() {
            attachedFiles_.removeAll(filePath);
            showAttachmentsPreview();
            updateSendButtonVisibility();
        });

        chipLayout->addWidget(iconLabel);
        chipLayout->addWidget(nameLabel);
        chipLayout->addWidget(removeBtn);

        layout->addWidget(fileChip);
    }

    // Добавляем растяжку в конец
    static_cast<QHBoxLayout *>(layout)->addStretch();

    attachmentsPreview_->setStyleSheet("background: transparent;");
    attachmentsPreview_->show();
}

void MainWindow::hideAttachmentsPreview() {
    if (attachedFiles_.isEmpty()) {
        attachmentsPreview_->hide();
    }
}

void MainWindow::showMentionsList(const QString &query) {
    // Очищаем старый layout
    QLayout *oldLayout = mentionsList_->layout();
    if (oldLayout) {
        QLayoutItem *item;
        while ((item = oldLayout->takeAt(0)) != nullptr) {
            delete item->widget();
            delete item;
        }
        delete oldLayout;
    }

    QVBoxLayout *mentionsLayout = new QVBoxLayout(mentionsList_);
    mentionsLayout->setContentsMargins(8, 8, 8, 8);
    mentionsLayout->setSpacing(4);

    // Получаем список участников текущего чата
    QStringList matchingUsers;
    for (const auto &chat: availableChats_) {
        if (chat.id == currentChatId_) {
            for (const auto &participant: chat.participants) {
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
    for (const QString &userName: matchingUsers) {
        if (count >= 5) break;

        QPushButton *userBtn = new QPushButton(QString("@%1").arg(userName), mentionsList_);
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

void MainWindow::hideMentionsList() {
    mentionsList_->hide();
}

void MainWindow::toggleVoiceRecording() {
    if (voiceRecorder_->isRecording()) {
        stopVoiceRecording();
    } else {
        startVoiceRecording();
    }
}

void MainWindow::startVoiceRecording() {
    if (voiceRecorder_->isRecording()) return;

    // Check microphone availability
    if (!VoiceRecorder::isMicrophoneAvailable()) {
        ToastManager::instance()->showToast("No microphone available", ToastType::Error, QString(), this);
        return;
    }

    // Update UI to recording state
    if (voiceButton_) {
        QPixmap stopIcon(28, 28);
        stopIcon.fill(Qt::transparent);
        QPainter stopPainter(&stopIcon);
        stopPainter.setRenderHint(QPainter::Antialiasing);
        stopPainter.setBrush(QColor("#F44336"));
        stopPainter.setPen(Qt::NoPen);
        stopPainter.drawRoundedRect(6, 6, 16, 16, 3, 3);
        voiceButton_->setIcon(QIcon(stopIcon));
        voiceButton_->setStyleSheet(QString(
            "QPushButton {"
            "background-color: rgba(244, 67, 54, 0.2);"
            "border: none;"
            "border-radius: 20px;"
            "}"
            "QPushButton:hover {"
            "background-color: rgba(244, 67, 54, 0.3);"
            "}"
        ));
        voiceButton_->setToolTip("Stop recording");
    }

    // Disable text input during recording
    if (messageInputEdit_) {
        messageInputEdit_->setPlaceholderText("Recording... 00:00");
        messageInputEdit_->setEnabled(false);
    }

    // Start actual recording
    if (!voiceRecorder_->startRecording()) {
        ToastManager::instance()->showToast("Failed to start recording", ToastType::Error, QString(), this);
        restoreVoiceButtonIcon();
        if (messageInputEdit_) {
            messageInputEdit_->setPlaceholderText("Write a message...");
            messageInputEdit_->setEnabled(true);
        }
        return;
    }

    qDebug() << "[MainWindow] Voice recording started";
}

void MainWindow::restoreVoiceButtonIcon() {
    if (voiceButton_) {
        QColor iconColor = isDarkTheme_ ? QColor(180, 195, 210) : QColor(ThemePalette::ACCENT_PRIMARY);
        QPixmap micIcon(28, 28);
        micIcon.fill(Qt::transparent);
        QPainter micPainter(&micIcon);
        micPainter.setRenderHint(QPainter::Antialiasing);
        micPainter.setPen(QPen(iconColor, 2.0));
        micPainter.setBrush(Qt::NoBrush);
        micPainter.drawRoundedRect(10, 4, 8, 12, 4, 4);
        micPainter.drawArc(6, 10, 16, 10, 0, -180 * 16);
        micPainter.drawLine(14, 20, 14, 24);
        micPainter.drawLine(9, 24, 19, 24);
        voiceButton_->setIcon(QIcon(micIcon));

        QString btnBgColor = isDarkTheme_ ? "transparent" : "transparent";
        QString btnHoverColor = isDarkTheme_ ? "rgba(255, 255, 255, 0.1)" : "rgba(42, 171, 238, 0.15)";
        voiceButton_->setStyleSheet(QString(
            "QPushButton {"
            "background-color: %1;"
            "border: none;"
            "border-radius: 20px;"
            "}"
            "QPushButton:hover {"
            "background-color: %2;"
            "}"
        ).arg(btnBgColor, btnHoverColor));
        voiceButton_->setToolTip("Record voice message");
    }
}

void MainWindow::stopVoiceRecording() {
    if (!voiceRecorder_->isRecording()) return;

    qDebug() << "[MainWindow] Stopping voice recording";
    voiceRecorder_->stopRecording();
    // UI restoration and send dialog handled in recordingFinished signal
}

void MainWindow::sendVoiceMessage() {
    if (currentChatId_.empty()) {
        ToastManager::instance()->showToast("Select a chat first", ToastType::Warning, QString(), this);
        voiceRecorder_->cancelRecording();
        return;
    }

    // Get recorded audio as raw data (not Base64)
    QByteArray audioData = voiceRecorder_->getRecordedAudioData();
    if (audioData.isEmpty()) {
        ToastManager::instance()->showToast("No audio recorded", ToastType::Error, QString(), this);
        return;
    }

    int duration = voiceRecorder_->duration();
    qDebug() << "[MainWindow] Uploading voice message, duration:" << duration << "seconds, data size:" << audioData.
            size();

    // Store pending data for upload completion handler
    pendingVoiceData_ = audioData;
    pendingVoiceDuration_ = duration;

    // Show uploading toast
    ToastManager::instance()->showToast("Uploading voice message...", ToastType::Info, QString(), this);

    // Upload via HTTP API
    httpClient_->uploadAudio(audioData, duration);

    // Cleanup recorder (the actual message will be sent in onVoiceUploadComplete)
    voiceRecorder_->cancelRecording();
}

void MainWindow::onVoiceUploadComplete(const QString &fileId, const QString &url) {
    qDebug() << "[MainWindow] Voice upload complete, fileId:" << fileId << "url:" << url;

    // Restore UI after upload (Telegram-style)
    if (messageInputEdit_) {
        messageInputEdit_->setPlaceholderText("Write a message...");
        messageInputEdit_->setEnabled(true);
    }
    restoreVoiceButtonIcon();

    if (currentChatId_.empty()) {
        ToastManager::instance()->showToast("Chat not selected", ToastType::Error, QString(), this);
        return;
    }

    // Create VoiceMetadata
    VoiceMetadata voiceData;
    voiceData.fileId = fileId.toStdString();
    voiceData.durationSecs = pendingVoiceDuration_;
    voiceData.mimeType = "audio/wav";
    voiceData.url = url.toStdString();

    // Send voice message via WebSocket (metadata only)
    try {
        client_->sendVoiceMessage(currentChatId_, voiceData);

        // Show in chat immediately (optimistic update)
        QString currentUserId = QString::fromStdString(client_->getCurrentUser().id);
        QString currentUserName = QString::fromStdString(client_->getCurrentUser().name);
        qint64 timestamp = QDateTime::currentMSecsSinceEpoch();

        // Display as voice message in chat with proper voice metadata
        QString displayText = QString("🎤 Voice message (%1:%2)")
                .arg(pendingVoiceDuration_ / 60, 2, 10, QChar('0'))
                .arg(pendingVoiceDuration_ % 60, 2, 10, QChar('0'));

        onNewMessageWithVoice(currentUserId, currentUserName, displayText, timestamp,
                              fileId, "audio/wav", pendingVoiceDuration_);

        ToastManager::instance()->showToast("Voice message sent", ToastType::Success, QString(), this);

        // Clear failed upload tracking on success
        hasFailedUpload_ = false;
        failedUploadPath_.clear();
    } catch (const std::exception &e) {
        qWarning() << "[MainWindow] Failed to send voice message:" << e.what();
        ToastManager::instance()->showToast(QString("Failed to send: %1").arg(e.what()), ToastType::Error, QString(),
                                            this);
    }

    // Clear pending data
    pendingVoiceData_.clear();
    pendingVoiceDuration_ = 0;
}

void MainWindow::onVoiceUploadFailed(const QString &error) {
    qWarning() << "[MainWindow] Voice upload failed:" << error;

    // Restore UI after failed upload
    if (messageInputEdit_) {
        messageInputEdit_->setPlaceholderText("Write a message...");
        messageInputEdit_->setEnabled(true);
    }
    restoreVoiceButtonIcon();

    // Save locally for retry later (Requirements 8.1, 8.2)
    if (!pendingVoiceData_.isEmpty()) {
        QString savedPath = saveVoiceMessageLocally(pendingVoiceData_, pendingVoiceDuration_);
        if (!savedPath.isEmpty()) {
            failedUploadPath_ = savedPath;
            hasFailedUpload_ = true;

            // Show toast with retry action button (Requirement 8.2)
            ToastManager::instance()->showToast(
                QString("Upload failed: %1. Voice message saved locally.").arg(error),
                ToastType::Error,
                "Retry", // Action button text
                this
            );
        } else {
            // Failed to save locally
            ToastManager::instance()->showToast(
                QString("Upload failed: %1. Could not save locally.").arg(error),
                ToastType::Error,
                QString(),
                this
            );
        }
    } else {
        ToastManager::instance()->showToast(
            QString("Upload failed: %1").arg(error),
            ToastType::Error,
            QString(),
            this
        );
    }

    // Clear pending data (but keep failedUploadPath_ for retry)
    pendingVoiceData_.clear();
    pendingVoiceDuration_ = 0;
}

void MainWindow::onVoiceUploadProgress(int percent) {
    qDebug() << "[MainWindow] Voice upload progress:" << percent << "%";
    // Could update a progress indicator here if needed
}

QString MainWindow::saveVoiceMessageLocally(const QByteArray &audioData, int durationSecs) {
    // Save to temp directory for later retry (Requirement 8.2)
    QString tempDir = QDir::tempPath() + "/simplechat/pending";
    QDir().mkpath(tempDir);

    QString fileName = QString("%1/%2_%3.wav")
            .arg(tempDir)
            .arg(QDateTime::currentMSecsSinceEpoch())
            .arg(durationSecs);

    QFile file(fileName);
    if (file.open(QIODevice::WriteOnly)) {
        file.write(audioData);
        file.close();
        qDebug() << "[MainWindow] Saved voice message locally:" << fileName;
        return fileName;
    } else {
        qWarning() << "[MainWindow] Failed to save voice message locally:" << file.errorString();
        return QString();
    }
}

void MainWindow::retryFailedVoiceUpload() {
    // Retry uploading a failed voice message (Requirements 8.1, 8.3)
    if (!hasFailedUpload_ || failedUploadPath_.isEmpty()) {
        qDebug() << "[MainWindow] No failed upload to retry";
        return;
    }

    qDebug() << "[MainWindow] Retrying failed upload:" << failedUploadPath_;

    // Read the saved audio file
    QFile file(failedUploadPath_);
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "[MainWindow] Failed to read saved voice message:" << file.errorString();
        ToastManager::instance()->showToast("Could not read saved voice message", ToastType::Error, QString(), this);
        hasFailedUpload_ = false;
        failedUploadPath_.clear();
        return;
    }

    QByteArray audioData = file.readAll();
    file.close();

    if (audioData.isEmpty()) {
        qWarning() << "[MainWindow] Saved voice message is empty";
        ToastManager::instance()->showToast("Saved voice message is empty", ToastType::Error, QString(), this);
        hasFailedUpload_ = false;
        failedUploadPath_.clear();
        return;
    }

    // Extract duration from filename (format: timestamp_duration.wav)
    QFileInfo fileInfo(failedUploadPath_);
    QString baseName = fileInfo.baseName();
    QStringList parts = baseName.split('_');
    int duration = 0;
    if (parts.size() >= 2) {
        duration = parts.last().toInt();
    }

    // Store for upload completion handler
    pendingVoiceData_ = audioData;
    pendingVoiceDuration_ = duration;

    // Show uploading toast
    ToastManager::instance()->showToast("Retrying voice message upload...", ToastType::Info, QString(), this);

    // Upload via HTTP API
    httpClient_->uploadAudio(audioData, duration);

    // Clear failed upload tracking (will be set again if retry fails)
    hasFailedUpload_ = false;

    // Delete the local file after successful read (will be re-saved if upload fails again)
    QFile::remove(failedUploadPath_);
    failedUploadPath_.clear();
}

void MainWindow::checkPendingVoiceUploads() {
    // Check for pending voice uploads in temp directory (Requirement 8.3)
    QString tempDir = QDir::tempPath() + "/simplechat/pending";
    QDir dir(tempDir);

    if (!dir.exists()) {
        return;
    }

    QStringList filters;
    filters << "*.wav";
    QFileInfoList files = dir.entryInfoList(filters, QDir::Files, QDir::Time);

    if (!files.isEmpty()) {
        // There are pending uploads
        qDebug() << "[MainWindow] Found" << files.size() << "pending voice upload(s)";

        // Use the most recent one
        failedUploadPath_ = files.first().absoluteFilePath();
        hasFailedUpload_ = true;
    }
}

void MainWindow::offerRetryPendingUploads() {
    // Offer to retry pending uploads when network is restored (Requirement 8.3)
    checkPendingVoiceUploads();

    if (hasFailedUpload_) {
        ToastManager::instance()->showToast(
            "You have unsent voice messages. Would you like to retry?",
            ToastType::Warning,
            "Retry",
            this
        );
    }
}

void MainWindow::playVoiceMessage(const QString &base64Data, int durationSecs) {
    if (base64Data.isEmpty()) {
        ToastManager::instance()->showToast("No audio data", ToastType::Error, QString(), this);
        return;
    }

    qDebug() << "[MainWindow] Playing voice message, duration:" << durationSecs << "seconds";

    // Stop any currently playing audio
    if (voicePlayer_->isPlaying()) {
        voicePlayer_->stop();
    }

    // Set audio data and play
    voicePlayer_->setAudioData(base64Data, durationSecs);
    voicePlayer_->setDarkTheme(isDarkTheme_);

    // For inline playback, don't show the floating player
    // The inline player in the message bubble handles the UI
    voicePlayer_->hide();
    voicePlayer_->play();
}

void MainWindow::playVoiceMessageByFileId(const QString &fileId, int durationSecs) {
    if (fileId.isEmpty()) {
        ToastManager::instance()->showToast("No audio file ID", ToastType::Error, QString(), this);
        return;
    }

    qDebug() << "[MainWindow] Playing voice message by fileId:" << fileId << "duration:" << durationSecs;

    // Stop any currently playing audio
    if (voicePlayer_->isPlaying()) {
        voicePlayer_->stop();
    }

    voicePlayer_->setDarkTheme(isDarkTheme_);

    // For inline playback, don't show the floating player
    // The inline player in the message bubble handles the UI
    voicePlayer_->hide();

    // Load audio by fileId (will check cache first, then download)
    voicePlayer_->loadAudioByFileId(fileId, durationSecs);
}

void MainWindow::onVoicePlayButtonClicked(const QModelIndex& index) {
    if (!index.isValid()) return;
    
    QVariant data = index.data(Qt::UserRole);
    if (!data.canConvert<MessageData>()) return;
    
    MessageData message = data.value<MessageData>();
    if (!message.isVoiceMessage()) return;
    
    qDebug() << "[MainWindow] Voice play button clicked for message"
             << "voiceDuration:" << message.voiceDuration
             << "voiceFileId:" << message.voiceFileId
             << "hasVoiceData:" << !message.voiceData.isEmpty();
    
    // Get the QListWidgetItem for this index
    QListWidgetItem* item = messageListWidget_->item(index.row());
    if (!item) return;
    
    // Check if this is the currently playing message
    if (currentPlayingVoiceIndex_.isValid() && currentPlayingVoiceIndex_ == index) {
        // Toggle play/pause
        if (voicePlayer_->isPlaying()) {
            voicePlayer_->pause();
            message.isVoicePlaying = false;
        } else {
            voicePlayer_->play();
            message.isVoicePlaying = true;
        }
        // Update the QListWidgetItem data directly
        item->setData(Qt::UserRole, QVariant::fromValue(message));
        // Also update the model
        if (messageModel_) {
            messageModel_->setData(index, QVariant::fromValue(message), Qt::UserRole);
        }
        // Force repaint
        if (messageListWidget_) {
            messageListWidget_->viewport()->update();
        }
        return;
    }
    
    // Stop any currently playing audio and reset its state
    if (currentPlayingVoiceIndex_.isValid()) {
        QListWidgetItem* oldItem = messageListWidget_->item(currentPlayingVoiceIndex_.row());
        if (oldItem) {
            QVariant oldData = oldItem->data(Qt::UserRole);
            if (oldData.canConvert<MessageData>()) {
                MessageData oldMessage = oldData.value<MessageData>();
                oldMessage.isVoicePlaying = false;
                oldMessage.voicePlaybackProgress = 0.0;
                oldMessage.voiceCurrentPositionMs = 0;
                oldItem->setData(Qt::UserRole, QVariant::fromValue(oldMessage));
                if (messageModel_) {
                    messageModel_->setData(currentPlayingVoiceIndex_, QVariant::fromValue(oldMessage), Qt::UserRole);
                }
            }
        }
    }
    
    if (voicePlayer_->isPlaying()) {
        voicePlayer_->stop();
    }
    
    // Store the new playing index
    currentPlayingVoiceIndex_ = QPersistentModelIndex(index);
    
    // Update message state to playing
    message.isVoicePlaying = true;
    message.voicePlaybackProgress = 0.0;
    message.voiceCurrentPositionMs = 0;
    // Update the QListWidgetItem data directly
    item->setData(Qt::UserRole, QVariant::fromValue(message));
    // Also update the model
    if (messageModel_) {
        messageModel_->setData(index, QVariant::fromValue(message), Qt::UserRole);
    }
    // Force repaint
    if (messageListWidget_) {
        messageListWidget_->viewport()->update();
    }
    
    // Hide the floating player - we're using inline playback now
    voicePlayer_->hide();
    
    // Connect position updates for this playback session
    disconnect(voicePlayer_, &VoicePlayer::positionChanged, this, &MainWindow::onVoicePlayerPositionChanged);
    disconnect(voicePlayer_, &VoicePlayer::positionChangedMs, this, &MainWindow::onVoicePlayerPositionChangedMs);
    disconnect(voicePlayer_, &VoicePlayer::finished, this, &MainWindow::onVoicePlayerFinished);
    connect(voicePlayer_, &VoicePlayer::positionChanged, this, &MainWindow::onVoicePlayerPositionChanged);
    connect(voicePlayer_, &VoicePlayer::positionChangedMs, this, &MainWindow::onVoicePlayerPositionChangedMs);
    connect(voicePlayer_, &VoicePlayer::finished, this, &MainWindow::onVoicePlayerFinished);
    
    // Load and play the audio
    if (message.hasVoiceFileId()) {
        voicePlayer_->loadAudioByFileId(message.voiceFileId, message.voiceDuration);
    } else if (!message.voiceData.isEmpty()) {
        voicePlayer_->setAudioData(message.voiceData, message.voiceDuration);
        voicePlayer_->play();
    }
}

void MainWindow::onVoicePlayerPositionChanged(int secs) {
    if (!currentPlayingVoiceIndex_.isValid()) return;
    
    // Get the QListWidgetItem directly
    QListWidgetItem* item = messageListWidget_->item(currentPlayingVoiceIndex_.row());
    if (!item) return;
    
    QVariant data = item->data(Qt::UserRole);
    if (!data.canConvert<MessageData>()) return;
    
    MessageData message = data.value<MessageData>();
    message.voiceCurrentPositionMs = static_cast<qint64>(secs) * 1000;  // Convert to ms
    message.isVoicePlaying = true;  // Ensure playing state is set
    
    // Calculate progress with double precision
    if (message.voiceDuration > 0) {
        message.voicePlaybackProgress = static_cast<double>(secs) / static_cast<double>(message.voiceDuration);
        qDebug() << "[MainWindow] Voice progress:" << message.voicePlaybackProgress 
                 << "position:" << secs << "/" << message.voiceDuration;
    } else {
        qDebug() << "[MainWindow] Voice duration is 0, cannot calculate progress";
    }
    
    // Update the QListWidgetItem data directly
    item->setData(Qt::UserRole, QVariant::fromValue(message));
    
    // Also update the model if available
    if (messageModel_) {
        messageModel_->setData(currentPlayingVoiceIndex_, QVariant::fromValue(message), Qt::UserRole);
    }
    
    // Force repaint of the item
    if (messageListWidget_) {
        messageListWidget_->viewport()->update();
    }
}

/**
 * @brief Handle voice player position changes with millisecond precision
 * 
 * Uses MessageModel::updateVoiceProgress for efficient updates
 * that trigger targeted repaints.
 * 
 * Feature: voice-player-improvements
 * Validates: Requirements 2.3
 * 
 * @param positionMs Current position in milliseconds
 * @param durationMs Total duration in milliseconds
 */
void MainWindow::onVoicePlayerPositionChangedMs(qint64 positionMs, qint64 durationMs) {
    if (!currentPlayingVoiceIndex_.isValid()) return;
    
    // Use MessageModel's updateVoiceProgress for efficient updates (Req 2.3)
    if (messageModel_) {
        messageModel_->updateVoiceProgress(currentPlayingVoiceIndex_.row(), positionMs, durationMs);
    }
    
    // Also update QListWidgetItem for compatibility
    QListWidgetItem* item = messageListWidget_->item(currentPlayingVoiceIndex_.row());
    if (item) {
        QVariant data = item->data(Qt::UserRole);
        if (data.canConvert<MessageData>()) {
            MessageData message = data.value<MessageData>();
            message.voiceCurrentPositionMs = positionMs;
            message.isVoicePlaying = true;
            
            // Calculate progress with double precision (Req 2.2)
            if (durationMs > 0) {
                message.voicePlaybackProgress = static_cast<double>(positionMs) / static_cast<double>(durationMs);
            }
            
            item->setData(Qt::UserRole, QVariant::fromValue(message));
        }
    }
    
    // Force repaint of the item
    if (messageListWidget_) {
        messageListWidget_->viewport()->update();
    }
}

void MainWindow::onVoicePlayerFinished() {
    qDebug() << "[MainWindow] Voice playback finished";
    
    if (!currentPlayingVoiceIndex_.isValid()) return;
    
    // Use MessageModel's setVoicePlaying for efficient update (Req 2.5)
    if (messageModel_) {
        messageModel_->setVoicePlaying(currentPlayingVoiceIndex_.row(), false);
        messageModel_->updateVoiceProgress(currentPlayingVoiceIndex_.row(), 0, 1);
    }
    
    // Get the QListWidgetItem directly
    QListWidgetItem* item = messageListWidget_->item(currentPlayingVoiceIndex_.row());
    if (!item) return;
    
    QVariant data = item->data(Qt::UserRole);
    if (!data.canConvert<MessageData>()) return;
    
    MessageData message = data.value<MessageData>();
    message.isVoicePlaying = false;
    message.voicePlaybackProgress = 0.0;
    message.voiceCurrentPositionMs = 0;
    
    // Update the QListWidgetItem data directly
    item->setData(Qt::UserRole, QVariant::fromValue(message));
    
    // Clear the playing index
    currentPlayingVoiceIndex_ = QPersistentModelIndex();
    
    // Force repaint
    if (messageListWidget_) {
        messageListWidget_->viewport()->update();
    }
}

void MainWindow::setupMessageDisplayArea() {
    isScrolledToBottom_ = true;
    typingAnimationDots_ = 0;

    // Находим layout с messageBrowser
    QLayout *mainLayout = ui->centralwidget->layout();
    QVBoxLayout *messageLayout = nullptr;

    for (int i = 0; i < mainLayout->count(); ++i) {
        QLayoutItem *item = mainLayout->itemAt(i);
        if (item && item->layout()) {
            QVBoxLayout *vLayout = qobject_cast<QVBoxLayout *>(item->layout());
            if (vLayout) {
                for (int j = 0; j < vLayout->count(); ++j) {
                    QLayoutItem *childItem = vLayout->itemAt(j);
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
    QWidget *messageAreaContainer = new QWidget(this);
    messageAreaContainer->setStyleSheet("background-color: transparent;");
    QVBoxLayout *containerLayout = new QVBoxLayout(messageAreaContainer);
    containerLayout->setContentsMargins(0, 0, 0, 0);
    containerLayout->setSpacing(0);

    // Typing indicator container with animated dots and text (Requirements MI2.4-MI2.5, MI4.3)
    QWidget *typingContainer = new QWidget(messageAreaContainer);
    typingContainer->setStyleSheet(QString(
        "QWidget {"
        "background-color: %1;"
        "border-bottom: 1px solid %2;"
        "}"
    ).arg(StyleEngine::secondaryBackground(isDarkTheme_), StyleEngine::borderColor(isDarkTheme_)));

    QHBoxLayout *typingLayout = new QHBoxLayout(typingContainer);
    typingLayout->setContentsMargins(16, 8, 16, 8);
    typingLayout->setSpacing(8);

    // Animated typing indicator (three dots with wave effect)
    typingIndicator_ = new TypingIndicator(typingContainer);
    typingIndicator_->setDarkTheme(isDarkTheme_);
    typingIndicator_->setDotSize(6);
    typingIndicator_->setSpacing(3);
    typingIndicator_->setPulseEnabled(true);
    typingLayout->addWidget(typingIndicator_);

    // Typing text label (shows who is typing)
    typingIndicatorLabel_ = new QLabel(typingContainer);
    typingIndicatorLabel_->setStyleSheet(QString(
            "QLabel {"
            "color: %1;"
            "font-size: %2px;"
            "font-family: %3;"
            "font-style: italic;"
            "background-color: transparent;"
            "}"
        ).arg(StyleEngine::secondaryText(isDarkTheme_))
        .arg(Typography::FONT_SIZE_SM)
        .arg(Typography::FONT_FAMILY));
    typingLayout->addWidget(typingIndicatorLabel_);
    typingLayout->addStretch();

    typingContainer->hide();

    // Typing animation timer (for legacy text animation)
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
        QScrollBar *scrollBar = ui->messageBrowser->verticalScrollBar();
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
        QLayoutItem *item = messageLayout->itemAt(i);
        if (item && item->widget() == ui->messageBrowser) {
            browserIndex = i;
            break;
        }
    }

    if (browserIndex >= 0) {
        // Убираем messageBrowser из старого layout
        messageLayout->takeAt(browserIndex);

        // Добавляем в контейнер (typingContainer вместо typingIndicatorLabel_)
        containerLayout->addWidget(typingContainer);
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

void MainWindow::showJumpToLatestButton() {
    if (!jumpToLatestButton_->isVisible()) {
        jumpToLatestButton_->show();

        // Пересчитываем позицию
        int x = (ui->messageBrowser->width() - jumpToLatestButton_->width()) / 2;
        int y = ui->messageBrowser->height() - jumpToLatestButton_->height() - 16;
        jumpToLatestButton_->move(x, y);

        // Анимация появления
        QGraphicsOpacityEffect *effect = new QGraphicsOpacityEffect(jumpToLatestButton_);
        jumpToLatestButton_->setGraphicsEffect(effect);
        QPropertyAnimation *anim = new QPropertyAnimation(effect, "opacity");
        anim->setDuration(150);
        anim->setStartValue(0.0);
        anim->setEndValue(1.0);
        anim->start(QAbstractAnimation::DeleteWhenStopped);
    }
}

void MainWindow::hideJumpToLatestButton() {
    if (jumpToLatestButton_->isVisible()) {
        QGraphicsOpacityEffect *effect = qobject_cast<QGraphicsOpacityEffect *>(jumpToLatestButton_->graphicsEffect());
        if (!effect) {
            effect = new QGraphicsOpacityEffect(jumpToLatestButton_);
            jumpToLatestButton_->setGraphicsEffect(effect);
        }

        QPropertyAnimation *anim = new QPropertyAnimation(effect, "opacity");
        anim->setDuration(150);
        anim->setStartValue(1.0);
        anim->setEndValue(0.0);
        connect(anim, &QPropertyAnimation::finished, [this]() {
            jumpToLatestButton_->hide();
        });
        anim->start(QAbstractAnimation::DeleteWhenStopped);
    }
}

void MainWindow::scrollToBottom() {
    QScrollBar *scrollBar = ui->messageBrowser->verticalScrollBar();
    if (scrollBar) {
        QPropertyAnimation *anim = new QPropertyAnimation(scrollBar, QByteArray("value"));
        anim->setDuration(300);
        anim->setStartValue(scrollBar->value());
        anim->setEndValue(scrollBar->maximum());
        anim->setEasingCurve(QEasingCurve::OutQuad);
        anim->start(QAbstractAnimation::DeleteWhenStopped);
    }

    isScrolledToBottom_ = true;
    hideJumpToLatestButton();
}

void MainWindow::updateTypingAnimation() {
    // Get typing container (parent of typingIndicator_)
    QWidget *typingContainer = typingIndicator_ ? typingIndicator_->parentWidget() : nullptr;

    if (typingUsers_.isEmpty()) {
        if (typingContainer) {
            typingContainer->hide();
        }
        if (typingIndicator_) {
            typingIndicator_->stop();
        }
        typingAnimationTimer_->stop();
        return;
    }

    // Update text label (animated dots are handled by TypingIndicator component)
    QString text;
    if (typingUsers_.size() == 1) {
        text = QString("%1 is typing").arg(typingUsers_[0]);
    } else if (typingUsers_.size() == 2) {
        text = QString("%1 and %2 are typing").arg(typingUsers_[0], typingUsers_[1]);
    } else {
        text = QString("%1 people are typing").arg(typingUsers_.size());
    }

    if (typingIndicatorLabel_) {
        typingIndicatorLabel_->setText(text);
    }
}

// Функция для получения цвета аватара из строки
QString getAvatarColor(const std::string &colorStr) {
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
QString createAvatarHtml(const QString &name, const QString &color, int size = 32) {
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

// Функция для создания разделителя дат (Requirement 5.7)
QString MainWindow::createDateSeparatorHtml(const QDate &date) const {
    bool isDark = isDarkTheme_;
    QString bgColor = isDark ? ThemePalette::DARK_SECONDARY_BG : ThemePalette::LIGHT_SECONDARY_BG;
    QString textColor = isDark ? ThemePalette::DARK_TEXT_SECONDARY : ThemePalette::LIGHT_TEXT_SECONDARY;

    QString dateStr = date.toString("dd MMMM yyyy");

    return QString(
                "<div style='text-align: center; margin: 24px 0;'>"
                "<span style='background-color: %1; color: %2; padding: 6px 12px; "
                "border-radius: 12px; font-size: %3px; font-weight: %4; "
                "font-family: %5;'>%6</span>"
                "</div>"
            ).arg(bgColor)
            .arg(textColor)
            .arg(Typography::FONT_SIZE_SM)
            .arg(Typography::FONT_WEIGHT_MEDIUM)
            .arg(Typography::FONT_FAMILY)
            .arg(dateStr);
}

// Функция для показа анимации реакции (Requirement MI2.6)
// Float up + fade out за 1s
void MainWindow::showReactionAnimation(const QString &emoji, const QPoint &position) {
    // Create reaction animation widget
    ReactionAnimation *reaction = new ReactionAnimation(this);

    // Map position to global coordinates if needed
    QPoint globalPos = ui->messageBrowser->mapToGlobal(position);
    QPoint localPos = mapFromGlobal(globalPos);

    // Show reaction with float up + fade out animation
    // Duration: 1000ms (MI2.6)
    reaction->showReaction(emoji, localPos, AnimationConfig::REACTION_DURATION);
}

// Функция для создания современного message bubble
// isDark parameter added for theme-aware styling (Requirements 4.1-4.5)
QString createMessageBubbleHtml(
    const QString &text,
    const QString &senderName,
    const QString &avatarColor,
    const QString &time,
    bool isOwn,
    bool showAvatar,
    bool /*isGroupChat*/,
    const QString &replyContext = "",
    bool isRead = false,
    bool isDark = true
) {
    Q_UNUSED(avatarColor);

    QString containerStyle;
    QString textColor;
    QString statusHtml = "";

    // Get theme-aware colors (Requirements 4.2, 4.3, 4.4, 4.5)
    QString outgoingBg = StyleEngine::outgoingMessageColor(isDark);
    QString incomingBg = StyleEngine::incomingMessageColor(isDark);

    // Text colors based on theme
    QString outgoingTextColor = isDark ? "#FFFFFF" : ThemePalette::LIGHT_TEXT_PRIMARY;
    QString incomingTextColor = isDark ? "#E0E0E0" : ThemePalette::LIGHT_TEXT_PRIMARY;
    QString timeColor = isDark ? "rgba(255,255,255,0.6)" : "rgba(0,0,0,0.45)";
    QString nameColor = isDark ? "#7EB8E7" : "#3390C1"; // Accent color for sender name

    // Process text - escape HTML and convert newlines
    QString processedText = text.toHtmlEscaped().replace("\n", "<br>");

    // Reply context HTML
    QString replyHtml = "";
    if (!replyContext.isEmpty()) {
        QString replyBorderColor = isOwn ? "rgba(255,255,255,0.5)" : ThemePalette::ACCENT_PRIMARY;
        QString replyTextColor = isOwn ? "rgba(255,255,255,0.85)" : (isDark ? "#B0B0B0" : "#666666");

        replyHtml = QString(
            "<div style='"
            "border-left: 2px solid %1; "
            "padding-left: 8px; "
            "margin-bottom: 6px; "
            "font-size: 12px; "
            "color: %2; "
            "'>"
            "↩ %3"
            "</div>"
        ).arg(replyBorderColor, replyTextColor, replyContext.toHtmlEscaped());
    }

    // Delivery status for own messages
    if (isOwn) {
        statusHtml = createDeliveryStatusHtml(isRead);
    }

    QString bubbleHtml;

    if (isOwn) {
        // === OUTGOING MESSAGE (right aligned) ===
        textColor = outgoingTextColor;
        containerStyle = "margin: 4px 0; text-align: right; padding-right: 12px; padding-left: 25%;";

        // Border style for light theme
        QString borderStyle = isDark ? "" : "";
        QString shadowStyle = isDark
                                  ? "box-shadow: 0 1px 2px rgba(0,0,0,0.1);"
                                  : "box-shadow: 0 1px 2px rgba(0,0,0,0.06);";

        bubbleHtml = QString(
                    "<div style='"
                    "display: inline-block; "
                    "background-color: %1; "
                    "padding: 8px 12px 6px 12px; "
                    "border-radius: 18px 18px 4px 18px; "
                    "text-align: left; "
                    "max-width: 100%%; "
                    "%2"
                    "%3"
                    "'>"
                    "%4" // Reply context
                    "<div style='color: %5; font-size: 14px; line-height: 1.4; font-family: \"Segoe UI\", \"SF Pro Text\", sans-serif;'>%6</div>"
                    "<div style='text-align: right; margin-top: 4px;'>"
                    "<span style='font-size: 11px; color: %7;'>%8</span>"
                    "%9" // Status
                    "</div>"
                    "</div>"
                ).arg(outgoingBg)
                .arg(borderStyle)
                .arg(shadowStyle)
                .arg(replyHtml)
                .arg(textColor)
                .arg(processedText)
                .arg(timeColor)
                .arg(time)
                .arg(statusHtml);
    } else {
        // === INCOMING MESSAGE (left aligned) ===
        textColor = incomingTextColor;
        containerStyle = "margin: 4px 0; text-align: left; padding-left: 12px; padding-right: 25%;";

        // Border and shadow for light theme
        QString borderStyle = isDark ? "" : "border: 1px solid #E5E5E5; ";
        QString shadowStyle = isDark
                                  ? "box-shadow: 0 1px 2px rgba(0,0,0,0.15);"
                                  : "box-shadow: 0 1px 2px rgba(0,0,0,0.06);";

        // Sender name header (only for incoming messages)
        QString nameHtml = "";
        if (showAvatar && !senderName.isEmpty()) {
            nameHtml = QString(
                "<div style='font-size: 13px; font-weight: 600; color: %1; margin-bottom: 4px;'>%2</div>"
            ).arg(nameColor, senderName.toHtmlEscaped());
        }

        bubbleHtml = QString(
                    "<div style='"
                    "display: inline-block; "
                    "background-color: %1; "
                    "padding: 8px 12px 6px 12px; "
                    "border-radius: 18px 18px 18px 4px; "
                    "text-align: left; "
                    "max-width: 100%%; "
                    "%2"
                    "%3"
                    "'>"
                    "%4" // Sender name
                    "%5" // Reply context
                    "<div style='color: %6; font-size: 14px; line-height: 1.4; font-family: \"Segoe UI\", \"SF Pro Text\", sans-serif;'>%7</div>"
                    "<div style='text-align: right; margin-top: 4px;'>"
                    "<span style='font-size: 11px; color: %8;'>%9</span>"
                    "</div>"
                    "</div>"
                ).arg(incomingBg)
                .arg(borderStyle)
                .arg(shadowStyle)
                .arg(nameHtml)
                .arg(replyHtml)
                .arg(textColor)
                .arg(processedText)
                .arg(timeColor)
                .arg(time);
    }

    return QString("<div style='%1'>%2</div>").arg(containerStyle, bubbleHtml);
}

void MainWindow::loadChats() {
    try {
        availableChats_ = client_->getChats();
        ui->chatListWidget->clear();

        if (availableChats_.empty()) {
            qDebug() << "[MainWindow] No chats found";
            // Показываем Empty State
            QListWidgetItem *emptyItem = new QListWidgetItem(
                "No conversations yet\nStart a new conversation or add friends");
            emptyItem->setFlags(Qt::NoItemFlags); // Не выбираемый
            emptyItem->setTextAlignment(Qt::AlignCenter);
            ui->chatListWidget->addItem(emptyItem);
            return;
        }

        qDebug() << "[MainWindow] Loading" << availableChats_.size() << "chats";
    } catch (const std::exception &e) {
        qWarning() << "[MainWindow] Error loading chats:" << e.what();
        QMessageBox::warning(this, "Error", QString("Failed to load chats: %1").arg(e.what()));
        return;
    }

    for (const auto &chat: availableChats_) {
        QString name;
        QString avatarColor = "#5865F2";
        QString lastMessage = "";
        QString lastMessageTime = "";

        if (chat.type == ChatType::DIRECT) {
            // Для DIRECT чатов всегда используем имя собеседника
            std::string myId = client_->getCurrentUser().id;
            bool foundOther = false;
            for (const auto &p: chat.participants) {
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
                const auto &lastMsg = messages[0];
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

        QListWidgetItem *item = new QListWidgetItem(itemText);
        item->setData(Qt::UserRole, QString::fromStdString(chat.id));

        // Дополнительные данные для кастомного делегата
        item->setData(Qt::UserRole + 1, avatarColor); // Avatar color
        item->setData(Qt::UserRole + 2, false); // Online status (будет обновляться при событиях)
        item->setData(Qt::UserRole + 3, 0); // Unread count (можно добавить позже)

        // Проверяем онлайн статус для участников чата
        bool hasOnlineUser = false;
        if (chat.type == ChatType::DIRECT) {
            std::string myId = client_->getCurrentUser().id;
            for (const auto &p: chat.participants) {
                if (p.id != myId) {
                    if (onlineUsers_.contains(QString::fromStdString(p.id))) {
                        hasOnlineUser = true;
                        break;
                    }
                }
            }
        } else {
            // Для групповых чатов проверяем всех участников
            for (const auto &p: chat.participants) {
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

void MainWindow::loadMessages(const std::string &chatId) {
    qDebug() << "[MainWindow] loadMessages called for chatId:" << QString::fromStdString(chatId);
    qDebug() << "[MainWindow] messageListWidget_:" << (messageListWidget_ ? "valid" : "nullptr");
    qDebug() << "[MainWindow] messageDelegate_:" << (messageDelegate_ ? "valid" : "nullptr");
    qDebug() << "[MainWindow] messageModel_:" << (messageModel_ ? "valid" : "nullptr");

    // Use new styled message list widget for all messages (Requirements MS1-MS11)
    // Hide the old HTML-based message browser
    ui->messageBrowser->hide();

    // Show and clear the new styled message list widget
    if (messageListWidget_) {
        messageListWidget_->clear();
        messageListWidget_->show();
        messageListWidget_->raise(); // Ensure it's on top
        qDebug() << "[MainWindow] messageListWidget_ shown, geometry:" << messageListWidget_->geometry();
    } else {
        qWarning() << "[MainWindow] messageListWidget_ is nullptr!";
        // Fallback to old messageBrowser
        ui->messageBrowser->show();
    }

    // Clear model
    if (messageModel_) {
        messageModel_->clear();
    }

    // Reset message grouping tracking (Requirement 5.5)
    lastDisplayedSenderId_.clear();
    lastDisplayedTimestamp_ = 0;

    // Reset date separator tracking (Requirement 5.7)
    lastDisplayedDate_ = QDate();

    if (chatId.empty()) {
        qDebug() << "[MainWindow] Cannot load messages: chatId is empty";
        return;
    }

    try {
        auto messages = client_->getMessages(chatId, 50, 0);
        qDebug() << "[MainWindow] Loaded" << messages.size() << "messages for chat" << QString::fromStdString(chatId);

        if (messages.empty()) {
            // Show empty state in messageListWidget
            if (messageListWidget_) {
                QListWidgetItem *emptyItem = new QListWidgetItem();
                emptyItem->setText("💬 No messages yet. Start the conversation!");
                emptyItem->setTextAlignment(Qt::AlignCenter);
                emptyItem->setFlags(emptyItem->flags() & ~Qt::ItemIsSelectable);
                messageListWidget_->addItem(emptyItem);
            }
            return;
        }

        // Reverse to display chronological order
        std::reverse(messages.begin(), messages.end());

        // Store messages for context menu
        std::map<std::string, Message> messageMap;

        // Определяем тип чата (group или direct)
        bool isGroupChat = false;
        for (const auto &chat: availableChats_) {
            if (chat.id == chatId) {
                isGroupChat = (chat.type == ChatType::GROUP);
                break;
            }
        }

        // Convert messages to MessageData and add to model
        QList<MessageData> messageDataList;
        std::string lastSenderId = "";
        QDateTime lastMessageTime;
        QDate lastMessageDate;

        for (const auto &msg: messages) {
            messageMap[msg.id] = msg;

            std::string senderName = "Unknown";
            bool isSelf = (msg.senderId == client_->getCurrentUser().id);

            if (isSelf) {
                senderName = client_->getCurrentUser().name;
            } else {
                for (const auto &chat: availableChats_) {
                    if (chat.id == chatId) {
                        for (const auto &p: chat.participants) {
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
            QString text = QString::fromStdString(msg.text).trimmed();

            // Если текст пустой, используем заглушку
            if (text.isEmpty()) {
                text = "(empty message)";
            }

            // Check if this is a voice message [VOICE:duration:base64data] (legacy format)
            // or a message with voiceData metadata (new format)
            bool isVoiceMessage = false;
            int voiceDuration = 0;
            QString voiceBase64;
            QString voiceFileId;
            QString voiceMimeType;

            // Check for new voice metadata format first
            if (msg.isVoiceMessage() && msg.voiceData.has_value()) {
                isVoiceMessage = true;
                voiceDuration = msg.voiceData->durationSecs;
                voiceFileId = QString::fromStdString(msg.voiceData->fileId);
                voiceMimeType = QString::fromStdString(msg.voiceData->mimeType);

                // Create display text for voice message
                int mins = voiceDuration / 60;
                int secs = voiceDuration % 60;
                text = QString("🎤 Voice message (%1:%2)")
                        .arg(mins, 2, 10, QChar('0'))
                        .arg(secs, 2, 10, QChar('0'));
            } else {
                // Check for legacy [VOICE:duration:base64data] format
                QRegularExpression voiceRegex("^\\[VOICE:(\\d+):(.+)\\]$");
                QRegularExpressionMatch match = voiceRegex.match(text);
                if (match.hasMatch()) {
                    isVoiceMessage = true;
                    voiceDuration = match.captured(1).toInt();
                    voiceBase64 = match.captured(2);

                    // Create display text for voice message
                    int mins = voiceDuration / 60;
                    int secs = voiceDuration % 60;
                    text = QString("🎤 Voice message (%1:%2)")
                            .arg(mins, 2, 10, QChar('0'))
                            .arg(secs, 2, 10, QChar('0'));
                }
            }

            // Determine if this is first in sequence (Requirements MS11.1-MS11.4)
            bool isFirstInSequence = false;
            if (lastSenderId.empty() || lastSenderId != msg.senderId) {
                isFirstInSequence = true;
            } else {
                // First in sequence if more than 5 minutes passed
                qint64 timeDiff = msg.timestamp - lastMessageTime.toMSecsSinceEpoch();
                isFirstInSequence = (timeDiff > 5 * 60 * 1000); // 5 minutes
            }

            // Create MessageData for new styled rendering
            MessageData msgData;
            msgData.senderId = QString::fromStdString(msg.senderId);
            msgData.senderName = QString::fromStdString(senderName);
            msgData.content = text;
            msgData.plainText = text;
            msgData.timestamp = msgDateTime;
            msgData.direction = isSelf ? MessageDirection::Outgoing : MessageDirection::Incoming;
            msgData.status = MessageStatus::Read; // Default to read for loaded messages
            msgData.type = isVoiceMessage ? MessageType::Voice : MessageType::Text;
            msgData.isFirstInSequence = isFirstInSequence;

            // Store voice data for playback
            if (isVoiceMessage) {
                msgData.voiceData = voiceBase64; // Legacy Base64 data
                msgData.voiceFileId = voiceFileId; // New file-based ID
                msgData.voiceMimeType = voiceMimeType;
                msgData.voiceDuration = voiceDuration;
            }

            messageDataList.append(msgData);

            // Update tracking for grouping
            lastSenderId = msg.senderId;
            lastMessageTime = msgDateTime;
            lastMessageDate = msgDateTime.date();
        }

        // Store last sender info for real-time message grouping (Requirement 5.5)
        lastDisplayedSenderId_ = QString::fromStdString(lastSenderId);
        lastDisplayedTimestamp_ = lastMessageTime.toMSecsSinceEpoch();

        // Store last date for real-time date separator (Requirement 5.7)
        lastDisplayedDate_ = lastMessageDate;

        // Add messages to model
        if (messageModel_) {
            messageModel_->addMessages(messageDataList);
        }

        // Add items to list widget using MessageDelegate
        if (messageListWidget_ && messageDelegate_) {
            for (int i = 0; i < messageDataList.size(); ++i) {
                const MessageData &msgData = messageDataList[i];

                QListWidgetItem *item = new QListWidgetItem();
                item->setData(Qt::UserRole, QVariant::fromValue(msgData));

                // Calculate size hint manually based on content
                // Use a reasonable default height that will be adjusted by delegate
                int viewportWidth = messageListWidget_->viewport()->width();
                if (viewportWidth <= 0) viewportWidth = 400; // Default width

                // Estimate height based on content length
                int estimatedHeight = 80; // Base height for bubble + margins
                if (msgData.shouldShowSenderName()) {
                    estimatedHeight += 20; // Add space for sender name
                }
                // Add more height for longer messages
                int textLength = msgData.content.length();
                if (textLength > 50) {
                    estimatedHeight += (textLength / 50) * 20;
                }

                item->setSizeHint(QSize(viewportWidth, estimatedHeight));

                messageListWidget_->addItem(item);
            }

            qDebug() << "[MainWindow] Added" << messageListWidget_->count() << "items to messageListWidget_";
            qDebug() << "[MainWindow] messageListWidget_ visible:" << messageListWidget_->isVisible();
            qDebug() << "[MainWindow] messageListWidget_ geometry:" << messageListWidget_->geometry();

            // Force update to recalculate sizes
            messageListWidget_->doItemsLayout();

            // Scroll to bottom
            QTimer::singleShot(50, [this]() {
                if (messageListWidget_) {
                    messageListWidget_->scrollToBottom();
                }
            });
        }

        qDebug() << "[MainWindow] Loaded" << messageDataList.size() << "messages with new styled rendering";
    } catch (const std::exception &e) {
        qWarning() << "[MainWindow] Error processing messages:" << e.what();
        // Show error in messageListWidget
        if (messageListWidget_) {
            QListWidgetItem *errorItem = new QListWidgetItem();
            errorItem->setText(QString("Error: %1").arg(e.what()));
            errorItem->setForeground(QColor("#f04747"));
            messageListWidget_->addItem(errorItem);
        }
    }
}

void MainWindow::on_sendButton_clicked() {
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
        QPropertyAnimation *scaleAnim = new QPropertyAnimation(sendButtonNew_, "geometry");
        scaleAnim->setDuration(100);
        QRect original = sendButtonNew_->geometry();
        QRect scaled = QRect(
            original.x() + 2, original.y() + 2,
            original.width() - 4, original.height() - 4
        );
        scaleAnim->setStartValue(original);
        scaleAnim->setEndValue(scaled);
        scaleAnim->setEasingCurve(QEasingCurve::OutQuad);

        QPropertyAnimation *scaleBack = new QPropertyAnimation(sendButtonNew_, "geometry");
        scaleBack->setDuration(150);
        scaleBack->setStartValue(scaled);
        scaleBack->setEndValue(original);
        scaleBack->setEasingCurve(QEasingCurve::OutQuad);

        QSequentialAnimationGroup *group = new QSequentialAnimationGroup(this);
        group->addAnimation(scaleAnim);
        group->addAnimation(scaleBack);
        group->start(QAbstractAnimation::DeleteWhenStopped);
    }
}

void MainWindow::showReplyContext(const QString &replyToId, const QString &replyText, const QString &replySender) {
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

void MainWindow::on_chatListWidget_currentItemChanged(QListWidgetItem *current, QListWidgetItem *previous) {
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
        auto it = std::find_if(allUsers.begin(), allUsers.end(), [&](const User &u) {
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
            } catch (const std::exception &e) {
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

void MainWindow::onNewMessage(const QString &senderId, const QString &senderName, const QString &text,
                              qint64 timestamp) {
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

    // Check if this is a voice message [VOICE:duration:base64data]
    bool isVoiceMessage = false;
    int voiceDuration = 0;
    QString voiceBase64;

    QRegularExpression voiceRegex("^\\[VOICE:(\\d+):(.+)\\]$");
    QRegularExpressionMatch match = voiceRegex.match(trimmedText);
    if (match.hasMatch()) {
        isVoiceMessage = true;
        voiceDuration = match.captured(1).toInt();
        voiceBase64 = match.captured(2);

        // Create display text for voice message
        int mins = voiceDuration / 60;
        int secs = voiceDuration % 60;
        trimmedText = QString("🎤 Voice message (%1:%2)")
                .arg(mins, 2, 10, QChar('0'))
                .arg(secs, 2, 10, QChar('0'));

        qDebug() << "[MainWindow] Voice message detected, duration:" << voiceDuration << "seconds";
    }

    QDateTime msgDateTime = QDateTime::fromMSecsSinceEpoch(timestamp);

    qDebug() << "[MainWindow] New message:" << trimmedText.left(50) << "from" << senderName;
    bool isSelf = (senderId.toStdString() == client_->getCurrentUser().id);

    // Message grouping logic (Requirement 5.5, MS11.1-MS11.4)
    // Show sender name only for the first message in a group
    bool isFirstInSequence = false;
    if (lastDisplayedSenderId_.isEmpty() || lastDisplayedSenderId_ != senderId) {
        isFirstInSequence = true;
    } else {
        // First in sequence if more than 5 minutes passed
        qint64 timeDiff = timestamp - lastDisplayedTimestamp_;
        isFirstInSequence = (timeDiff > 5 * 60 * 1000); // 5 minutes
    }

    // Create MessageData for new styled rendering
    MessageData msgData;
    msgData.senderId = senderId;
    msgData.senderName = senderName;
    msgData.content = trimmedText;
    msgData.plainText = trimmedText;
    msgData.timestamp = msgDateTime;
    msgData.direction = isSelf ? MessageDirection::Outgoing : MessageDirection::Incoming;
    msgData.status = isSelf ? MessageStatus::Sent : MessageStatus::Read;
    msgData.type = isVoiceMessage ? MessageType::Voice : MessageType::Text;
    msgData.isFirstInSequence = isFirstInSequence;

    // Store voice data for playback
    if (isVoiceMessage) {
        msgData.voiceData = voiceBase64;
        msgData.voiceDuration = voiceDuration;
    }

    // Update tracking variables for next message grouping
    lastDisplayedSenderId_ = senderId;
    lastDisplayedTimestamp_ = timestamp;
    lastDisplayedDate_ = msgDateTime.date();

    // Add to model
    if (messageModel_) {
        messageModel_->addMessage(msgData);
    }

    // Add to list widget using MessageDelegate
    if (messageListWidget_ && messageDelegate_) {
        QListWidgetItem *item = new QListWidgetItem();
        item->setData(Qt::UserRole, QVariant::fromValue(msgData));

        // Calculate size hint using delegate
        QStyleOptionViewItem option;
        option.rect = QRect(0, 0, messageListWidget_->viewport()->width(), 100);
        QSize sizeHint = messageDelegate_->sizeHint(option, QModelIndex());
        item->setSizeHint(sizeHint);

        messageListWidget_->addItem(item);

        // Scroll to bottom with animation
        QTimer::singleShot(50, [this]() {
            if (messageListWidget_) {
                messageListWidget_->scrollToBottom();
            }
        });
    }

    // Обновляем список чатов для показа нового сообщения
    loadChats();
}

void MainWindow::onNewMessageWithVoice(const QString &senderId, const QString &senderName, const QString &text,
                                       qint64 timestamp,
                                       const QString &voiceFileId, const QString &voiceMimeType, int voiceDuration) {
    // Проверяем, что это сообщение для текущего чата
    if (currentChatId_.empty() || senderId.isEmpty()) {
        return;
    }

    QString trimmedText = text.trimmed();
    if (trimmedText.isEmpty()) {
        trimmedText = "(empty message)";
    }

    QDateTime msgDateTime = QDateTime::fromMSecsSinceEpoch(timestamp);

    qDebug() << "[MainWindow] New message with voice:" << trimmedText.left(50) << "from" << senderName;
    bool isSelf = (senderId.toStdString() == client_->getCurrentUser().id);

    // Message grouping logic (Requirement 5.5, MS11.1-MS11.4)
    bool isFirstInSequence = false;
    if (lastDisplayedSenderId_.isEmpty() || lastDisplayedSenderId_ != senderId) {
        isFirstInSequence = true;
    } else {
        qint64 timeDiff = timestamp - lastDisplayedTimestamp_;
        isFirstInSequence = (timeDiff > 5 * 60 * 1000);
    }

    // Create MessageData for new styled rendering
    MessageData msgData;
    msgData.senderId = senderId;
    msgData.senderName = senderName;
    msgData.content = trimmedText;
    msgData.plainText = trimmedText;
    msgData.timestamp = msgDateTime;
    msgData.direction = isSelf ? MessageDirection::Outgoing : MessageDirection::Incoming;
    msgData.status = isSelf ? MessageStatus::Sent : MessageStatus::Read;
    msgData.isFirstInSequence = isFirstInSequence;

    // Check if this is a voice message
    if (!voiceFileId.isEmpty()) {
        msgData.type = MessageType::Voice;
        msgData.voiceFileId = voiceFileId;
        msgData.voiceMimeType = voiceMimeType;
        msgData.voiceDuration = voiceDuration;
    } else {
        msgData.type = MessageType::Text;
    }

    // Update tracking variables for next message grouping
    lastDisplayedSenderId_ = senderId;
    lastDisplayedTimestamp_ = timestamp;
    lastDisplayedDate_ = msgDateTime.date();

    // Add to model
    if (messageModel_) {
        messageModel_->addMessage(msgData);
    }

    // Add to list widget using MessageDelegate
    if (messageListWidget_ && messageDelegate_) {
        QListWidgetItem *item = new QListWidgetItem();
        item->setData(Qt::UserRole, QVariant::fromValue(msgData));

        // Calculate size hint using delegate
        QStyleOptionViewItem option;
        option.rect = QRect(0, 0, messageListWidget_->viewport()->width(), 100);
        QSize sizeHint = messageDelegate_->sizeHint(option, QModelIndex());
        item->setSizeHint(sizeHint);

        messageListWidget_->addItem(item);

        // Scroll to bottom with animation
        QTimer::singleShot(50, [this]() {
            if (messageListWidget_) {
                messageListWidget_->scrollToBottom();
            }
        });
    }

    // Обновляем список чатов для показа нового сообщения
    loadChats();
}

void MainWindow::onCreateChat() {
    // Создание группового чата с современным Telegram-style дизайном
    // Личные чаты создаются через поиск пользователей в панели контактов

    QDialog dialog(this);
    dialog.setWindowTitle("Create Group Chat");
    dialog.setMinimumSize(420, 520);
    dialog.setMaximumSize(500, 650);

    // Telegram-style дизайн
    QString primaryBg = StyleEngine::primaryBackground(isDarkTheme_);
    QString secondaryBg = StyleEngine::secondaryBackground(isDarkTheme_);
    QString surfaceColor = StyleEngine::surfaceColor(isDarkTheme_);
    QString borderColor = StyleEngine::borderColor(isDarkTheme_);
    QString textPrimary = StyleEngine::primaryText(isDarkTheme_);
    QString textSecondary = StyleEngine::secondaryText(isDarkTheme_);
    QString hoverColor = StyleEngine::hoverColor(isDarkTheme_);
    QString selectedColor = StyleEngine::selectedColor(isDarkTheme_);

    dialog.setStyleSheet(QString(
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
            "QListWidget {"
            "  background-color: %4;"
            "  color: %2;"
            "  border: none;"
            "  border-radius: 12px;"
            "  padding: 4px;"
            "  outline: none;"
            "  font-size: 15px;"
            "}"
            "QListWidget::item {"
            "  padding: 12px 14px;"
            "  border-radius: 8px;"
            "  margin: 2px 4px;"
            "  color: %2;"
            "}"
            "QListWidget::item:hover { background-color: %8; color: %2; }"
            "QListWidget::item:selected { background-color: %9; color: #000000; }"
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
            "QPushButton#primaryBtn:hover { background-color: %10; }"
            "QPushButton#primaryBtn:pressed { background-color: %11; }"
            "QPushButton#primaryBtn:disabled { background-color: %12; color: %7; }"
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
        .arg(ThemePalette::ACCENT_PRIMARY, textSecondary, hoverColor, selectedColor)
        .arg(ThemePalette::ACCENT_HOVER, ThemePalette::ACCENT_PRESSED, borderColor));

    QVBoxLayout *layout = new QVBoxLayout(&dialog);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(16);

    // Заголовок с иконкой
    QHBoxLayout *headerLayout = new QHBoxLayout();
    headerLayout->setSpacing(12);

    // Иконка группы
    QLabel *iconLabel = new QLabel(&dialog);
    QPixmap groupIcon(48, 48);
    groupIcon.fill(Qt::transparent);
    QPainter iconPainter(&groupIcon);
    iconPainter.setRenderHint(QPainter::Antialiasing);
    iconPainter.setPen(QPen(QColor(ThemePalette::ACCENT_PRIMARY), 2.5));
    iconPainter.setBrush(Qt::NoBrush);
    // Два человечка
    iconPainter.drawEllipse(10, 8, 12, 12);
    iconPainter.drawArc(6, 22, 20, 14, 0, 180 * 16);
    iconPainter.drawEllipse(26, 8, 12, 12);
    iconPainter.drawArc(22, 22, 20, 14, 0, 180 * 16);
    iconLabel->setPixmap(groupIcon);
    iconLabel->setFixedSize(48, 48);
    headerLayout->addWidget(iconLabel);

    QVBoxLayout *titleLayout = new QVBoxLayout();
    titleLayout->setSpacing(4);
    QLabel *titleLabel = new QLabel("Create Group Chat", &dialog);
    titleLabel->setStyleSheet(QString("font-size: %1px; font-weight: 600; color: %2;")
        .arg(Typography::FONT_SIZE_XL).arg(textPrimary));
    QLabel *subtitleLabel = new QLabel("Add members to start a group conversation", &dialog);
    subtitleLabel->setStyleSheet(QString("font-size: %1px; color: %2;")
        .arg(Typography::FONT_SIZE_SM).arg(textSecondary));
    titleLayout->addWidget(titleLabel);
    titleLayout->addWidget(subtitleLabel);
    headerLayout->addLayout(titleLayout);
    headerLayout->addStretch();
    layout->addLayout(headerLayout);

    layout->addSpacing(8);

    // Название группы
    QLabel *nameLabel = new QLabel("Group Name", &dialog);
    nameLabel->setStyleSheet(QString("font-size: %1px; font-weight: 500; color: %2;")
        .arg(Typography::FONT_SIZE_SM).arg(textSecondary));
    layout->addWidget(nameLabel);

    QLineEdit *nameEdit = new QLineEdit(&dialog);
    nameEdit->setPlaceholderText("Enter group name...");
    nameEdit->setMinimumHeight(44);
    layout->addWidget(nameEdit);

    layout->addSpacing(8);

    // Поиск участников
    QLabel *searchLabel = new QLabel("Add Members", &dialog);
    searchLabel->setStyleSheet(QString("font-size: %1px; font-weight: 500; color: %2;")
        .arg(Typography::FONT_SIZE_SM).arg(textSecondary));
    layout->addWidget(searchLabel);

    QLineEdit *searchEdit = new QLineEdit(&dialog);
    searchEdit->setPlaceholderText("Search users...");
    searchEdit->setMinimumHeight(44);
    layout->addWidget(searchEdit);

    // Список пользователей
    QListWidget *resultsList = new QListWidget(&dialog);
    resultsList->setSelectionMode(QAbstractItemView::MultiSelection);
    resultsList->setMinimumHeight(180);
    layout->addWidget(resultsList);

    // Счётчик выбранных
    QLabel *selectedLabel = new QLabel("0 members selected", &dialog);
    selectedLabel->setStyleSheet(QString("font-size: %1px; color: %2;")
        .arg(Typography::FONT_SIZE_SM).arg(textSecondary));
    selectedLabel->setAlignment(Qt::AlignRight);
    layout->addWidget(selectedLabel);

    layout->addStretch();

    // Кнопки
    QHBoxLayout *buttonLayout = new QHBoxLayout();
    buttonLayout->setSpacing(12);

    QPushButton *cancelButton = new QPushButton("Cancel", &dialog);
    cancelButton->setObjectName("secondaryBtn");
    cancelButton->setMinimumHeight(44);
    cancelButton->setCursor(Qt::PointingHandCursor);

    QPushButton *createButton = new QPushButton("Create Group", &dialog);
    createButton->setObjectName("primaryBtn");
    createButton->setMinimumHeight(44);
    createButton->setEnabled(false);
    createButton->setCursor(Qt::PointingHandCursor);

    buttonLayout->addWidget(cancelButton);
    buttonLayout->addWidget(createButton);
    layout->addLayout(buttonLayout);

    // Загружаем всех пользователей
    std::vector<User> allUsers = client_->getAllUsers(true);
    std::vector<User> filteredUsers = allUsers;

    auto updateCreateButton = [&]() {
        int selectedCount = resultsList->selectedItems().size();
        selectedLabel->setText(QString("%1 member%2 selected")
            .arg(selectedCount)
            .arg(selectedCount == 1 ? "" : "s"));
        createButton->setEnabled(selectedCount >= 1);
    };

    auto updateResults = [&]() {
        resultsList->clear();
        QString query = searchEdit->text().trimmed().toLower();

        filteredUsers.clear();
        if (query.isEmpty()) {
            filteredUsers = allUsers;
        } else {
            for (const auto &u: allUsers) {
                if (QString::fromStdString(u.name).toLower().contains(query)) {
                    filteredUsers.push_back(u);
                }
            }
        }

        for (const auto &u: filteredUsers) {
            QString name = QString::fromStdString(u.name);
            QString status = onlineUsers_.contains(QString::fromStdString(u.id)) ? "🟢 " : "";
            QListWidgetItem *item = new QListWidgetItem(QString("%1%2").arg(status, name));
            item->setData(Qt::UserRole, QString::fromStdString(u.id));
            resultsList->addItem(item);
        }

        updateCreateButton();
    };

    connect(searchEdit, &QLineEdit::textChanged, [&]() { updateResults(); });
    connect(resultsList, &QListWidget::itemSelectionChanged, [&]() { updateCreateButton(); });

    connect(createButton, &QPushButton::clicked, [&]() {
        auto selected = resultsList->selectedItems();
        if (selected.isEmpty()) {
            QMessageBox::warning(&dialog, "Error", "Please select at least one member for the group.");
            return;
        }

        Chat chat;
        chat.id = "";
        chat.type = ChatType::GROUP;
        chat.participants.push_back(client_->getCurrentUser());

        // Добавляем выбранных участников
        QStringList participantNames;
        for (auto *item: selected) {
            QString userId = item->data(Qt::UserRole).toString();
            auto it = std::find_if(allUsers.begin(), allUsers.end(), [&](const User &u) {
                return u.id == userId.toStdString();
            });
            if (it != allUsers.end()) {
                chat.participants.push_back(*it);
                participantNames << QString::fromStdString(it->name);
            }
        }

        // Устанавливаем имя группы
        QString groupName = nameEdit->text().trimmed();
        if (!groupName.isEmpty()) {
            chat.name = groupName.toStdString();
        } else {
            // Генерируем имя из участников
            if (participantNames.isEmpty()) {
                chat.name = "Group Chat";
            } else if (participantNames.size() <= 3) {
                chat.name = participantNames.join(", ").toStdString();
            } else {
                chat.name = (participantNames.mid(0, 3).join(", ") + " +" +
                             QString::number(participantNames.size() - 3)).toStdString();
            }
        }

        try {
            Chat created = client_->createChat(chat);
            loadChats();
            // Выбираем созданный чат
            for (int i = 0; i < ui->chatListWidget->count(); ++i) {
                if (ui->chatListWidget->item(i)->data(Qt::UserRole).toString().toStdString() == created.id) {
                    ui->chatListWidget->setCurrentRow(i);
                    break;
                }
            }
            dialog.accept();
        } catch (const std::exception &e) {
            QMessageBox::critical(&dialog, "Error", QString("Failed to create group: %1").arg(e.what()));
        }
    });

    connect(cancelButton, &QPushButton::clicked, &dialog, &QDialog::reject);

    updateResults();
    dialog.exec();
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

void MainWindow::handleTypingEvent(const Event &event) {
    try {
        json payload = json::parse(event.payload);
        std::string chatId = payload.value("chatId", "");
        std::string userId = payload.value("userId", "");
        bool isTyping = payload.value("isTyping", false);

        if (chatId != currentChatId_) return;
        if (userId == client_->getCurrentUser().id) return; // Don't show own typing

        // Get user name
        QString userName = "Someone";
        for (const auto &chat: availableChats_) {
            if (chat.id == chatId) {
                for (const auto &p: chat.participants) {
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
    // Get typing container (parent of typingIndicator_)
    QWidget *typingContainer = typingIndicator_ ? typingIndicator_->parentWidget() : nullptr;

    if (typingUsers_.isEmpty()) {
        // Hide typing indicator
        if (typingContainer) {
            typingContainer->hide();
        }
        if (typingIndicator_) {
            typingIndicator_->stop();
        }
        if (typingAnimationTimer_) {
            typingAnimationTimer_->stop();
        }
        statusBar()->showMessage("🟢 Connected", 0);
        return;
    }

    // Show typing indicator with animated dots (Requirements MI2.4-MI2.5)
    if (typingContainer) {
        typingContainer->show();
    }
    if (typingIndicator_) {
        typingIndicator_->start();
    }
    if (!typingAnimationTimer_->isActive()) {
        typingAnimationDots_ = 0;
        typingAnimationTimer_->start();
    }
    updateTypingAnimation();

    // Also update status bar
    QString typingText;
    if (typingUsers_.size() == 1) {
        typingText = QString("✍️ %1 is typing...").arg(typingUsers_.first());
    } else {
        typingText = QString("✍️ %1 are typing...").arg(typingUsers_.join(", "));
    }

    statusBar()->showMessage(typingText, 0);
}

void MainWindow::handleUserStatusEvent(const Event &event) {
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

void MainWindow::handleMessageEdited(const Event &event) {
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

void MainWindow::handleMessageDeleted(const Event &event) {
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
    QTimer *connectionCheckTimer = new QTimer(this);
    connectionCheckTimer->setInterval(1000); // Check every second
    connect(connectionCheckTimer, &QTimer::timeout, [this]() {
        if (!client_->isConnected() && !isReconnecting_) {
            statusBar()->showMessage("🔴 Disconnected - Reconnecting...", 0);
            isReconnecting_ = true;
            reconnectTimer_->start();
            // Show toast notification for disconnection (Requirements NT1.8)
            ToastManager::instance()->showWarning("Connection lost. Reconnecting...", this);
        } else if (client_->isConnected() && isReconnecting_) {
            statusBar()->showMessage("🟢 Connected", 0);
            isReconnecting_ = false;
            reconnectTimer_->stop();
            loadChats(); // Reload data after reconnection
            // Show toast notification for reconnection (Requirements NT1.7)
            ToastManager::instance()->showSuccess("Connected successfully!", this);

            // Offer to retry pending voice uploads (Requirement 8.3)
            offerRetryPendingUploads();
        }
    });
    connectionCheckTimer->start();

    // Check for pending uploads on startup
    checkPendingVoiceUploads();
}

void MainWindow::onReconnectTimer() {
    if (!client_->isConnected()) {
        try {
            if (client_->connect()) {
                // Re-authenticate - in real app, store credentials securely
                statusBar()->showMessage("🟢 Reconnected - Please login again", 0);
                // Show toast notification (Requirements NT1.7)
                ToastManager::instance()->showInfo("Reconnected. Please login again.", this);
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
    Chat *currentChat = nullptr;
    for (auto &chat: availableChats_) {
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
    for (const auto &p: currentChat->participants) {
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
    Chat *currentChat = nullptr;
    for (auto &chat: availableChats_) {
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
    for (const auto &u: allUsers) {
        bool isParticipant = false;
        for (const auto &p: currentChat->participants) {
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

        auto it = std::find_if(allUsers.begin(), allUsers.end(), [&](const User &u) {
            return u.name == selectedName.toStdString();
        });

        if (it != allUsers.end()) {
            try {
                client_->addChatParticipant(currentChatId_, it->id);
                loadChats();
                loadMessages(currentChatId_);
                QMessageBox::information(this, "Success", QString("Added %1 to the chat.").arg(selectedName));
            } catch (const std::exception &e) {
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
    Chat *currentChat = nullptr;
    for (auto &chat: availableChats_) {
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
    for (const auto &p: currentChat->participants) {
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
        for (const auto &p: currentChat->participants) {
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
            } catch (const std::exception &e) {
                QMessageBox::critical(this, "Error", QString("Failed to remove participant: %1").arg(e.what()));
            }
        }
    }
}

void MainWindow::onUserSearch(const QString &query) {
    QString searchText = query.trimmed();

    if (searchText.isEmpty()) {
        // Перезагружаем чаты чтобы показать все
        loadChats();
        return;
    }

    // Сначала ищем в существующих чатах
    bool foundInChats = false;
    for (int i = 0; i < ui->chatListWidget->count(); ++i) {
        QListWidgetItem *item = ui->chatListWidget->item(i);
        QString itemType = item->data(Qt::UserRole + 1).toString();
        if (itemType == "USER") {
            // Пропускаем элементы пользователей при поиске в чатах
            continue;
        }
        bool matches = item->text().contains(searchText, Qt::CaseInsensitive);
        item->setHidden(!matches);
        if (matches) foundInChats = true;
    }

    // Если не нашли в чатах, ищем пользователей на сервере
    if (!foundInChats) {
        try {
            std::vector<User> users = client_->searchUsers(searchText.toStdString());

            // Скрываем все элементы чатов
            for (int i = 0; i < ui->chatListWidget->count(); ++i) {
                QListWidgetItem *item = ui->chatListWidget->item(i);
                QString itemType = item->data(Qt::UserRole + 1).toString();
                if (itemType != "USER") {
                    item->setHidden(true);
                }
            }

            // Удаляем старые результаты поиска пользователей
            for (int i = ui->chatListWidget->count() - 1; i >= 0; --i) {
                QListWidgetItem *item = ui->chatListWidget->item(i);
                QString itemType = item->data(Qt::UserRole + 1).toString();
                if (itemType == "USER") {
                    delete ui->chatListWidget->takeItem(i);
                }
            }

            // Добавляем найденных пользователей
            for (const auto &user: users) {
                QString name = QString::fromStdString(user.name);
                bool isOnline = onlineUsers_.contains(QString::fromStdString(user.id));
                QString statusIndicator = isOnline ? "[Online] " : "";

                QListWidgetItem *item = new QListWidgetItem(statusIndicator + name);
                item->setData(Qt::UserRole, QString::fromStdString(user.id));
                item->setData(Qt::UserRole + 1, "USER"); // Помечаем как пользователя
                item->setData(Qt::UserRole + 2, isOnline); // Статус онлайн

                // Устанавливаем цвет текста в зависимости от статуса
                if (isOnline) {
                    item->setForeground(QColor(ThemePalette::ONLINE));
                }

                ui->chatListWidget->addItem(item);
            }

            if (users.empty()) {
                // Показываем сообщение что пользователи не найдены
                QListWidgetItem *noResultItem = new QListWidgetItem("No users found");
                noResultItem->setData(Qt::UserRole + 1, "INFO");
                noResultItem->setFlags(noResultItem->flags() & ~Qt::ItemIsSelectable);
                noResultItem->setForeground(QColor(StyleEngine::secondaryText(isDarkTheme_)));
                ui->chatListWidget->addItem(noResultItem);
            }
        } catch (const std::exception &e) {
            qWarning() << "[MainWindow] Error searching users:" << e.what();
        }
    }
}

void MainWindow::onCreateGroupChat() {
    // Теперь onCreateChat создаёт только групповые чаты
    onCreateChat();
}

void MainWindow::openProfileWindow() {
    if (!profileWindow_) {
        profileWindow_ = new ProfileWindow(client_, this);
        connect(profileWindow_, &ProfileWindow::userNameChanged, this, [this](const QString &newName) {
            setWindowTitle(QString("SimpleChat - %1").arg(newName));
            loadChats(); // Refresh to show new name
        });
    }
    profileWindow_->show();
    profileWindow_->raise();
    profileWindow_->activateWindow();
}

void MainWindow::openSettingsWindow() {
    if (!settingsWindow_) {
        settingsWindow_ = new SettingsWindow(client_, this);
        connect(settingsWindow_, &SettingsWindow::themeChanged, this, &MainWindow::applyGlobalTheme);
    }
    settingsWindow_->show();
    settingsWindow_->raise();
    settingsWindow_->activateWindow();
}

void MainWindow::applyGlobalTheme(bool isDark) {
    isDarkTheme_ = isDark;

    // Get colors from StyleEngine (Requirements 2.1-2.7, 3.1-3.6)
    QString primaryBg = StyleEngine::primaryBackground(isDark);
    QString secondaryBg = StyleEngine::secondaryBackground(isDark);
    QString surfaceColor = StyleEngine::surfaceColor(isDark);
    QString borderColor = StyleEngine::borderColor(isDark);
    QString textPrimary = StyleEngine::primaryText(isDark);
    QString textSecondary = StyleEngine::secondaryText(isDark);

    // Apply glassmorphism style to QMenu (Requirements CM1.1-CM1.9)
    QString contextMenuStyle = StyleEngine::contextMenuStyle(isDark);
    QString contextMenuItemStyle = StyleEngine::contextMenuItemStyle(isDark);

    // Update main window stylesheet (Requirement 1.3 - apply within 100ms)
    setStyleSheet(QString(
                      "QMainWindow {"
                      "background-color: %1;"
                      "}"
                      "QMenuBar {"
                      "background-color: %2;"
                      "color: %3;"
                      "border-bottom: 1px solid %4;"
                      "padding: 8px 12px;"
                      "font-size: %5px;"
                      "font-weight: %6;"
                      "font-family: %7;"
                      "}"
                      "QMenuBar::item {"
                      "background-color: transparent;"
                      "padding: 8px 16px;"
                      "border-radius: 6px;"
                      "margin: 0 2px;"
                      "}"
                      "QMenuBar::item:hover {"
                      "background-color: %8;"
                      "}"
                      "QMenuBar::item:selected {"
                      "background-color: %9;"
                      "color: #ffffff;"
                      "}"
                      "QStatusBar {"
                      "background-color: %2;"
                      "color: %10;"
                      "border-top: 1px solid %4;"
                      "padding: 6px 12px;"
                      "font-size: %11px;"
                      "font-family: %7;"
                      "}"
                  ).arg(primaryBg)
                  .arg(secondaryBg)
                  .arg(textPrimary)
                  .arg(borderColor)
                  .arg(Typography::FONT_SIZE_BASE)
                  .arg(Typography::FONT_WEIGHT_MEDIUM)
                  .arg(Typography::FONT_FAMILY)
                  .arg(surfaceColor)
                  .arg(ThemePalette::ACCENT_PRIMARY)
                  .arg(textSecondary)
                  .arg(Typography::FONT_SIZE_SM)
                  + contextMenuStyle + contextMenuItemStyle);

    // Update message browser
    ui->messageBrowser->setStyleSheet(QString(
            "QTextBrowser {"
            "background-color: %1;"
            "color: %2;"
            "border: none;"
            "padding: 16px;"
            "font-family: %3;"
            "font-size: %4px;"
            "selection-background-color: %5;"
            "selection-color: #ffffff;"
            "}"
            "QScrollBar:vertical {"
            "background-color: %1;"
            "width: 12px;"
            "border: none;"
            "border-radius: 6px;"
            "}"
            "QScrollBar::handle:vertical {"
            "background-color: %6;"
            "border-radius: 6px;"
            "min-height: 30px;"
            "margin: 2px;"
            "}"
            "QScrollBar::handle:vertical:hover {"
            "background-color: %7;"
            "}"
            "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {"
            "height: 0px;"
            "}"
        ).arg(primaryBg)
        .arg(textPrimary)
        .arg(Typography::FONT_FAMILY)
        .arg(Typography::FONT_SIZE_BASE)
        .arg(ThemePalette::ACCENT_PRIMARY)
        .arg(borderColor)
        .arg(textSecondary));

    // Update HTML stylesheet for messages
    ui->messageBrowser->document()->setDefaultStyleSheet(QString(
            "body { "
            "margin: 0; "
            "padding: 0; "
            "background-color: %1; "
            "color: %2; "
            "font-family: %3; "
            "font-size: %4px; "
            "line-height: 1.4; "
            "}"
        ).arg(primaryBg)
        .arg(textPrimary)
        .arg(Typography::FONT_FAMILY)
        .arg(Typography::FONT_SIZE_BASE));

    // Update contact list (Requirements 3.1, 3.2, 3.3, 3.4)
    // Light theme: bg=#F7F7F8, hover=#EBEBEB, selected=semi-transparent accent
    // Убираем правую границу для плавного перехода
    QString hoverColor = StyleEngine::hoverColor(isDark);
    QString selectedColor = StyleEngine::selectedColor(isDark);

    ui->chatListWidget->setStyleSheet(QString(
            "QListWidget {"
            "background-color: %1;"
            "color: %2;"
            "border: none;"
            "outline: none;"
            "padding: 8px;"
            "font-family: %4;"
            "}"
            "QListWidget::item {"
            "background-color: transparent;"
            "border-radius: 12px;"
            "min-height: 56px;"
            "margin: 4px 0px;"
            "}"
            "QListWidget::item:hover {"
            "background-color: %5;"
            "}"
            "QListWidget::item:selected {"
            "background-color: %6;"
            "}"
            "QScrollBar:vertical {"
            "background-color: %1;"
            "width: 12px;"
            "border-radius: 6px;"
            "}"
            "QScrollBar::handle:vertical {"
            "background-color: %3;"
            "border-radius: 6px;"
            "min-height: 30px;"
            "margin: 2px;"
            "}"
            "QScrollBar::handle:vertical:hover {"
            "background-color: %7;"
            "}"
            "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {"
            "height: 0px;"
            "}"
        ).arg(secondaryBg)
        .arg(textPrimary)
        .arg(borderColor)
        .arg(Typography::FONT_FAMILY)
        .arg(hoverColor)
        .arg(selectedColor)
        .arg(textSecondary));

    // Update message input container (Requirement L5.1)
    // Light theme: white background (#FFFFFF)
    // Убираем верхнюю границу для плавного перехода
    if (messageInputContainer_) {
        messageInputContainer_->setStyleSheet(QString(
            "QWidget {"
            "background-color: %1;"
            "border: none;"
            "}"
        ).arg(primaryBg));
    }

    // Update message input field (Requirement L5.2)
    // Light theme: background #F0F0F0 (surfaceInputColor), border-radius 24px
    QString surfaceInputColor = StyleEngine::surfaceInputColor(isDark);
    if (messageInputEdit_) {
        messageInputEdit_->setStyleSheet(QString(
                "QTextEdit {"
                "background-color: %1;"
                "color: %2;"
                "border: none;"
                "border-radius: 24px;"
                "padding: 12px 16px;"
                "font-size: %3px;"
                "font-family: %4;"
                "selection-background-color: %5;"
                "selection-color: #ffffff;"
                "}"
                "QTextEdit:focus {"
                "border: 1px solid %5;"
                "}"
            ).arg(surfaceInputColor)
            .arg(textPrimary)
            .arg(Typography::FONT_SIZE_BASE)
            .arg(Typography::FONT_FAMILY)
            .arg(ThemePalette::ACCENT_PRIMARY));
    }

    // Update buttons with theme-aware colors (Requirements L5.5, L5.6)
    // Light theme: icon buttons color #8E8E93 (textSecondary)
    // Hover: use hoverColor (#EBEBEB for light theme) for visible feedback
    if (attachButton_) {
        attachButton_->setStyleSheet(QString(
                "QPushButton {"
                "background-color: transparent;"
                "color: %1;"
                "border: none;"
                "border-radius: 8px;"
                "font-size: 20px;"
                "}"
                "QPushButton:hover {"
                "background-color: %2;"
                "color: %3;"
                "}"
            ).arg(textSecondary)
            .arg(hoverColor)
            .arg(textPrimary));
    }

    // Emoji button (Requirement L5.5)
    if (emojiButton_) {
        emojiButton_->setStyleSheet(QString(
                "QPushButton {"
                "background-color: transparent;"
                "color: %1;"
                "border: none;"
                "border-radius: 8px;"
                "font-size: 20px;"
                "}"
                "QPushButton:hover {"
                "background-color: %2;"
                "color: %3;"
                "}"
            ).arg(textSecondary)
            .arg(hoverColor)
            .arg(textPrimary));
    }

    // Voice button (Requirement L5.5)
    if (voiceButton_) {
        voiceButton_->setStyleSheet(QString(
                "QPushButton {"
                "background-color: transparent;"
                "color: %1;"
                "border: none;"
                "border-radius: 8px;"
                "font-size: 20px;"
                "}"
                "QPushButton:hover {"
                "background-color: %2;"
                "color: %3;"
                "}"
            ).arg(textSecondary)
            .arg(hoverColor)
            .arg(textPrimary));
    }

    // Update send button with accent color (Requirement L5.6)
    // Light theme: accent color #2AABEE
    if (sendButtonNew_) {
        sendButtonNew_->setStyleSheet(QString(
                "QPushButton {"
                "background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 %1, stop:1 %2);"
                "color: #ffffff;"
                "border: none;"
                "border-radius: 20px;"
                "font-size: 18px;"
                "font-weight: %3;"
                "}"
                "QPushButton:hover {"
                "background-color: %4;"
                "}"
                "QPushButton:pressed {"
                "background-color: %5;"
                "}"
                "QPushButton:disabled {"
                "background-color: %6;"
                "color: %7;"
                "}"
            ).arg(ThemePalette::ACCENT_PRIMARY)
            .arg(ThemePalette::ACCENT_LIGHT)
            .arg(Typography::FONT_WEIGHT_MEDIUM)
            .arg(ThemePalette::ACCENT_HOVER)
            .arg(ThemePalette::ACCENT_PRESSED)
            .arg(borderColor)
            .arg(textSecondary));
    }

    // Update ContactItemDelegate with new theme (Requirements D4.1-D4.5)
    if (contactDelegate_) {
        contactDelegate_->setIsDarkTheme(isDark);
        // Force repaint of contact list to apply new theme colors
        ui->chatListWidget->viewport()->update();
    }

    // Update search edit (Requirement 3.5)
    // Light theme: bg=#F0F0F0 (LIGHT_SURFACE_INPUT), rounded corners 18px
    // Note: surfaceInputColor already declared above

    if (searchEdit_) {
        searchEdit_->setStyleSheet(QString(
                "QLineEdit {"
                "background-color: %1;"
                "color: %2;"
                "border: none;"
                "border-radius: 18px;"
                "padding: 10px 16px;"
                "font-size: %3px;"
                "font-family: %4;"
                "}"
                "QLineEdit::placeholder {"
                "color: %5;"
                "}"
            ).arg(surfaceInputColor)
            .arg(textPrimary)
            .arg(Typography::FONT_SIZE_BASE)
            .arg(Typography::FONT_FAMILY)
            .arg(textSecondary));
    }

    // Update contact panel container
    if (QWidget *contactPanel = ui->chatListWidget->parentWidget()) {
        contactPanel->setStyleSheet(QString("background-color: %1;").arg(secondaryBg));

        // Update search widget container - убираем нижнюю границу для плавного перехода
        if (searchEdit_ && searchEdit_->parentWidget()) {
            searchEdit_->parentWidget()->setStyleSheet(QString(
                "QWidget {"
                "background-color: %1;"
                "}"
            ).arg(secondaryBg));
        }
    }

    // Title bar - без границы для плавного перехода (Requirements L7.1-L7.3)
    // Light theme: white background (#FFFFFF), accent text (#2AABEE), gradient icon
    // Dark theme: DARK_PRIMARY_BG (#17212B)
    QString titleBarBg = isDark ? ThemePalette::DARK_PRIMARY_BG : ThemePalette::LIGHT_PRIMARY_BG;

    // Update title bar
    if (titleBar_) {
        titleBar_->setStyleSheet(QString(
            "QWidget#titleBar {"
            "background-color: %1;"
            "border: none;"
            "}"
        ).arg(titleBarBg));

        // Обновляем иконку приложения (Requirement L7.3: gradient from #2AABEE to #6EC9F7)
        if (QLabel *iconLabel = titleBar_->findChild<QLabel *>()) {
            if (iconLabel != titleLabel_) {
                QPixmap iconPixmap(32, 32);
                iconPixmap.fill(Qt::transparent);
                QPainter iconPainter(&iconPixmap);
                iconPainter.setRenderHint(QPainter::Antialiasing);

                // Рисуем градиентный чат-пузырь
                QLinearGradient gradient(0, 0, 32, 32);
                gradient.setColorAt(0, QColor(ThemePalette::ACCENT_PRIMARY));
                gradient.setColorAt(1, QColor(ThemePalette::ACCENT_LIGHT));
                iconPainter.setBrush(gradient);
                iconPainter.setPen(Qt::NoPen);

                // Основной пузырь
                QPainterPath bubblePath;
                bubblePath.addRoundedRect(2, 2, 26, 22, 8, 8);
                bubblePath.moveTo(6, 22);
                bubblePath.lineTo(2, 30);
                bubblePath.lineTo(14, 22);
                iconPainter.drawPath(bubblePath);

                // Три точки внутри пузыря
                iconPainter.setBrush(Qt::white);
                iconPainter.drawEllipse(8, 10, 4, 4);
                iconPainter.drawEllipse(14, 10, 4, 4);
                iconPainter.drawEllipse(20, 10, 4, 4);

                iconLabel->setPixmap(iconPixmap);
            }
        }
    }

    // Title label styling (Requirement L7.2: text color ACCENT_PRIMARY #2AABEE)
    if (titleLabel_) {
        // Красивый заголовок с акцентным цветом для обеих тем
        titleLabel_->setStyleSheet(QString(
                "QLabel {"
                "font-size: %1px;"
                "font-weight: 700;"
                "color: %2;"
                "font-family: %3;"
                "background-color: transparent;"
                "letter-spacing: 0.5px;"
                "}"
            ).arg(Typography::FONT_SIZE_TITLE)
            .arg(ThemePalette::ACCENT_PRIMARY)
            .arg(Typography::FONT_FAMILY));
    }

    // Статус-бар скрыт, но обновляем стиль на случай если понадобится
    statusBar()->hide();

    // Update floating menu and trigger button for theme (Requirements 6.1-6.5)
    // Light theme: white background with light shadow, gray border
    // Dark theme: dark semi-transparent background with accent border
    QString menuBgColor = isDark ? "rgba(14, 22, 33, 0.95)" : "#FFFFFF";
    QString menuBorderColor = isDark ? "rgba(42, 171, 238, 0.4)" : ThemePalette::LIGHT_BORDER;
    QString menuShadow = isDark ? "" : "box-shadow: 0 2px 8px rgba(0, 0, 0, 0.15);";
    QString triggerBgColor = isDark ? "#0a0f14" : "#FFFFFF";
    QString triggerBorderColor = isDark ? "transparent" : ThemePalette::LIGHT_BORDER;
    // Light theme: transparent button background, semi-transparent accent hover (Requirement 6.4)
    QString menuBtnBgColor = isDark ? "rgba(43, 82, 120, 0.6)" : "transparent";
    QString menuBtnHoverColor = isDark ? "rgba(43, 82, 120, 0.9)" : "rgba(42, 171, 238, 0.15)";
    QString menuBtnPressedColor = isDark ? "rgba(42, 171, 238, 0.7)" : "rgba(42, 171, 238, 0.25)";
    // Light theme: accent color icons (Requirement 6.3, 6.5)
    QColor iconColor = isDark ? QColor("#FFFFFF") : QColor(ThemePalette::ACCENT_PRIMARY);

    // Update trigger button (Requirements 6.2, 6.5)
    // Light theme: white background with gray border, accent arrow
    if (menuTriggerBtn_) {
        menuTriggerBtn_->setStyleSheet(QString(
            "QWidget#menuTrigger {"
            "background-color: %1;"
            "border-radius: 8px;"
            "border: 1px solid %2;"
            "}"
        ).arg(triggerBgColor, triggerBorderColor));

        // Update arrow icon - accent color for light theme (Requirement 6.5)
        if (QLabel *arrowLabel = menuTriggerBtn_->findChild<QLabel *>()) {
            QPixmap arrowIcon(24, 24);
            arrowIcon.fill(Qt::transparent);
            QPainter arrowPainter(&arrowIcon);
            arrowPainter.setRenderHint(QPainter::Antialiasing);
            arrowPainter.setPen(QPen(iconColor, 2.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            arrowPainter.drawLine(15, 4, 8, 12);
            arrowPainter.drawLine(8, 12, 15, 20);
            arrowLabel->setPixmap(arrowIcon);
        }
    }

    // Update floating menu with glassmorphism (Requirements VE1.1-VE1.2, 6.1)
    // Use GlassWidget methods instead of stylesheet
    if (floatingMenu_) {
        // Cast to GlassWidget to access glassmorphism methods
        GlassWidget *glassMenu = qobject_cast<GlassWidget *>(floatingMenu_);
        if (glassMenu) {
            // Update glassmorphism colors based on theme
            if (isDark) {
                glassMenu->setBackgroundColor(QColor(14, 22, 33, 230)); // Dark semi-transparent
                glassMenu->setBorderColor(QColor(42, 171, 238, 100)); // Accent border
            } else {
                glassMenu->setBackgroundColor(QColor(255, 255, 255, 230)); // Light semi-transparent white
                glassMenu->setBorderColor(QColor(200, 200, 200, 150)); // Gray border
            }
            glassMenu->updateBlurredBackground();
        }

        // Update menu button styles (Requirements 6.3, 6.4)
        // Light theme: transparent background, semi-transparent accent hover
        QString menuBtnStyle = QString(
            "QPushButton {"
            "background-color: %1;"
            "border: none;"
            "border-radius: 22px;"
            "}"
            "QPushButton:hover {"
            "background-color: %2;"
            "}"
            "QPushButton:pressed {"
            "background-color: %3;"
            "}"
        ).arg(menuBtnBgColor, menuBtnHoverColor, menuBtnPressedColor);

        // Update all menu buttons and their icons
        auto updateMenuButton = [&](QPushButton *btn, std::function<void(QPainter &, const QColor &)> drawIcon) {
            if (btn) {
                btn->setStyleSheet(menuBtnStyle);
                QPixmap icon(32, 32);
                icon.fill(Qt::transparent);
                QPainter painter(&icon);
                painter.setRenderHint(QPainter::Antialiasing);
                drawIcon(painter, iconColor);
                btn->setIcon(QIcon(icon));
            }
        };

        // Plus icon
        updateMenuButton(menuNewChatBtn_, [](QPainter &p, const QColor &c) {
            p.setPen(QPen(c, 2.5));
            p.drawLine(16, 6, 16, 26);
            p.drawLine(6, 16, 26, 16);
        });

        // Profile icon
        updateMenuButton(menuProfileBtn_, [](QPainter &p, const QColor &c) {
            p.setPen(QPen(c, 2.0));
            p.setBrush(Qt::NoBrush);
            p.drawEllipse(11, 5, 10, 10);
            p.drawArc(6, 17, 20, 12, 0, 180 * 16);
        });

        // Settings icon (sun/gear)
        updateMenuButton(menuSettingsBtn_, [](QPainter &p, const QColor &c) {
            p.setPen(QPen(c, 2.0));
            p.setBrush(Qt::NoBrush);
            p.drawEllipse(10, 10, 12, 12);
            for (int i = 0; i < 8; i++) {
                double angle = i * 45 * M_PI / 180;
                int x1 = 16 + 8 * cos(angle);
                int y1 = 16 + 8 * sin(angle);
                int x2 = 16 + 11 * cos(angle);
                int y2 = 16 + 11 * sin(angle);
                p.drawLine(x1, y1, x2, y2);
            }
        });

        // About icon (i in circle)
        updateMenuButton(menuAboutBtn_, [](QPainter &p, const QColor &c) {
            p.setPen(QPen(c, 2.0));
            p.setBrush(Qt::NoBrush);
            p.drawEllipse(6, 6, 20, 20);
            p.drawLine(16, 13, 16, 22);
            p.drawPoint(16, 9);
        });
    }

    // Update input field container - убираем границу для плавного перехода
    if (messageInputContainer_) {
        messageInputContainer_->setStyleSheet(QString(
            "QWidget#inputAreaContainer {"
            "background-color: %1;"
            "border: none;"
            "}"
        ).arg(primaryBg));
    }

    // Update input field container (the rounded one) - Requirements D5.2
    // Dark theme: DARK_SURFACE (#1F2936), Light theme: semi-transparent
    if (QWidget *inputFieldContainer = messageInputContainer_
                                           ? messageInputContainer_->findChild<QWidget *>("inputFieldContainer")
                                           : nullptr) {
        QString inputBgColor = isDark ? ThemePalette::DARK_SURFACE : "rgba(0, 0, 0, 0.06)";
        inputFieldContainer->setStyleSheet(QString(
            "QWidget#inputFieldContainer {"
            "background-color: %1;"
            "border-radius: 24px;"
            "border: none;"
            "}"
        ).arg(inputBgColor));
    }

    // Update input area icon buttons - Requirements D5.5
    // Dark theme: DARK_TEXT_SECONDARY (#6C7883), Light theme: #707579
    QString iconBtnStyle = QString(
        "QPushButton {"
        "background-color: transparent;"
        "border: none;"
        "border-radius: 20px;"
        "}"
        "QPushButton:hover {"
        "background-color: %1;"
        "}"
    ).arg(isDark ? "rgba(255, 255, 255, 0.1)" : "rgba(0, 0, 0, 0.05)");

    QColor inputIconColor = isDark ? QColor(ThemePalette::DARK_TEXT_SECONDARY) : QColor("#707579");

    auto updateInputButton = [&](QPushButton *btn, std::function<void(QPainter &, const QColor &)> drawIcon) {
        if (btn) {
            btn->setStyleSheet(iconBtnStyle);
            QPixmap icon(28, 28);
            icon.fill(Qt::transparent);
            QPainter painter(&icon);
            painter.setRenderHint(QPainter::Antialiasing);
            drawIcon(painter, inputIconColor);
            btn->setIcon(QIcon(icon));
        }
    };

    // Attach button icon
    updateInputButton(attachButton_, [](QPainter &p, const QColor &c) {
        p.setPen(QPen(c, 1.8));
        p.setBrush(Qt::NoBrush);
        p.drawRoundedRect(6, 4, 16, 20, 2, 2);
        p.drawLine(6, 8, 22, 8);
        p.drawLine(14, 4, 14, 8);
    });

    // Emoji button icon
    updateInputButton(emojiButton_, [](QPainter &p, const QColor &c) {
        p.setPen(QPen(c, 1.8));
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(4, 4, 20, 20);
        p.drawPoint(10, 11);
        p.drawPoint(18, 11);
        p.drawArc(8, 12, 12, 8, -30 * 16, -120 * 16);
    });

    // Voice button icon (if not recording)
    if (voiceButton_ && !isRecordingVoice_) {
        updateInputButton(voiceButton_, [](QPainter &p, const QColor &c) {
            p.setPen(QPen(c, 1.8));
            p.setBrush(Qt::NoBrush);
            p.drawRoundedRect(10, 4, 8, 14, 4, 4);
            p.drawLine(8, 18, 8, 20);
            p.drawLine(20, 18, 20, 20);
            p.drawArc(8, 14, 12, 8, 0, 180 * 16);
            p.drawLine(14, 22, 14, 26);
            p.drawLine(10, 26, 18, 26);
        });
    }

    // Update message input text color
    if (messageInputEdit_) {
        messageInputEdit_->setStyleSheet(QString(
                "QTextEdit#messageInputEdit {"
                "background-color: transparent;"
                "color: %1;"
                "border: none;"
                "padding: 0px;"
                "font-size: %2px;"
                "font-family: %3;"
                "selection-background-color: %4;"
                "selection-color: #ffffff;"
                "}"
            ).arg(textPrimary)
            .arg(Typography::FONT_SIZE_BASE)
            .arg(Typography::FONT_FAMILY)
            .arg(ThemePalette::ACCENT_PRIMARY));
    }

    // Update central widget background
    if (ui->centralwidget) {
        ui->centralwidget->setStyleSheet(QString(
            "QWidget#centralwidget {"
            "background-color: %1;"
            "}"
        ).arg(primaryBg));
    }

    // Update message list widget and delegate theme (Requirements MS9.4, MS10.1-MS10.7)
    if (messageDelegate_) {
        messageDelegate_->setTheme(isDark);
    }
    if (messageListWidget_) {
        messageListWidget_->setStyleSheet(StyleEngine::messageListStyle(isDark));
        messageListWidget_->viewport()->update();
    }

    // Update visual effects components theme (Requirements MI2.4-MI2.5, MI4.3, NT1.2-NT1.3)
    if (typingIndicator_) {
        typingIndicator_->setDarkTheme(isDark);
    }

    // Update ToastManager theme for notifications (Requirements NT1.2-NT1.3)
    ToastManager::instance()->setDarkTheme(isDark);

    // Update VoicePlayer theme
    if (voicePlayer_) {
        voicePlayer_->setDarkTheme(isDark);
    }

    // Update typing indicator container style
    if (typingIndicator_ && typingIndicator_->parentWidget()) {
        QWidget *typingContainer = typingIndicator_->parentWidget();
        typingContainer->setStyleSheet(QString(
            "QWidget {"
            "background-color: %1;"
            "border-bottom: 1px solid %2;"
            "}"
        ).arg(secondaryBg, borderColor));
    }

    // Update typing label style
    if (typingIndicatorLabel_) {
        typingIndicatorLabel_->setStyleSheet(QString(
                "QLabel {"
                "color: %1;"
                "font-size: %2px;"
                "font-family: %3;"
                "font-style: italic;"
                "background-color: transparent;"
                "}"
            ).arg(textSecondary)
            .arg(Typography::FONT_SIZE_SM)
            .arg(Typography::FONT_FAMILY));
    }

    // Reload messages to apply new theme
    if (!currentChatId_.empty()) {
        loadMessages(currentChatId_);
    }
}

void MainWindow::showMessageContextMenu(const QPoint &pos, const QString &messageId, bool isOwnMessage) {
    // Create context menu with glassmorphism style (Requirements CM1.1-CM1.9)
    QMenu *contextMenu = new QMenu(this);
    contextMenu->setAttribute(Qt::WA_DeleteOnClose);

    // Apply glassmorphism style from StyleEngine (Requirements CM1.1-CM1.6)
    QString menuStyle = StyleEngine::contextMenuStyle(isDarkTheme_);
    QString itemStyle = StyleEngine::contextMenuItemStyle(isDarkTheme_);
    contextMenu->setStyleSheet(menuStyle + itemStyle);

    // Add shadow effect for elevation (Requirements VE2.3-VE2.4)
    QGraphicsDropShadowEffect *shadowEffect = new QGraphicsDropShadowEffect(contextMenu);
    shadowEffect->setBlurRadius(24);
    shadowEffect->setOffset(0, 8);
    shadowEffect->setColor(isDarkTheme_ ? QColor(0, 0, 0, 100) : QColor(0, 0, 0, 30));
    contextMenu->setGraphicsEffect(shadowEffect);

    // Reply action (available for all messages)
    QAction *replyAction = contextMenu->addAction("Reply");
    connect(replyAction, &QAction::triggered, [this, messageId]() {
        // TODO: Implement reply functionality
        Q_UNUSED(messageId);
    });

    // Copy action
    QAction *copyAction = contextMenu->addAction("Copy");
    connect(copyAction, &QAction::triggered, [this]() {
        ui->messageBrowser->copy();
    });

    // Edit action (only for own messages)
    if (isOwnMessage) {
        QAction *editAction = contextMenu->addAction("Edit");
        connect(editAction, &QAction::triggered, [this, messageId]() {
            // TODO: Implement edit functionality
            Q_UNUSED(messageId);
        });
    }

    contextMenu->addSeparator();

    // Delete action (only for own messages)
    if (isOwnMessage) {
        QAction *deleteAction = contextMenu->addAction("Delete");
        deleteAction->setProperty("destructive", true);
        connect(deleteAction, &QAction::triggered, [this, messageId]() {
            // TODO: Implement delete functionality
            Q_UNUSED(messageId);
        });
    }

    // Show menu at cursor position
    contextMenu->popup(ui->messageBrowser->mapToGlobal(pos));
}


// === MESSAGE LIST WIDGET INTEGRATION ===
// Requirements: MS9.4, MS10.1-MS10.7

void MainWindow::setupMessageListWidget() {
    // Create message list widget (Requirements MS10.1-MS10.7)
    messageListWidget_ = new QListWidget(this);
    messageListWidget_->setObjectName("messageList");

    // Apply QSS styling from StyleEngine
    messageListWidget_->setStyleSheet(StyleEngine::messageListStyle(isDarkTheme_));

    // Configure list widget properties
    messageListWidget_->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    messageListWidget_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    messageListWidget_->setSelectionMode(QAbstractItemView::SingleSelection);
    messageListWidget_->setSpacing(0);
    messageListWidget_->setUniformItemSizes(false);

    // Create and configure MessageDelegate (Requirement MS9.4)
    messageDelegate_ = new MessageDelegate(isDarkTheme_, this);
    messageListWidget_->setItemDelegate(messageDelegate_);
    
    // Connect voice play button click signal for inline playback
    connect(messageDelegate_, &MessageDelegate::voicePlayClicked, this, &MainWindow::onVoicePlayButtonClicked);
    
    // Install event filter on viewport to handle clicks on voice play button
    messageListWidget_->viewport()->installEventFilter(this);

    // Create MessageModel for managing messages
    messageModel_ = new MessageModel(this);

    // Connect theme change signals (Requirement MS9.4)
    connect(ThemeManager::instance(), &ThemeManager::themeChanged, this, [this](ThemeManager::Theme theme) {
        bool isDark = (theme == ThemeManager::Dark);

        // Update delegate theme
        if (messageDelegate_) {
            messageDelegate_->setTheme(isDark);
        }

        // Update list widget styling
        if (messageListWidget_) {
            messageListWidget_->setStyleSheet(StyleEngine::messageListStyle(isDark));
            messageListWidget_->viewport()->update();
        }
    });

    // Connect click handler for voice message playback
    // Note: Voice playback is now handled by clicking the play button in the bubble
    // via voicePlayClicked signal from MessageDelegate
    connect(messageListWidget_, &QListWidget::itemClicked, this, [this](QListWidgetItem *item) {
        if (!item) return;
        // Item selection is handled automatically by QListWidget
        // Voice playback is triggered by clicking the play button in the message bubble
    });

    // Find the parent of messageBrowser and add messageListWidget as sibling
    // messageBrowser may be inside messageAreaContainer after setupMessageDisplayArea
    QWidget *browserParent = ui->messageBrowser->parentWidget();
    if (browserParent) {
        QLayout *parentLayout = browserParent->layout();
        if (parentLayout) {
            QVBoxLayout *vLayout = qobject_cast<QVBoxLayout *>(parentLayout);
            if (vLayout) {
                // Find messageBrowser position in parent layout
                int browserIndex = -1;
                for (int i = 0; i < vLayout->count(); ++i) {
                    QLayoutItem *item = vLayout->itemAt(i);
                    if (item && item->widget() == ui->messageBrowser) {
                        browserIndex = i;
                        break;
                    }
                }

                if (browserIndex >= 0) {
                    // Insert messageListWidget right after messageBrowser
                    vLayout->insertWidget(browserIndex + 1, messageListWidget_);
                    messageListWidget_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
                    messageListWidget_->hide();
                    qDebug() << "[MainWindow] Message list widget added to parent layout at index" << (
                        browserIndex + 1);
                } else {
                    // Fallback: just add to parent layout
                    vLayout->addWidget(messageListWidget_);
                    messageListWidget_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
                    messageListWidget_->hide();
                    qDebug() << "[MainWindow] Message list widget added to parent layout (fallback)";
                }
            } else {
                // Not a VBoxLayout, try adding directly
                parentLayout->addWidget(messageListWidget_);
                messageListWidget_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
                messageListWidget_->hide();
                qDebug() << "[MainWindow] Message list widget added to non-VBox parent layout";
            }
        } else {
            qWarning() << "[MainWindow] Browser parent has no layout, cannot add messageListWidget";
        }
    } else {
        qWarning() << "[MainWindow] messageBrowser has no parent widget";
    }

    qDebug() << "[MainWindow] Message list widget setup complete";
}

void MainWindow::addTestMessages() {
    if (!messageListWidget_ || !messageModel_) {
        qWarning() << "[MainWindow] Cannot add test messages: widgets not initialized";
        return;
    }

    // Clear existing items
    messageListWidget_->clear();
    messageModel_->clear();

    // Create test messages with different statuses and directions
    // Requirements: MS11.1-MS11.4 (message sequencing)

    QDateTime now = QDateTime::currentDateTime();

    // Test message 1: Incoming message (first in sequence)
    MessageData msg1;
    msg1.senderId = "user1";
    msg1.senderName = "Alice";
    msg1.content = "Hey! How are you doing today?";
    msg1.plainText = msg1.content;
    msg1.timestamp = now.addSecs(-3600); // 1 hour ago
    msg1.direction = MessageDirection::Incoming;
    msg1.status = MessageStatus::Read;
    msg1.type = MessageType::Text;
    msg1.isFirstInSequence = true;

    // Test message 2: Incoming message (same sender, within 5 min - not first in sequence)
    MessageData msg2;
    msg2.senderId = "user1";
    msg2.senderName = "Alice";
    msg2.content = "I was thinking we could meet up later.";
    msg2.plainText = msg2.content;
    msg2.timestamp = now.addSecs(-3540); // 59 minutes ago
    msg2.direction = MessageDirection::Incoming;
    msg2.status = MessageStatus::Read;
    msg2.type = MessageType::Text;
    msg2.isFirstInSequence = false;

    // Test message 3: Outgoing message (Sending status)
    MessageData msg3;
    msg3.senderId = "me";
    msg3.senderName = "You";
    msg3.content = "Sure! That sounds great. What time works for you?";
    msg3.plainText = msg3.content;
    msg3.timestamp = now.addSecs(-3480); // 58 minutes ago
    msg3.direction = MessageDirection::Outgoing;
    msg3.status = MessageStatus::Sent;
    msg3.type = MessageType::Text;
    msg3.isFirstInSequence = true;

    // Test message 4: Incoming message (different sender - first in sequence)
    MessageData msg4;
    msg4.senderId = "user2";
    msg4.senderName = "Bob";
    msg4.content = "Hey everyone! Mind if I join?";
    msg4.plainText = msg4.content;
    msg4.timestamp = now.addSecs(-3000); // 50 minutes ago
    msg4.direction = MessageDirection::Incoming;
    msg4.status = MessageStatus::Read;
    msg4.type = MessageType::Text;
    msg4.isFirstInSequence = true;

    // Test message 5: Outgoing message (Delivered status)
    MessageData msg5;
    msg5.senderId = "me";
    msg5.senderName = "You";
    msg5.content = "Of course! The more the merrier 😊";
    msg5.plainText = msg5.content;
    msg5.timestamp = now.addSecs(-2940); // 49 minutes ago
    msg5.direction = MessageDirection::Outgoing;
    msg5.status = MessageStatus::Delivered;
    msg5.type = MessageType::Text;
    msg5.isFirstInSequence = true;

    // Test message 6: Incoming message (after 5+ min gap - first in sequence)
    MessageData msg6;
    msg6.senderId = "user1";
    msg6.senderName = "Alice";
    msg6.content = "How about 3 PM at the coffee shop?";
    msg6.plainText = msg6.content;
    msg6.timestamp = now.addSecs(-600); // 10 minutes ago (5+ min gap)
    msg6.direction = MessageDirection::Incoming;
    msg6.status = MessageStatus::Read;
    msg6.type = MessageType::Text;
    msg6.isFirstInSequence = true;

    // Test message 7: Outgoing message (Read status)
    MessageData msg7;
    msg7.senderId = "me";
    msg7.senderName = "You";
    msg7.content = "Perfect! See you there!";
    msg7.plainText = msg7.content;
    msg7.timestamp = now.addSecs(-540); // 9 minutes ago
    msg7.direction = MessageDirection::Outgoing;
    msg7.status = MessageStatus::Read;
    msg7.type = MessageType::Text;
    msg7.isFirstInSequence = true;

    // Test message 8: Outgoing message (Failed status)
    MessageData msg8;
    msg8.senderId = "me";
    msg8.senderName = "You";
    msg8.content = "This message failed to send";
    msg8.plainText = msg8.content;
    msg8.timestamp = now.addSecs(-60); // 1 minute ago
    msg8.direction = MessageDirection::Outgoing;
    msg8.status = MessageStatus::Failed;
    msg8.type = MessageType::Text;
    msg8.isFirstInSequence = true;

    // Test message 9: Outgoing message (Sending status)
    MessageData msg9;
    msg9.senderId = "me";
    msg9.senderName = "You";
    msg9.content = "Sending this message now...";
    msg9.plainText = msg9.content;
    msg9.timestamp = now;
    msg9.direction = MessageDirection::Outgoing;
    msg9.status = MessageStatus::Sending;
    msg9.type = MessageType::Text;
    msg9.isFirstInSequence = false; // Same sender as previous

    // Add messages to model
    QList<MessageData> messages = {msg1, msg2, msg3, msg4, msg5, msg6, msg7, msg8, msg9};
    messageModel_->addMessages(messages);

    // Update sequencing based on model logic
    messageModel_->updateMessageSequencing();

    // Add items to list widget
    for (int i = 0; i < messageModel_->rowCount(); ++i) {
        MessageData msg = messageModel_->messageAt(i);

        QListWidgetItem *item = new QListWidgetItem();
        item->setData(Qt::UserRole, QVariant::fromValue(msg));

        // Calculate size hint using delegate
        QStyleOptionViewItem option;
        option.rect = QRect(0, 0, messageListWidget_->viewport()->width(), 100);
        QSize sizeHint = messageDelegate_->sizeHint(option, messageListWidget_->model()->index(i, 0));
        item->setSizeHint(sizeHint);

        messageListWidget_->addItem(item);
    }

    // Switch from old messageBrowser to new messageListWidget
    // Hide the old HTML-based message browser
    ui->messageBrowser->hide();

    // Show the new styled message list widget
    messageListWidget_->show();

    // Scroll to bottom
    messageListWidget_->scrollToBottom();

    qDebug() << "[MainWindow] Added" << messages.size() << "test messages - switched to new message styling";
}
