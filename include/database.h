// ============================================================================
// include/database.hpp
// SQLite3 wrapper - слой персистентности
// ============================================================================

#pragma once

#include "types.h"
#include <string>
#include <vector>
#include <optional>
#include <sqlite3.h>
#include <memory>
#include <mutex>

/**
 * @brief Класс для работы с SQLite3 базой данных
 *
 * Управляет:
 * - Таблицами: users, chats, chat_participants, messages
 * - Транзакциями
 * - Thread-safe операциями
 */
class Database {
public:
    /**
     * @brief Конструктор
     * @param dbPath Путь к файлу SQLite
     */
    explicit Database(const std::string& dbPath);

    /**
     * @brief Деструктор - закрывает БД
     */
    ~Database();

    /**
     * @brief Подключиться к БД и создать таблицы
     * @return true если успешно
     */
    bool initialize();

    /**
     * @brief Начать транзакцию
     */
    void beginTransaction();

    /**
     * @brief Подтвердить транзакцию
     */
    void commit();

    /**
     * @brief Откатить транзакцию
     */
    void rollback();

    // ========================================================================
    // USER OPERATIONS
    // ========================================================================

    /**
     * @brief Вставить нового пользователя
     * @param user Пользователь для вставки
     * @return true если успешно
     */
    bool insertUser(const User& user);

    /**
     * @brief Получить пользователя по имени
     * @param name Имя пользователя
     * @return User или nullopt если не найден
     */
    std::optional<User> getUserByName(const std::string& name);

    /**
     * @brief Получить пользователя по ID
     * @param userId ID пользователя
     * @return User или nullopt если не найден
     */
    std::optional<User> getUserById(const std::string& userId);

    /**
     * @brief Получить всех пользователей
     * @return Вектор всех пользователей
     */
    std::vector<User> getAllUsers();

    /**
     * @brief Поиск пользователей по имени (частичное совпадение)
     * @param query Поисковый запрос
     * @return Вектор найденных пользователей
     */
    std::vector<User> searchUsers(const std::string& query);

    // ========================================================================
    // CHAT OPERATIONS
    // ========================================================================

    /**
     * @brief Создать новый чат
     * @param chat Структура чата
     * @return true если успешно
     */
    bool createChat(const Chat& chat);

    /**
     * @brief Получить чат по ID
     * @param chatId ID чата
     * @return Chat или nullopt если не найден
     */
    std::optional<Chat> getChatById(const std::string& chatId);

    /**
     * @brief Получить все чаты пользователя
     * @param userId ID пользователя
     * @return Вектор чатов, в которых участвует пользователь
     */
    std::vector<Chat> getChatsByUserId(const std::string& userId);

    /**
     * @brief Добавить участника в чат
     * @param chatId ID чата
     * @param userId ID пользователя
     * @return true если успешно
     */
    bool addChatParticipant(const std::string& chatId, const std::string& userId);

    /**
     * @brief Получить ID всех участников чата
     * @param chatId ID чата
     * @return Вектор ID участников
     */
    std::vector<std::string> getChatParticipantIds(const std::string& chatId);

    // ========================================================================
    // MESSAGE OPERATIONS
    // ========================================================================

    /**
     * @brief Вставить сообщение в БД
     * @param chatId ID целевого чата
     * @param message Сообщение
     * @return true если успешно
     */
    bool insertMessage(const std::string& chatId, const Message& message);

    /**
     * @brief Получить все сообщения из чата
     * @param chatId ID чата
     * @param limit Максимум результатов
     * @param offset Смещение (для pagination)
     * @return Вектор сообщений
     */
    std::vector<Message> getMessages(const std::string& chatId,
                                    size_t limit = 50,
                                    size_t offset = 0);

    /**
     * @brief Получить последнее сообщение чата
     * @param chatId ID чата
     * @return Message или nullopt если чат пуст
     */
    std::optional<Message> getLastMessage(const std::string& chatId);

    /**
     * @brief Удалить сообщение
     * @param messageId ID сообщения
     * @return true если успешно
     */
    bool deleteMessage(const std::string& messageId);

    /**
     * @brief Обновить текст сообщения
     * @param messageId ID сообщения
     * @param newText Новый текст
     * @return true если успешно
     */
    bool updateMessage(const std::string& messageId, const std::string& newText);

    /**
     * @brief Получить ID чата по ID сообщения
     * @param messageId ID сообщения
     * @return ID чата или пустая строка если не найдено
     */
    std::string getChatIdByMessageId(const std::string& messageId);

    /**
     * @brief Удалить участника из чата
     * @param chatId ID чата
     * @param userId ID пользователя
     * @return true если успешно
     */
    bool removeChatParticipant(const std::string& chatId, const std::string& userId);

    // ========================================================================
    // UTILITY
    // ========================================================================

    /**
     * @brief Закрыть БД
     */
    void close();

    /**
     * @brief Проверить, открыта ли БД
     */
    bool isOpen() const { return db_ != nullptr; }

private:
    /**
     * @brief Создать таблицы в БД
     * @return true если успешно
     */
    bool createTables();

    /**
     * @brief Выполнить миграции для существующих БД
     * @return true если успешно
     */
    bool runMigrations();

    /**
     * @brief Выполнить SQL запрос
     * @param sql SQL строка
     * @return true если успешно
     */
    bool executeSQL(const std::string& sql);

    /**
     * @brief Получить ID участников чата (без блокировки мьютекса)
     * @note Внутренний метод для использования внутри других методов с мьютексом
     */
    std::vector<std::string> getChatParticipantIdsUnlocked(const std::string& chatId);

    /**
     * @brief Получить пользователя по ID (без блокировки мьютекса)
     * @note Внутренний метод для использования внутри других методов с мьютексом
     */
    std::optional<User> getUserByIdUnlocked(const std::string& userId);

    /**
     * @brief Добавить участника в чат (без блокировки мьютекса)
     * @note Внутренний метод для использования внутри других методов с мьютексом
     */
    bool addChatParticipantUnlocked(const std::string& chatId, const std::string& userId);

    sqlite3* db_;
    std::string dbPath_;
    mutable std::mutex db_mutex_;
};
