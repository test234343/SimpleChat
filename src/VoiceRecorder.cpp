#include "VoiceRecorder.h"
#include <QMediaDevices>
#include <QAudioDevice>
#include <QMediaFormat>
#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QDebug>
#include <QDateTime>

VoiceRecorder::VoiceRecorder(QObject* parent)
    : QObject(parent)
    , m_captureSession(nullptr)
    , m_audioInput(nullptr)
    , m_recorder(nullptr)
    , m_durationTimer(nullptr)
    , m_isRecording(false)
    , m_duration(0)
{
    setupRecorder();
    
    // Timer for duration updates
    m_durationTimer = new QTimer(this);
    m_durationTimer->setInterval(1000);
    connect(m_durationTimer, &QTimer::timeout, this, &VoiceRecorder::onDurationTimer);
}

VoiceRecorder::~VoiceRecorder()
{
    if (m_isRecording) {
        stopRecording();
    }
    cleanupTempFile();
}

void VoiceRecorder::setupRecorder()
{
    // Check for available audio input
    QAudioDevice defaultDevice = QMediaDevices::defaultAudioInput();
    if (defaultDevice.isNull()) {
        qWarning() << "[VoiceRecorder] No audio input device available";
        return;
    }
    
    qDebug() << "[VoiceRecorder] Using audio device:" << defaultDevice.description();
    
    // Create capture session
    m_captureSession = new QMediaCaptureSession(this);
    
    // Create audio input
    m_audioInput = new QAudioInput(defaultDevice, this);
    m_audioInput->setVolume(1.0);
    m_captureSession->setAudioInput(m_audioInput);
    
    // Create recorder
    m_recorder = new QMediaRecorder(this);
    m_captureSession->setRecorder(m_recorder);
    
    // Configure media format for voice messages
    QMediaFormat format;
    format.setFileFormat(QMediaFormat::Wave);  // WAV for compatibility
    format.setAudioCodec(QMediaFormat::AudioCodec::Wave);
    m_recorder->setMediaFormat(format);
    
    // Set quality
    m_recorder->setQuality(QMediaRecorder::NormalQuality);
    m_recorder->setAudioSampleRate(44100);
    m_recorder->setAudioChannelCount(1);  // Mono for voice
    
    // Connect signals
    connect(m_recorder, &QMediaRecorder::recorderStateChanged,
            this, &VoiceRecorder::onRecorderStateChanged);
    connect(m_recorder, &QMediaRecorder::errorOccurred,
            this, &VoiceRecorder::onRecorderError);
}

bool VoiceRecorder::isMicrophoneAvailable()
{
    QAudioDevice defaultDevice = QMediaDevices::defaultAudioInput();
    return !defaultDevice.isNull();
}

QString VoiceRecorder::generateTempFilePath()
{
    QString tempDir = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
    QString timestamp = QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss");
    return QDir(tempDir).filePath(QString("voice_%1.wav").arg(timestamp));
}

bool VoiceRecorder::startRecording()
{
    if (m_isRecording) {
        qWarning() << "[VoiceRecorder] Already recording";
        return false;
    }
    
    if (!m_recorder) {
        emit errorOccurred(tr("Recorder not initialized"));
        return false;
    }
    
    if (!isMicrophoneAvailable()) {
        emit errorOccurred(tr("No microphone available"));
        return false;
    }
    
    // Generate output path
    m_outputPath = generateTempFilePath();
    m_recorder->setOutputLocation(QUrl::fromLocalFile(m_outputPath));
    
    qDebug() << "[VoiceRecorder] Starting recording to:" << m_outputPath;
    
    // Reset duration
    m_duration = 0;
    emit durationChanged(m_duration);
    
    // Start recording
    m_recorder->record();
    
    return true;
}

void VoiceRecorder::stopRecording()
{
    if (!m_isRecording) {
        return;
    }
    
    qDebug() << "[VoiceRecorder] Stopping recording, duration:" << m_duration << "seconds";
    
    m_durationTimer->stop();
    
    if (m_recorder) {
        m_recorder->stop();
    }
}

void VoiceRecorder::cancelRecording()
{
    stopRecording();
    cleanupTempFile();
    m_duration = 0;
    emit durationChanged(m_duration);
}

void VoiceRecorder::cleanupTempFile()
{
    if (!m_outputPath.isEmpty() && QFile::exists(m_outputPath)) {
        QFile::remove(m_outputPath);
        qDebug() << "[VoiceRecorder] Removed temp file:" << m_outputPath;
    }
    m_outputPath.clear();
}

QString VoiceRecorder::getRecordedAudioBase64() const
{
    if (m_outputPath.isEmpty() || !QFile::exists(m_outputPath)) {
        return QString();
    }
    
    QFile file(m_outputPath);
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "[VoiceRecorder] Failed to open recorded file:" << m_outputPath;
        return QString();
    }
    
    QByteArray audioData = file.readAll();
    file.close();
    
    // Convert to Base64
    QString base64 = QString::fromLatin1(audioData.toBase64());
    
    qDebug() << "[VoiceRecorder] Audio data size:" << audioData.size() 
             << "bytes, Base64 size:" << base64.size();
    
    return base64;
}

QByteArray VoiceRecorder::getRecordedAudioData() const
{
    if (m_outputPath.isEmpty() || !QFile::exists(m_outputPath)) {
        return QByteArray();
    }
    
    QFile file(m_outputPath);
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "[VoiceRecorder] Failed to open recorded file:" << m_outputPath;
        return QByteArray();
    }
    
    QByteArray audioData = file.readAll();
    file.close();
    
    qDebug() << "[VoiceRecorder] Audio data size:" << audioData.size() << "bytes";
    
    return audioData;
}

void VoiceRecorder::onDurationTimer()
{
    m_duration++;
    emit durationChanged(m_duration);
    
    // Limit recording to 5 minutes
    if (m_duration >= 300) {
        qDebug() << "[VoiceRecorder] Max duration reached, stopping";
        stopRecording();
    }
}

void VoiceRecorder::onRecorderStateChanged(QMediaRecorder::RecorderState state)
{
    qDebug() << "[VoiceRecorder] State changed:" << state;
    
    switch (state) {
        case QMediaRecorder::RecordingState:
            m_isRecording = true;
            m_durationTimer->start();
            emit recordingChanged(true);
            break;
            
        case QMediaRecorder::StoppedState:
            m_isRecording = false;
            m_durationTimer->stop();
            emit recordingChanged(false);
            
            // Emit finished signal with recorded file info
            if (!m_outputPath.isEmpty() && QFile::exists(m_outputPath)) {
                emit recordingFinished(m_outputPath, m_duration);
                
                // Emit readyToUpload signal for HTTP upload workflow
                QByteArray audioData = getRecordedAudioData();
                if (!audioData.isEmpty()) {
                    emit readyToUpload(audioData, m_duration);
                }
            }
            break;
            
        case QMediaRecorder::PausedState:
            // Not used for voice messages
            break;
    }
}

void VoiceRecorder::onRecorderError(QMediaRecorder::Error error, const QString& errorString)
{
    qWarning() << "[VoiceRecorder] Error:" << error << "-" << errorString;
    
    m_isRecording = false;
    m_durationTimer->stop();
    emit recordingChanged(false);
    emit errorOccurred(errorString);
}
