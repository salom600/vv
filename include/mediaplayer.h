#ifndef MEDIAPLAYER_H
#define MEDIAPLAYER_H

#include <QObject>
#include <QMediaPlayer>
#include <QAudioOutput>
#include <QVideoSink>
#include <QString>
#include <QUrl>

class MediaPlayer : public QObject
{
    Q_OBJECT

public:
    explicit MediaPlayer(QObject *parent = nullptr);
    ~MediaPlayer();

    void setSource(const QString &filePath);
    QString getSource() const { return currentSource; }
    
    void play();
    void pause();
    void stop();
    
    bool isPlaying() const { return playbackState == PlayingState; }
    bool isPaused() const { return playbackState == PausedState; }
    
    void setVolume(int volume);
    int getVolume() const { return currentVolume; }
    
    void setMuted(bool muted);
    bool isMuted() const { return isAudioMuted; }
    
    void setPosition(qint64 positionMs);
    qint64 getPosition() const { return currentPosition; }
    
    qint64 getDuration() const { return mediaDuration; }
    
    void setVideoSink(QVideoSink *sink);

signals:
    void playbackStateChanged(bool isPlaying);
    void positionChanged(qint64 positionMs);
    void durationChanged(qint64 durationMs);
    void mediaLoaded();
    void mediaEnded();
    void errorOccurred(const QString &error);

private slots:
    void onPlaybackStateChanged(QMediaPlayer::PlaybackState state);
    void onPositionChanged(qint64 position);
    void onDurationChanged(qint64 duration);
    void onErrorOccurred(QMediaPlayer::Error error);

private:
    enum PlaybackState {
        StoppedState,
        PlayingState,
        PausedState
    };

    QMediaPlayer *player;
    QAudioOutput *audioOutput;
    QVideoSink *videoSink;
    
    QString currentSource;
    PlaybackState playbackState;
    int currentVolume;
    bool isAudioMuted;
    qint64 currentPosition;
    qint64 mediaDuration;
};

#endif // MEDIAPLAYER_H
