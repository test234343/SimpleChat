
// ============================================================================
// scripts/init_database.cpp
// Скрипт инициализации базы данных с примерными данными
// ============================================================================

#include <sqlite3.h>
#include <iostream>
#include <string>
#include <vector>
#include <chrono>
#include <sstream>
#include <iomanip>
#include <cstdint>

/**
 * @brief Инициализирует базу данных с примерными данными
 * 
 * Использование:
 *   g++ -std=c++17 init_database.cpp -lsqlite3 -o init_db
 *   ./init_db data/chat.db
 */

class DatabaseInitializer {
private:
    sqlite3* db_;
    
public:
    DatabaseInitializer(const std::string& dbPath) : db_(nullptr) {
        int rc = sqlite3_open(dbPath.c_str(), &db_);
        if (rc != SQLITE_OK) {
            throw std::runtime_error(std::string("Cannot open database: ") + sqlite3_errmsg(db_));
        }
        std::cout << "[Init] Database opened: " << dbPath << std::endl;
    }
    
    ~DatabaseInitializer() {
        if (db_) {
            sqlite3_close(db_);
        }
    }
    
    void initialize() {
        std::cout << "\n[Init] Starting database initialization..." << std::endl;
        
        // Включить foreign keys
        executeSQL("PRAGMA foreign_keys = ON;");
        
        // Создать таблицы
        createTables();
        
        // Вставить примерные данные
        insertSampleData();
        
        std::cout << "[Init] ✓ Database initialization completed successfully!\n" << std::endl;
    }
    
private:
    void createTables() {
        std::cout << "[Init] Creating tables..." << std::endl;
        
        // Users table
        std::string usersSql = R"(
            CREATE TABLE IF NOT EXISTS users (
                id TEXT PRIMARY KEY,
                name TEXT UNIQUE NOT NULL,
                avatarColor TEXT NOT NULL,
                passwordHash TEXT NOT NULL,
                created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
            );
        )";
        executeSQL(usersSql);
        std::cout << "  ✓ users table created" << std::endl;
        
