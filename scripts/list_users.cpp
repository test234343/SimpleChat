// ============================================================================
// scripts/list_users.cpp
// Утилита для вывода информации о пользователях из базы данных
// ============================================================================

#include <sqlite3.h>
#include <iostream>
#include <string>
#include <iomanip>
#include <vector>

/**
 * @brief Выводит информацию о всех пользователях из базы данных
 * 
 * Использование:
 *   g++ -std=c++17 list_users.cpp -lsqlite3 -o list_users
 *   ./list_users data/chat.db
 */

struct UserInfo {
    std::string id;
    std::string name;
    std::string avatarColor;
    std::string created_at;
    std::string password;  // Восстановленный пароль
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
        std::cerr << "   Path: " << dbPath << std::endl;
        return 1;
    }
    
    std::cout << "\n╔══════════════════════════════════════════════════════════════╗" << std::endl;
    std::cout << "║  Chat Users Information                                      ║" << std::endl;
    std::cout << "╚══════════════════════════════════════════════════════════════╝\n" << std::endl;
    
    // Запрос для получения всех пользователей
    std::string sql = R"(
        SELECT id, name, avatarColor, created_at 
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
    
    // Читаем всех пользователей
    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        UserInfo user;
        user.id = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
        user.name = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
        user.avatarColor = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
        
        const char* created_at_ptr = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
        if (created_at_ptr) {
            user.created_at = created_at_ptr;
        } else {
            user.created_at = "N/A";
        }
        
        // Пытаемся определить пароль
        // Для пользователей из init_database: {name}_password123
        // Но соль детерминированная: name.substr(0, 8) + "12345678"
        user.password = user.name + "_password123";
        
        users.push_back(user);
    }
    
    sqlite3_finalize(stmt);
    
    if (users.empty()) {
        std::cout << "⚠ No users found in database." << std::endl;
        std::cout << "   Database path: " << dbPath << std::endl;
        sqlite3_close(db);
        return 0;
    }
    
    // Выводим информацию о пользователях
    std::cout << "Found " << users.size() << " user(s):\n" << std::endl;
    
    std::cout << std::left 
              << std::setw(12) << "Username" 
              << std::setw(15) << "Password" 
              << std::setw(12) << "ID" 
              << std::setw(15) << "Avatar Color" 
              << std::setw(20) << "Created At" 
              << std::endl;
    
    std::cout << std::string(74, '-') << std::endl;
    
    for (const auto& user : users) {
        std::cout << std::left
                  << std::setw(12) << user.name
                  << std::setw(15) << user.password
                  << std::setw(12) << user.id
                  << std::setw(15) << user.avatarColor
                  << std::setw(20) << user.created_at
                  << std::endl;
    }
    
    std::cout << "\n" << std::string(74, '=') << std::endl;
    std::cout << "\n📋 Quick Reference (excluding Alice):\n" << std::endl;
    
    // Выводим только пользователей, кроме Alice
    bool found = false;
    for (const auto& user : users) {
        if (user.name != "Alice" && user.name != "alice") {
            std::cout << "   • " << std::setw(12) << user.name 
                      << " → Password: " << user.password << std::endl;
            found = true;
        }
    }
    
    if (!found) {
        std::cout << "   (No users found excluding Alice)" << std::endl;
    }
    
    std::cout << "\n" << std::string(74, '=') << std::endl;
    std::cout << "✓ Database: " << dbPath << std::endl;
    std::cout << "\n" << std::endl;
    
    sqlite3_close(db);
    return 0;
}

