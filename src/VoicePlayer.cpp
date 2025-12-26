#include "VoicePlayer.h"
#include "HttpClient.h"
#include "AudioCache.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QPainter>
#include <QFile>
#include <QDir>
#include <QStandardPaths>
#include <QDateTime>
#include <QDebug>

VoicePlayer::VoicePlayer(QWidget* parent)
    : QWidget(parent)
    , m_player(nullptr)
    , m_audioOutput(nullptr)
    , m_playButton(nullptr)
    , m_progressSlider(nullptr)
    , m_timeLabel(nullptr)
    , m_waveformLabel(nullptr)
    , m_isPlaying(false)
    , m_isDarkTheme(true)
    , m_isCompact(false)
    , m_sliderPressed(false)
    , m_isLoading(false)
    , m_duration(0)
    , m_currentPosition(0)
    , m_httpClient(nullptr)
    , m_pendingDuration(0)
    , m_progressTimer(nullptr)
{
    setupUI();
    setupProgressTimer();
    
    // Setup media player
    m_player = new QMediaPlayer(this);
    m_audioOutput = new QAudioOutput(this);
    m_player->setAudioOutput(m_audioOutput);
    m_audioOutput->setVolume(1.0);
    
    // Connect signals
    connect(m_player, &QMediaPlayer::mediaStatusChanged,
            this, &VoicePlayer::onMediaStatusChanged);
    connect(m_player, &QMediaPlayer::playbackStateChanged,
            this, &VoicePlayer::onPlaybackStateChanged);
    connect(m_player, &QMediaPlayer::positionChanged,
            this, &VoicePlayer::onPositionChanged);
    connect(m_player, &QMediaPlayer::durationChanged,
            this, &VoicePlayer::onDurationChanged);
    connect(m_player, &QMediaPlayer::errorOccurred,
            this, &VoicePlayer::onErrorOccurred);
}

VoicePlayer::~VoicePlayer()
{
    // Stop progress timer
    if (m_progressTimer) {
        m_progressTimer->stop();
    }
    stop();
    cleanupTempFile();
}

void VoicePlayer::setupUI()
{
    QHBoxLayout* layout = new QHBoxLayout(this);
    layout->setContentsMargins(8, 4, 8, 4);
    layout->setSpacing(8);
    
    // Play/Pause button
    m_playButton = new QPushButton(this);
    m_playButton->setFixedSize(36, 36);
    m_playButton->setCursor(Qt::PointingHandCursor);
    connect(m_playButton, &QPushButton::clicked, this, &VoicePlayer::togglePlayPause);
    
    // Progress slider
    m_progressSlider = new QSlider(Qt::Horizontal, this);
    m_progressSlider->setMinimum(0);
    m_progressSlider->setMaximum(100);
    m_progressSlider->setValue(0);
    m_progressSlider->setMinimumWidth(100);
    connect(m_progressSlider, &QSlider::sliderPressed, this, &VoicePlayer::onSliderPressed);
    connect(m_progressSlider, &QSlider::sliderReleased, this, &VoicePlayer::onSliderReleased);
    connect(m_progressSlider, &QSlider::sliderMoved, this, &VoicePlayer::onSliderMoved);
    
    // Time label
    m_timeLabel = new QLabel("0:00", this);
    m_timeLabel->setMinimumWidth(45);
    m_timeLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    
    layout->addWidget(m_playButton);
    layout->addWidget(m_progressSlider, 1);
    layout->addWidget(m_timeLabel);
    
    // Apply initial theme
    setDarkTheme(m_isDarkTheme);
    updatePlayButtonIcon();
}

void VoicePlayer::setDarkTheme(bool isDark)
{
    m_isDarkTheme = isDark;
    
    QString bgColor = isDark ? "#2B5278" : "#EFFDDE";
    QString textColor = isDark ? "#FFFFFF" : "#000000";
    QString accentColor = "#2AABEE";
    QString sliderBg = isDark ? "#1A3A52" : "#D4E8D4";
    QString sliderHandle = accentColor;
    
    // Play button style
    m_playButton->setStyleSheet(QString(
        "QPushButton {"
        "  background-color: %1;"
        "  border: none;"
        "  border-radius: 18px;"
        "}"
        "QPushButton:hover {"
        "  background-color: %2;"
        "}"
    ).arg(accentColor, isDark ? "#3BB5F0" : "#1E9AD6"));
    
    // Slider style
    m_progressSlider->setStyleSheet(QString(
        "QSlider::groove:horizontal {"
        "  background: %1;"
        "  height: 4px;"
        "  border-radius: 2px;"
        "}"
        "QSlider::handle:horizontal {"
        "  background: %2;"
        "  width: 12px;"
        "  height: 12px;"
        "  margin: -4px 0;"
        "  border-radius: 6px;"
        "}"
        "QSlider::sub-page:horizontal {"
        "  background: %2;"
        "  border-radius: 2px;"
        "}"
    ).arg(sliderBg, sliderHandle));
    
    // Time label style
    m_timeLabel->setStyleSheet(QString(
        "QLabel {"
        "  color: %1;"
        "  font-size: 11px;"
        "  background: transparent;"
        "}"
    ).arg(textColor));
    
    updatePlayButtonIcon();
}

