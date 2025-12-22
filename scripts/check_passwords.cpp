// ============================================================================
// scripts/check_passwords.cpp
// Утилита для проверки паролей пользователей
// Пытается определить правильные пароли для входа
// ============================================================================

#include <sqlite3.h>
#include <iostream>
#include <string>
#include <iomanip>
#include <vector>
#include <sstream>
#include <cstdint>

/**
 * @brief Проверяет пароль против хеша из базы данных
 * Использует тот же алгоритм, что и в types.cpp и init_database.cpp
 */

// Простая хеш-функция (копия из types.cpp)
std::string simpleHash(const std::string& input, const std::string& salt) {
    constexpr uint32_t FNV_OFFSET_BASIS = 2166136261u;
    constexpr uint32_t FNV_PRIME = 16777619u;
    
    uint32_t hash = FNV_OFFSET_BASIS;
    
    std::string combined = salt + input + salt;
    for (char c : combined) {
        hash ^= static_cast<unsigned char>(c);
        hash *= FNV_PRIME;
        hash = (hash << 13) | (hash >> 19);
        hash ^= static_cast<unsigned char>(c) * 31;
    }
    
    for (int round = 0; round < 1000; ++round) {
        for (char c : combined) {
            hash = ((hash << 5) + hash) + static_cast<unsigned char>(c);
            hash ^= hash >> 7;
        }
    }
    
    std::stringstream ss;
    ss << std::hex << hash;
    std::string result = ss.str();
    
    return salt + ":" + result;
}

// Проверка пароля (копия из types.cpp)
bool verifyPassword(const std::string& password, const std::string& hash) {
    if (password.empty() || hash.empty()) {
        return false;
    }
    
    if (hash.find(':') == std::string::npos) {
        // Старый формат
        std::string key = "a-very-secret-key";
        std::string hashedPassword = password;
        for (size_t i = 0; i < password.size(); ++i) {
            hashedPassword[i] = password[i] ^ key[i % key.size()];
        }
        return hashedPassword == hash;
    }
    
    size_t colonPos = hash.find(':');
    if (colonPos == std::string::npos) {
        return false;
    }
    
    std::string salt = hash.substr(0, colonPos);
    std::string storedHash = hash.substr(colonPos + 1);
    
    std::string computedHash = simpleHash(password, salt);
    size_t computedColonPos = computedHash.find(':');
    if (computedColonPos == std::string::npos) {
        return false;
    }
    
    std::string computedHashValue = computedHash.substr(computedColonPos + 1);
    
    return computedHashValue == storedHash;
}

struct UserInfo {
    std::string id;
    std::string name;
    std::string passwordHash;
    std::string workingPassword;
    bool passwordFound;
};

int main(int argc, char* argv[]) {
    std::string dbPath = "data/chat.db";
    
    if (argc > 1) {
        dbPath = argv[1];
    }
    
    sqlite3* db = nullptr;
    int rc = sqlite3_open(dbPath.c_str(), &db);
    
    if (rc != SQLITE_OK) {
        std::cerr << "❌ ERROR: Cannot open database: " << sqlite3_errmsg(db) << std::endl;
        return 1;
    }
    
    std::cout << "\n╔══════════════════════════════════════════════════════════════╗" << std::endl;
    std::cout << "║  Password Checker for Chat Users                             ║" << std::endl;
    std::cout << "╚══════════════════════════════════════════════════════════════╝\n" << std::endl;
    
    std::string sql = R"(
        SELECT id, name, passwordHash 
        FROM users 
        ORDER BY created_at ASC;
    )";
    
    sqlite3_stmt* stmt = nullptr;
    rc = sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);
    
    if (rc != SQLITE_OK) {
        std::cerr << "❌ ERROR: Failed to prepare statement: " << sqlite3_errmsg(db) << std::endl;
        sqlite3_close(db);
        return 1;
    }
    
    std::vector<UserInfo> users;
    
    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        UserInfo user;
        user.id = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
        user.name = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
        user.passwordHash = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
        user.passwordFound = false;
        
        // Пробуем стандартный пароль: {name}_password123
        std::string testPassword = user.name + "_password123";
        if (verifyPassword(testPassword, user.passwordHash)) {
            user.workingPassword = testPassword;
            user.passwordFound = true;
        } else {
            // Пробуем другие варианты
            std::vector<std::string> testPasswords = {
                user.name + "_password123",
                user.name + "123",
                "password",
                user.name,
                user.name + "_pass",
            };
            
            for (const auto& pwd : testPasswords) {
                if (verifyPassword(pwd, user.passwordHash)) {
                    user.workingPassword = pwd;
                    user.passwordFound = true;
                    break;
                }
            }
        }
        
        users.push_back(user);
    }
    
    sqlite3_finalize(stmt);
    
    if (users.empty()) {
        std::cout << "⚠ No users found in database." << std::endl;
        sqlite3_close(db);
        return 0;
    }
    
    std::cout << "Found " << users.size() << " user(s):\n" << std::endl;
    
    std::cout << std::left 
              << std::setw(12) << "Username" 
              << std::setw(20) << "Password" 
              << std::setw(10) << "Status" 
              << std::endl;
    
    std::cout << std::string(42, '-') << std::endl;
    
    for (const auto& user : users) {
        std::cout << std::left
                  << std::setw(12) << user.name;
        
        if (user.passwordFound) {
            std::cout << std::setw(20) << user.workingPassword
                      << std::setw(10) << "✓ Found";
        } else {
            std::cout << std::setw(20) << "???"
                      << std::setw(10) << "✗ Unknown";
        }
        std::cout << std::endl;
    }
    
    std::cout << "\n" << std::string(42, '=') << std::endl;
    std::cout << "\n📋 Working Passwords (excluding Alice):\n" << std::endl;
    
    bool found = false;
    for (const auto& user : users) {
        if (user.name != "Alice" && user.name != "alice" && user.passwordFound) {
            std::cout << "   • " << std::setw(12) << user.name 
                      << " → " << user.workingPassword << std::endl;
            found = true;
        }
    }
    
    if (!found) {
        std::cout << "   ⚠ Could not determine passwords for users." << std::endl;
        std::cout << "   Try registering new users or check database initialization." << std::endl;
    }
    
    std::cout << "\n" << std::string(42, '=') << std::endl;
    std::cout << "✓ Database: " << dbPath << std::endl;
    std::cout << "\n" << std::endl;
    
    sqlite3_close(db);
    return 0;
}

