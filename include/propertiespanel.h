#ifndef PROPERTIESPANEL_H
#define PROPERTIESPANEL_H

#include <QWidget>
#include <QVBoxLayout>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QComboBox>
#include <QCheckBox>
#include <QSlider>
#include <QPushButton>

class Track;

class PropertiesPanel : public QWidget
{
    Q_OBJECT

public:
    explicit PropertiesPanel(QWidget *parent = nullptr);
    ~PropertiesPanel();

    void setTrack(Track *track);
    Track* getTrack() const { return currentTrack; }
    
    void clearProperties();

signals:
    void propertyChanged(const QString &propertyName, QVariant value);
    void deleteRequested(Track *track);

private slots:
    void onNameChanged(const QString &name);
    void onStartTimeChanged(qint64 timeMs);
    void onDurationChanged(qint64 timeMs);
    void onVolumeChanged(int volume);
    void onOpacityChanged(double opacity);
    void onScaleChanged(double scale);
    void onRotationChanged(int rotation);
    void onDeleteClicked();
    void onLockToggled(bool checked);
    void onVisibilityToggled(bool checked);
    void onMuteToggled(bool checked);

private:
    void setupUI();
    void updateFromTrack();
    void createVideoProperties();
    void createAudioProperties();
    void createImageProperties();
    void createTimeControls();
    void createTransformControls();
    void createAppearanceControls();

    QVBoxLayout *mainLayout;
    QFormLayout *formLayout;
    
    QLabel *titleLabel;
    QLineEdit *nameEdit;
    
    // Time controls
    QSpinBox *startTimeSpin;
    QSpinBox *durationSpin;
    
    // Audio controls
    QSlider *volumeSlider;
    QCheckBox *muteCheck;
    
    // Transform controls
    QDoubleSpinBox *scaleSpin;
    QSpinBox *rotationSpin;
    QDoubleSpinBox *opacitySpin;
    
    // Track state
    QCheckBox *lockCheck;
    QCheckBox *visibilityCheck;
    
    QPushButton *deleteButton;
    
    Track *currentTrack;
    bool updating;
};

#endif // PROPERTIESPANEL_H
