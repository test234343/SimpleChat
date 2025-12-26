// ============================================================================
// src/database.cpp
// Реализация SQLite3 wrapper
// ============================================================================

#include "database.h"
#include <iostream>
#include <sqlite3.h>
#include <stdexcept>

Database::Database(const std::string& dbPath)
    : db_(nullptr), dbPath_(dbPath) {
}

Database::~Database() {
    close();
}

bool Database::initialize() {
    std::lock_guard<std::mutex> lock(db_mutex_);

    int rc = sqlite3_open(dbPath_.c_str(), &db_);
    if (rc != SQLITE_OK) {
        std::cerr << "[Database] Error opening database: " << sqlite3_errmsg(db_) << std::endl;
        return false;
    }

    // Включить foreign keys
    executeSQL("PRAGMA foreign_keys = ON;");

    return createTables();
}

bool Database::createTables() {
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

    // Chats table
    std::string chatsSql = R"(
        CREATE TABLE IF NOT EXISTS chats (
            id TEXT PRIMARY KEY,
            type TEXT NOT NULL CHECK(type IN ('DIRECT', 'GROUP')),
            name TEXT,
            created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
        );
    )";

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

    // Messages table
    std::string messagesSql = R"(
        CREATE TABLE IF NOT EXISTS messages (
            id TEXT PRIMARY KEY,
            chat_id TEXT NOT NULL,
            sender_id TEXT NOT NULL,
            text TEXT,
            imageUrl TEXT,
            replyTo_id TEXT,
            voice_file_id TEXT,
            voice_duration INTEGER,
            voice_mime_type TEXT,
            timestamp INTEGER NOT NULL,
            created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
            FOREIGN KEY (chat_id) REFERENCES chats(id) ON DELETE CASCADE,
            FOREIGN KEY (sender_id) REFERENCES users(id) ON DELETE CASCADE,
            FOREIGN KEY (replyTo_id) REFERENCES messages(id) ON DELETE SET NULL
        );
    )";

    if (!executeSQL(usersSql) ||
        !executeSQL(chatsSql) ||
        !executeSQL(participantsSql) ||
        !executeSQL(messagesSql)) {
        return false;
    }

    // Run migrations for existing databases
    if (!runMigrations()) {
        return false;
    }

    // Indexes for performance (run after migrations)
    std::string indexesSql1 = "CREATE INDEX IF NOT EXISTS idx_messages_chat_timestamp ON messages(chat_id, timestamp DESC);";
    std::string indexesSql2 = "CREATE INDEX IF NOT EXISTS idx_participants_user ON chat_participants(user_id);";
    std::string indexesSql3 = "CREATE INDEX IF NOT EXISTS idx_messages_voice ON messages(voice_file_id) WHERE voice_file_id IS NOT NULL;";

    return executeSQL(indexesSql1) &&
           executeSQL(indexesSql2) &&
           executeSQL(indexesSql3);
}

bool Database::runMigrations() {
    // Migration: Add voice message columns if they don't exist
    // Check if voice_file_id column exists
    std::string checkSql = "SELECT voice_file_id FROM messages LIMIT 1;";
    sqlite3_stmt* stmt = nullptr;
    int rc = sqlite3_prepare_v2(db_, checkSql.c_str(), -1, &stmt, nullptr);
    
    if (rc != SQLITE_OK) {
        // Column doesn't exist, add it
        std::cout << "[Database] Running migration: Adding voice message columns..." << std::endl;
        
        if (!executeSQL("ALTER TABLE messages ADD COLUMN voice_file_id TEXT;")) {
            std::cerr << "[Database] Migration failed: voice_file_id" << std::endl;
            return false;
        }
        if (!executeSQL("ALTER TABLE messages ADD COLUMN voice_duration INTEGER;")) {
            std::cerr << "[Database] Migration failed: voice_duration" << std::endl;
            return false;
        }
        if (!executeSQL("ALTER TABLE messages ADD COLUMN voice_mime_type TEXT;")) {
            std::cerr << "[Database] Migration failed: voice_mime_type" << std::endl;
            return false;
        }
        
        std::cout << "[Database] Migration completed: Voice message columns added" << std::endl;
    } else {
        sqlite3_finalize(stmt);
    }
    
    return true;
}

