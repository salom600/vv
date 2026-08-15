#include "propertiespanel.h"
#include "track.h"
#include <QVBoxLayout>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QCheckBox>
#include <QSlider>
#include <QPushButton>
#include <QGroupBox>

PropertiesPanel::PropertiesPanel(QWidget *parent)
    : QWidget(parent), currentTrack(nullptr), updating(false)
{
    setupUI();
}

PropertiesPanel::~PropertiesPanel()
{
}

void PropertiesPanel::setupUI()
{
    mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(15);
    
    // Title
    titleLabel = new QLabel(tr("Properties"), this);
    titleLabel->setAlignment(Qt::AlignCenter);
    QFont titleFont = titleLabel->font();
    titleFont.setPointSize(14);
    titleFont.setBold(true);
    titleLabel->setFont(titleFont);
    mainLayout->addWidget(titleLabel);
    
    // Create form layout for properties
    formLayout = new QFormLayout();
    formLayout->setSpacing(10);
    formLayout->setLabelAlignment(Qt::AlignLeft);
    formLayout->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    
    // Name edit
    nameEdit = new QLineEdit(this);
    nameEdit->setPlaceholderText(tr("Track Name"));
    connect(nameEdit, &QLineEdit::textChanged, this, &PropertiesPanel::onNameChanged);
    formLayout->addRow(tr("Name:"), nameEdit);
    
    mainLayout->addLayout(formLayout);
    
    // Time controls group
    createTimeControls();
    
    // Transform controls group
    createTransformControls();
    
    // Appearance controls group
    createAppearanceControls();
    
    // Delete button
    deleteButton = new QPushButton(tr("Delete Track"), this);
    deleteButton->setStyleSheet("background-color: #dc3545; color: white; font-weight: bold;");
    deleteButton->setMinimumHeight(35);
    connect(deleteButton, &QPushButton::clicked, this, &PropertiesPanel::onDeleteClicked);
    mainLayout->addWidget(deleteButton);
    
    mainLayout->addStretch();
    
    // Initially disable all controls
    setEnabled(false);
}

void PropertiesPanel::createTimeControls()
{
    QGroupBox *timeGroup = new QGroupBox(tr("Timing"), this);
    QVBoxLayout *timeLayout = new QVBoxLayout(timeGroup);
    timeLayout->setSpacing(8);
    
    startTimeSpin = new QSpinBox(this);
    startTimeSpin->setRange(0, 999999);
    startTimeSpin->setSuffix(" ms");
    startTimeSpin->setToolTip(tr("Start time in milliseconds"));
    connect(startTimeSpin, QOverload<int>::of(&QSpinBox::valueChanged), 
            this, [this](int value) { onStartTimeChanged(value); });
    
    durationSpin = new QSpinBox(this);
    durationSpin->setRange(1, 999999);
    durationSpin->setSuffix(" ms");
    durationSpin->setToolTip(tr("Duration in milliseconds"));
    connect(durationSpin, QOverload<int>::of(&QSpinBox::valueChanged), 
            this, [this](int value) { onDurationChanged(value); });
    
    timeLayout->addWidget(new QLabel(tr("Start Time:"), this));
    timeLayout->addWidget(startTimeSpin);
    timeLayout->addWidget(new QLabel(tr("Duration:"), this));
    timeLayout->addWidget(durationSpin);
    
    mainLayout->addWidget(timeGroup);
}

void PropertiesPanel::createTransformControls()
{
    QGroupBox *transformGroup = new QGroupBox(tr("Transform"), this);
    QVBoxLayout *transformLayout = new QVBoxLayout(transformGroup);
    transformLayout->setSpacing(8);
    
    scaleSpin = new QDoubleSpinBox(this);
    scaleSpin->setRange(0.1, 10.0);
    scaleSpin->setValue(1.0);
    scaleSpin->setDecimals(2);
    scaleSpin->setSingleStep(0.1);
    scaleSpin->setToolTip(tr("Scale factor"));
    connect(scaleSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), 
            this, &PropertiesPanel::onScaleChanged);
    
    rotationSpin = new QSpinBox(this);
    rotationSpin->setRange(0, 360);
    rotationSpin->setSuffix("°");
    rotationSpin->setToolTip(tr("Rotation angle"));
    connect(rotationSpin, QOverload<int>::of(&QSpinBox::valueChanged), 
            this, &PropertiesPanel::onRotationChanged);
    
    transformLayout->addWidget(new QLabel(tr("Scale:"), this));
    transformLayout->addWidget(scaleSpin);
    transformLayout->addWidget(new QLabel(tr("Rotation:"), this));
    transformLayout->addWidget(rotationSpin);
    
    mainLayout->addWidget(transformGroup);
}

