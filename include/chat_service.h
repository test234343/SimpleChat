// ============================================================================
// include/chat_service.hpp
// Основной сервис управления логикой чата
// ============================================================================

#pragma once

#include "types.h"
#include "database.h"
#include <memory>
#include <functional>
#include <map>
#include <mutex>
#include <vector>

/**
 * @brief Основной сервис для управления логикой чата
 *
 * Отвечает за:
 * - Аутентификацию пользователей
 * - Управление чатами и сообщениями
 * - Трансляцию событий
 * - Координацию между клиентами
 */
class ChatService {
public:
    using EventCallback = std::function<void(const Event&)>;

    /**
     * @brief Конструктор
     * @param dbPath Путь к файлу базы данных
     * @throws std::runtime_error если не удается инициализировать БД
     */
    explicit ChatService(const std::string& dbPath = "data/chat.db");

    /**
     * @brief Деструктор
     */
    ~ChatService();

    // ========================================================================
    // AUTHENTICATION (6 API операций)
    // ========================================================================

    /**
     * @brief Аутентифицировать пользователя
     * @param name Имя пользователя
     * @param password Пароль
     * @return Объект User с информацией о пользователе
     * @throws std::runtime_error если аутентификация не удалась
     */
    User authenticate(const std::string& name, const std::string& password);

    /**
     * @brief Зарегистрировать нового пользователя
     * @param name Имя пользователя
     * @param password Пароль
     * @return Объект User с информацией о новом пользователе
     * @throws std::runtime_error если регистрация не удалась (пользователь уже существует)
     */
    User registerUser(const std::string& name, const std::string& password);

    /**
     * @brief Получить всех пользователей (кроме указанного)
     * @param excludeUserId ID пользователя для исключения (опционально)
     * @return Вектор User объектов
     */
    std::vector<User> getAllUsers(const std::string& excludeUserId = "");

    /**
     * @brief Поиск пользователей по имени
     * @param query Поисковый запрос
     * @return Вектор найденных пользователей
     */
    std::vector<User> searchUsers(const std::string& query);

    // ========================================================================
    // CHAT OPERATIONS (4 основные операции)
    // ========================================================================

    /**
     * @brief Получить все чаты пользователя
     * @param userId ID пользователя
     * @return Вектор Chat объектов
     * @throws std::runtime_error если ошибка БД
     */
    std::vector<Chat> getChats(const std::string& userId);

    /**
     * @brief Создать новый чат
     * @param chat Структура Chat с информацией о новом чате
     * @return Созданный Chat с ID
     * @throws std::invalid_argument если данные невалидны
     * @throws std::runtime_error если ошибка БД
     *
     * @example
     * Chat newChat;
     * newChat.type = ChatType::GROUP;
     * newChat.name = "Project Alpha";
     * newChat.participants = {alice, bob, charlie};
     * Chat created = service.createChat(newChat);
     */
    Chat createChat(const Chat& chat);

    /**
     * @brief Получить конкретный чат по ID
     * @param chatId ID чата
     * @return Chat если найден, nullopt иначе
     */
    std::optional<Chat> getChat(const std::string& chatId);

    // ========================================================================
    // MESSAGE OPERATIONS (3 основные операции)
    // ========================================================================

    /**
     * @brief Отправить сообщение в чат
     * @param chatId ID чата
     * @param message Объект Message для отправки
     * @throws std::invalid_argument если сообщение невалидно
     * @throws std::runtime_error если чат не найден
     *
     * @example
     * Message msg;
     * msg.id = Utils::generateUUID();
     * msg.senderId = user.id;
     * msg.text = "Hello, team!";
     * msg.timestamp = Utils::getCurrentTimestamp();
     * service.sendMessage(chatId, msg);
     */
    void sendMessage(const std::string& chatId, const Message& message);

    /**
     * @brief Получить сообщения из чата с пагинацией
     * @param chatId ID чата
     * @param limit Максимум сообщений для возврата (default 50)
     * @param offset Смещение для пагинации (default 0)
     * @return Вектор Message объектов
     *
     * @example
     * // Получить первые 50 сообщений
     * auto messages = service.getMessages(chatId);
     *
     * // Получить следующие 50
     * auto next = service.getMessages(chatId, 50, 50);
     */
    std::vector<Message> getMessages(const std::string& chatId,
                                    size_t limit = 50,
                                    size_t offset = 0);

