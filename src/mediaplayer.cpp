#include "mediaplayer.h"
#include <QMediaPlayer>
#include <QAudioOutput>
#include <QVideoSink>

MediaPlayer::MediaPlayer(QObject *parent)
    : QObject(parent), playbackState(StoppedState), currentVolume(100), 
      isAudioMuted(false), currentPosition(0), mediaDuration(0)
{
    player = new QMediaPlayer(this);
    audioOutput = new QAudioOutput(this);
    videoSink = new QVideoSink(this);
    
    player->setAudioOutput(audioOutput);
    player->setVideoSink(videoSink);
    
    // Connect signals
    connect(player, &QMediaPlayer::playbackStateChanged, 
            this, &MediaPlayer::onPlaybackStateChanged);
    connect(player, &QMediaPlayer::positionChanged, 
            this, &MediaPlayer::onPositionChanged);
    connect(player, &QMediaPlayer::durationChanged, 
            this, &MediaPlayer::onDurationChanged);
    connect(player, &QMediaPlayer::errorOccurred, 
            this, &MediaPlayer::onErrorOccurred);
}

MediaPlayer::~MediaPlayer()
{
    stop();
}

void MediaPlayer::setSource(const QString &filePath)
{
    currentSource = filePath;
    player->setSource(QUrl::fromLocalFile(filePath));
}

void MediaPlayer::play()
{
    if (currentSource.isEmpty()) {
        emit errorOccurred(tr("No media source set"));
        return;
    }
    
    player->play();
    playbackState = PlayingState;
    emit playbackStateChanged(true);
}

void MediaPlayer::pause()
{
    player->pause();
    playbackState = PausedState;
    emit playbackStateChanged(false);
}

void MediaPlayer::stop()
{
    player->stop();
    playbackState = StoppedState;
    currentPosition = 0;
    emit positionChanged(0);
    emit playbackStateChanged(false);
}

void MediaPlayer::setVolume(int volume)
{
    currentVolume = qBound(0, volume, 100);
    audioOutput->setVolume(currentVolume / 100.0);
}

void MediaPlayer::setMuted(bool muted)
{
    isAudioMuted = muted;
    audioOutput->setMuted(muted);
}

void MediaPlayer::setPosition(qint64 positionMs)
{
    player->setPosition(positionMs);
}

void MediaPlayer::setVideoSink(QVideoSink *sink)
{
    if (sink) {
        videoSink = sink;
        player->setVideoSink(videoSink);
    }
}

void MediaPlayer::onPlaybackStateChanged(QMediaPlayer::PlaybackState state)
{
    switch (state) {
        case QMediaPlayer::PlayingState:
            playbackState = PlayingState;
            emit playbackStateChanged(true);
            break;
        case QMediaPlayer::PausedState:
            playbackState = PausedState;
            emit playbackStateChanged(false);
            break;
        case QMediaPlayer::StoppedState:
            playbackState = StoppedState;
            emit playbackStateChanged(false);
            break;
    }
}

void MediaPlayer::onPositionChanged(qint64 position)
{
    currentPosition = position;
    emit positionChanged(position);
}

void MediaPlayer::onDurationChanged(qint64 duration)
{
    mediaDuration = duration;
    emit durationChanged(duration);
}

void MediaPlayer::onErrorOccurred(QMediaPlayer::Error error)
{
    QString errorMsg;
    switch (error) {
        case QMediaPlayer::ResourceError:
            errorMsg = tr("Resource error: Cannot open file");
            break;
        case QMediaPlayer::FormatError:
            errorMsg = tr("Format error: Unsupported format");
            break;
        case QMediaPlayer::AccessDeniedError:
            errorMsg = tr("Access denied: Permission error");
            break;
        default:
            errorMsg = tr("Unknown error occurred");
            break;
    }
    
    emit errorOccurred(errorMsg);
}
