#include "AudioCache.h"
#include <QDateTime>
#include <QDebug>
#include <QMutexLocker>

AudioCache& AudioCache::instance()
{
    static AudioCache instance;
    return instance;
}

AudioCache::AudioCache(QObject* parent)
    : QObject(parent)
    , maxSize_(50 * 1024 * 1024)  // 50MB default
    , currentSize_(0)
{
    qDebug() << "[AudioCache] Initialized with max size:" << maxSize_ / (1024 * 1024) << "MB";
}

AudioCache::~AudioCache()
{
    clear();
}

void AudioCache::store(const QString& fileId, const QByteArray& data)
{
    if (fileId.isEmpty() || data.isEmpty()) {
        return;
    }
    
    QMutexLocker locker(&mutex_);
    
    size_t dataSize = static_cast<size_t>(data.size());
    
    // Don't cache if single item exceeds max size
    if (dataSize > maxSize_) {
        qWarning() << "[AudioCache] Data too large to cache:" << dataSize << "bytes";
        return;
    }
    
    // Remove existing entry if present
    if (cache_.contains(fileId)) {
        currentSize_ -= cache_[fileId].data.size();
        cache_.remove(fileId);
        accessOrder_.removeAll(fileId);
    }
    
    // Evict old entries if needed
    evictIfNeeded(dataSize);
    
    // Store new entry
    CacheEntry entry;
    entry.data = data;
    entry.lastAccess = QDateTime::currentMSecsSinceEpoch();
    
    cache_[fileId] = entry;
    accessOrder_.append(fileId);
    currentSize_ += dataSize;
    
    qDebug() << "[AudioCache] Stored fileId:" << fileId 
             << "size:" << dataSize 
             << "total:" << currentSize_ << "/" << maxSize_;
}

std::optional<QByteArray> AudioCache::get(const QString& fileId)
{
    QMutexLocker locker(&mutex_);
    
    if (!cache_.contains(fileId)) {
        return std::nullopt;
    }
    
    // Update access time and order
    cache_[fileId].lastAccess = QDateTime::currentMSecsSinceEpoch();
    updateAccessOrder(fileId);
    
    qDebug() << "[AudioCache] Cache hit for fileId:" << fileId;
    
    return cache_[fileId].data;
}

bool AudioCache::contains(const QString& fileId)
{
    QMutexLocker locker(&mutex_);
    return cache_.contains(fileId);
}

void AudioCache::remove(const QString& fileId)
{
    QMutexLocker locker(&mutex_);
    
    if (cache_.contains(fileId)) {
        currentSize_ -= cache_[fileId].data.size();
        cache_.remove(fileId);
        accessOrder_.removeAll(fileId);
        
        qDebug() << "[AudioCache] Removed fileId:" << fileId;
    }
}

void AudioCache::clear()
{
    QMutexLocker locker(&mutex_);
    
    cache_.clear();
    accessOrder_.clear();
    currentSize_ = 0;
    
    qDebug() << "[AudioCache] Cache cleared";
}

void AudioCache::setMaxSize(size_t bytes)
{
    QMutexLocker locker(&mutex_);
    
    maxSize_ = bytes;
    
    // Evict if current size exceeds new max
    while (currentSize_ > maxSize_ && !accessOrder_.isEmpty()) {
        QString oldest = accessOrder_.first();
        currentSize_ -= cache_[oldest].data.size();
        cache_.remove(oldest);
        accessOrder_.removeFirst();
    }
    
    qDebug() << "[AudioCache] Max size set to:" << maxSize_ / (1024 * 1024) << "MB";
}

int AudioCache::count() const
{
    QMutexLocker locker(&mutex_);
    return cache_.count();
}

void AudioCache::evictIfNeeded(size_t newDataSize)
{
    // Called with mutex already locked
    
    while (currentSize_ + newDataSize > maxSize_ && !accessOrder_.isEmpty()) {
        // Remove least recently used (first in list)
        QString oldest = accessOrder_.first();
        
        qDebug() << "[AudioCache] Evicting LRU entry:" << oldest;
        
        currentSize_ -= cache_[oldest].data.size();
        cache_.remove(oldest);
        accessOrder_.removeFirst();
    }
}

void AudioCache::updateAccessOrder(const QString& fileId)
{
    // Called with mutex already locked
    
    // Move to end of list (most recently used)
    accessOrder_.removeAll(fileId);
    accessOrder_.append(fileId);
}
