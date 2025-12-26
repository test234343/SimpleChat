#ifndef VOICERECORDER_H
#define VOICERECORDER_H

#include <QObject>
#include <QMediaRecorder>
#include <QMediaCaptureSession>
#include <QAudioInput>
#include <QUrl>
#include <QTimer>
#include <QTemporaryFile>
#include <QBuffer>

/**
 * @brief VoiceRecorder - класс для записи голосовых сообщений
 * 
 * Использует Qt Multimedia для захвата аудио с микрофона
 * и сохранения в формате WAV/MP3.
 */
class VoiceRecorder : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool recording READ isRecording NOTIFY recordingChanged)
    Q_PROPERTY(int duration READ duration NOTIFY durationChanged)

public:
    explicit VoiceRecorder(QObject* parent = nullptr);
    ~VoiceRecorder();

    /**
     * @brief Проверить, идёт ли запись
     */
    bool isRecording() const { return m_isRecording; }

    /**
     * @brief Получить текущую длительность записи в секундах
     */
    int duration() const { return m_duration; }

    /**
     * @brief Получить записанные аудио данные в формате Base64
     * @return Base64 строка с аудио данными или пустая строка
     * @deprecated Use getRecordedAudioData() instead for HTTP upload
     */
    QString getRecordedAudioBase64() const;

    /**
     * @brief Получить записанные аудио данные как QByteArray
     * @return Бинарные данные аудио или пустой массив
     */
    QByteArray getRecordedAudioData() const;

    /**
     * @brief Получить путь к записанному файлу
     */
    QString getRecordedFilePath() const { return m_outputPath; }

    /**
     * @brief Проверить доступность микрофона
     */
    static bool isMicrophoneAvailable();

public slots:
    /**
     * @brief Начать запись
     * @return true если запись началась успешно
     */
    bool startRecording();

    /**
     * @brief Остановить запись
     */
    void stopRecording();

    /**
     * @brief Отменить запись (удалить файл)
     */
    void cancelRecording();

signals:
    /**
     * @brief Сигнал об изменении состояния записи
     */
    void recordingChanged(bool recording);

    /**
     * @brief Сигнал об изменении длительности
     */
    void durationChanged(int seconds);

    /**
     * @brief Сигнал о завершении записи
     * @param filePath Путь к записанному файлу
     * @param durationSecs Длительность в секундах
     */
    void recordingFinished(const QString& filePath, int durationSecs);

    /**
     * @brief Сигнал готовности к загрузке (для HTTP upload)
     * @param audioData Бинарные данные аудио
     * @param durationSecs Длительность в секундах
     */
    void readyToUpload(const QByteArray& audioData, int durationSecs);

    /**
     * @brief Сигнал об ошибке
     */
    void errorOccurred(const QString& error);

    /**
     * @brief Сигнал об уровне громкости (для визуализации)
     */
    void audioLevelChanged(qreal level);

private slots:
    void onDurationTimer();
    void onRecorderStateChanged(QMediaRecorder::RecorderState state);
    void onRecorderError(QMediaRecorder::Error error, const QString& errorString);

private:
    void setupRecorder();
    void cleanupTempFile();
    QString generateTempFilePath();

    QMediaCaptureSession* m_captureSession;
    QAudioInput* m_audioInput;
    QMediaRecorder* m_recorder;
    QTimer* m_durationTimer;

    bool m_isRecording;
    int m_duration;
    QString m_outputPath;
};

#endif // VOICERECORDER_H