void Database::beginTransaction() {
    std::lock_guard<std::mutex> lock(db_mutex_);
    executeSQL("BEGIN TRANSACTION;");
}

void Database::commit() {
    std::lock_guard<std::mutex> lock(db_mutex_);
    executeSQL("COMMIT;");
}

void Database::rollback() {
    std::lock_guard<std::mutex> lock(db_mutex_);
    executeSQL("ROLLBACK;");
}

bool Database::executeSQL(const std::string& sql) {
    if (!db_) {
        std::cerr << "[Database] Error: Database not initialized" << std::endl;
        return false;
    }

    char* errMsg = nullptr;
    int rc = sqlite3_exec(db_, sql.c_str(), nullptr, nullptr, &errMsg);

    if (rc != SQLITE_OK) {
        std::string errorMsg = errMsg ? errMsg : "Unknown SQLite error";
        std::cerr << "[Database] SQL error (" << rc << "): " << errorMsg << std::endl;
        std::cerr << "[Database] Failed SQL: " << sql << std::endl;
        
        if (errMsg) {
            sqlite3_free(errMsg);
        }
        
        // Проверяем критические ошибки
        if (rc == SQLITE_CORRUPT || rc == SQLITE_NOTADB) {
            std::cerr << "[Database] CRITICAL: Database file is corrupted!" << std::endl;
        } else if (rc == SQLITE_FULL || rc == SQLITE_IOERR) {
            std::cerr << "[Database] CRITICAL: Disk I/O error!" << std::endl;
        }
        
        return false;
    }

    return true;
}

// ============================================================================
// USER OPERATIONS
// ============================================================================

bool Database::insertUser(const User& user) {
    std::lock_guard<std::mutex> lock(db_mutex_);

    if (!db_) return false;

    std::string sql = R"(
        INSERT INTO users (id, name, avatarColor, passwordHash)
        VALUES (?, ?, ?, ?);
    )";

    sqlite3_stmt* stmt = nullptr;
    int rc = sqlite3_prepare_v2(db_, sql.c_str(), -1, &stmt, nullptr);

    if (rc != SQLITE_OK) {
        std::cerr << "[Database] Prepare error (" << rc << "): " << sqlite3_errmsg(db_) << std::endl;
        std::cerr << "[Database] Failed SQL: " << sql << std::endl;
        if (stmt) {
            sqlite3_finalize(stmt);
        }
        return false;
    }

    sqlite3_bind_text(stmt, 1, user.id.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 2, user.name.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 3, user.avatarColor.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 4, user.passwordHash.c_str(), -1, SQLITE_STATIC);

    rc = sqlite3_step(stmt);
    bool success = (rc == SQLITE_DONE);
    
    if (!success && rc != SQLITE_CONSTRAINT) {
        std::cerr << "[Database] Step error (" << rc << "): " << sqlite3_errmsg(db_) << std::endl;
    } else if (rc == SQLITE_CONSTRAINT) {
        std::cerr << "[Database] Constraint violation: User with this name may already exist" << std::endl;
    }
    
    sqlite3_finalize(stmt);
    return success;
}

std::optional<User> Database::getUserByName(const std::string& name) {
    std::lock_guard<std::mutex> lock(db_mutex_);

    if (!db_) return std::nullopt;

    std::string sql = R"(
        SELECT id, name, avatarColor, passwordHash FROM users WHERE name = ?;
    )";

    sqlite3_stmt* stmt = nullptr;
    int rc = sqlite3_prepare_v2(db_, sql.c_str(), -1, &stmt, nullptr);

    if (rc != SQLITE_OK) {
        return std::nullopt;
    }

    sqlite3_bind_text(stmt, 1, name.c_str(), -1, SQLITE_STATIC);

    if (sqlite3_step(stmt) == SQLITE_ROW) {
        User user;
        user.id = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
        user.name = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
        user.avatarColor = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
        user.passwordHash = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));

        sqlite3_finalize(stmt);
        return user;
    }

    sqlite3_finalize(stmt);
    return std::nullopt;
}

