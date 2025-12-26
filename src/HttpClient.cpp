#include "HttpClient.h"
#include <QHttpMultiPart>
#include <QJsonDocument>
#include <QJsonObject>
#include <QDebug>
#include <QTimer>

HttpClient::HttpClient(const QString& baseUrl, QObject* parent)
    : QObject(parent)
    , networkManager_(new QNetworkAccessManager(this))
    , baseUrl_(baseUrl)
    , maxRetries_(3)
    , currentRetry_(0)
    , pendingDuration_(0)
{
    qDebug() << "[HttpClient] Created with base URL:" << baseUrl_;
}

HttpClient::~HttpClient()
{
}

void HttpClient::setAuthToken(const QString& token)
{
    authToken_ = token;
    qDebug() << "[HttpClient] Auth token set";
}

QNetworkRequest HttpClient::createRequest(const QString& endpoint)
{
    QUrl url(baseUrl_ + endpoint);
    QNetworkRequest request(url);
    
    if (!authToken_.isEmpty()) {
        request.setRawHeader("Authorization", ("Bearer " + authToken_).toUtf8());
    }
    
    return request;
}

void HttpClient::uploadAudio(const QByteArray& audioData, int durationSecs)
{
    if (audioData.isEmpty()) {
        emit uploadFailed("No audio data to upload");
        return;
    }
    
    // Store for retry
    pendingAudioData_ = audioData;
    pendingDuration_ = durationSecs;
    currentRetry_ = 0;
    
    qDebug() << "[HttpClient] Starting upload, size:" << audioData.size() 
             << "bytes, duration:" << durationSecs << "seconds";
    
    // Create multipart request
    QHttpMultiPart* multiPart = new QHttpMultiPart(QHttpMultiPart::FormDataType);
    
    // Audio file part
    QHttpPart audioPart;
    audioPart.setHeader(QNetworkRequest::ContentTypeHeader, QVariant("audio/wav"));
    audioPart.setHeader(QNetworkRequest::ContentDispositionHeader, 
                        QVariant("form-data; name=\"file\"; filename=\"voice.wav\""));
    audioPart.setBody(audioData);
    multiPart->append(audioPart);
    
    // Duration part
    QHttpPart durationPart;
    durationPart.setHeader(QNetworkRequest::ContentDispositionHeader, 
                           QVariant("form-data; name=\"duration\""));
    durationPart.setBody(QString::number(durationSecs).toUtf8());
    multiPart->append(durationPart);
    
    // Create request
    QNetworkRequest request = createRequest("/api/audio/upload");
    
    // Send request
    QNetworkReply* reply = networkManager_->post(request, multiPart);
    multiPart->setParent(reply); // Delete multiPart with reply
    
    connect(reply, &QNetworkReply::uploadProgress, this, &HttpClient::onUploadProgress);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        onUploadFinished(reply);
    });
}

void HttpClient::onUploadFinished(QNetworkReply* reply)
{
    reply->deleteLater();
    
    if (reply->error() != QNetworkReply::NoError) {
        int statusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        QString errorMsg = reply->errorString();
        
        qWarning() << "[HttpClient] Upload error:" << statusCode << errorMsg;
        
        // Retry on server errors (5xx) or network errors
        if ((statusCode >= 500 || statusCode == 0) && currentRetry_ < maxRetries_) {
            currentRetry_++;
            qDebug() << "[HttpClient] Retrying upload, attempt" << currentRetry_ << "of" << maxRetries_;
            
            // Exponential backoff: 1s, 2s, 4s
            int delay = 1000 * (1 << (currentRetry_ - 1));
            QTimer::singleShot(delay, this, &HttpClient::retryUpload);
            return;
        }
        
        emit uploadFailed(QString("Upload failed: %1 (HTTP %2)").arg(errorMsg).arg(statusCode));
        return;
    }
    
    // Parse response
    QByteArray responseData = reply->readAll();
    QJsonDocument doc = QJsonDocument::fromJson(responseData);
    
    if (!doc.isObject()) {
        emit uploadFailed("Invalid server response");
        return;
    }
    
    QJsonObject obj = doc.object();
    
    if (obj.contains("error")) {
        emit uploadFailed(obj["error"].toString());
        return;
    }
    
    QString fileId = obj["fileId"].toString();
    QString url = obj["url"].toString();
    
    if (fileId.isEmpty()) {
        emit uploadFailed("Server did not return fileId");
        return;
    }
    
    qDebug() << "[HttpClient] Upload complete, fileId:" << fileId;
    
    // Clear pending data
    pendingAudioData_.clear();
    pendingDuration_ = 0;
    
    emit uploadComplete(fileId, url);
}

