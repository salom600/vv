#ifndef TRACK_H
#define TRACK_H

#include <QWidget>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QString>
#include <QColor>

class Track : public QWidget
{
    Q_OBJECT

public:
    enum TrackType {
        VideoTrack,
        AudioTrack,
        ImageTrack
    };

    explicit Track(TrackType type, int trackNumber, QWidget *parent = nullptr);
    ~Track();

    TrackType getTrackType() const { return trackType; }
    int getTrackNumber() const { return trackNumber; }
    QString getTrackName() const { return trackName; }
    
    void setMediaFile(const QString &filePath);
    QString getMediaFile() const { return mediaFilePath; }
    
    void setLocked(bool locked);
    bool isLocked() const { return isTrackLocked; }
    
    void setVisible(bool visible);
    bool isVisible() const { return isTrackVisible; }
    
    void setMuted(bool muted);
    bool isMuted() const { return isTrackMuted; }
    
    void setDuration(qint64 durationMs);
    qint64 getDuration() const { return clipDuration; }
    
    void setStartTime(qint64 startTimeMs);
    qint64 getStartTime() const { return clipStartTime; }
    
    void select();
    void deselect();
    bool isSelected() const { return selected; }

signals:
    void trackClicked(Track *track);
    void lockToggled(bool locked);
    void visibilityToggled(bool visible);
    void muteToggled(bool muted);
    void mediaChanged(const QString &filePath);

private slots:
    void onLockButtonClicked();
    void onEyeButtonClicked();
    void onMuteButtonClicked();

private:
    void setupUI();
    void updateIcons();
    QColor getTrackColor() const;

    // UI Components
    QHBoxLayout *mainLayout;
    QPushButton *lockButton;
    QPushButton *eyeButton;
    QPushButton *muteButton;
    QLabel *trackLabel;
    QLabel *mediaLabel;
    
    TrackType trackType;
    int trackNumber;
    QString trackName;
    QString mediaFilePath;
    
    bool isTrackLocked;
    bool isTrackVisible;
    bool isTrackMuted;
    bool selected;
    
    qint64 clipDuration;
    qint64 clipStartTime;
};

#endif // TRACK_H
