// ============================================================================
// src/types.cpp
// Реализация утилит для типов
// ============================================================================

#include "types.h"
#include <random>
#include <sstream>
#include <iomanip>
#include <chrono>
#include <algorithm>
#include <cstring>

// Для более безопасного хеширования используем простой алгоритм на основе SHA-подобной функции
// В production рекомендуется использовать bcrypt или argon2
namespace {
    // Простая хеш-функция на основе FNV-1a и дополнительных операций
    // Это лучше чем XOR, но все еще не идеально для production
    std::string simpleHash(const std::string& input, const std::string& salt) {
        constexpr uint32_t FNV_OFFSET_BASIS = 2166136261u;
        constexpr uint32_t FNV_PRIME = 16777619u;
        
        uint32_t hash = FNV_OFFSET_BASIS;
        
        // Хешируем соль и пароль вместе
        std::string combined = salt + input + salt;
        for (char c : combined) {
            hash ^= static_cast<unsigned char>(c);
            hash *= FNV_PRIME;
            // Дополнительные операции для усложнения
            hash = (hash << 13) | (hash >> 19);
            hash ^= static_cast<unsigned char>(c) * 31;
        }
        
        // Множественные раунды
        for (int round = 0; round < 1000; ++round) {
            for (char c : combined) {
                hash = ((hash << 5) + hash) + static_cast<unsigned char>(c);
                hash ^= hash >> 7;
            }
        }
        
        // Конвертируем в hex строку
        std::stringstream ss;
        ss << std::hex << hash;
        std::string result = ss.str();
        
        // Добавляем соль в начало для хранения
        return salt + ":" + result;
    }
    
    std::string generateSalt() {
        static std::random_device rd;
        static std::mt19937 gen(rd());
        static std::uniform_int_distribution<> dis(0, 15);
        
        std::stringstream ss;
        for (int i = 0; i < 16; ++i) {
            ss << std::hex << dis(gen);
        }
        return ss.str();
    }
}


namespace Utils {

/**
 * @brief Генерирует UUID v4
 */
std::string generateUUID() {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_int_distribution<> dis(0, 15);

    std::stringstream ss;

    for (int i = 0; i < 8; ++i) {
        ss << std::hex << dis(gen);
    }
    ss << "-";
    for (int i = 0; i < 4; ++i) {
        ss << std::hex << dis(gen);
    }
    ss << "-4"; // Version 4
    for (int i = 0; i < 3; ++i) {
        ss << std::hex << dis(gen);
    }
    ss << "-";
    ss << std::hex << (8 + dis(gen) % 4); // Variant 10
    for (int i = 0; i < 3; ++i) {
        ss << std::hex << dis(gen);
    }
    ss << "-";
    for (int i = 0; i < 12; ++i) {
        ss << std::hex << dis(gen);
    }

    return ss.str();
}

/**
 * @brief Получить текущее время в миллисекундах
 */
int64_t getCurrentTimestamp() {
    auto now = std::chrono::high_resolution_clock::now();
    auto duration = now.time_since_epoch();
    return std::chrono::duration_cast<std::chrono::milliseconds>(duration).count();
}

/**
 * @brief Выбрать случайный цвет аватара
 */
std::string getRandomAvatarColor() {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_int_distribution<> dis(0, AvatarColors::COUNT - 1);

    return std::string(AvatarColors::COLORS[dis(gen)]);
}

/**
 * @brief Хешировать пароль с использованием соли
 * @note Используется улучшенный алгоритм хеширования с солью
 * @note Для production рекомендуется использовать bcrypt, argon2 или scrypt
 * @note Текущая реализация безопаснее чем XOR, но для критичных систем используйте специализированные библиотеки
 */
std::string hashPassword(const std::string& password) {
    if (password.empty()) {
        throw std::invalid_argument("Password cannot be empty");
    }
    
    // Генерируем случайную соль
    std::string salt = generateSalt();
    
    // Хешируем пароль с солью
    return simpleHash(password, salt);
}

/**
 * @brief Проверить пароль против хеша
 * @param password Пароль для проверки
 * @param hash Хранимый хеш в формате "salt:hash"
 * @return true если пароль совпадает
 */
bool verifyPassword(const std::string& password, const std::string& hash) {
    if (password.empty() || hash.empty()) {
        return false;
    }
    
    // Проверяем старый формат (для обратной совместимости)
    if (hash.find(':') == std::string::npos) {
        // Старый формат без соли - используем простую проверку для миграции
        // В production нужно перехешировать все пароли
        std::string key = "a-very-secret-key";
        std::string hashedPassword = password;
        for (size_t i = 0; i < password.size(); ++i) {
            hashedPassword[i] = password[i] ^ key[i % key.size()];
        }
        return hashedPassword == hash;
    }
    
    // Новый формат с солью
    size_t colonPos = hash.find(':');
    if (colonPos == std::string::npos) {
        return false;
    }
    
    std::string salt = hash.substr(0, colonPos);
    std::string storedHash = hash.substr(colonPos + 1);
    
    // Вычисляем хеш пароля с той же солью
    std::string computedHash = simpleHash(password, salt);
    size_t computedColonPos = computedHash.find(':');
    if (computedColonPos == std::string::npos) {
        return false;
    }
    
    std::string computedHashValue = computedHash.substr(computedColonPos + 1);
    
    return computedHashValue == storedHash;
}

} // namespace Utils