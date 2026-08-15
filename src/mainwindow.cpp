#include "mainwindow.h"
#include "videowidget.h"
#include "timeline.h"
#include "propertiespanel.h"
#include "track.h"
#include <QApplication>
#include <QSplitter>
#include <QFileDialog>
#include <QMessageBox>
#include <QStatusBar>
#include <QToolBar>
#include <QMenuBar>
#include <QMenu>
#include <QAction>
#include <QIcon>
#include <QStyle>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), mdiArea(nullptr), videoWidget(nullptr), 
      timeline(nullptr), propertiesPanel(nullptr)
{
    setupUI();
    setupMenuBar();
    setupToolBar();
    setupStatusBar();
    createConnections();
    
    setWindowTitle("Video Editor Pro 2026");
    resize(1400, 900);
}

MainWindow::~MainWindow()
{
}

void MainWindow::setupUI()
{
    // Create central widget and main splitter
    QWidget *centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);
    
    QHBoxLayout *mainLayout = new QHBoxLayout(centralWidget);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);
    
    QSplitter *leftSplitter = new QSplitter(Qt::Vertical, this);
    leftSplitter->setHandleWidth(2);
    
    // Video preview area
    videoWidget = new VideoWidget(this);
    videoWidget->setMinimumSize(640, 360);
    videoWidget->setBackgroundColor(Qt::black);
    leftSplitter->addWidget(videoWidget);
    
    // Timeline area
    timeline = new Timeline(this);
    timeline->setMinimumHeight(200);
    leftSplitter->addWidget(timeline);
    
    leftSplitter->setStretchFactor(0, 3);
    leftSplitter->setStretchFactor(1, 2);
    
    // Properties panel on the right
    propertiesPanel = new PropertiesPanel(this);
    propertiesPanel->setMinimumWidth(280);
    propertiesPanel->setMaximumWidth(400);
    
    mainLayout->addWidget(leftSplitter, 1);
    mainLayout->addWidget(propertiesPanel, 0);
}

void MainWindow::setupMenuBar()
{
    QMenuBar *menuBar = this->menuBar();
    
    // File menu
    QMenu *fileMenu = menuBar->addMenu(tr("&File"));
    
    newAction = fileMenu->addAction(tr("&New Project"));
    newAction->setShortcut(QKeySequence::New);
    connect(newAction, &QAction::triggered, this, &MainWindow::newProject);
    
    openAction = fileMenu->addAction(tr("&Open Project"));
    openAction->setShortcut(QKeySequence::Open);
    connect(openAction, &QAction::triggered, this, &MainWindow::openProject);
    
    saveAction = fileMenu->addAction(tr("&Save Project"));
    saveAction->setShortcut(QKeySequence::Save);
    connect(saveAction, &QAction::triggered, this, &MainWindow::saveProject);
    
    fileMenu->addSeparator();
    
    importAction = fileMenu->addAction(tr("&Import Media"));
    importAction->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_I));
    connect(importAction, &QAction::triggered, this, &MainWindow::importMedia);
    
    exportAction = fileMenu->addAction(tr("&Export Video"));
    exportAction->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_E));
    connect(exportAction, &QAction::triggered, this, &MainWindow::exportVideo);
    
    fileMenu->addSeparator();
    
    exitAction = fileMenu->addAction(tr("E&xit"));
    exitAction->setShortcut(QKeySequence::Quit);
    connect(exitAction, &QAction::triggered, qApp, &QApplication::quit);
    
    // Edit menu
    QMenu *editMenu = menuBar->addMenu(tr("&Edit"));
    
    // Help menu
    QMenu *helpMenu = menuBar->addMenu(tr("&Help"));
    
    aboutAction = helpMenu->addAction(tr("&About"));
    connect(aboutAction, &QAction::triggered, this, &MainWindow::aboutApp);
}

void MainWindow::setupToolBar()
{
    QToolBar *toolBar = addToolBar(tr("Main Toolbar"));
    toolBar->setMovable(false);
    
    playAction = toolBar->addAction(style()->standardIcon(QStyle::SP_MediaPlay), tr("Play"));
    connect(playAction, &QAction::triggered, timeline, &Timeline::onPlayClicked);
    
    pauseAction = toolBar->addAction(style()->standardIcon(QStyle::SP_MediaPause), tr("Pause"));
    connect(pauseAction, &QAction::triggered, timeline, &Timeline::onPauseClicked);
    
    stopAction = toolBar->addAction(style()->standardIcon(QStyle::SP_MediaStop), tr("Stop"));
    connect(stopAction, &QAction::triggered, timeline, &Timeline::onStopClicked);
    
    toolBar->addSeparator();
    
    QAction *importToolAction = toolBar->addAction(tr("Import"));
    connect(importToolAction, &QAction::triggered, this, &MainWindow::importMedia);
    
    QAction *exportToolAction = toolBar->addAction(tr("Export"));
    connect(exportToolAction, &QAction::triggered, this, &MainWindow::exportVideo);
}

