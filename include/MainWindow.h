#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "chat_client.h"
#include "ContactItemDelegate.h"
#include <memory>
#include <QTimer>
#include <QSet>
#include <QLineEdit>
#include <QPushButton>
#include <QTextEdit>
#include <QWidget>
#include <QStringList>
#include <QLabel>

class ProfileWindow;
class SettingsWindow;

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class QListWidgetItem;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(std::shared_ptr<ChatClient> client, QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void on_sendButton_clicked();
    void on_chatListWidget_currentItemChanged(QListWidgetItem *current, QListWidgetItem *previous);
    void onNewMessage(const QString& senderId, const QString& senderName, const QString& text, qint64 timestamp);
    void onCreateChat();
    void loadChats();
    void onMessageEditTextChanged();
    void onTypingTimeout();
    void onReconnectTimer();

private:
    void loadMessages(const std::string& chatId);
    void setupReconnection();
    void applyDiscordDarkTheme();
    void setupContactListPanel();
    void setupMessageInputArea();
    void updateSendButtonVisibility();
    void showAttachmentsPreview();
    void hideAttachmentsPreview();
    void showMentionsList(const QString& query);
    void hideMentionsList();
    void startVoiceRecording();
    void stopVoiceRecording();
    void sendVoiceMessage();
    void handleTypingEvent(const Event& event);
    void handleUserStatusEvent(const Event& event);
    void handleMessageEdited(const Event& event);
    void handleMessageDeleted(const Event& event);
    void showReplyContext(const QString& replyToId, const QString& replyText, const QString& replySender);
    void clearReplyContext();
    void showMessageContextMenu(const QPoint& pos, const QString& messageId, bool isOwnMessage);
    void updateTypingIndicator();
    void showChatSettings();
    void addParticipantToGroup();
    void removeParticipantFromGroup();
    void openProfileWindow();
    void openSettingsWindow();
    void applyGlobalTheme(bool isDark);
    void onUserSearch(const QString& query);
    void onCreateGroupChat();

    Ui::MainWindow *ui;
    std::shared_ptr<ChatClient> client_;
    std::vector<Chat> availableChats_;
    std::string currentChatId_;
    
    // Contact list UI elements
    QLineEdit* searchEdit_;
    QPushButton* newChatButton_;
    QPushButton* createGroupButton_;
    QPushButton* profileButton_;
    QPushButton* settingsButton_;
    ContactItemDelegate* contactDelegate_;
    
    // Windows
    ProfileWindow* profileWindow_;
    SettingsWindow* settingsWindow_;
    
    // Theme
    bool isDarkTheme_;
    
    // Message input area elements
    QWidget* messageInputContainer_;
    QTextEdit* messageInputEdit_;  // Заменяем QLineEdit на QTextEdit для многострочности
    QPushButton* attachButton_;
    QPushButton* emojiButton_;
    QPushButton* voiceButton_;
    QPushButton* sendButtonNew_;  // Новая кнопка отправки
    QWidget* attachmentsPreview_;
    QWidget* mentionsList_;
    QTimer* typingIndicatorTimer_;
    QStringList attachedFiles_;
    bool isRecordingVoice_;
    QTimer* voiceRecordTimer_;
    int voiceRecordDuration_;
    
    // Typing indicator
    QTimer* typingTimer_;
    QTimer* typingDisplayTimer_;
    QStringList typingUsers_;
    
    // Online status tracking
    QSet<QString> onlineUsers_;
    
    // Reply context
    QString replyToMessageId_;
    QString replyToText_;
    QString replyToSender_;
    
    // Reconnection
    QTimer* reconnectTimer_;
    bool isReconnecting_;
    
    // Message display elements
    QPushButton* jumpToLatestButton_;
    QLabel* typingIndicatorLabel_;
    QTimer* typingAnimationTimer_;
    int typingAnimationDots_;
    bool isScrolledToBottom_;
    
    void setupMessageDisplayArea();
    void showJumpToLatestButton();
    void hideJumpToLatestButton();
    void scrollToBottom();
    void updateTypingAnimation();
};

#endif // MAINWINDOW_H