void VoicePlayer::setCompact(bool compact)
{
    m_isCompact = compact;
    if (compact) {
        m_playButton->setFixedSize(28, 28);
        setFixedHeight(36);
    } else {
        m_playButton->setFixedSize(36, 36);
        setFixedHeight(44);
    }
}

void VoicePlayer::setAudioData(const QString& base64Data, int durationSecs)
{
    if (base64Data.isEmpty()) {
        qWarning() << "[VoicePlayer] Empty audio data";
        return;
    }
    
    // Decode Base64
    m_audioData = QByteArray::fromBase64(base64Data.toLatin1());
    
    if (m_audioData.isEmpty()) {
        qWarning() << "[VoicePlayer] Failed to decode Base64 audio data";
        return;
    }
    
    qDebug() << "[VoicePlayer] Decoded audio data:" << m_audioData.size() << "bytes";
    
    // Save to temp file (QMediaPlayer needs a file)
    cleanupTempFile();
    
    QString tempDir = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
    QString timestamp = QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss_zzz");
    m_tempFilePath = QDir(tempDir).filePath(QString("voice_play_%1.wav").arg(timestamp));
    
    QFile file(m_tempFilePath);
    if (file.open(QIODevice::WriteOnly)) {
        file.write(m_audioData);
        file.close();
        
        m_player->setSource(QUrl::fromLocalFile(m_tempFilePath));
        qDebug() << "[VoicePlayer] Audio file saved to:" << m_tempFilePath;
    } else {
        qWarning() << "[VoicePlayer] Failed to save temp audio file";
    }
    
    setDuration(durationSecs);
}

void VoicePlayer::setAudioFile(const QString& filePath, int durationSecs)
{
    if (!QFile::exists(filePath)) {
        qWarning() << "[VoicePlayer] Audio file not found:" << filePath;
        return;
    }
    
    m_player->setSource(QUrl::fromLocalFile(filePath));
    setDuration(durationSecs);
}

void VoicePlayer::setAudioDataRaw(const QByteArray& audioData, int durationSecs)
{
    if (audioData.isEmpty()) {
        qWarning() << "[VoicePlayer] Empty audio data";
        return;
    }
    
    m_audioData = audioData;
    
    qDebug() << "[VoicePlayer] Setting raw audio data:" << m_audioData.size() << "bytes";
    
    // Save to temp file (QMediaPlayer needs a file)
    cleanupTempFile();
    
    QString tempDir = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
    QString timestamp = QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss_zzz");
    m_tempFilePath = QDir(tempDir).filePath(QString("voice_play_%1.wav").arg(timestamp));
    
    QFile file(m_tempFilePath);
    if (file.open(QIODevice::WriteOnly)) {
        file.write(m_audioData);
        file.close();
        
        m_player->setSource(QUrl::fromLocalFile(m_tempFilePath));
        qDebug() << "[VoicePlayer] Audio file saved to:" << m_tempFilePath;
    } else {
        qWarning() << "[VoicePlayer] Failed to save temp audio file";
    }
    
    setDuration(durationSecs);
}

void VoicePlayer::setDuration(int secs)
{
    m_duration = secs;
    updateTimeLabel();
    emit durationChanged(secs);
}

void VoicePlayer::play()
{
    if (m_player->source().isEmpty()) {
        qWarning() << "[VoicePlayer] No audio source set";
        return;
    }
    
    m_player->play();
    
    // Start progress timer for smooth updates (Req 2.1)
    if (m_progressTimer) {
        m_progressTimer->start();
    }
}

void VoicePlayer::pause()
{
    m_player->pause();
    
    // Stop progress timer when paused (Req 2.5)
    if (m_progressTimer) {
        m_progressTimer->stop();
    }
}