std::optional<User> Database::getUserByIdUnlocked(const std::string& userId) {
    if (!db_) return std::nullopt;

    std::string sql = R"(
        SELECT id, name, avatarColor, passwordHash FROM users WHERE id = ?;
    )";

    sqlite3_stmt* stmt = nullptr;
    int rc = sqlite3_prepare_v2(db_, sql.c_str(), -1, &stmt, nullptr);

    if (rc != SQLITE_OK) {
        return std::nullopt;
    }

    sqlite3_bind_text(stmt, 1, userId.c_str(), -1, SQLITE_STATIC);

    if (sqlite3_step(stmt) == SQLITE_ROW) {
        User user;
        user.id = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
        user.name = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
        user.avatarColor = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
        user.passwordHash = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));

        sqlite3_finalize(stmt);
        return user;
    }

    sqlite3_finalize(stmt);
    return std::nullopt;
}

std::optional<User> Database::getUserById(const std::string& userId) {
    std::lock_guard<std::mutex> lock(db_mutex_);
    return getUserByIdUnlocked(userId);
}

std::vector<User> Database::getAllUsers() {
    std::lock_guard<std::mutex> lock(db_mutex_);

    std::vector<User> users;
    if (!db_) return users;

    // Оптимизация: не выбираем passwordHash, так как он не используется
    std::string sql = R"(
        SELECT id, name, avatarColor FROM users ORDER BY created_at DESC;
    )";

    sqlite3_stmt* stmt = nullptr;
    int rc = sqlite3_prepare_v2(db_, sql.c_str(), -1, &stmt, nullptr);

    if (rc != SQLITE_OK) {
        return users;
    }

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        User user;
        user.id = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
        user.name = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
        user.avatarColor = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
        // Не загружаем хеш пароля для безопасности - passwordHash остается пустым

        users.push_back(user);
    }

    sqlite3_finalize(stmt);
    return users;
}

std::vector<User> Database::searchUsers(const std::string& query) {
    std::lock_guard<std::mutex> lock(db_mutex_);

    std::vector<User> users;
    if (!db_) return users;

    std::string sql = R"(
        SELECT id, name, avatarColor, passwordHash FROM users 
        WHERE name LIKE ? 
        ORDER BY name ASC;
    )";

    sqlite3_stmt* stmt = nullptr;
    int rc = sqlite3_prepare_v2(db_, sql.c_str(), -1, &stmt, nullptr);

    if (rc != SQLITE_OK) {
        return users;
    }

    std::string likeQuery = "%" + query + "%";
    sqlite3_bind_text(stmt, 1, likeQuery.c_str(), -1, SQLITE_STATIC);

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        User user;
        user.id = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
        user.name = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
        user.avatarColor = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
        // Skip password hash
        users.push_back(user);
    }

    sqlite3_finalize(stmt);
    return users;
}

// ============================================================================
// CHAT OPERATIONS
// ============================================================================

