#ifndef HTTPCLIENT_H
#define HTTPCLIENT_H

#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QString>
#include <QByteArray>
#include <QUrl>

/**
 * @brief HttpClient - HTTP клиент для загрузки/скачивания аудио файлов
 * 
 * Используется для взаимодействия с HTTP Audio API сервера.
 * Поддерживает загрузку аудио с progress signals и retry логику.
 */
class HttpClient : public QObject
{
    Q_OBJECT

public:
    explicit HttpClient(const QString& baseUrl, QObject* parent = nullptr);
    ~HttpClient();

    /**
     * @brief Загрузить аудио файл на сервер
     * @param audioData Бинарные данные аудио
     * @param durationSecs Длительность в секундах
     */
    void uploadAudio(const QByteArray& audioData, int durationSecs);

    /**
     * @brief Скачать аудио файл с сервера
     * @param fileId ID файла на сервере
     */
    void downloadAudio(const QString& fileId);

    /**
     * @brief Установить токен аутентификации
     * @param token Bearer токен
     */
    void setAuthToken(const QString& token);

    /**
     * @brief Получить базовый URL
     */
    QString baseUrl() const { return baseUrl_; }

    /**
     * @brief Установить максимальное количество попыток
     */
    void setMaxRetries(int retries) { maxRetries_ = retries; }

signals:
    /**
     * @brief Загрузка завершена успешно
     * @param fileId ID загруженного файла
     * @param url URL для скачивания
     */
    void uploadComplete(const QString& fileId, const QString& url);

    /**
     * @brief Ошибка загрузки
     * @param error Описание ошибки
     */
    void uploadFailed(const QString& error);

    /**
     * @brief Скачивание завершено успешно
     * @param fileId ID файла
     * @param data Бинарные данные аудио
     */
    void downloadComplete(const QString& fileId, const QByteArray& data);

    /**
     * @brief Ошибка скачивания
     * @param fileId ID файла
     * @param error Описание ошибки
     */
    void downloadFailed(const QString& fileId, const QString& error);

    /**
     * @brief Прогресс загрузки
     * @param percent Процент завершения (0-100)
     */
    void uploadProgress(int percent);

    /**
     * @brief Прогресс скачивания
     * @param fileId ID файла
     * @param percent Процент завершения (0-100)
     */
    void downloadProgress(const QString& fileId, int percent);

private slots:
    void onUploadFinished(QNetworkReply* reply);
    void onDownloadFinished(QNetworkReply* reply);
    void onUploadProgress(qint64 bytesSent, qint64 bytesTotal);
    void onDownloadProgress(qint64 bytesReceived, qint64 bytesTotal);

private:
    void retryUpload();
    QNetworkRequest createRequest(const QString& endpoint);

    QNetworkAccessManager* networkManager_;
    QString baseUrl_;
    QString authToken_;
    
    // Retry state
    int maxRetries_;
    int currentRetry_;
    QByteArray pendingAudioData_;
    int pendingDuration_;
    
    // Current download tracking
    QString currentDownloadFileId_;
};

#endif // HTTPCLIENT_H
