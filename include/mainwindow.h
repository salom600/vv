#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QStackedWidget>
#include <QToolBar>
#include <QStatusBar>
#include <QMdiArea>
#include <QMenuBar>
#include <QMenu>
#include <QAction>

class VideoWidget;
class Timeline;
class PropertiesPanel;
class Track;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void newProject();
    void openProject();
    void saveProject();
    void importMedia();
    void exportVideo();
    void aboutApp();
    void onTrackSelected(Track* track);
    void updatePlaybackState(bool isPlaying);

private:
    void setupUI();
    void setupMenuBar();
    void setupToolBar();
    void setupStatusBar();
    void createConnections();

    // UI Components
    QMdiArea *mdiArea;
    VideoWidget *videoWidget;
    Timeline *timeline;
    PropertiesPanel *propertiesPanel;
    
    // Menu actions
    QAction *newAction;
    QAction *openAction;
    QAction *saveAction;
    QAction *importAction;
    QAction *exportAction;
    QAction *exitAction;
    QAction *aboutAction;
    
    // Playback controls
    QAction *playAction;
    QAction *pauseAction;
    QAction *stopAction;
};

#endif // MAINWINDOW_H