        // Chats table
        std::string chatsSql = R"(
            CREATE TABLE IF NOT EXISTS chats (
                id TEXT PRIMARY KEY,
                type TEXT NOT NULL CHECK(type IN ('DIRECT', 'GROUP')),
                name TEXT,
                created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
            );
        )";
        executeSQL(chatsSql);
        std::cout << "  ✓ chats table created" << std::endl;
        
        // Chat participants table
        std::string participantsSql = R"(
            CREATE TABLE IF NOT EXISTS chat_participants (
                chat_id TEXT NOT NULL,
                user_id TEXT NOT NULL,
                joined_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
                PRIMARY KEY (chat_id, user_id),
                FOREIGN KEY (chat_id) REFERENCES chats(id) ON DELETE CASCADE,
                FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE CASCADE
            );
        )";
        executeSQL(participantsSql);
        std::cout << "  ✓ chat_participants table created" << std::endl;
        
        // Messages table
        std::string messagesSql = R"(
            CREATE TABLE IF NOT EXISTS messages (
                id TEXT PRIMARY KEY,
                chat_id TEXT NOT NULL,
                sender_id TEXT NOT NULL,
                text TEXT,
                imageUrl TEXT,
                replyTo_id TEXT,
                timestamp INTEGER NOT NULL,
                created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
                FOREIGN KEY (chat_id) REFERENCES chats(id) ON DELETE CASCADE,
                FOREIGN KEY (sender_id) REFERENCES users(id) ON DELETE CASCADE,
                FOREIGN KEY (replyTo_id) REFERENCES messages(id) ON DELETE SET NULL
            );
        )";
        executeSQL(messagesSql);
        std::cout << "  ✓ messages table created" << std::endl;
    }
    
    void insertSampleData() {
        std::cout << "[Init] Inserting sample data..." << std::endl;
        
        // Check if data already exists
        if (dataExists()) {
            std::cout << "  ⚠ Data already exists, skipping sample data insertion" << std::endl;
            return;
        }
        
        // Insert sample users
        insertUsers();
        
        // Insert sample chats
        insertChats();
        
        // Insert sample messages
        insertMessages();
        
        std::cout << "  ✓ Sample data inserted successfully" << std::endl;
    }
    
    bool dataExists() {
        sqlite3_stmt* stmt;
        const char* sql = "SELECT COUNT(*) FROM users;";
        
        if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) != SQLITE_OK) {
            return false;
        }
        
        bool exists = false;
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            int count = sqlite3_column_int(stmt, 0);
            exists = (count > 0);
        }
        
        sqlite3_finalize(stmt);
        return exists;
    }
    
    void insertUsers() {
        std::vector<std::tuple<std::string, std::string, std::string>> users = {
            {"user-001", "Alice", "#FF6B6B"},
            {"user-002", "Bob", "#4ECDC4"},
            {"user-003", "Charlie", "#45B7D1"},
            {"user-004", "Diana", "#FFA07A"},
            {"user-005", "Eve", "#98D8C8"}
        };
        
        for (const auto& [id, name, color] : users) {
            std::string sql = R"(
                INSERT OR IGNORE INTO users (id, name, avatarColor, passwordHash)
                VALUES (?, ?, ?, ?);
            )";
            
            sqlite3_stmt* stmt;
            sqlite3_prepare_v2(db_, sql.c_str(), -1, &stmt, nullptr);
            
            // Используем тот же алгоритм хеширования, что и в types.cpp
            std::string password = name + "_password123";
            std::string passwordHash;
            
            // Простая реализация хеширования (аналогично types.cpp)
            // В production используйте bcrypt или argon2
            constexpr uint32_t FNV_OFFSET_BASIS = 2166136261u;
            constexpr uint32_t FNV_PRIME = 16777619u;
            
            // Генерируем соль на основе имени (для детерминированности в тестовых данных)
            std::string salt = name.substr(0, 8) + "12345678";
            if (salt.length() > 16) salt = salt.substr(0, 16);
            
            uint32_t hash = FNV_OFFSET_BASIS;
            std::string combined = salt + password + salt;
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
            
            std::stringstream hashStream;
            hashStream << std::hex << hash;
            passwordHash = salt + ":" + hashStream.str();
            sqlite3_bind_text(stmt, 1, id.c_str(), -1, SQLITE_STATIC);
            sqlite3_bind_text(stmt, 2, name.c_str(), -1, SQLITE_STATIC);
            sqlite3_bind_text(stmt, 3, color.c_str(), -1, SQLITE_STATIC);
            sqlite3_bind_text(stmt, 4, passwordHash.c_str(), -1, SQLITE_TRANSIENT);
            
            if (sqlite3_step(stmt) != SQLITE_DONE) {
                std::cerr << "[Error] Failed to insert user: " << name << std::endl;
            }
            sqlite3_finalize(stmt);
        }
        
        std::cout << "  ✓ 5 sample users created" << std::endl;
    }
    
    void insertChats() {
        std::vector<std::tuple<std::string, std::string, std::string>> chats = {
            {"chat-001", "DIRECT", ""},
            {"chat-002", "GROUP", "Team Developers"},
            {"chat-003", "GROUP", "Project Alpha"},
            {"chat-004", "DIRECT", ""}
        };
        
        std::vector<std::tuple<std::string, std::string>> participants = {
            // DIRECT chat between Alice and Bob
            {"chat-001", "user-001"},
            {"chat-001", "user-002"},
            
            // GROUP chat - Team Developers
            {"chat-002", "user-001"},
            {"chat-002", "user-002"},
            {"chat-002", "user-003"},
            {"chat-002", "user-004"},
            
            // GROUP chat - Project Alpha
            {"chat-003", "user-002"},
            {"chat-003", "user-003"},
            {"chat-003", "user-005"},
            
            // DIRECT chat between Charlie and Diana
            {"chat-004", "user-003"},
            {"chat-004", "user-004"}
        };
        
        // Insert chats
        for (const auto& [id, type, name] : chats) {
            std::string sql = R"(
                INSERT OR IGNORE INTO chats (id, type, name)
                VALUES (?, ?, ?);
            )";
            
            sqlite3_stmt* stmt;
            sqlite3_prepare_v2(db_, sql.c_str(), -1, &stmt, nullptr);
            
            sqlite3_bind_text(stmt, 1, id.c_str(), -1, SQLITE_STATIC);
            sqlite3_bind_text(stmt, 2, type.c_str(), -1, SQLITE_STATIC);
            if (!name.empty()) {
                sqlite3_bind_text(stmt, 3, name.c_str(), -1, SQLITE_STATIC);
            } else {
                sqlite3_bind_null(stmt, 3);
            }
            
            if (sqlite3_step(stmt) != SQLITE_DONE) {
                std::cerr << "[Error] Failed to insert chat: " << id << std::endl;
            }
            sqlite3_finalize(stmt);
        }
        
        // Insert participants
        for (const auto& [chatId, userId] : participants) {
            std::string sql = R"(
                INSERT OR IGNORE INTO chat_participants (chat_id, user_id)
                VALUES (?, ?);
            )";
            
            sqlite3_stmt* stmt;
            sqlite3_prepare_v2(db_, sql.c_str(), -1, &stmt, nullptr);
            
            sqlite3_bind_text(stmt, 1, chatId.c_str(), -1, SQLITE_STATIC);
            sqlite3_bind_text(stmt, 2, userId.c_str(), -1, SQLITE_STATIC);
            
            if (sqlite3_step(stmt) != SQLITE_DONE) {
                std::cerr << "[Error] Failed to insert participant" << std::endl;
            }
            sqlite3_finalize(stmt);
        }
        
        std::cout << "  ✓ 4 sample chats created with participants" << std::endl;
    }
    
    void insertMessages() {
        auto now = std::chrono::system_clock::now();
        auto duration = now.time_since_epoch();
        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(duration).count();
        
        std::vector<std::tuple<std::string, std::string, std::string, std::string, int64_t>> messages = {
            // Messages in Team Developers chat
            {"msg-001", "chat-002", "user-001", "Hey team! Let's start the standup", static_cast<int64_t>(ms - 3600000)},
            {"msg-002", "chat-002", "user-002", "Sure! I'll go first", static_cast<int64_t>(ms - 3500000)},
            {"msg-003", "chat-002", "user-003", "I worked on the database layer", static_cast<int64_t>(ms - 3400000)},
            {"msg-004", "chat-002", "user-004", "And I completed the API endpoints", static_cast<int64_t>(ms - 3300000)},
            {"msg-005", "chat-002", "user-001", "Great progress everyone!", static_cast<int64_t>(ms - 3200000)},
            
            // Messages in Project Alpha chat
            {"msg-006", "chat-003", "user-002", "The deployment is ready for testing", static_cast<int64_t>(ms - 2000000)},
            {"msg-007", "chat-003", "user-005", "I'll run the test suite now", static_cast<int64_t>(ms - 1900000)},
            {"msg-008", "chat-003", "user-003", "All tests passed! ✓", static_cast<int64_t>(ms - 1800000)},
            
            // Messages in Alice-Bob chat
            {"msg-009", "chat-001", "user-001", "Hi Bob, did you get my email?", static_cast<int64_t>(ms - 900000)},
            {"msg-010", "chat-001", "user-002", "Yes, I'll review it tomorrow", static_cast<int64_t>(ms - 800000)},
        };
        
        for (const auto& [id, chatId, senderId, text, timestamp] : messages) {
            std::string sql = R"(
                INSERT OR IGNORE INTO messages (id, chat_id, sender_id, text, timestamp)
                VALUES (?, ?, ?, ?, ?);
            )";
            
            sqlite3_stmt* stmt;
            sqlite3_prepare_v2(db_, sql.c_str(), -1, &stmt, nullptr);
            
            sqlite3_bind_text(stmt, 1, id.c_str(), -1, SQLITE_STATIC);
            sqlite3_bind_text(stmt, 2, chatId.c_str(), -1, SQLITE_STATIC);
            sqlite3_bind_text(stmt, 3, senderId.c_str(), -1, SQLITE_STATIC);
            sqlite3_bind_text(stmt, 4, text.c_str(), -1, SQLITE_STATIC);
            sqlite3_bind_int64(stmt, 5, timestamp);
            
            if (sqlite3_step(stmt) != SQLITE_DONE) {
                std::cerr << "[Error] Failed to insert message: " << id << std::endl;
            }
            sqlite3_finalize(stmt);
        }
        
        std::cout << "  ✓ 10 sample messages created" << std::endl;
    }
    
    void executeSQL(const std::string& sql) {
        char* errMsg = nullptr;
        int rc = sqlite3_exec(db_, sql.c_str(), nullptr, nullptr, &errMsg);
        
        if (rc != SQLITE_OK) {
            std::cerr << "[Error] SQL error: " << errMsg << std::endl;
            sqlite3_free(errMsg);
            throw std::runtime_error("SQL execution failed");
        }
    }
};

int main(int argc, char* argv[]) {
    std::string dbPath = "data/chat.db";
    
    if (argc > 1) {
        dbPath = argv[1];
    }
    
    std::cout << "\n╔════════════════════════════════════════╗" << std::endl;
    std::cout << "║  Chat Database Initializer              ║" << std::endl;
    std::cout << "║  SQLite3 Database Setup Script          ║" << std::endl;
    std::cout << "╚════════════════════════════════════════╝\n" << std::endl;
    
    try {
        DatabaseInitializer initializer(dbPath);
        initializer.initialize();
        
        std::cout << "═══════════════════════════════════════════" << std::endl;
        std::cout << "✓ SUCCESS: Database ready!" << std::endl;
        std::cout << "  Location: " << dbPath << std::endl;
        std::cout << "  Status: Ready for chat server" << std::endl;
        std::cout << "═══════════════════════════════════════════\n" << std::endl;
        
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "\n❌ ERROR: " << e.what() << std::endl;
        return 1;
    }
}