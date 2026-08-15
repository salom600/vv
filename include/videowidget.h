#ifndef VIDEOWIDGET_H
#define VIDEOWIDGET_H

#include <QWidget>
#include <QVideoSink>
#include <QLabel>
#include <QString>

class VideoWidget : public QWidget
{
    Q_OBJECT

public:
    explicit VideoWidget(QWidget *parent = nullptr);
    ~Video();

    void setVideoSink(QVideoSink *sink);
    QVideoSink* getVideoSink() const { return videoSink; }
    
    void setBackgroundColor(const QColor &color);
    void setAspectRatioMode(Qt::AspectRatioMode mode);
    
    void clear();

signals:
    void clicked();
    void doubleClicked();

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private slots:
    void onVideoFrame(const QVideoFrame &frame);

private:
    void updateFrame();

    QVideoSink *videoSink;
    QLabel *videoLabel;
    QVideoFrame currentFrame;
    Qt::AspectRatioMode aspectRatioMode;
    bool hasVideo;
};

#endif // VIDEOWIDGET_H