void VoicePlayer::stop()
{
    m_player->stop();
    m_currentPosition = 0;
    m_progressSlider->setValue(0);
    updateTimeLabel();
    
    // Stop progress timer
    if (m_progressTimer) {
        m_progressTimer->stop();
    }
}

void VoicePlayer::togglePlayPause()
{
    if (m_isPlaying) {
        pause();
    } else {
        play();
    }
}

void VoicePlayer::onMediaStatusChanged(QMediaPlayer::MediaStatus status)
{
    qDebug() << "[VoicePlayer] Media status:" << status;
    
    if (status == QMediaPlayer::EndOfMedia) {
        m_isPlaying = false;
        m_currentPosition = 0;
        m_progressSlider->setValue(0);
        updatePlayButtonIcon();
        updateTimeLabel();
        emit playingChanged(false);
        emit finished();
    }
}

void VoicePlayer::onPlaybackStateChanged(QMediaPlayer::PlaybackState state)
{
    qDebug() << "[VoicePlayer] Playback state:" << state;
    
    bool wasPlaying = m_isPlaying;
    m_isPlaying = (state == QMediaPlayer::PlayingState);
    
    if (wasPlaying != m_isPlaying) {
        updatePlayButtonIcon();
        emit playingChanged(m_isPlaying);
    }
}

void VoicePlayer::onPositionChanged(qint64 position)
{
    if (m_sliderPressed) return;
    
    m_currentPosition = position / 1000;  // Convert to seconds
    
    qint64 totalDuration = m_player->duration();
    if (totalDuration > 0) {
        int sliderValue = (position * 100) / totalDuration;
        m_progressSlider->setValue(sliderValue);
    }
    
    updateTimeLabel();
    emit positionChanged(m_currentPosition);
}

void VoicePlayer::onDurationChanged(qint64 duration)
{
    if (duration > 0) {
        m_duration = duration / 1000;  // Convert to seconds
        updateTimeLabel();
        emit durationChanged(m_duration);
    }
}

void VoicePlayer::onSliderPressed()
{
    m_sliderPressed = true;
}

void VoicePlayer::onSliderReleased()
{
    m_sliderPressed = false;
    
    qint64 totalDuration = m_player->duration();
    if (totalDuration > 0) {
        qint64 newPosition = (m_progressSlider->value() * totalDuration) / 100;
        m_player->setPosition(newPosition);
    }
}

void VoicePlayer::onSliderMoved(int position)
{
    qint64 totalDuration = m_player->duration();
    if (totalDuration > 0) {
        m_currentPosition = (position * m_duration) / 100;
        updateTimeLabel();
    }
}

void VoicePlayer::onErrorOccurred(QMediaPlayer::Error error, const QString& errorString)
{
    qWarning() << "[VoicePlayer] Error:" << error << "-" << errorString;
}

void VoicePlayer::updateTimeLabel()
{
    QString currentTime = formatTime(m_currentPosition);
    QString totalTime = formatTime(m_duration);
    m_timeLabel->setText(QString("%1/%2").arg(currentTime, totalTime));
}

void VoicePlayer::updatePlayButtonIcon()
{
    // Create play/pause icon
    QPixmap icon(24, 24);
    icon.fill(Qt::transparent);
    
    QPainter painter(&icon);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(Qt::white);
    
    if (m_isPlaying) {
        // Pause icon (two vertical bars)
        painter.drawRect(6, 5, 4, 14);
        painter.drawRect(14, 5, 4, 14);
    } else {
        // Play icon (triangle)
        QPolygon triangle;
        triangle << QPoint(7, 4) << QPoint(7, 20) << QPoint(20, 12);
        painter.drawPolygon(triangle);
    }
    
    m_playButton->setIcon(QIcon(icon));
    m_playButton->setIconSize(QSize(24, 24));
}

QString VoicePlayer::formatTime(int seconds) const
{
    int mins = seconds / 60;
    int secs = seconds % 60;
    return QString("%1:%2").arg(mins, 2, 10, QChar('0')).arg(secs, 2, 10, QChar('0'));
}

void VoicePlayer::cleanupTempFile()
{
    if (!m_tempFilePath.isEmpty() && QFile::exists(m_tempFilePath)) {
        QFile::remove(m_tempFilePath);
        qDebug() << "[VoicePlayer] Removed temp file:" << m_tempFilePath;
    }
    m_tempFilePath.clear();
}