void MainWindow::setupStatusBar()
{
    QStatusBar *status = statusBar();
    status->showMessage(tr("Ready - Video Editor Pro 2026"));
}

void MainWindow::createConnections()
{
    connect(timeline, &Timeline::trackSelected, this, &MainWindow::onTrackSelected);
    connect(timeline, &Timeline::playRequested, this, [this]() {
        updatePlaybackState(true);
    });
    connect(timeline, &Timeline::pauseRequested, this, [this]() {
        updatePlaybackState(false);
    });
    connect(timeline, &Timeline::stopRequested, this, [this]() {
        updatePlaybackState(false);
    });
}

void MainWindow::newProject()
{
    int reply = QMessageBox::question(this, tr("New Project"),
        tr("Create a new project? Unsaved changes will be lost."),
        QMessageBox::Yes | QMessageBox::No);
    
    if (reply == QMessageBox::Yes) {
        timeline->clearTracks();
        propertiesPanel->clearProperties();
        videoWidget->clear();
        statusBar()->showMessage(tr("New project created"), 3000);
    }
}

void MainWindow::openProject()
{
    QString fileName = QFileDialog::getOpenFileName(this, tr("Open Project"), "",
        tr("Project Files (*.vpr);;All Files (*)"));
    
    if (!fileName.isEmpty()) {
        statusBar()->showMessage(tr("Opening project: ") + fileName, 3000);
        // TODO: Implement project loading
    }
}

void MainWindow::saveProject()
{
    QString fileName = QFileDialog::getSaveFileName(this, tr("Save Project"), "",
        tr("Project Files (*.vpr);;All Files (*)"));
    
    if (!fileName.isEmpty()) {
        statusBar()->showMessage(tr("Saving project: ") + fileName, 3000);
        // TODO: Implement project saving
    }
}

void MainWindow::importMedia()
{
    QStringList filters;
    filters << tr("Video Files (*.mp4 *.avi *.mkv *.mov *.wmv)")
            << tr("Image Files (*.jpg *.jpeg *.png *.bmp *.gif)")
            << tr("Audio Files (*.mp3 *.wav *.aac *.flac *.ogg)")
            << tr("All Supported Files (*.mp4 *.avi *.mkv *.mov *.wmv *.jpg *.jpeg *.png *.bmp *.gif *.mp3 *.wav *.aac *.flac *.ogg)");
    
    QFileDialog dialog(this, tr("Import Media"));
    dialog.setFileMode(QFileDialog::ExistingFiles);
    dialog.setNameFilters(filters);
    dialog.selectNameFilter(filters.last());
    
    if (dialog.exec()) {
        QStringList fileNames = dialog.selectedFiles();
        for (const QString &fileName : fileNames) {
            // Determine media type and create appropriate track
            Track::TrackType type = Track::VideoTrack;
            if (fileName.endsWith(".mp3") || fileName.endsWith(".wav") || 
                fileName.endsWith(".aac") || fileName.endsWith(".flac") || 
                fileName.endsWith(".ogg")) {
                type = Track::AudioTrack;
            } else if (fileName.endsWith(".jpg") || fileName.endsWith(".jpeg") || 
                       fileName.endsWith(".png") || fileName.endsWith(".bmp") || 
                       fileName.endsWith(".gif")) {
                type = Track::ImageTrack;
            }
            
            Track *track = new Track(type, timeline->getTrackCount(), this);
            track->setMediaFile(fileName);
            timeline->addTrack(track);
        }
        
        statusBar()->showMessage(tr("Imported %1 file(s)").arg(fileNames.size()), 3000);
    }
}

void MainWindow::exportVideo()
{
    QString fileName = QFileDialog::getSaveFileName(this, tr("Export Video"), "",
        tr("MP4 Video (*.mp4);;AVI Video (*.avi);;MKV Video (*.mkv)"));
    
    if (!fileName.isEmpty()) {
        statusBar()->showMessage(tr("Exporting to: ") + fileName, 3000);
        // TODO: Implement video export
        QMessageBox::information(this, tr("Export"), 
            tr("Export functionality will be implemented in future versions."));
    }
}

void MainWindow::aboutApp()
{
    QMessageBox::about(this, tr("About Video Editor Pro"),
        tr("<h2>Video Editor Pro 2026</h2>"
           "<p>Version 1.0.0</p>"
           "<p>A professional video editing application built with C++ and Qt.</p>"
           "<p>Features:</p>"
           "<ul>"
           "<li>Multi-track video editing</li>"
           "<li>Audio mixing and synchronization</li>"
           "<li>Image sequence support</li>"
           "<li>Real-time preview</li>"
           "<li>Professional timeline interface</li>"
           "</ul>"
           "<p>&copy; 2026 Video Editor Team</p>"));
}

void MainWindow::onTrackSelected(Track *track)
{
    propertiesPanel->setTrack(track);
}

void MainWindow::updatePlaybackState(bool isPlaying)
{
    playAction->setEnabled(!isPlaying);
    pauseAction->setEnabled(isPlaying);
    statusBar()->showMessage(isPlaying ? tr("Playing") : tr("Paused/Stopped"), 2000);
}