bool Database::createChat(const Chat& chat) {
    std::cout << "[Database] createChat called: id=" << chat.id 
              << ", type=" << (chat.type == ChatType::DIRECT ? "DIRECT" : "GROUP")
              << ", participants=" << chat.participants.size() << std::endl;
    
    std::lock_guard<std::mutex> lock(db_mutex_);
    std::cout << "[Database] Lock acquired" << std::endl;

    if (!db_) {
        std::cerr << "[Database] Database not initialized" << std::endl;
        return false;
    }

    // Insert chat
    std::string chatSql = R"(
        INSERT INTO chats (id, type, name) VALUES (?, ?, ?);
    )";

    std::cout << "[Database] Preparing statement..." << std::endl;
    sqlite3_stmt* stmt = nullptr;
    int rc = sqlite3_prepare_v2(db_, chatSql.c_str(), -1, &stmt, nullptr);

    if (rc != SQLITE_OK) {
        std::cerr << "[Database] Failed to prepare statement: " << sqlite3_errmsg(db_) << std::endl;
        return false;
    }
    std::cout << "[Database] Statement prepared successfully" << std::endl;

    std::string typeStr = (chat.type == ChatType::DIRECT) ? "DIRECT" : "GROUP";
    std::cout << "[Database] Binding parameters..." << std::endl;
    sqlite3_bind_text(stmt, 1, chat.id.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 2, typeStr.c_str(), -1, SQLITE_STATIC);
    // Для DIRECT чатов имя может быть пустым
    if (chat.name.empty() && chat.type == ChatType::DIRECT) {
        sqlite3_bind_null(stmt, 3);
        std::cout << "[Database] Bound NULL for name (DIRECT chat)" << std::endl;
    } else {
    sqlite3_bind_text(stmt, 3, chat.name.c_str(), -1, SQLITE_STATIC);
        std::cout << "[Database] Bound name: " << chat.name << std::endl;
    }

    std::cout << "[Database] Executing INSERT..." << std::endl;
    rc = sqlite3_step(stmt);

    if (rc != SQLITE_DONE) {
        std::cerr << "[Database] Failed to insert chat: " << sqlite3_errmsg(db_) << " (code: " << rc << ")" << std::endl;
        sqlite3_finalize(stmt);
        return false;
    }

    std::cout << "[Database] Chat inserted successfully" << std::endl;
    sqlite3_finalize(stmt);

    // Add participants (используем Unlocked версию, т.к. мьютекс уже захвачен)
    std::cout << "[Database] Adding " << chat.participants.size() << " participants..." << std::endl;
    for (size_t i = 0; i < chat.participants.size(); ++i) {
        const auto& participant = chat.participants[i];
        std::cout << "[Database] Adding participant " << (i+1) << "/" << chat.participants.size() 
                  << ": " << participant.id << std::endl;
        if (!addChatParticipantUnlocked(chat.id, participant.id)) {
            std::cerr << "[Database] Failed to add participant: " << participant.id << std::endl;
            return false;
        }
    }
    std::cout << "[Database] All participants added successfully" << std::endl;

    return true;
}

bool Database::addChatParticipant(const std::string& chatId, const std::string& userId) {
    std::lock_guard<std::mutex> lock(db_mutex_);
    return addChatParticipantUnlocked(chatId, userId);
}

bool Database::addChatParticipantUnlocked(const std::string& chatId, const std::string& userId) {
    // Check if participant already exists
    std::string checkSql = R"(
        SELECT 1 FROM chat_participants WHERE chat_id = ? AND user_id = ?;
    )";
    sqlite3_stmt* checkStmt = nullptr;
    int rc = sqlite3_prepare_v2(db_, checkSql.c_str(), -1, &checkStmt, nullptr);
    if (rc == SQLITE_OK) {
        sqlite3_bind_text(checkStmt, 1, chatId.c_str(), -1, SQLITE_STATIC);
        sqlite3_bind_text(checkStmt, 2, userId.c_str(), -1, SQLITE_STATIC);
        rc = sqlite3_step(checkStmt);
        bool exists = (rc == SQLITE_ROW);
        sqlite3_finalize(checkStmt);
        if (exists) {
            return true; // Already a participant, not an error
        }
    }

    std::string sql = R"(
        INSERT INTO chat_participants (chat_id, user_id) VALUES (?, ?);
    )";

    sqlite3_stmt* stmt = nullptr;
    rc = sqlite3_prepare_v2(db_, sql.c_str(), -1, &stmt, nullptr);

    if (rc != SQLITE_OK) {
        return false;
    }

    sqlite3_bind_text(stmt, 1, chatId.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 2, userId.c_str(), -1, SQLITE_STATIC);

    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    return rc == SQLITE_DONE;
}