    /**
     * @brief Редактировать сообщение
     * @param messageId ID сообщения
     * @param newText Новый текст сообщения
     * @throws std::runtime_error если сообщение не найдено или нет прав
     */
    void editMessage(const std::string& messageId, const std::string& newText);

    /**
     * @brief Удалить сообщение
     * @param messageId ID сообщения
     * @throws std::runtime_error если сообщение не найдено или нет прав
     */
    void deleteMessage(const std::string& messageId);

    /**
     * @brief Добавить участника в групповой чат
     * @param chatId ID чата
     * @param userId ID пользователя для добавления
     * @throws std::runtime_error если чат не найден или не является GROUP
     */
    void addChatParticipant(const std::string& chatId, const std::string& userId);

    /**
     * @brief Удалить участника из группового чата
     * @param chatId ID чата
     * @param userId ID пользователя для удаления
     * @throws std::runtime_error если чат не найден
     */
    void removeChatParticipant(const std::string& chatId, const std::string& userId);

    // ========================================================================
    // TYPING INDICATORS (Real-time уведомления)
    // ========================================================================

    /**
     * @brief Отправить уведомление о печати
     * @param chatId ID чата
     * @param userId ID пользователя который печатает
     * @param isTyping true если начал печатать, false если закончил
     *
     * @example
     * service.sendTyping(chatId, userId, true);  // Начал печатать
     * // ... пользователь печатает...
     * service.sendTyping(chatId, userId, false); // Закончил
     */
    void sendTyping(const std::string& chatId,
                   const std::string& userId,
                   bool isTyping);

    // ========================================================================
    // EVENT SYSTEM (Subscription pattern)
    // ========================================================================

    /**
     * @brief Подписаться на события (NEW_MESSAGE, NEW_CHAT, TYPING, etc.)
     * @param callback Функция обратного вызова которая будет вызвана при событии
     * @return Subscription ID для последующей отписки
     *
     * @example
     * int subId = service.subscribe([](const Event& e) {
     *     if (e.type == EventType::NEW_MESSAGE) {
     *         std::cout << "New message!" << std::endl;
     *     }
     * });
     *
     * // ... позже ...
     * service.unsubscribe(subId); // Отписаться
     */
    int subscribe(EventCallback callback);

    /**
     * @brief Отписаться от событий
     * @param subscriptionId ID подписки (полученный от subscribe)
     */
    void unsubscribe(int subscriptionId);
    
    /**
     * @brief Привязать подписку к пользователю
     */
    void setSubscriptionUser(int subscriptionId, const std::string& userId);

    // ========================================================================
    // SERVER MANAGEMENT
    // ========================================================================

    /**
     * @brief Запустить сервер
     * @param port Порт для прослушивания
     */
    void startServer(uint16_t port = 8080);

    /**
     * @brief Остановить сервер
     */
    void stop();

    /**
     * @brief Получить ID пользователя по имени
     * @param userId ID пользователя
     * @return User если найден
     * @throws std::runtime_error если не найден
     */
    User getUserById(const std::string& userId);

    /**
     * @brief Отметить пользователя как онлайн
     */
    void setUserOnline(const std::string& userId);

    /**
     * @brief Отметить пользователя как оффлайн
     */
    void setUserOffline(const std::string& userId);

private:
    /**
     * @brief Создать нового пользователя
     */
    User createNewUser(const std::string& name, const std::string& password);

    /**
     * @brief Трансляция события всем подписчикам
     */
    void broadcastEvent(const Event& event);

    /**
     * @brief Уведомить клиентов в чате об событии
     */
    void notifyClients(const std::string& chatId, const Event& event);

    // Subscription structure
    struct Subscription {
        EventCallback callback;
        std::string userId;
    };

    /**
     * @brief Проверить, онлайн ли пользователь
     */
    bool isUserOnline(const std::string& userId) const;
    
    /**
     * @brief Получить список онлайн пользователей
     */
    std::vector<std::string> getOnlineUsers() const;

    // Members
    std::unique_ptr<Database> db_;
    std::map<int, Subscription> subscribers_;
    int nextSubscriptionId_;
    bool running_;
    std::mutex subscribers_mutex_;
    std::map<std::string, bool> onlineUsers_;  // userId -> online status
    mutable std::mutex onlineUsers_mutex_;
};

