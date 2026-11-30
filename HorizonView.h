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

signals:
    void readingsChanged();
    void headingChanged();
    void diagnosticsVisibleChanged();

protected:
    void keyPressEvent(QKeyEvent* event) override;

private:
    void refresh();
    void updateAttitude();
    void updateHeading();
    void handleSensorTimeout();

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
