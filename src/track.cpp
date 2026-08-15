#include "track.h"
#include <QHBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QStyle>
#include <QColor>
#include <QPalette>

Track::Track(TrackType type, int trackNumber, QWidget *parent)
    : QWidget(parent), trackType(type), trackNumber(trackNumber), 
      isTrackLocked(false), isTrackVisible(true), isTrackMuted(false), 
      selected(false), clipDuration(0), clipStartTime(0)
{
    // Generate track name based on type and number
    switch (type) {
        case VideoTrack:
            trackName = tr("Video %1").arg(trackNumber + 1);
            break;
        case AudioTrack:
            trackName = tr("Audio %1").arg(trackNumber + 1);
            break;
        case ImageTrack:
            trackName = tr("Image %1").arg(trackNumber + 1);
            break;
    }
    
    setupUI();
}

Track::~Track()
{
}

void Track::setupUI()
{
    setMinimumHeight(60);
    setMaximumHeight(80);
    setAutoFillBackground(true);
    
    mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(5, 5, 5, 5);
    mainLayout->setSpacing(8);
    
    // Lock button (padlock icon)
    lockButton = new QPushButton(this);
    lockButton->setFixedSize(32, 32);
    lockButton->setCheckable(true);
    lockButton->setChecked(false);
    lockButton->setToolTip(tr("Lock/Unlock Track"));
    updateIcons();
    connect(lockButton, &QPushButton::clicked, this, &Track::onLockButtonClicked);
    
    // Eye button (visibility toggle)
    eyeButton = new QPushButton(this);
    eyeButton->setFixedSize(32, 32);
    eyeButton->setCheckable(true);
    eyeButton->setChecked(true);
    eyeButton->setToolTip(tr("Show/Hide Track"));
    updateIcons();
    connect(eyeButton, &QPushButton::clicked, this, &Track::onEyeButtonClicked);
    
    // Mute button (for audio tracks)
    muteButton = new QPushButton(this);
    muteButton->setFixedSize(32, 32);
    muteButton->setCheckable(true);
    muteButton->setChecked(false);
    muteButton->setToolTip(tr("Mute/Unmute Track"));
    updateIcons();
    connect(muteButton, &QPushButton::clicked, this, &Track::onMuteButtonClicked);
    
    // Only show mute button for audio tracks
    if (trackType != AudioTrack) {
        muteButton->setVisible(false);
    }
    
    // Track label
    trackLabel = new QLabel(trackName, this);
    trackLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    trackLabel->setMinimumWidth(100);
    QFont font = trackLabel->font();
    font.setBold(true);
    trackLabel->setFont(font);
    
    // Media file label
    mediaLabel = new QLabel(tr("No media"), this);
    mediaLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    mediaLabel->setStyleSheet("color: gray;");
    
    mainLayout->addWidget(lockButton);
    mainLayout->addWidget(eyeButton);
    mainLayout->addWidget(muteButton);
    mainLayout->addWidget(trackLabel);
    mainLayout->addWidget(mediaLabel, 1);
    
    // Set background color based on track type
    QPalette pal = palette();
    pal.setColor(QPalette::Window, getTrackColor());
    setPalette(pal);
    
    // Make widget clickable for selection
    setCursor(Qt::PointingHandCursor);
}

void Track::updateIcons()
{
    // Lock button icon
    if (isTrackLocked) {
        lockButton->setIcon(style()->standardIcon(QStyle::SP_DialogLockButton));
        lockButton->setToolTip(tr("Track Locked"));
    } else {
        lockButton->setIcon(style()->standardIcon(QStyle::SP_DialogOpenButton));
        lockButton->setToolTip(tr("Track Unlocked"));
    }
    
    // Eye button icon
    if (isTrackVisible) {
        eyeButton->setText("👁");
        eyeButton->setToolTip(tr("Track Visible"));
    } else {
        eyeButton->setText("🚫");
        eyeButton->setToolTip(tr("Track Hidden"));
    }
    
    // Mute button icon
    if (isTrackMuted) {
        muteButton->setText("🔇");
        muteButton->setToolTip(tr("Track Muted"));
    } else {
        muteButton->setText("🔊");
        muteButton->setToolTip(tr("Track Unmuted"));
    }
}

QColor Track::getTrackColor() const
{
    switch (trackType) {
        case VideoTrack:
            return QColor(65, 105, 225, 100);  // Royal Blue with transparency
        case AudioTrack:
            return QColor(34, 139, 34, 100);   // Forest Green with transparency
        case ImageTrack:
            return QColor(255, 140, 0, 100);   // Dark Orange with transparency
        default:
            return QColor(128, 128, 128, 100); // Gray
    }
}

void Track::setMediaFile(const QString &filePath)
{
    mediaFilePath = filePath;
    
    // Extract filename from path
    QString fileName = filePath;
    int lastSlash = filePath.lastIndexOf('/');
    int lastBackslash = filePath.lastIndexOf('\\');
    int separator = qMax(lastSlash, lastBackslash);
    if (separator >= 0) {
        fileName = filePath.mid(separator + 1);
    }
    
    mediaLabel->setText(fileName);
    mediaLabel->setStyleSheet("color: black; font-weight: bold;");
    
    emit mediaChanged(filePath);
}

void Track::setLocked(bool locked)
{
    isTrackLocked = locked;
    lockButton->setChecked(locked);
    updateIcons();
    emit lockToggled(locked);
}

void Track::setVisible(bool visible)
{
    isTrackVisible = visible;
    eyeButton->setChecked(visible);
    updateIcons();
    emit visibilityToggled(visible);
}

void Track::setMuted(bool muted)
{
    isTrackMuted = muted;
    muteButton->setChecked(muted);
    updateIcons();
    emit muteToggled(muted);
}

void Track::setDuration(qint64 durationMs)
{
    clipDuration = durationMs;
}

void Track::setStartTime(qint64 startTimeMs)
{
    clipStartTime = startTimeMs;
}

void Track::select()
{
    selected = true;
    QPalette pal = palette();
    pal.setColor(QPalette::Window, getTrackColor().lighter(120));
    setPalette(pal);
    emit trackClicked(this);
}

void Track::deselect()
{
    selected = false;
    QPalette pal = palette();
    pal.setColor(QPalette::Window, getTrackColor());
    setPalette(pal);
}

void Track::onLockButtonClicked()
{
    setLocked(!isTrackLocked);
}

void Track::onEyeButtonClicked()
{
    setVisible(!isTrackVisible);
}

void Track::onMuteButtonClicked()
{
    setMuted(!isTrackMuted);
}