std::vector<std::string> Database::getChatParticipantIdsUnlocked(const std::string& chatId) {
    std::vector<std::string> participantIds;
    if (!db_) return participantIds;

    std::string sql = "SELECT user_id FROM chat_participants WHERE chat_id = ?;";
    
    sqlite3_stmt* stmt = nullptr;
    int rc = sqlite3_prepare_v2(db_, sql.c_str(), -1, &stmt, nullptr);
    
    if (rc != SQLITE_OK) {
        return participantIds;
    }
    
    sqlite3_bind_text(stmt, 1, chatId.c_str(), -1, SQLITE_STATIC);
    
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        if (sqlite3_column_text(stmt, 0) != nullptr) {
            participantIds.push_back(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0)));
        }
    }
    
    sqlite3_finalize(stmt);
    return participantIds;
}

std::vector<std::string> Database::getChatParticipantIds(const std::string& chatId) {
    std::lock_guard<std::mutex> lock(db_mutex_);
    return getChatParticipantIdsUnlocked(chatId);
}

std::optional<Chat> Database::getChatById(const std::string& chatId) {
    std::lock_guard<std::mutex> lock(db_mutex_);

    if (!db_) return std::nullopt;

    std::string sql = R"(
        SELECT id, type, name FROM chats WHERE id = ?;
    )";

    sqlite3_stmt* stmt = nullptr;
    int rc = sqlite3_prepare_v2(db_, sql.c_str(), -1, &stmt, nullptr);

    if (rc != SQLITE_OK) {
        return std::nullopt;
    }

    sqlite3_bind_text(stmt, 1, chatId.c_str(), -1, SQLITE_STATIC);

    if (sqlite3_step(stmt) == SQLITE_ROW) {
        Chat chat;
        chat.id = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));

        std::string typeStr = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
        chat.type = (typeStr == "DIRECT") ? ChatType::DIRECT : ChatType::GROUP;

        if (sqlite3_column_text(stmt, 2) != nullptr) {
            chat.name = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
        }

        sqlite3_finalize(stmt);
        
        // Load participants (using unlocked versions since we already have the lock)
        auto participantIds = getChatParticipantIdsUnlocked(chatId);
        for (const auto& userId : participantIds) {
            auto userOpt = getUserByIdUnlocked(userId);
            if (userOpt) {
                chat.participants.push_back(*userOpt);
            }
        }
        
        return chat;
    }

    sqlite3_finalize(stmt);
    return std::nullopt;
}

std::vector<Chat> Database::getChatsByUserId(const std::string& userId) {
    std::lock_guard<std::mutex> lock(db_mutex_);

    std::vector<Chat> chats;
    if (!db_) return chats;

    std::string sql = R"(
        SELECT DISTINCT c.id, c.type, c.name FROM chats c
        INNER JOIN chat_participants cp ON c.id = cp.chat_id
        WHERE cp.user_id = ?
        ORDER BY c.created_at DESC;
    )";

    sqlite3_stmt* stmt = nullptr;
    int rc = sqlite3_prepare_v2(db_, sql.c_str(), -1, &stmt, nullptr);

    if (rc != SQLITE_OK) {
        return chats;
    }

    sqlite3_bind_text(stmt, 1, userId.c_str(), -1, SQLITE_STATIC);

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        Chat chat;
        chat.id = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));

        std::string typeStr = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
        chat.type = (typeStr == "DIRECT") ? ChatType::DIRECT : ChatType::GROUP;

        if (sqlite3_column_text(stmt, 2) != nullptr) {
            chat.name = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
        }

        // Load participants for this chat (using unlocked versions since we already have the lock)
        auto participantIds = getChatParticipantIdsUnlocked(chat.id);
        for (const auto& userId : participantIds) {
            auto userOpt = getUserByIdUnlocked(userId);
            if (userOpt) {
                chat.participants.push_back(*userOpt);
            }
        }

        chats.push_back(chat);
    }

    sqlite3_finalize(stmt);
    return chats;
}

