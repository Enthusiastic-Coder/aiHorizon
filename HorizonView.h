#pragma once

#include "HorizonAttitude.h"

#include <QAccelerometer>
#include <QElapsedTimer>
#include <QGyroscope>
#include <QMagnetometer>
#include <QPressureSensor>
#include <QQuickFramebufferObject>
#include <QRotationSensor>
#include <QStringList>
#include <QTimer>
#include <QtQmlIntegration>

class HorizonView : public QQuickFramebufferObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QString status READ status NOTIFY readingsChanged FINAL)
    Q_PROPERTY(QStringList diagnostics READ diagnostics NOTIFY readingsChanged FINAL)
    Q_PROPERTY(float magneticHeading READ magneticHeading NOTIFY headingChanged FINAL)
    Q_PROPERTY(bool headingAvailable READ headingAvailable NOTIFY headingChanged FINAL)
    Q_PROPERTY(bool headingHeld READ headingHeld NOTIFY headingChanged FINAL)
    Q_PROPERTY(QString replayTiming READ replayTiming NOTIFY replayTimingChanged FINAL)
    Q_PROPERTY(bool diagnosticsVisible READ diagnosticsVisible WRITE setDiagnosticsVisible
               NOTIFY diagnosticsVisibleChanged FINAL)

public:
    explicit HorizonView(QQuickItem* parent = nullptr);
    ~HorizonView() override;
    Renderer* createRenderer() const override;

    float pitch() const;
    float bank() const;
    QString status() const;
    QStringList diagnostics() const;
    float magneticHeading() const;
    bool headingAvailable() const;
    bool headingHeld() const { return _heading.status() == MagneticHeading::Status::Held; }
    bool diagnosticsVisible() const { return _diagnosticsVisible; }
    void setDiagnosticsVisible(bool visible);
    QString replayTiming() const;
    Q_INVOKABLE void toggleMotionReplay();

signals:
    void readingsChanged();
    void headingChanged();
    void diagnosticsVisibleChanged();
    void replayTimingChanged();

protected:
    void keyPressEvent(QKeyEvent* event) override;

private:
    void refresh();
    void updateAttitude();
    bool acceptAttitudeSample(float x, float y, float z, quint64 timestamp, int rotation);
    void updateHeading();
    void handleSensorTimeout();

#ifdef Q_OS_WIN
    struct ReplayTiming {
        qint64 previous = 0;
        qint64 total = 0;
        qint64 longest = 0;
        int count = 0;
        void record(qint64 timestamp);
    };
    void replayStep();
    void stopMotionReplay();

    QTimer _replayTimer;
    QMetaObject::Connection _replayFrameConnection;
    qint64 _replayStart = 0;
    qint64 _lastTimingReport = 0;
    ReplayTiming _replaySamples;
    ReplayTiming _replayFrames;
#endif

    struct ResourcePack {
        QByteArray data;
        QString root;
    };
    QList<ResourcePack> _packs;
    QStringList _assetMessages;

    QTimer _sensorTimeout;
    QTimer _magneticTimeout;
    QElapsedTimer _headingClock;
    HorizonAttitude _attitude;
    MagneticHeading _heading;
    QAccelerometer _accelerometer;
    QRotationSensor _rotationSensor;
    QPressureSensor _pressureSensor;
    QGyroscope _gyroSensor;
    QMagnetometer _magSensor;

    float _manualPitch = 0.0f;
    float _manualBank = 0.0f;
    float _manualHeading = 0.0f;
    bool _manual = false;
    bool _hasAttitude = false;
    bool _diagnosticsVisible = false;
    quint64 _lastSampleTimestamp = 0;
    quint64 _sampleIntervalUs = 0;
};