void VoicePlayer::setHttpClient(HttpClient* client)
{
    // Disconnect from previous client if any
    if (m_httpClient) {
        disconnect(m_httpClient, nullptr, this, nullptr);
    }
    
    m_httpClient = client;
    
    if (m_httpClient) {
        connect(m_httpClient, &HttpClient::downloadComplete,
                this, &VoicePlayer::onDownloadComplete);
        connect(m_httpClient, &HttpClient::downloadFailed,
                this, &VoicePlayer::onDownloadFailed);
        connect(m_httpClient, &HttpClient::downloadProgress,
                this, &VoicePlayer::onDownloadProgress);
        qDebug() << "[VoicePlayer] HttpClient connected";
    }
}

void VoicePlayer::loadAudioByFileId(const QString& fileId, int durationSecs)
{
    if (fileId.isEmpty()) {
        qWarning() << "[VoicePlayer] Empty fileId";
        emit loadingFailed("Empty file ID");
        return;
    }
    
    qDebug() << "[VoicePlayer] Loading audio by fileId:" << fileId;
    
    // Store pending info
    m_pendingFileId = fileId;
    m_pendingDuration = durationSecs;
    setDuration(durationSecs);
    
    // Check cache first (Requirements 6.5)
    AudioCache& cache = AudioCache::instance();
    if (cache.contains(fileId)) {
        qDebug() << "[VoicePlayer] Audio found in cache:" << fileId;
        auto cachedData = cache.get(fileId);
        if (cachedData.has_value()) {
            setAudioDataRaw(cachedData.value(), durationSecs);
            emit loadingComplete();
            return;
        }
    }
    
    // Not in cache, need to download
    if (!m_httpClient) {
        qWarning() << "[VoicePlayer] No HttpClient set, cannot download audio";
        emit loadingFailed("HTTP client not configured");
        return;
    }
    
    m_isLoading = true;
    emit loadingStarted();
    
    // Start download (Requirements 6.2)
    m_httpClient->downloadAudio(fileId);
}

void VoicePlayer::onDownloadComplete(const QString& fileId, const QByteArray& data)
{
    // Check if this is the file we're waiting for
    if (fileId != m_pendingFileId) {
        qDebug() << "[VoicePlayer] Received download for different fileId, ignoring";
        return;
    }
    
    qDebug() << "[VoicePlayer] Download complete for fileId:" << fileId 
             << "size:" << data.size() << "bytes";
    
    m_isLoading = false;
    
    // Store in cache for future playback (Requirements 6.5)
    AudioCache::instance().store(fileId, data);
    
    // Set audio data for playback
    setAudioDataRaw(data, m_pendingDuration);
    
    // Clear pending state
    m_pendingFileId.clear();
    
    emit loadingComplete();
}

void VoicePlayer::onDownloadFailed(const QString& fileId, const QString& error)
{
    // Check if this is the file we're waiting for
    if (fileId != m_pendingFileId) {
        return;
    }
    
    qWarning() << "[VoicePlayer] Download failed for fileId:" << fileId << "error:" << error;
    
    m_isLoading = false;
    m_pendingFileId.clear();
    
    emit loadingFailed(error);
}

void VoicePlayer::onDownloadProgress(const QString& fileId, int percent)
{
    // Check if this is the file we're waiting for
    if (fileId != m_pendingFileId) {
        return;
    }
    
    emit loadingProgress(percent);
}


/**
 * @brief Setup progress timer for smooth waveform updates
 * 
 * Creates a QTimer with 50ms interval (~20 FPS) for smooth animation.
 * 
 * Feature: voice-player-improvements
 * Validates: Requirements 2.1
 */
void VoicePlayer::setupProgressTimer()
{
    m_progressTimer = new QTimer(this);
    m_progressTimer->setInterval(50);  // 50ms = 20 updates per second (Req 2.1)
    connect(m_progressTimer, &QTimer::timeout, this, &VoicePlayer::onProgressTimerTick);
}

/**
 * @brief Timer tick handler for smooth progress updates
 * 
 * Emits positionChangedMs signal with current position and duration
 * in milliseconds for smooth waveform animation.
 * 
 * Feature: voice-player-improvements
 * Validates: Requirements 2.1, 2.3
 */
void VoicePlayer::onProgressTimerTick()
{
    if (!m_isPlaying) {
        return;
    }
    
    qint64 positionMs = m_player->position();
    qint64 durationMs = m_player->duration();
    
    // Emit millisecond-precision signal for smooth waveform updates (Req 2.1, 2.3)
    emit positionChangedMs(positionMs, durationMs);
}