// ============================================================================
// MESSAGE OPERATIONS
// ============================================================================

bool Database::insertMessage(const std::string& chatId, const Message& message) {
    std::lock_guard<std::mutex> lock(db_mutex_);

    if (!db_) return false;

    std::string sql = R"(
        INSERT INTO messages (id, chat_id, sender_id, text, imageUrl, voice_file_id, voice_duration, voice_mime_type, timestamp)
        VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?);
    )";

    sqlite3_stmt* stmt = nullptr;
    int rc = sqlite3_prepare_v2(db_, sql.c_str(), -1, &stmt, nullptr);

    if (rc != SQLITE_OK) {
        return false;
    }

    sqlite3_bind_text(stmt, 1, message.id.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 2, chatId.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 3, message.senderId.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 4, message.text.c_str(), -1, SQLITE_STATIC);

    if (message.imageUrl) {
        sqlite3_bind_text(stmt, 5, message.imageUrl->c_str(), -1, SQLITE_STATIC);
    } else {
        sqlite3_bind_null(stmt, 5);
    }

    // Voice metadata
    if (message.voiceData && message.voiceData->isValid()) {
        sqlite3_bind_text(stmt, 6, message.voiceData->fileId.c_str(), -1, SQLITE_STATIC);
        sqlite3_bind_int(stmt, 7, message.voiceData->durationSecs);
        sqlite3_bind_text(stmt, 8, message.voiceData->mimeType.c_str(), -1, SQLITE_STATIC);
    } else {
        sqlite3_bind_null(stmt, 6);
        sqlite3_bind_null(stmt, 7);
        sqlite3_bind_null(stmt, 8);
    }

    sqlite3_bind_int64(stmt, 9, message.timestamp);

    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    return rc == SQLITE_DONE;
}

std::vector<Message> Database::getMessages(const std::string& chatId,
                                         size_t limit,
                                         size_t offset) {
    std::lock_guard<std::mutex> lock(db_mutex_);

    std::vector<Message> messages;
    if (!db_) return messages;

    std::string sql = R"(
        SELECT 
            m.id, m.sender_id, m.text, m.imageUrl, m.timestamp,
            m.voice_file_id, m.voice_duration, m.voice_mime_type,
            r.id, r.text, r.imageUrl, u.name
        FROM messages m
        LEFT JOIN messages r ON m.replyTo_id = r.id
        LEFT JOIN users u ON r.sender_id = u.id
        WHERE m.chat_id = ?
        ORDER BY m.timestamp DESC
        LIMIT ? OFFSET ?;
    )";

    sqlite3_stmt* stmt = nullptr;
    int rc = sqlite3_prepare_v2(db_, sql.c_str(), -1, &stmt, nullptr);

    if (rc != SQLITE_OK) {
        std::cerr << "[Database] SQL error in getMessages: " << sqlite3_errmsg(db_) << std::endl;
        return messages;
    }

    sqlite3_bind_text(stmt, 1, chatId.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_int64(stmt, 2, limit);
    sqlite3_bind_int64(stmt, 3, offset);

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        Message msg;
        msg.id = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
        msg.senderId = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
        
        if (sqlite3_column_text(stmt, 2) != nullptr) {
            msg.text = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
        }
        
        if (sqlite3_column_text(stmt, 3) != nullptr) {
            msg.imageUrl = std::string(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3)));
        }
        
        msg.timestamp = sqlite3_column_int64(stmt, 4);

        // Voice metadata
        if (sqlite3_column_text(stmt, 5) != nullptr) {
            VoiceMetadata voice;
            voice.fileId = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 5));
            voice.durationSecs = sqlite3_column_int(stmt, 6);
            if (sqlite3_column_text(stmt, 7) != nullptr) {
                voice.mimeType = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 7));
            }
            msg.voiceData = voice;
        }

        // Process Reply Context (columns shifted by 3 due to voice fields)
        if (sqlite3_column_text(stmt, 8) != nullptr) {
            ReplyContext reply;
            reply.id = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 8));
            if (sqlite3_column_text(stmt, 9) != nullptr) {
                reply.text = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 9));
            }
            
            if (sqlite3_column_text(stmt, 10) != nullptr) {
                reply.imageUrl = std::string(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 10)));
            }
            
            if (sqlite3_column_text(stmt, 11) != nullptr) {
                reply.senderName = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 11));
            } else {
                reply.senderName = "Unknown";
            }
            
            msg.replyTo = reply;
        }

        messages.push_back(msg);
    }

    sqlite3_finalize(stmt);
    return messages;
}

