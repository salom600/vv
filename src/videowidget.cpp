#include "videowidget.h"
#include <QVideoSink>
#include <QLabel>
#include <QPainter>
#include <QPaintEvent>
#include <QMouseEvent>
#include <QResizeEvent>
#include <QColor>

VideoWidget::VideoWidget(QWidget *parent)
    : QWidget(parent), videoSink(nullptr), aspectRatioMode(Qt::KeepAspectRatio), hasVideo(false)
{
    setMinimumSize(320, 240);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    
    // Create internal video label
    videoLabel = new QLabel(this);
    videoLabel->setAlignment(Qt::AlignCenter);
    videoLabel->setStyleSheet("background-color: black;");
    
    // Create video sink for receiving frames
    videoSink = new QVideoSink(this);
    connect(videoSink, &QVideoSink::videoFrameChanged, 
            this, &VideoWidget::onVideoFrame);
    
    setBackgroundColor(Qt::black);
}

VideoWidget::~VideoWidget()
{
}

void VideoWidget::setVideoSink(QVideoSink *sink)
{
    if (sink) {
        videoSink = sink;
        connect(videoSink, &QVideoSink::videoFrameChanged, 
                this, &VideoWidget::onVideoFrame);
    }
}

void VideoWidget::setBackgroundColor(const QColor &color)
{
    QPalette pal = palette();
    pal.setColor(QPalette::Window, color);
    setAutoFillBackground(true);
    setPalette(pal);
}

void VideoWidget::setAspectRatioMode(Qt::AspectRatioMode mode)
{
    aspectRatioMode = mode;
    update();
}

void VideoWidget::clear()
{
    hasVideo = false;
    currentFrame = QVideoFrame();
    videoLabel->clear();
    update();
}

void VideoWidget::paintEvent(QPaintEvent *event)
{
    QWidget::paintEvent(event);
    
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    
    // Fill background
    painter.fillRect(rect(), Qt::black);
    
    // Draw video frame if available
    if (hasVideo && currentFrame.isValid()) {
        QRect targetRect = rect();
        
        if (aspectRatioMode == Qt::KeepAspectRatio) {
            QSize frameSize = currentFrame.size();
            targetRect = QRect(QPoint(0, 0), frameSize);
            targetRect.moveCenter(rect().center());
            
            // Scale to fit while maintaining aspect ratio
            if (frameSize.width() > rect().width() || frameSize.height() > rect().height()) {
                targetRect = frameSize.scaledRect(rect(), aspectRatioMode);
            }
        }
        
        painter.drawImage(targetRect, currentFrame.toImage());
    } else {
        // Draw placeholder text
        painter.setPen(Qt::white);
        QFont font = painter.font();
        font.setPointSize(14);
        painter.setFont(font);
        painter.drawText(rect(), Qt::AlignCenter, tr("Video Preview\nImport media to begin"));
    }
}

void VideoWidget::mousePressEvent(QMouseEvent *event)
{
    QWidget::mousePressEvent(event);
    emit clicked();
}

void VideoWidget::mouseDoubleClickEvent(QMouseEvent *event)
{
    QWidget::mouseDoubleClickEvent(event);
    emit doubleClicked();
}

void VideoWidget::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    videoLabel->resize(event->size());
    update();
}

void VideoWidget::onVideoFrame(const QVideoFrame &frame)
{
    currentFrame = frame;
    hasVideo = true;
    update();
}

void VideoWidget::updateFrame()
{
    update();
}
