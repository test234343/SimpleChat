#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QResizeEvent>
#include <QPersistentModelIndex>
#include "chat_client.h"
#include "ContactItemDelegate.h"
#include "MessageDelegate.h"
#include "MessageModel.h"
#include "TypingIndicator.h"
#include "ToastManager.h"
#include "VoiceRecorder.h"
#include "VoicePlayer.h"
#include "HttpClient.h"
#include <memory>
#include <QTimer>
#include <QSet>
#include <QLineEdit>
#include <QPushButton>
#include <QTextEdit>
#include <QWidget>
#include <QStringList>
#include <QLabel>
#include <QDateTime>
#include <QListWidget>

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

protected:
    void resizeEvent(QResizeEvent* event) override;
    bool eventFilter(QObject* obj, QEvent* event) override;

private slots:
    void on_sendButton_clicked();
    void on_chatListWidget_currentItemChanged(QListWidgetItem *current, QListWidgetItem *previous);
    void onNewMessage(const QString& senderId, const QString& senderName, const QString& text, qint64 timestamp);
    void onNewMessageWithVoice(const QString& senderId, const QString& senderName, const QString& text, qint64 timestamp,
                               const QString& voiceFileId, const QString& voiceMimeType, int voiceDuration);
    void onCreateChat();
    void loadChats();
    void onMessageEditTextChanged();
    void onTypingTimeout();
    void onReconnectTimer();
    void onVoiceUploadComplete(const QString& fileId, const QString& url);
    void onVoiceUploadFailed(const QString& error);
    void onVoiceUploadProgress(int percent);
    void onVoicePlayButtonClicked(const QModelIndex& index);
    void onVoicePlayerPositionChanged(int secs);
    /**
     * @brief Handle voice player position changes with millisecond precision
     * @param positionMs Current position in milliseconds
     * @param durationMs Total duration in milliseconds
     * 
     * Feature: voice-player-improvements
     * Validates: Requirements 2.3
     */
    void onVoicePlayerPositionChangedMs(qint64 positionMs, qint64 durationMs);
    void onVoicePlayerFinished();

private:
    void loadMessages(const std::string& chatId);
    void setupReconnection();
    void applyDiscordDarkTheme();
    void setupFloatingActionHub();
    void setupTitleBar();
    void setupFloatingMenu();
    void toggleFloatingMenu();
    void positionFloatingHub();
    void positionFloatingMenu();
    void setupContactListPanel();
    void setupMessageInputArea();
    void updateSendButtonVisibility();
    void showAttachmentsPreview();
    void hideAttachmentsPreview();
    void showMentionsList(const QString& query);
    void hideMentionsList();
    void toggleVoiceRecording();
    void startVoiceRecording();
    void stopVoiceRecording();
    void sendVoiceMessage();
    void restoreVoiceButtonIcon();
    void playVoiceMessage(const QString& base64Data, int durationSecs);
    void playVoiceMessageByFileId(const QString& fileId, int durationSecs);
    QString saveVoiceMessageLocally(const QByteArray& audioData, int durationSecs);
    void retryFailedVoiceUpload();
    void checkPendingVoiceUploads();
    void offerRetryPendingUploads();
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
    
    // Top title bar
    QWidget* titleBar_;
    QLabel* titleLabel_;
    
    // Floating Action Menu (expandable)
    QWidget* menuTriggerBtn_;
    QWidget* floatingMenu_;
    QPushButton* menuNewChatBtn_;
    QPushButton* menuGroupBtn_;
    QPushButton* menuProfileBtn_;
    QPushButton* menuSettingsBtn_;
    QPushButton* menuAboutBtn_;
    bool isMenuExpanded_;
    int menuExpandedHeight_;
    
    // Legacy floating hub (deprecated)
    QWidget* floatingHub_;
    QPushButton* hubNewChatBtn_;
    QPushButton* hubGroupBtn_;
    QPushButton* hubProfileBtn_;
    QPushButton* hubSettingsBtn_;
    QPushButton* hubAboutBtn_;
    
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
    VoiceRecorder* voiceRecorder_;  // Real voice recorder
    VoicePlayer* voicePlayer_;      // Voice message player
    QPersistentModelIndex currentPlayingVoiceIndex_;  // Index of currently playing voice message
    
    // HTTP client for audio upload/download
    HttpClient* httpClient_;
    QByteArray pendingVoiceData_;   // Audio data waiting to be uploaded
    int pendingVoiceDuration_;      // Duration of pending voice message
    QString failedUploadPath_;      // Path to locally saved failed upload for retry
    bool hasFailedUpload_;          // Flag indicating there's a failed upload to retry
    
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
    TypingIndicator* typingIndicator_;  // Animated typing indicator (Requirements MI2.4-MI2.5, MI4.3)
    QLabel* typingIndicatorLabel_;      // Legacy label for typing text
    QTimer* typingAnimationTimer_;
    int typingAnimationDots_;
    bool isScrolledToBottom_;
    
    // Message list with custom delegate (Requirements MS9.4, MS10.1-MS10.7)
    QListWidget* messageListWidget_;
    MessageDelegate* messageDelegate_;
    MessageModel* messageModel_;
    
    // Message grouping tracking (Requirement 5.5)
    QString lastDisplayedSenderId_;
    qint64 lastDisplayedTimestamp_;
    
    // Date separator tracking (Requirement 5.7)
    QDate lastDisplayedDate_;
    
    void setupMessageDisplayArea();
    void setupMessageListWidget();  // New: Setup message list with delegate
    void showJumpToLatestButton();
    void hideJumpToLatestButton();
    void scrollToBottom();
    void updateTypingAnimation();
    void addTestMessages();  // New: Add test messages for verification
    
    // Date separator helper (Requirement 5.7)
    QString createDateSeparatorHtml(const QDate& date) const;
    
    // Reaction animation helper (Requirement MI2.6)
    void showReactionAnimation(const QString& emoji, const QPoint& position);
};

#endif // MAINWINDOW_H
