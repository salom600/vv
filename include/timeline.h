#ifndef TIMELINE_H
#define TIMELINE_H

#include <QWidget>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include <QTimeEdit>

class Track;

class Timeline : public QWidget
{
    Q_OBJECT

public:
    explicit Timeline(QWidget *parent = nullptr);
    ~Timeline();

    void addTrack(Track *track);
    void removeTrack(Track *track);
    void clearTracks();
    
    int getTrackCount() const { return tracks.count(); }
    Track* getTrack(int index) const;
    
    void setCurrentTime(qint64 timeMs);
    qint64 getCurrentTime() const { return currentTime; }
    
    void setDuration(qint64 durationMs);
    qint64 getDuration() const { return totalDuration; }

signals:
    void timeChanged(qint64 timeMs);
    void playRequested();
    void pauseRequested();
    void stopRequested();
    void trackSelected(Track *track);
    void seekRequested(qint64 timeMs);

private slots:
    void onPlayClicked();
    void onPauseClicked();
    void onStopClicked();
    void onSliderMoved(int position);
    void updateTimeDisplay();

private:
    void setupUI();
    void createTimeControls();
    void updateSliderRange();

    // UI Components
    QVBoxLayout *mainLayout;
    QHBoxLayout *controlsLayout;
    
    QPushButton *playButton;
    QPushButton *pauseButton;
    QPushButton *stopButton;
    
    QSlider *timeSlider;
    QLabel *currentTimeLabel;
    QLabel *totalTimeLabel;
    QTimeEdit *timeEdit;
    
    QWidget *tracksContainer;
    QVBoxLayout *tracksLayout;
    
    QList<Track*> tracks;
    qint64 currentTime;
    qint64 totalDuration;
    bool isPlaying;
};

#endif // TIMELINE_H