void PropertiesPanel::createAppearanceControls()
{
    QGroupBox *appearanceGroup = new QGroupBox(tr("Appearance"), this);
    QVBoxLayout *appearanceLayout = new QVBoxLayout(appearanceGroup);
    appearanceLayout->setSpacing(8);
    
    opacitySpin = new QDoubleSpinBox(this);
    opacitySpin->setRange(0.0, 1.0);
    opacitySpin->setValue(1.0);
    opacitySpin->setDecimals(2);
    opacitySpin->setSingleStep(0.05);
    opacitySpin->setToolTip(tr("Opacity (0-1)"));
    connect(opacitySpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), 
            this, &PropertiesPanel::onOpacityChanged);
    
    volumeSlider = new QSlider(Qt::Horizontal, this);
    volumeSlider->setRange(0, 100);
    volumeSlider->setValue(100);
    volumeSlider->setToolTip(tr("Volume level"));
    connect(volumeSlider, &QSlider::valueChanged, this, &PropertiesPanel::onVolumeChanged);
    
    muteCheck = new QCheckBox(tr("Mute"), this);
    connect(muteCheck, &QCheckBox::toggled, this, &PropertiesPanel::onMuteToggled);
    
    lockCheck = new QCheckBox(tr("Lock Track"), this);
    connect(lockCheck, &QCheckBox::toggled, this, &PropertiesPanel::onLockToggled);
    
    visibilityCheck = new QCheckBox(tr("Visible"), this);
    visibilityCheck->setChecked(true);
    connect(visibilityCheck, &QCheckBox::toggled, this, &PropertiesPanel::onVisibilityToggled);
    
    appearanceLayout->addWidget(new QLabel(tr("Opacity:"), this));
    appearanceLayout->addWidget(opacitySpin);
    appearanceLayout->addWidget(new QLabel(tr("Volume:"), this));
    appearanceLayout->addWidget(volumeSlider);
    appearanceLayout->addWidget(muteCheck);
    appearanceLayout->addWidget(lockCheck);
    appearanceLayout->addWidget(visibilityCheck);
    
    mainLayout->addWidget(appearanceGroup);
}

void PropertiesPanel::setTrack(Track *track)
{
    updating = true;
    currentTrack = track;
    
    if (track) {
        setEnabled(true);
        titleLabel->setText(tr("Properties: ") + track->getTrackName());
        nameEdit->setText(track->getTrackName());
        
        startTimeSpin->setValue(static_cast<int>(track->getStartTime()));
        durationSpin->setValue(static_cast<int>(track->getDuration()));
        
        lockCheck->setChecked(track->isLocked());
        visibilityCheck->setChecked(track->isVisible());
        muteCheck->setChecked(track->isMuted());
        
        // Show/hide audio controls based on track type
        bool isAudio = (track->getTrackType() == Track::AudioTrack);
        volumeSlider->setVisible(isAudio);
        muteCheck->setVisible(isAudio);
        
        updateFromTrack();
    } else {
        clearProperties();
    }
    
    updating = false;
}

void PropertiesPanel::clearProperties()
{
    currentTrack = nullptr;
    setEnabled(false);
    titleLabel->setText(tr("Properties"));
    nameEdit->clear();
    startTimeSpin->setValue(0);
    durationSpin->setValue(0);
    scaleSpin->setValue(1.0);
    rotationSpin->setValue(0);
    opacitySpin->setValue(1.0);
    volumeSlider->setValue(100);
    muteCheck->setChecked(false);
    lockCheck->setChecked(false);
    visibilityCheck->setChecked(true);
}

void PropertiesPanel::updateFromTrack()
{
    if (!currentTrack || updating) return;
    
    // Update UI from track properties
    // This can be expanded based on track capabilities
}

void PropertiesPanel::onNameChanged(const QString &name)
{
    if (updating || !currentTrack) return;
    emit propertyChanged("name", name);
}

void PropertiesPanel::onStartTimeChanged(qint64 timeMs)
{
    if (updating || !currentTrack) return;
    emit propertyChanged("startTime", timeMs);
}

void PropertiesPanel::onDurationChanged(qint64 timeMs)
{
    if (updating || !currentTrack) return;
    emit propertyChanged("duration", timeMs);
}

void PropertiesPanel::onVolumeChanged(int volume)
{
    if (updating || !currentTrack) return;
    emit propertyChanged("volume", volume);
}

void PropertiesPanel::onOpacityChanged(double opacity)
{
    if (updating || !currentTrack) return;
    emit propertyChanged("opacity", opacity);
}

void PropertiesPanel::onScaleChanged(double scale)
{
    if (updating || !currentTrack) return;
    emit propertyChanged("scale", scale);
}

void PropertiesPanel::onRotationChanged(int rotation)
{
    if (updating || !currentTrack) return;
    emit propertyChanged("rotation", rotation);
}

void PropertiesPanel::onDeleteClicked()
{
    if (currentTrack) {
        emit deleteRequested(currentTrack);
    }
}

void PropertiesPanel::onLockToggled(bool checked)
{
    if (updating || !currentTrack) return;
    currentTrack->setLocked(checked);
}

void PropertiesPanel::onVisibilityToggled(bool checked)
{
    if (updating || !currentTrack) return;
    currentTrack->setVisible(checked);
}

void PropertiesPanel::onMuteToggled(bool checked)
{
    if (updating || !currentTrack) return;
    currentTrack->setMuted(checked);
}
