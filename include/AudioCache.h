#ifndef AUDIOCACHE_H
#define AUDIOCACHE_H

#include <QObject>
#include <QMap>
#include <QString>
#include <QByteArray>
#include <QMutex>
#include <optional>

/**
 * @brief AudioCache - LRU кэш для загруженных аудио файлов
 * 
 * Singleton класс для кэширования аудио данных на клиенте.
 * Использует LRU (Least Recently Used) стратегию вытеснения.
 */
class AudioCache : public QObject
{
    Q_OBJECT

public:
    /**
     * @brief Получить singleton instance
     */
    static AudioCache& instance();

    /**
     * @brief Сохранить аудио в кэш
     * @param fileId ID файла
     * @param data Бинарные данные аудио
     */
    void store(const QString& fileId, const QByteArray& data);

    /**
     * @brief Получить аудио из кэша
     * @param fileId ID файла
     * @return Данные аудио или nullopt если не найдено
     */
    std::optional<QByteArray> get(const QString& fileId);

    /**
     * @brief Проверить наличие аудио в кэше
     * @param fileId ID файла
     */
    bool contains(const QString& fileId);

    /**
     * @brief Удалить аудио из кэша
     * @param fileId ID файла
     */
    void remove(const QString& fileId);

    /**
     * @brief Очистить весь кэш
     */
    void clear();

    /**
     * @brief Установить максимальный размер кэша
     * @param bytes Размер в байтах
     */
    void setMaxSize(size_t bytes);

    /**
     * @brief Получить текущий размер кэша
     */
    size_t currentSize() const { return currentSize_; }

    /**
     * @brief Получить максимальный размер кэша
     */
    size_t maxSize() const { return maxSize_; }

    /**
     * @brief Получить количество элементов в кэше
     */
    int count() const;

private:
    explicit AudioCache(QObject* parent = nullptr);
    ~AudioCache();
    
    // Prevent copying
    AudioCache(const AudioCache&) = delete;
    AudioCache& operator=(const AudioCache&) = delete;

    void evictIfNeeded(size_t newDataSize);
    void updateAccessOrder(const QString& fileId);

    struct CacheEntry {
        QByteArray data;
        qint64 lastAccess;  // Timestamp for LRU
    };

    QMap<QString, CacheEntry> cache_;
    QList<QString> accessOrder_;  // Most recent at end
    
    size_t maxSize_;
    size_t currentSize_;
    
    mutable QMutex mutex_;
};

#endif // AUDIOCACHE_H
