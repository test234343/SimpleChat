// ============================================================================
// src/audio_storage.cpp
// Реализация хранилища аудио файлов
// ============================================================================

#include "audio_storage.h"
#include "types.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <chrono>
#include <iomanip>
#include <sstream>
#include <cstring>

namespace fs = std::filesystem;

AudioStorage::AudioStorage(const std::string& basePath)
    : basePath_(basePath)
{
    // Создать базовую директорию если не существует
    if (!fs::exists(basePath_)) {
        fs::create_directories(basePath_);
        std::cout << "[AudioStorage] Created base directory: " << basePath_ << std::endl;
    }
}

std::string AudioStorage::storeAudio(const std::vector<uint8_t>& data,
                                      const std::string& mimeType)
{
    // Валидация размера
    if (!isValidSize(data.size())) {
        std::cerr << "[AudioStorage] File too large: " << data.size() << " bytes" << std::endl;
        return "";
    }

    // Валидация MIME типа
    if (!isValidMimeType(mimeType)) {
        std::cerr << "[AudioStorage] Invalid MIME type: " << mimeType << std::endl;
        return "";
    }

    // Валидация формата (WAV header)
    if (!isValidFormat(data)) {
        std::cerr << "[AudioStorage] Invalid audio format" << std::endl;
        return "";
    }

    // Генерировать уникальный ID
    std::string fileId = Utils::generateUUID();
    std::string extension = getExtension(mimeType);
    std::string filePath = generateFilePath(fileId, extension);

    // Создать директории
    if (!ensureDirectoryExists(filePath)) {
        std::cerr << "[AudioStorage] Failed to create directories for: " << filePath << std::endl;
        return "";
    }

    // Записать файл
    std::lock_guard<std::mutex> lock(mutex_);
    
    std::ofstream file(filePath, std::ios::binary);
    if (!file) {
        std::cerr << "[AudioStorage] Failed to create file: " << filePath << std::endl;
        return "";
    }

    file.write(reinterpret_cast<const char*>(data.data()), data.size());
    file.close();

    if (!file) {
        std::cerr << "[AudioStorage] Failed to write file: " << filePath << std::endl;
        return "";
    }

    // Добавить в кэш
    pathCache_[fileId] = filePath;

    std::cout << "[AudioStorage] Stored audio: " << fileId << " (" << data.size() << " bytes)" << std::endl;
    return fileId;
}

std::optional<std::vector<uint8_t>> AudioStorage::getAudio(const std::string& fileId)
{
    auto pathOpt = getFilePath(fileId);
    if (!pathOpt) {
        return std::nullopt;
    }

    std::lock_guard<std::mutex> lock(mutex_);
    
    std::ifstream file(*pathOpt, std::ios::binary | std::ios::ate);
    if (!file) {
        std::cerr << "[AudioStorage] Failed to open file: " << *pathOpt << std::endl;
        return std::nullopt;
    }

    std::streamsize size = file.tellg();
    file.seekg(0, std::ios::beg);

    std::vector<uint8_t> data(size);
    if (!file.read(reinterpret_cast<char*>(data.data()), size)) {
        std::cerr << "[AudioStorage] Failed to read file: " << *pathOpt << std::endl;
        return std::nullopt;
    }

    return data;
}

std::optional<std::string> AudioStorage::getFilePath(const std::string& fileId)
{
    if (fileId.empty()) {
        return std::nullopt;
    }

    // Проверить кэш
    {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = pathCache_.find(fileId);
        if (it != pathCache_.end() && fs::exists(it->second)) {
            return it->second;
        }
    }

    // Поиск файла
    std::string path = findFile(fileId);
    if (path.empty()) {
        return std::nullopt;
    }

    // Обновить кэш
    {
        std::lock_guard<std::mutex> lock(mutex_);
        pathCache_[fileId] = path;
    }

    return path;
}

bool AudioStorage::deleteAudio(const std::string& fileId)
{
    auto pathOpt = getFilePath(fileId);
    if (!pathOpt) {
        return false;
    }

    std::lock_guard<std::mutex> lock(mutex_);
    
    std::error_code ec;
    bool removed = fs::remove(*pathOpt, ec);
    
    if (removed) {
        pathCache_.erase(fileId);
        std::cout << "[AudioStorage] Deleted audio: " << fileId << std::endl;
    }

    return removed;
}

bool AudioStorage::exists(const std::string& fileId)
{
    return getFilePath(fileId).has_value();
}

bool AudioStorage::isValidSize(size_t bytes)
{
    return bytes > 0 && bytes <= MAX_FILE_SIZE;
}

bool AudioStorage::isValidFormat(const std::vector<uint8_t>& data)
{
    // Минимальный размер WAV заголовка
    if (data.size() < 44) {
        return false;
    }

    // Проверка WAV сигнатуры: "RIFF" в начале и "WAVE" на позиции 8
    if (data[0] != 'R' || data[1] != 'I' || data[2] != 'F' || data[3] != 'F') {
        return false;
    }
    if (data[8] != 'W' || data[9] != 'A' || data[10] != 'V' || data[11] != 'E') {
        return false;
    }

    return true;
}

bool AudioStorage::isValidMimeType(const std::string& mimeType)
{
    return mimeType == MIME_WAV || mimeType == MIME_WAVE;
}

std::string AudioStorage::getExtension(const std::string& mimeType)
{
    if (mimeType == MIME_WAV || mimeType == MIME_WAVE) {
        return ".wav";
    }
    return ".bin";
}

std::string AudioStorage::generateFilePath(const std::string& fileId,
                                            const std::string& extension)
{
    // Получить текущую дату
    auto now = std::chrono::system_clock::now();
    auto time = std::chrono::system_clock::to_time_t(now);
    std::tm tm = *std::localtime(&time);

    std::ostringstream pathStream;
    pathStream << basePath_ << "/"
               << std::setfill('0') << std::setw(4) << (tm.tm_year + 1900) << "/"
               << std::setfill('0') << std::setw(2) << (tm.tm_mon + 1) << "/"
               << std::setfill('0') << std::setw(2) << tm.tm_mday << "/"
               << fileId << extension;

    return pathStream.str();
}

bool AudioStorage::ensureDirectoryExists(const std::string& filePath)
{
    fs::path path(filePath);
    fs::path dir = path.parent_path();

    if (fs::exists(dir)) {
        return true;
    }

    std::error_code ec;
    bool created = fs::create_directories(dir, ec);
    
    if (!created && ec) {
        std::cerr << "[AudioStorage] Failed to create directory: " << dir 
                  << " - " << ec.message() << std::endl;
        return false;
    }

    return true;
}

std::string AudioStorage::findFile(const std::string& fileId)
{
    if (!fs::exists(basePath_)) {
        return "";
    }

    // Поиск по всем поддиректориям (YYYY/MM/DD)
    for (const auto& yearEntry : fs::directory_iterator(basePath_)) {
        if (!yearEntry.is_directory()) continue;
        
        for (const auto& monthEntry : fs::directory_iterator(yearEntry.path())) {
            if (!monthEntry.is_directory()) continue;
            
            for (const auto& dayEntry : fs::directory_iterator(monthEntry.path())) {
                if (!dayEntry.is_directory()) continue;
                
                // Проверить файлы в директории дня
                for (const auto& fileEntry : fs::directory_iterator(dayEntry.path())) {
                    if (!fileEntry.is_regular_file()) continue;
                    
                    std::string filename = fileEntry.path().stem().string();
                    if (filename == fileId) {
                        return fileEntry.path().string();
                    }
                }
            }
        }
    }

    return "";
}
