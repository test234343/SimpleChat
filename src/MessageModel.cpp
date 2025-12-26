/**
 * @file MessageModel.cpp
 * @brief Implementation of MessageModel for chat message management
 * 
 * Feature: message-styling
 * Validates: Requirements MS11.1-MS11.4
 */

#include "MessageModel.h"

MessageModel::MessageModel(QObject* parent)
    : QAbstractListModel(parent)
{
}

int MessageModel::rowCount(const QModelIndex& parent) const
{
    if (parent.isValid()) {
        return 0;
    }
    return m_messages.count();
}

QVariant MessageModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_messages.count()) {
        return QVariant();
    }

    const MessageData& message = m_messages.at(index.row());

    switch (role) {
        case Qt::DisplayRole:
            return message.plainText;
        case Qt::UserRole:  // Also support Qt::UserRole for compatibility
        case MessageDataRole:
            return QVariant::fromValue(message);
        default:
            return QVariant();
    }
}

bool MessageModel::setData(const QModelIndex& index, const QVariant& value, int role)
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_messages.count()) {
        return false;
    }

    if (role == Qt::UserRole || role == MessageDataRole) {
        if (value.canConvert<MessageData>()) {
            m_messages[index.row()] = value.value<MessageData>();
            emit dataChanged(index, index, {role});
            return true;
        }
    }

    return false;
}

Qt::ItemFlags MessageModel::flags(const QModelIndex& index) const
{
    if (!index.isValid()) {
        return Qt::NoItemFlags;
    }
    return Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsEditable;
}

QHash<int, QByteArray> MessageModel::roleNames() const
{
    QHash<int, QByteArray> roles;
    roles[Qt::DisplayRole] = "display";
    roles[MessageDataRole] = "messageData";
    return roles;
}

void MessageModel::addMessage(const MessageData& message)
{
    beginInsertRows(QModelIndex(), m_messages.count(), m_messages.count());
    m_messages.append(message);
    endInsertRows();
    
    updateMessageSequencing();
}

void MessageModel::addMessages(const QList<MessageData>& messages)
{
    if (messages.isEmpty()) {
        return;
    }
    
    beginInsertRows(QModelIndex(), m_messages.count(), m_messages.count() + messages.count() - 1);
    m_messages.append(messages);
    endInsertRows();
    
    updateMessageSequencing();
}

void MessageModel::clear()
{
    if (m_messages.isEmpty()) {
        return;
    }
    
    beginRemoveRows(QModelIndex(), 0, m_messages.count() - 1);
    m_messages.clear();
    endRemoveRows();
}

QList<MessageData> MessageModel::messages() const
{
    return m_messages;
}

MessageData MessageModel::messageAt(int index) const
{
    if (index < 0 || index >= m_messages.count()) {
        return MessageData();
    }
    return m_messages.at(index);
}

/**
 * @brief Update message sequencing flags
 * 
 * Algorithm from design document:
 * for each message in list:
 *     if (previousMessage == null):
 *         message.isFirstInSequence = true
 *     else if (message.senderId != previousMessage.senderId):
 *         message.isFirstInSequence = true
 *     else if (message.timestamp - previousMessage.timestamp > 5 minutes):
 *         message.isFirstInSequence = true
 *     else:
 *         message.isFirstInSequence = false
 * 
 * Validates: Requirements MS11.1-MS11.4
 */
void MessageModel::updateMessageSequencing()
{
    if (m_messages.isEmpty()) {
        return;
    }

    for (int i = 0; i < m_messages.count(); ++i) {
        MessageData& message = m_messages[i];
        
        if (i == 0) {
            // MS11.1: First message is always first in sequence
            message.isFirstInSequence = true;
        } else {
            const MessageData& previousMessage = m_messages.at(i - 1);
            
            // MS11.3: Reset grouping when sender changes
            if (message.senderId != previousMessage.senderId) {
                message.isFirstInSequence = true;
            }
            // MS11.4: Reset grouping after 5-minute gap
            else if (previousMessage.timestamp.secsTo(message.timestamp) > SEQUENCE_GAP_MINUTES * 60) {
                message.isFirstInSequence = true;
            }
            // MS11.2: Group consecutive messages from same sender within time window
            else {
                message.isFirstInSequence = false;
            }
        }
    }

    // Notify views that data has changed
    if (!m_messages.isEmpty()) {
        emit dataChanged(index(0), index(m_messages.count() - 1));
    }
}

/**
 * @brief Update voice playback progress for a specific message
 * 
 * Updates voicePlaybackProgress and voiceCurrentPositionMs in MessageData
 * and emits dataChanged for the specific index to trigger repaint.
 * 
 * Feature: voice-player-improvements
 * Validates: Requirements 2.3
 * 
 * @param messageIndex Index of the message in the model
 * @param progressMs Current position in milliseconds
 * @param durationMs Total duration in milliseconds
 */
void MessageModel::updateVoiceProgress(int messageIndex, qint64 progressMs, qint64 durationMs)
{
    if (messageIndex < 0 || messageIndex >= m_messages.count()) {
        return;
    }
    
    MessageData& message = m_messages[messageIndex];
    
    // Update position in milliseconds (Req 2.2)
    message.voiceCurrentPositionMs = progressMs;
    
    // Calculate progress as double 0.0-1.0 (Req 2.2)
    if (durationMs > 0) {
        message.voicePlaybackProgress = static_cast<double>(progressMs) / static_cast<double>(durationMs);
        // Clamp to valid range
        message.voicePlaybackProgress = qBound(0.0, message.voicePlaybackProgress, 1.0);
    } else {
        message.voicePlaybackProgress = 0.0;
    }
    
    // Emit dataChanged for this specific index to trigger repaint (Req 2.3, 3.1)
    QModelIndex idx = index(messageIndex);
    emit dataChanged(idx, idx, {Qt::UserRole, MessageDataRole});
}

/**
 * @brief Set voice playing state for a message
 * 
 * Updates isVoicePlaying in MessageData and emits dataChanged
 * for the specific index to trigger repaint.
 * 
 * Feature: voice-player-improvements
 * Validates: Requirements 2.5
 * 
 * @param messageIndex Index of the message
 * @param isPlaying Whether voice is currently playing
 */
void MessageModel::setVoicePlaying(int messageIndex, bool isPlaying)
{
    if (messageIndex < 0 || messageIndex >= m_messages.count()) {
        return;
    }
    
    MessageData& message = m_messages[messageIndex];
    
    // Only update if state changed
    if (message.isVoicePlaying != isPlaying) {
        message.isVoicePlaying = isPlaying;
        
        // If paused, maintain current position (Req 2.5)
        // Progress is preserved, no reset needed
        
        // Emit dataChanged for this specific index
        QModelIndex idx = index(messageIndex);
        emit dataChanged(idx, idx, {Qt::UserRole, MessageDataRole});
    }
}