std::optional<Message> Database::getLastMessage(const std::string& chatId) {
    auto msgs = getMessages(chatId, 1, 0);
    if (!msgs.empty()) {
        return msgs[0];
    }
    return std::nullopt;
}

bool Database::deleteMessage(const std::string& messageId) {
    std::lock_guard<std::mutex> lock(db_mutex_);

    if (!db_) return false;

    std::string sql = "DELETE FROM messages WHERE id = ?;";

    sqlite3_stmt* stmt = nullptr;
    int rc = sqlite3_prepare_v2(db_, sql.c_str(), -1, &stmt, nullptr);

    if (rc != SQLITE_OK) {
        return false;
    }

    sqlite3_bind_text(stmt, 1, messageId.c_str(), -1, SQLITE_STATIC);

    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    return rc == SQLITE_DONE;
}

bool Database::updateMessage(const std::string& messageId, const std::string& newText) {
    std::lock_guard<std::mutex> lock(db_mutex_);

    if (!db_) return false;

    std::string sql = "UPDATE messages SET text = ? WHERE id = ?;";

    sqlite3_stmt* stmt = nullptr;
    int rc = sqlite3_prepare_v2(db_, sql.c_str(), -1, &stmt, nullptr);

    if (rc != SQLITE_OK) {
        return false;
    }

    sqlite3_bind_text(stmt, 1, newText.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 2, messageId.c_str(), -1, SQLITE_STATIC);

    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    return rc == SQLITE_DONE;
}

std::string Database::getChatIdByMessageId(const std::string& messageId) {
    std::lock_guard<std::mutex> lock(db_mutex_);

    if (!db_) return "";

    std::string sql = "SELECT chat_id FROM messages WHERE id = ?;";

    sqlite3_stmt* stmt = nullptr;
    int rc = sqlite3_prepare_v2(db_, sql.c_str(), -1, &stmt, nullptr);

    if (rc != SQLITE_OK) {
        return "";
    }

    sqlite3_bind_text(stmt, 1, messageId.c_str(), -1, SQLITE_STATIC);

    std::string chatId;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        if (sqlite3_column_text(stmt, 0) != nullptr) {
            chatId = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
        }
    }

    sqlite3_finalize(stmt);
    return chatId;
}

bool Database::removeChatParticipant(const std::string& chatId, const std::string& userId) {
    std::lock_guard<std::mutex> lock(db_mutex_);

    if (!db_) return false;

    std::string sql = "DELETE FROM chat_participants WHERE chat_id = ? AND user_id = ?;";

    sqlite3_stmt* stmt = nullptr;
    int rc = sqlite3_prepare_v2(db_, sql.c_str(), -1, &stmt, nullptr);

    if (rc != SQLITE_OK) {
        return false;
    }

    sqlite3_bind_text(stmt, 1, chatId.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 2, userId.c_str(), -1, SQLITE_STATIC);

    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    return rc == SQLITE_DONE;
}

void Database::close() {
    if (db_) {
        sqlite3_close(db_);
        db_ = nullptr;
    }
}