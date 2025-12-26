// ============================================================================
// include/types.hpp
// Структуры данных - прямой портаж из TypeScript types.ts
// ============================================================================

#pragma once

#include <string>
#include <vector>
#include <optional>
#include <cstdint>
#include <algorithm>

// Forward declarations
struct Message;
struct User;
struct Chat;

/**
 * @brief Перечисление типов чатов
 * @note Аналог TypeScript enum ChatType
 */
enum class ChatType {
    DIRECT,  // Личное сообщение 1-на-1
    GROUP    // Групповой чат
};

/**
 * @brief Перечисление типов событий для синхронизации
 */
enum class EventType {
    NEW_MESSAGE,    // Новое сообщение в чате
    NEW_CHAT,       // Создан новый чат
    USER_JOINED,    // Новый пользователь присоединился
    USER_ONLINE,    // Пользователь подключился
    USER_OFFLINE,   // Пользователь отключился
    TYPING,         // Пользователь печатает
    CHAT_INFO,      // Информация о чате
    MESSAGE_EDITED, // Сообщение отредактировано
    MESSAGE_DELETED // Сообщение удалено
};

/**
 * @brief Структура пользователя
 * @note Соответствует TypeScript User interface
 */
struct User {
    std::string id;           // UUID
    std::string name;         // Имя пользователя
    std::string avatarColor;  // CSS класс цвета (e.g., "bg-red-500")

    // Для внутреннего использования на сервере (не передается клиентам)
    mutable std::string passwordHash;  // bcrypt хеш

    bool operator==(const User& other) const {
        return id == other.id && name == other.name;
    }

    bool isValid() const {
        return !id.empty() && !name.empty() && !avatarColor.empty();
    }
};



/**
 * @brief Структура метаданных голосового сообщения
 * @note Хранит только метаданные, аудио данные хранятся отдельно на сервере
 */
struct VoiceMetadata {
    std::string fileId;      // UUID файла на сервере
    int durationSecs;        // Длительность в секундах
    std::string mimeType;    // MIME тип (e.g., "audio/wav")
    std::string url;         // URL для скачивания (опционально, генерируется)

    VoiceMetadata() : durationSecs(0) {}
    
    VoiceMetadata(const std::string& fid, int duration, const std::string& mime)
        : fileId(fid), durationSecs(duration), mimeType(mime) {}

    bool isValid() const {
        return !fileId.empty() && durationSecs > 0 && !mimeType.empty();
    }
    
    // Генерировать URL из fileId
    std::string getUrl() const {
        if (!url.empty()) return url;
        return "/api/audio/" + fileId;
    }
};

/**
 * @brief Структура для ссылки на ответ
 * @note Аналог TypeScript Message.replyTo поле
 */
struct ReplyContext {
    std::string id;                      // ID оригинального сообщения
    std::string senderName;              // Имя отправителя
    std::string text;                    // Текст сообщения (если текстовое)
    std::optional<std::string> imageUrl; // Data URL изображения

    bool isValid() const {
        return !id.empty() && !senderName.empty();
    }
};

/**
 * @brief Структура сообщения
 * @note Аналог TypeScript Message interface
 */
struct Message {
    std::string id;              // UUID
    std::string senderId;        // ID отправителя
    std::string text;            // Текст сообщения
    std::optional<std::string> imageUrl;  // Base64 или URL изображения
    std::optional<VoiceMetadata> voiceData;  // Метаданные голосового сообщения
    int64_t timestamp;           // Timestamp в миллисекундах
    std::optional<ReplyContext> replyTo;  // Контекст ответа

    bool isVoiceMessage() const {
        return voiceData.has_value() && voiceData->isValid();
    }

    bool isValid() const {
        return !id.empty() && !senderId.empty() &&
               (!text.empty() || imageUrl.has_value() || isVoiceMessage());
    }
};

/**
 * @brief Структура чата
 * @note Аналог TypeScript Chat interface
 */
struct Chat {
    std::string id;                         // UUID
    ChatType type;                          // DIRECT или GROUP
    std::string name;                       // Имя группы (если GROUP)
    std::vector<User> participants;         // Участники
    std::vector<Message> messages;          // Сообщения
    std::optional<std::string> lastMessage; // Последнее сообщение (кэш)
    std::optional<int64_t> lastMessageTimestamp;  // Время последнего сообщения
    std::vector<std::string> typingUserIds; // IDs пользователей, печатающих сейчас

    bool isParticipant(const std::string& userId) const {
        return std::any_of(participants.begin(), participants.end(),
                          [&userId](const User& u) { return u.id == userId; });
    }

    std::optional<User> getParticipant(const std::string& userId) const {
        auto it = std::find_if(participants.begin(), participants.end(),
                              [&userId](const User& u) { return u.id == userId; });
        if (it != participants.end()) return *it;
        return std::nullopt;
    }

    bool isValid() const {
        // ID может быть пустым при создании (будет сгенерирован на сервере)
        return !participants.empty() &&
               (type == ChatType::DIRECT || !name.empty());
    }
};

/**
 * @brief Структура события для трансляции
 */
struct Event {
    EventType type;
    std::string payload;  // JSON строка с данными события
    std::string timestamp; // ISO 8601 timestamp

    Event() : type(EventType::NEW_MESSAGE), timestamp("") {}
    Event(EventType t, const std::string& p)
        : type(t), payload(p), timestamp("") {}
};

// Константы цветов аватаров
namespace AvatarColors {
    constexpr std::string_view COLORS[] = {
        "bg-red-500",
        "bg-orange-500",
        "bg-amber-500",
        "bg-green-500",
        "bg-emerald-500",
        "bg-teal-500",
        "bg-cyan-500",
        "bg-sky-500",
        "bg-blue-500",
        "bg-indigo-500",
        "bg-violet-500",
        "bg-purple-500",
        "bg-fuchsia-500",
        "bg-pink-500",
        "bg-rose-500"
    };

    constexpr size_t COUNT = std::size(COLORS);
}

// Утилиты
namespace Utils {
    /**
     * @brief Генерирует UUID v4
     * @return UUID в формате "xxxxxxxx-xxxx-4xxx-yxxx-xxxxxxxxxxxx"
     */
    std::string generateUUID();

    /**
     * @brief Получить текущее время в миллисекундах с Unix epoch
     */
    int64_t getCurrentTimestamp();

    /**
     * @brief Выбрать случайный цвет аватара
     */
    std::string getRandomAvatarColor();

    /**
     * @brief Хешировать пароль с использованием bcrypt
     */
    std::string hashPassword(const std::string& password);

    /**
     * @brief Проверить пароль против хеша
     */
    bool verifyPassword(const std::string& password, const std::string& hash);
}

