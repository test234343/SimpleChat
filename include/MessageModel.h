#ifndef MESSAGEMODEL_H
#define MESSAGEMODEL_H

#include <QAbstractListModel>
#include <QList>
#include "MessageData.h"

/**
 * @brief MessageModel - Model for managing chat messages
 * 
 * Provides a Qt model for message list views with support for:
 * - Adding and removing messages
 * - Message sequencing (grouping consecutive messages from same sender)
 * - Automatic isFirstInSequence flag management
 * 
 * Feature: message-styling
 * Validates: Requirements MS11.1-MS11.4
 */
class MessageModel : public QAbstractListModel
{
    Q_OBJECT

public:
    /**
     * @brief Custom roles for message data access
     */
    enum MessageRoles {
        MessageDataRole = Qt::UserRole + 1
    };

    /**
     * @brief Construct a new MessageModel
     * @param parent Parent QObject
     */
    explicit MessageModel(QObject* parent = nullptr);

    /**
     * @brief Get the number of messages in the model
     * @param parent Parent index (unused for list models)
     * @return int Number of messages
     */
    int rowCount(const QModelIndex& parent = QModelIndex()) const override;

    /**
     * @brief Get data for a message at the given index
     * @param index Model index
     * @param role Data role
     * @return QVariant Message data
     */
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;

    /**
     * @brief Set data for a message at the given index
     * @param index Model index
     * @param value New value
     * @param role Data role
     * @return bool True if data was set successfully
     */
    bool setData(const QModelIndex& index, const QVariant& value, int role = Qt::EditRole) override;

    /**
     * @brief Get item flags for the given index
     * @param index Model index
     * @return Qt::ItemFlags Item flags
     */
    Qt::ItemFlags flags(const QModelIndex& index) const override;

    /**
     * @brief Get role names for QML integration
     * @return QHash<int, QByteArray> Role name mapping
     */
    QHash<int, QByteArray> roleNames() const override;

    /**
     * @brief Add a message to the model
     * @param message MessageData to add
     * 
     * Automatically updates message sequencing after adding.
     */
    void addMessage(const MessageData& message);

    /**
     * @brief Add multiple messages to the model
     * @param messages List of MessageData to add
     * 
     * Automatically updates message sequencing after adding all messages.
     */
    void addMessages(const QList<MessageData>& messages);

    /**
     * @brief Clear all messages from the model
     */
    void clear();

    /**
     * @brief Get all messages in the model
     * @return QList<MessageData> List of all messages
     */
    QList<MessageData> messages() const;

    /**
     * @brief Get a message at a specific index
     * @param index Index of the message
     * @return MessageData Message at the index (empty if invalid)
     */
    MessageData messageAt(int index) const;

    /**
     * @brief Update message sequencing flags
     * 
     * Sets isFirstInSequence based on:
     * - First message in list is always first in sequence
     * - Sender changes mark new sequence
     * - Time gap > 5 minutes marks new sequence
     * 
     * Validates: Requirements MS11.1-MS11.4
     */
    void updateMessageSequencing();

    /**
     * @brief Update voice playback progress for a specific message
     * @param messageIndex Index of the message in the model
     * @param progressMs Current position in milliseconds
     * @param durationMs Total duration in milliseconds
     * 
     * Emits dataChanged for the specific index to trigger repaint.
     * 
     * Feature: voice-player-improvements
     * Validates: Requirements 2.3
     */
    void updateVoiceProgress(int messageIndex, qint64 progressMs, qint64 durationMs);

    /**
     * @brief Set voice playing state for a message
     * @param messageIndex Index of the message
     * @param isPlaying Whether voice is currently playing
     * 
     * Feature: voice-player-improvements
     * Validates: Requirements 2.5
     */
    void setVoicePlaying(int messageIndex, bool isPlaying);

    /**
     * @brief Time gap in minutes that resets message grouping
     * 
     * Validates: Requirement MS11.4
     */
    static constexpr int SEQUENCE_GAP_MINUTES = 5;

private:
    QList<MessageData> m_messages;  ///< List of messages
};

#endif // MESSAGEMODEL_H
