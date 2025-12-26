#ifndef MESSAGEDATA_H
#define MESSAGEDATA_H

#include <QString>
#include <QDateTime>
#include <QPixmap>
#include <QVariant>

/**
 * @brief Type of message content
 */
enum class MessageType {
    Text,       ///< Plain text message
    RichText,   ///< Rich text with formatting
    Image,      ///< Image attachment
    File,       ///< File attachment
    Audio,      ///< Audio message
    Video,      ///< Video message
    Voice,      ///< Voice message (recorded audio)
    System      ///< System notification
};

/**
 * @brief Message delivery status
 */
enum class MessageStatus {
    Sending,    ///< ⏱ Message is being sent (yellow)
    Sent,       ///< ✓ Message sent to server (gray)
    Delivered,  ///< ✓✓ Message delivered to recipient (blue)
    Read,       ///< ✓✓ Message read by recipient (green/light blue)
    Failed      ///< ✕ Message failed to send (red)
};

/**
 * @brief Message direction (incoming or outgoing)
 */
enum class MessageDirection {
    Outgoing,   ///< Right-aligned, no sender name displayed
    Incoming    ///< Left-aligned, shows sender name
};

/**
 * @brief Data structure for chat messages
 * 
 * Contains all information needed to render and manage a message
 * in the chat interface.
 */
struct MessageData {
    // Identity
    QString senderId;           ///< Unique identifier of the sender
    QString senderName;         ///< Display name for incoming messages
    QPixmap senderAvatar;       ///< Optional avatar image
    
    // Content
    MessageType type = MessageType::Text;   ///< Type of message content
    QString content;            ///< Message content (may contain HTML for RichText)
    QString plainText;          ///< Plain text version of content
    
    // Voice message data
    QString voiceData;          ///< Base64 encoded audio data for voice messages (legacy)
    QString voiceFileId;        ///< File ID for HTTP-based voice messages
    QString voiceMimeType;      ///< MIME type for voice messages (e.g., "audio/wav")
    int voiceDuration = 0;      ///< Duration in seconds for voice messages
    
    // Metadata
    QDateTime timestamp;        ///< When the message was sent
    MessageDirection direction = MessageDirection::Incoming;  ///< Message direction
    MessageStatus status = MessageStatus::Sent;         ///< Delivery status
    
    // Rendering state (mutable for caching in const methods)
    mutable QPixmap renderedCache;  ///< Cached rendered pixmap
    mutable bool isCacheDirty = true;   ///< Whether cache needs refresh
    
    // Interaction state
    bool isSelected = false;        ///< Whether message is selected
    bool isHovered = false;         ///< Whether message is hovered
    bool isFirstInSequence = true;  ///< Show sender name only for first message in sequence
    
    // Voice playback state (for inline player)
    mutable bool isVoicePlaying = false;         ///< Whether voice is currently playing
    mutable double voicePlaybackProgress = 0.0;  ///< Playback progress 0.0-1.0 (double for precision)
    mutable qint64 voiceCurrentPositionMs = 0;   ///< Current position in milliseconds (Req 2.2)
    
    /**
     * @brief Get current position in seconds (helper for display)
     * @return Current position in seconds
     * 
     * Feature: voice-player-improvements
     * Validates: Requirements 2.2
     */
    int voiceCurrentPositionSecs() const {
        return static_cast<int>(voiceCurrentPositionMs / 1000);
    }
    
    /**
     * @brief Default constructor
     */
    MessageData() = default;
    
    /**
     * @brief Convenience constructor for creating messages
     * @param content Message content
     * @param dir Message direction
     * @param sender Sender name (default "You" for outgoing)
     */
    MessageData(const QString& content,
                MessageDirection dir,
                const QString& sender = "You")
        : senderName(sender)
        , content(content)
        , plainText(content)
        , timestamp(QDateTime::currentDateTime())
        , direction(dir)
    {}
    
    /**
     * @brief Check if message is outgoing
     */
    bool isOutgoing() const { return direction == MessageDirection::Outgoing; }
    
    /**
     * @brief Check if message is incoming
     */
    bool isIncoming() const { return direction == MessageDirection::Incoming; }
    
    /**
     * @brief Check if sender name should be displayed
     */
    bool shouldShowSenderName() const {
        return isIncoming() && isFirstInSequence;
    }
    
    /**
     * @brief Check if this is a voice message
     */
    bool isVoiceMessage() const {
        return type == MessageType::Voice && (!voiceData.isEmpty() || !voiceFileId.isEmpty());
    }
    
    /**
     * @brief Check if this voice message uses file-based storage
     */
    bool hasVoiceFileId() const {
        return type == MessageType::Voice && !voiceFileId.isEmpty();
    }
};

// Register MessageData with Qt's meta-object system for use in QVariant
Q_DECLARE_METATYPE(MessageData)

#endif // MESSAGEDATA_H
