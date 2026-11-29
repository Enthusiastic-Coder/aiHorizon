#include "HorizonView.h"

#include <QKeyEvent>
#include <QQuickWindow>
#include <QResource>
#include <QScreen>

#include <jibbs/android/assetpack.h>

#include <algorithm>
#include <cmath>

HorizonView::HorizonView(QQuickItem* parent) : QQuickFramebufferObject(parent)
{
    setMirrorVertically(true);

    AssetPack assets("com/enthusiasticcoder/aihorizon");
    for (const QString& pack : {QStringLiteral("main"), QStringLiteral("patch"), QStringLiteral("extra")}) {
#ifdef Q_OS_ANDROID
        const QString directory = pack;
#else
        const QString directory = QStringLiteral("scripts");
#endif
        QByteArray data = assets.getDataFromAsset(directory, pack + ".obb");
        const QString root = pack == "extra" ? QStringLiteral("/hello") : QString();
        if (!data.isEmpty() && QResource::registerResource(
                                  reinterpret_cast<const uchar*>(data.constData()), root)) {
            _packs.append({std::move(data), root});
        } else {
            _assetMessages << tr("Resource pack unavailable: %1").arg(pack);
        }
    }

#ifdef Q_OS_ANDROID
    _sensorTimeout.setSingleShot(true);
    _sensorTimeout.setInterval(1500);
    connect(&_sensorTimeout, &QTimer::timeout, this, &HorizonView::handleSensorTimeout);
    connect(&_accelerometer, &QSensor::readingChanged, this, &HorizonView::updateAttitude);
    connect(&_compassSensor, &QSensor::readingChanged, this, &HorizonView::updateHeading);
    _headingTimeout.setSingleShot(true);
    _headingTimeout.setInterval(2000);
    connect(&_headingTimeout, &QTimer::timeout, this, [this] {
        _hasHeading = false;
        _headingFilter.reset();
        emit readingsChanged();
    });

    if (_accelerometer.connectToBackend()) {
        if (_accelerometer.isFeatureSupported(QSensor::AccelerationMode))
            _accelerometer.setAccelerationMode(QAccelerometer::Gravity);
        _accelerometer.setDataRate(50);
        if (_accelerometer.start())
            _sensorTimeout.start();
        else
            handleSensorTimeout();
    }

    QSensor* diagnosticSensors[] = {&_rotationSensor, &_pressureSensor, &_gyroSensor, &_magSensor};
    for (QSensor* sensor : diagnosticSensors)
        connect(sensor, &QSensor::readingChanged, this, &HorizonView::readingsChanged);
#else
    _manual = true;
#endif
}

HorizonView::~HorizonView()
{
    for (const auto& pack : _packs)
        QResource::unregisterResource(reinterpret_cast<const uchar*>(pack.data.constData()), pack.root);
}

float HorizonView::pitch() const
{
    return _manual ? _manualPitch : _attitude.pitch();
}

float HorizonView::bank() const
{
    return _manual ? _manualBank : _attitude.bank();
}

QString HorizonView::status() const
{
#ifdef Q_OS_WIN
    return tr("Manual mode · Use the arrow keys to adjust pitch and bank");
#else
    if (_manual)
        return tr("Manual attitude");
    if (!_hasAttitude)
        return tr("Attitude sensor unavailable");
    if (!_attitude.bankAvailable())
        return tr("Bank unavailable at this angle");
    return {};
#endif
}

void HorizonView::refresh()
{
    update();
    emit readingsChanged();
}

void HorizonView::updateAttitude()
{
    const auto* reading = _accelerometer.reading();
    if (!reading)
        return;

    const QScreen* display = window() ? window()->screen() : nullptr;
    const int rotation = display ? display->angleBetween(display->orientation(),
                                                          display->nativeOrientation()) : 0;
    const auto timestamp = reading->timestamp();
    if (_attitude.update(reading->x(), reading->y(), reading->z(), timestamp, rotation)) {
        _sampleIntervalUs = _hasAttitude && timestamp > _lastSampleTimestamp
                                ? timestamp - _lastSampleTimestamp : 0;
        _lastSampleTimestamp = timestamp;
        _hasAttitude = true;
        _manual = false;
        _sensorTimeout.start();
        refresh();
    }
}

void HorizonView::handleSensorTimeout()
{
    _hasAttitude = false;
    _attitude.reset();
    if (_accelerometer.accelerationMode() == QAccelerometer::Gravity) {
        _accelerometer.stop();
        _accelerometer.setAccelerationMode(QAccelerometer::Combined);
        if (_accelerometer.start())
            _sensorTimeout.start();
    }
    refresh();
}

