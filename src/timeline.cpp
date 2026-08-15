#include "timeline.h"
#include "track.h"
#include <QScrollArea>
#include <QPushButton>
#include <QSlider>
#include <QLabel>
#include <QTimeEdit>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QStyle>
#include <QTimer>

Timeline::Timeline(QWidget *parent)
    : QWidget(parent), currentTime(0), totalDuration(0), isPlaying(false)
{
    setupUI();
}

Timeline::~Timeline()
{
    clearTracks();
}

void Timeline::setupUI()
{
    mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(5, 5, 5, 5);
    mainLayout->setSpacing(5);
    
    // Create time controls
    createTimeControls();
    
    // Create tracks container with scroll area
    QScrollArea *scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    
    tracksContainer = new QWidget(this);
    tracksLayout = new QVBoxLayout(tracksContainer);
    tracksLayout->setContentsMargins(0, 0, 0, 0);
    tracksLayout->setSpacing(2);
    tracksLayout->addStretch();
    
    scrollArea->setWidget(tracksContainer);
    mainLayout->addWidget(scrollArea, 1);
}

void Timeline::createTimeControls()
{
    controlsLayout = new QHBoxLayout();
    controlsLayout->setSpacing(10);
    
    // Playback buttons
    playButton = new QPushButton(this);
    playButton->setIcon(style()->standardIcon(QStyle::SP_MediaPlay));
    playButton->setToolTip(tr("Play"));
    playButton->setFixedSize(40, 30);
    connect(playButton, &QPushButton::clicked, this, &Timeline::onPlayClicked);
    
    pauseButton = new QPushButton(this);
    pauseButton->setIcon(style()->standardIcon(QStyle::SP_MediaPause));
    pauseButton->setToolTip(tr("Pause"));
    pauseButton->setFixedSize(40, 30);
    connect(pauseButton, &QPushButton::clicked, this, &Timeline::onPauseClicked);
    
    stopButton = new QPushButton(this);
    stopButton->setIcon(style()->standardIcon(QStyle::SP_MediaStop));
    stopButton->setToolTip(tr("Stop"));
    stopButton->setFixedSize(40, 30);
    connect(stopButton, &QPushButton::clicked, this, &Timeline::onStopClicked);
    
    // Time slider
    timeSlider = new QSlider(Qt::Horizontal, this);
    timeSlider->setRange(0, 1000);
    timeSlider->setValue(0);
    timeSlider->setMinimumWidth(200);
    connect(timeSlider, &QSlider::sliderMoved, this, &Timeline::onSliderMoved);
    
    // Time labels
    currentTimeLabel = new QLabel(tr("00:00:00"), this);
    currentTimeLabel->setMinimumWidth(80);
    
    QLabel *separatorLabel = new QLabel("/", this);
    separatorLabel->setFixedWidth(10);
    
    totalTimeLabel = new QLabel(tr("00:00:00"), this);
    totalTimeLabel->setMinimumWidth(80);
    
    // Time edit for precise control
    timeEdit = new QTimeEdit(this);
    timeEdit->setDisplayFormat("hh:mm:ss.zzz");
    timeEdit->setMinimumWidth(120);
    connect(timeEdit, &QTimeEdit::timeChanged, this, [this](const QTime &time) {
        qint64 ms = QTime(0, 0).msecsTo(time);
        emit seekRequested(ms);
    });
    
    controlsLayout->addWidget(playButton);
    controlsLayout->addWidget(pauseButton);
    controlsLayout->addWidget(stopButton);
    controlsLayout->addSpacing(20);
    controlsLayout->addWidget(currentTimeLabel);
    controlsLayout->addWidget(separatorLabel);
    controlsLayout->addWidget(totalTimeLabel);
    controlsLayout->addSpacing(20);
    controlsLayout->addWidget(timeSlider, 1);
    controlsLayout->addSpacing(20);
    controlsLayout->addWidget(timeEdit);
    
    mainLayout->addLayout(controlsLayout);
}

void Timeline::addTrack(Track *track)
{
    if (!track) return;
    
    tracks.append(track);
    tracksLayout->insertWidget(tracks.count() - 1, track);
    
    connect(track, &Track::trackClicked, this, [this](Track *t) {
        emit trackSelected(t);
    });
    
    updateSliderRange();
}

void Timeline::removeTrack(Track *track)
{
    if (!track || !tracks.contains(track)) return;
    
    tracks.removeOne(track);
    tracksLayout->removeWidget(track);
    track->deleteLater();
    
    updateSliderRange();
}

void Timeline::clearTracks()
{
    while (!tracks.isEmpty()) {
        Track *track = tracks.takeFirst();
        tracksLayout->removeWidget(track);
        track->deleteLater();
    }
    
    currentTime = 0;
    totalDuration = 0;
    updateTimeDisplay();
    timeSlider->setValue(0);
}

Track* Timeline::getTrack(int index) const
{
    if (index >= 0 && index < tracks.count()) {
        return tracks.at(index);
    }
    return nullptr;
}

void Timeline::setCurrentTime(qint64 timeMs)
{
    currentTime = timeMs;
    updateTimeDisplay();
    
    if (totalDuration > 0) {
        int sliderPos = static_cast<int>((timeMs * 1000) / totalDuration);
        timeSlider->blockSignals(true);
        timeSlider->setValue(sliderPos);
        timeSlider->blockSignals(false);
    }
    
    emit timeChanged(timeMs);
}

void Timeline::setDuration(qint64 durationMs)
{
    totalDuration = durationMs;
    updateSliderRange();
    updateTimeDisplay();
}

void Timeline::updateSliderRange()
{
    // Calculate total duration from all tracks
    qint64 maxDuration = 0;
    for (Track *track : tracks) {
        qint64 trackEnd = track->getStartTime() + track->getDuration();
        if (trackEnd > maxDuration) {
            maxDuration = trackEnd;
        }
    }
    
    if (maxDuration > 0) {
        setDuration(maxDuration);
    } else {
        setDuration(60000); // Default 1 minute
    }
}

void Timeline::onPlayClicked()
{
    if (isPlaying) return;
    
    isPlaying = true;
    emit playRequested();
    
    // Simple playback simulation - in real implementation, this would use a timer
    QTimer::singleShot(0, this, [this]() {
        // Start playback logic here
    });
}

void Timeline::onPauseClicked()
{
    if (!isPlaying) return;
    
    isPlaying = false;
    emit pauseRequested();
}

void Timeline::onStopClicked()
{
    isPlaying = false;
    setCurrentTime(0);
    emit stopRequested();
}

void Timeline::onSliderMoved(int position)
{
    if (totalDuration <= 0) return;
    
    qint64 timeMs = (position * totalDuration) / 1000;
    setCurrentTime(timeMs);
    emit seekRequested(timeMs);
}

void Timeline::updateTimeDisplay()
{
    QTime current(0, 0, 0, 0);
    current = current.addMSecs(currentTime);
    currentTimeLabel->setText(current.toString("hh:mm:ss.zzz"));
    
    QTime total(0, 0, 0, 0);
    total = total.addMSecs(totalDuration);
    totalTimeLabel->setText(total.toString("hh:mm:ss.zzz"));
    
    timeEdit->blockSignals(true);
    timeEdit->setTime(current);
    timeEdit->blockSignals(false);
}
