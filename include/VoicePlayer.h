#ifndef VOICEPLAYER_H
#define VOICEPLAYER_H

#include <QWidget>
#include <QMediaPlayer>
#include <QAudioOutput>
#include <QPushButton>
#include <QSlider>
#include <QLabel>
#include <QTimer>
#include <QBuffer>
#include <QTemporaryFile>

class HttpClient;

/**
 * @brief VoicePlayer - виджет для воспроизведения голосовых сообщений
 * 
 * Компактный плеер с кнопкой play/pause, прогресс-баром и временем.
 * Поддерживает воспроизведение из Base64 данных или файла.
 */
class VoicePlayer : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(bool playing READ isPlaying NOTIFY playingChanged)
    Q_PROPERTY(int duration READ duration WRITE setDuration NOTIFY durationChanged)

public:
    explicit VoicePlayer(QWidget* parent = nullptr);
    ~VoicePlayer();

    /**
     * @brief Установить аудио данные из Base64 строки
     * @param base64Data Base64 закодированные аудио данные
     * @param durationSecs Длительность в секундах (для отображения)
     * @deprecated Use setAudioDataRaw() for HTTP downloaded data
     */
    void setAudioData(const QString& base64Data, int durationSecs = 0);

    /**
     * @brief Установить аудио данные напрямую (без Base64)
     * @param audioData Бинарные аудио данные
     * @param durationSecs Длительность в секундах
     */
    void setAudioDataRaw(const QByteArray& audioData, int durationSecs = 0);

    /**
     * @brief Установить аудио из файла
     * @param filePath Путь к аудио файлу
     * @param durationSecs Длительность в секундах
     */
    void setAudioFile(const QString& filePath, int durationSecs = 0);

    /**
     * @brief Загрузить аудио по fileId через HTTP API
     * 
     * Сначала проверяет AudioCache, если не найдено - загружает через HttpClient.
     * После загрузки сохраняет в кэш для последующих воспроизведений.
     * 
     * @param fileId ID файла на сервере
     * @param durationSecs Длительность в секундах (для отображения)
     */
    void loadAudioByFileId(const QString& fileId, int durationSecs = 0);

    /**
     * @brief Установить HttpClient для загрузки аудио
     * @param client Указатель на HttpClient (не владеет)
     */
    void setHttpClient(HttpClient* client);

    /**
     * @brief Проверить, воспроизводится ли аудио
     */
    bool isPlaying() const { return m_isPlaying; }

    /**
     * @brief Получить длительность в секундах
     */
    int duration() const { return m_duration; }

    /**
     * @brief Установить длительность
     */
    void setDuration(int secs);

    /**
     * @brief Установить тему (светлая/тёмная)
     */
    void setDarkTheme(bool isDark);

    /**
     * @brief Установить компактный режим
     */
    void setCompact(bool compact);

public slots:
    void play();
    void pause();
    void stop();
    void togglePlayPause();

signals:
    void playingChanged(bool playing);
    void durationChanged(int secs);
    void positionChanged(int secs);
    /**
     * @brief Emitted with millisecond precision for smooth waveform updates
     * @param positionMs Current position in milliseconds
     * @param durationMs Total duration in milliseconds
     * 
     * Feature: voice-player-improvements
     * Validates: Requirements 2.1, 2.3
     */
    void positionChangedMs(qint64 positionMs, qint64 durationMs);
    void finished();
    void loadingStarted();
    void loadingProgress(int percent);
    void loadingComplete();
    void loadingFailed(const QString& error);

private slots:
    void onMediaStatusChanged(QMediaPlayer::MediaStatus status);
    void onPlaybackStateChanged(QMediaPlayer::PlaybackState state);
    void onPositionChanged(qint64 position);
    void onDurationChanged(qint64 duration);
    void onSliderPressed();
    void onSliderReleased();
    void onSliderMoved(int position);
    void onErrorOccurred(QMediaPlayer::Error error, const QString& errorString);
    void onDownloadComplete(const QString& fileId, const QByteArray& data);
    void onDownloadFailed(const QString& fileId, const QString& error);
    void onDownloadProgress(const QString& fileId, int percent);
    /**
     * @brief Timer tick handler for smooth progress updates
     * 
     * Feature: voice-player-improvements
     * Validates: Requirements 2.1
     */
    void onProgressTimerTick();

private:
    void setupUI();
    void updateTimeLabel();
    void updatePlayButtonIcon();
    QString formatTime(int seconds) const;
    void cleanupTempFile();
    /**
     * @brief Setup progress timer for smooth updates
     * 
     * Feature: voice-player-improvements
     * Validates: Requirements 2.1
     */
    void setupProgressTimer();

    QMediaPlayer* m_player;
    QAudioOutput* m_audioOutput;
    
    QPushButton* m_playButton;
    QSlider* m_progressSlider;
    QLabel* m_timeLabel;
    QLabel* m_waveformLabel;  // Visual waveform representation
    
    bool m_isPlaying;
    bool m_isDarkTheme;
    bool m_isCompact;
    bool m_sliderPressed;
    bool m_isLoading;
    int m_duration;
    int m_currentPosition;
    
    QString m_tempFilePath;
    QByteArray m_audioData;
    
    // HTTP integration
    HttpClient* m_httpClient;
    QString m_pendingFileId;
    int m_pendingDuration;
    
    // Progress timer for smooth updates (Req 2.1)
    QTimer* m_progressTimer;
};

#endif // VOICEPLAYER_H