void HorizonView::updateHeading()
{
    const auto* reading = _compassSensor.reading();
    if (reading && std::isfinite(reading->azimuth())) {
        // Qt's Android compass backend leaves the reading timestamp unset.
        const auto receivedAt = _headingClock.nsecsElapsed() / 1000;
        _heading = _headingFilter.update(reading->azimuth(), receivedAt);
        _hasHeading = true;
        _headingTimeout.start();
        emit readingsChanged();
    }
}

void HorizonView::setDiagnosticsVisible(bool visible)
{
    if (_diagnosticsVisible == visible)
        return;

    _diagnosticsVisible = visible;
#ifdef Q_OS_ANDROID
    _hasHeading = false;
    _headingFilter.reset();
    _headingTimeout.stop();
    if (visible)
        _headingClock.start();
    QSensor* sensors[] = {&_rotationSensor, &_pressureSensor, &_gyroSensor,
                         &_magSensor, &_compassSensor};
    for (QSensor* sensor : sensors)
        sensor->setActive(visible);
#endif
    emit diagnosticsVisibleChanged();
    refresh();
}

QStringList HorizonView::diagnostics() const
{
    QStringList lines;
    const float pitch = this->pitch();
    const float bank = this->bank();
    if (_diagnosticsVisible) {
        if (_manual || _hasAttitude) {
            lines << tr("Pitch: %1°").arg(pitch, 0, 'f', 1);
            if (_manual || _attitude.bankAvailable())
                lines << tr("Bank: %1°").arg(bank, 0, 'f', 1);
        }

        const auto appendAxes = [&lines](const QString& label, double x, double y, double z) {
            lines << label.arg(x, 0, 'f', 1).arg(y, 0, 'f', 1).arg(z, 0, 'f', 1);
        };
        if (_hasAttitude) {
            lines << (_accelerometer.accelerationMode() == QAccelerometer::Gravity
                          ? tr("Source: gravity sensor") : tr("Source: accelerometer"));
            const auto* reading = _accelerometer.reading();
            appendAxes(tr("Acceleration: %1, %2, %3 m/s²"), reading->x(), reading->y(), reading->z());
            if (_sampleIntervalUs > 0)
                lines << tr("Sample interval: %1 ms").arg(_sampleIntervalUs / 1000.0, 0, 'f', 1);
        }

        const auto currentReading = [](const auto& sensor) {
            const auto* reading = sensor.reading();
            return sensor.isActive() && reading && reading->timestamp() > 0 ? reading : nullptr;
        };
        if (const auto* reading = currentReading(_rotationSensor))
            appendAxes(tr("Rotation: %1, %2, %3°"), reading->x(), reading->y(), reading->z());
        if (const auto* reading = currentReading(_pressureSensor))
            lines << tr("Pressure: %1 hPa").arg(reading->pressure() / 100, 0, 'f', 1);
        if (const auto* reading = currentReading(_gyroSensor))
            appendAxes(tr("Gyroscope: %1, %2, %3°/s"), reading->x(), reading->y(), reading->z());
        if (const auto* reading = currentReading(_magSensor))
            appendAxes(tr("Magnetic field: %1, %2, %3 µT"), reading->x() * 1e6,
                       reading->y() * 1e6, reading->z() * 1e6);
#ifdef Q_OS_ANDROID
        if (_hasHeading && _compassSensor.isActive()) {
            const float azimuth = _heading < 0 ? _heading + 360.0f : _heading;
            lines << tr("Magnetic heading: %1°").arg(azimuth, 0, 'f', 1);
        } else {
            lines << tr("Magnetic heading unavailable");
        }
#endif
        lines << _assetMessages;
    }

    return lines;
}

void HorizonView::keyPressEvent(QKeyEvent* event)
{
    if (_hasAttitude) {
        QQuickFramebufferObject::keyPressEvent(event);
        return;
    }

    const float pitch = this->pitch();
    const float bank = this->bank();
    _manualPitch = pitch;
    _manualBank = bank;
    switch (event->key()) {
    case Qt::Key_Left:
        _manualBank = std::remainder(bank + 5.0f, 360.0f);
        break;
    case Qt::Key_Right:
        _manualBank = std::remainder(bank - 5.0f, 360.0f);
        break;
    case Qt::Key_Up:
        _manualPitch = std::min(pitch + 5.0f, 90.0f);
        break;
    case Qt::Key_Down:
        _manualPitch = std::max(pitch - 5.0f, -90.0f);
        break;
    default:
        QQuickFramebufferObject::keyPressEvent(event);
        return;
    }
    _manual = true;
    event->accept();
    refresh();
}