void HttpClient::retryUpload()
{
    if (pendingAudioData_.isEmpty()) {
        emit uploadFailed("No pending data for retry");
        return;
    }
    
    qDebug() << "[HttpClient] Retrying upload...";
    
    // Create multipart request
    QHttpMultiPart* multiPart = new QHttpMultiPart(QHttpMultiPart::FormDataType);
    
    QHttpPart audioPart;
    audioPart.setHeader(QNetworkRequest::ContentTypeHeader, QVariant("audio/wav"));
    audioPart.setHeader(QNetworkRequest::ContentDispositionHeader, 
                        QVariant("form-data; name=\"file\"; filename=\"voice.wav\""));
    audioPart.setBody(pendingAudioData_);
    multiPart->append(audioPart);
    
    QHttpPart durationPart;
    durationPart.setHeader(QNetworkRequest::ContentDispositionHeader, 
                           QVariant("form-data; name=\"duration\""));
    durationPart.setBody(QString::number(pendingDuration_).toUtf8());
    multiPart->append(durationPart);
    
    QNetworkRequest request = createRequest("/api/audio/upload");
    QNetworkReply* reply = networkManager_->post(request, multiPart);
    multiPart->setParent(reply);
    
    connect(reply, &QNetworkReply::uploadProgress, this, &HttpClient::onUploadProgress);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        onUploadFinished(reply);
    });
}

void HttpClient::onUploadProgress(qint64 bytesSent, qint64 bytesTotal)
{
    if (bytesTotal > 0) {
        int percent = static_cast<int>((bytesSent * 100) / bytesTotal);
        emit uploadProgress(percent);
    }
}

void HttpClient::downloadAudio(const QString& fileId)
{
    if (fileId.isEmpty()) {
        emit downloadFailed(fileId, "Empty fileId");
        return;
    }
    
    currentDownloadFileId_ = fileId;
    
    qDebug() << "[HttpClient] Starting download for fileId:" << fileId;
    
    QNetworkRequest request = createRequest("/api/audio/" + fileId);
    QNetworkReply* reply = networkManager_->get(request);
    
    connect(reply, &QNetworkReply::downloadProgress, this, &HttpClient::onDownloadProgress);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        onDownloadFinished(reply);
    });
}

void HttpClient::onDownloadFinished(QNetworkReply* reply)
{
    reply->deleteLater();
    
    QString fileId = currentDownloadFileId_;
    currentDownloadFileId_.clear();
    
    if (reply->error() != QNetworkReply::NoError) {
        int statusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        QString errorMsg = reply->errorString();
        
        qWarning() << "[HttpClient] Download error:" << statusCode << errorMsg;
        
        if (statusCode == 404) {
            emit downloadFailed(fileId, "Audio file not found");
        } else if (statusCode == 401) {
            emit downloadFailed(fileId, "Unauthorized - please re-login");
        } else {
            emit downloadFailed(fileId, QString("Download failed: %1").arg(errorMsg));
        }
        return;
    }
    
    QByteArray data = reply->readAll();
    
    if (data.isEmpty()) {
        emit downloadFailed(fileId, "Empty response from server");
        return;
    }
    
    qDebug() << "[HttpClient] Download complete, fileId:" << fileId << "size:" << data.size();
    
    emit downloadComplete(fileId, data);
}

void HttpClient::onDownloadProgress(qint64 bytesReceived, qint64 bytesTotal)
{
    if (bytesTotal > 0) {
        int percent = static_cast<int>((bytesReceived * 100) / bytesTotal);
        emit downloadProgress(currentDownloadFileId_, percent);
    }
}
