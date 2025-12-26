// ============================================================================
// include/audio_storage.h
// Хранилище аудио файлов для голосовых сообщений
// ============================================================================

#pragma once

#include <string>
#include <vector>
#include <optional>
#include <cstdint>
#include <mutex>
#include <map>

/**
 * @brief Класс для хранения и управления аудио файлами
 * 
 * Хранит аудио файлы в файловой системе с организацией по датам:
 * basePath/YYYY/MM/DD/fileId.wav
 */
class AudioStorage {
public:
    // Максимальный размер файла (10MB)
    static constexpr size_t MAX_FILE_SIZE = 10 * 1024 * 1024;
    
    // Поддерживаемые MIME типы
    static constexpr const char* MIME_WAV = "audio/wav";
    static constexpr const char* MIME_WAVE = "audio/wave";

    /**
     * @brief Конструктор
     * @param basePath Базовый путь для хранения файлов
     */
    explicit AudioStorage(const std::string& basePath);

    /**
     * @brief Деструктор
     */
    ~AudioStorage() = default;

    /**
     * @brief Сохранить аудио файл
     * @param data Бинарные данные аудио
     * @param mimeType MIME тип файла
     * @return fileId если успешно, пустая строка при ошибке
     */
    std::string storeAudio(const std::vector<uint8_t>& data, 
                           const std::string& mimeType);

    /**
     * @brief Получить аудио файл по ID
     * @param fileId Идентификатор файла
     * @return Данные файла или nullopt если не найден
     */
    std::optional<std::vector<uint8_t>> getAudio(const std::string& fileId);

    /**
     * @brief Получить путь к файлу для стриминга
     * @param fileId Идентификатор файла
     * @return Путь к файлу или nullopt если не найден
     */
    std::optional<std::string> getFilePath(const std::string& fileId);

    /**
     * @brief Удалить аудио файл
     * @param fileId Идентификатор файла
     * @return true если успешно удален
     */
    bool deleteAudio(const std::string& fileId);

    /**
     * @brief Проверить, существует ли файл
     * @param fileId Идентификатор файла
     * @return true если файл существует
     */
    bool exists(const std::string& fileId);

    /**
     * @brief Валидация размера файла
     * @param bytes Размер в байтах
     * @return true если размер допустим (≤ 10MB)
     */
    static bool isValidSize(size_t bytes);

    /**
     * @brief Валидация формата аудио (WAV)
     * @param data Данные файла
     * @return true если формат валидный
     */
    static bool isValidFormat(const std::vector<uint8_t>& data);

    /**
     * @brief Валидация MIME типа
     * @param mimeType MIME тип
     * @return true если тип поддерживается
     */
    static bool isValidMimeType(const std::string& mimeType);

    /**
     * @brief Получить расширение файла по MIME типу
     * @param mimeType MIME тип
     * @return Расширение (e.g., ".wav")
     */
    static std::string getExtension(const std::string& mimeType);

private:
    /**
     * @brief Генерировать путь к файлу на основе текущей даты
     * @param fileId Идентификатор файла
     * @param extension Расширение файла
     * @return Полный путь к файлу
     */
    std::string generateFilePath(const std::string& fileId, 
                                  const std::string& extension);

    /**
     * @brief Создать директории для пути
     * @param path Путь к файлу
     * @return true если директории созданы или существуют
     */
    bool ensureDirectoryExists(const std::string& path);

    /**
     * @brief Найти файл по ID (поиск по всем датам)
     * @param fileId Идентификатор файла
     * @return Путь к файлу или пустая строка
     */
    std::string findFile(const std::string& fileId);

    std::string basePath_;
    mutable std::mutex mutex_;
    
    // Кэш путей к файлам (fileId -> path)
    mutable std::map<std::string, std::string> pathCache_;
};
