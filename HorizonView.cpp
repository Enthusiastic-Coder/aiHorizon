#include "HorizonView.h"

#include <QKeyEvent>
#include <QQuickWindow>
#include <QResource>
#include <QScreen>

#include <jibbs/android/assetpack.h>

#include <algorithm>
#include <chrono>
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
    _headingClock.start();
    _magneticTimeout.setSingleShot(true);
    _magneticTimeout.setInterval(2000);
    connect(&_magneticTimeout, &QTimer::timeout, this, [this] {
        updateHeading();
        emit readingsChanged();
    });
    connect(&_magSensor, &QSensor::readingChanged, this, [this] {
        _magneticTimeout.start();
        updateHeading();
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

    _magSensor.start();
    QSensor* diagnosticSensors[] = {&_rotationSensor, &_pressureSensor, &_gyroSensor};
    for (QSensor* sensor : diagnosticSensors)
        connect(sensor, &QSensor::readingChanged, this, &HorizonView::readingsChanged);
#else
    _manual = true;
#ifdef Q_OS_WIN
    _replayTimer.setTimerType(Qt::PreciseTimer);
    _replayTimer.setInterval(20);
    connect(&_replayTimer, &QTimer::timeout, this, &HorizonView::replayStep);
    connect(this, &QQuickItem::windowChanged, this, [this](QQuickWindow*) {
        if (_replayTimer.isActive())
            stopMotionReplay();
    });
#endif
#endif
}

HorizonView::~HorizonView()
{
#ifdef Q_OS_WIN
    disconnect(_replayFrameConnection);
#endif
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

float HorizonView::magneticHeading() const
{
#ifdef Q_OS_WIN
    return _manualHeading;
#else
    return _heading.degrees();
#endif
}

bool HorizonView::headingAvailable() const
{
#ifdef Q_OS_WIN
    return true;
#else
    return _heading.status() != MagneticHeading::Status::Unavailable;
#endif
}

QString HorizonView::status() const
{
#ifdef Q_OS_WIN
    if (_replayTimer.isActive())
        return tr("Motion replay · F6 to stop");
    return tr("Manual mode · Arrow keys for pitch and bank · Z/X for heading · F6 for replay");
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
    if (acceptAttitudeSample(reading->x(), reading->y(), reading->z(), timestamp, rotation)) {
        _sensorTimeout.start();
        updateHeading();
        refresh();
    }
}

bool HorizonView::acceptAttitudeSample(float x, float y, float z, quint64 timestamp, int rotation)
{
    if (!_attitude.update(x, y, z, timestamp, rotation))
        return false;

    _sampleIntervalUs = _hasAttitude && timestamp > _lastSampleTimestamp
                            ? timestamp - _lastSampleTimestamp : 0;
    _lastSampleTimestamp = timestamp;
    _hasAttitude = true;
    _manual = false;
    return true;
}

#ifdef Q_OS_WIN
namespace {
qint64 monotonicNanoseconds()
{
    using namespace std::chrono;
    return duration_cast<nanoseconds>(steady_clock::now().time_since_epoch()).count();
}
}

void HorizonView::ReplayTiming::record(qint64 timestamp)
{
    if (previous > 0 && timestamp > previous) {
        const qint64 interval = timestamp - previous;
        total += interval;
        longest = std::max(longest, interval);
        ++count;
    }
    previous = timestamp;
}

void HorizonView::replayStep()
{
    const qint64 now = monotonicNanoseconds();
    const double seconds = (now - _replayStart) / 1e9;
    if (seconds >= 8.0) {
        stopMotionReplay();
        return;
    }

    const auto ramp = [](double value) {
        const double t = std::clamp(value, 0.0, 1.0);
        return t * t * (3.0 - 2.0 * t);
    };
    // Bank slowly, pitch quickly, hold, then return to level.
    const double bank = 0.65 * (ramp(seconds / 3.0) - ramp((seconds - 5.5) / 2.0));
    const double pitch = 0.35 * (ramp((seconds - 3.0) / 0.35) - ramp((seconds - 5.5) / 1.5));
    const double horizontal = 9.81 * std::cos(pitch);
    acceptAttitudeSample(float(horizontal * std::sin(bank)), float(horizontal * std::cos(bank)),
                         float(9.81 * std::sin(pitch)), (now - _replayStart) / 1000, 0);
    _replaySamples.record(now);
    if (now - _lastTimingReport >= 250000000) {
        _lastTimingReport = now;
        emit replayTimingChanged();
    }
    refresh();
}

void HorizonView::stopMotionReplay()
{
    _replayTimer.stop();
    disconnect(_replayFrameConnection);
    _hasAttitude = false;
    _manual = true;
    _attitude.reset();
    emit replayTimingChanged();
    refresh();
}
#endif

void HorizonView::toggleMotionReplay()
{
#ifdef Q_OS_WIN
    if (_replayTimer.isActive()) {
        stopMotionReplay();
        return;
    }
    if (!window())
        return;

    _attitude.reset();
    _hasAttitude = false;
    _replaySamples = {};
    _replayFrames = {};
    _replayStart = _lastTimingReport = monotonicNanoseconds();
    const qint64 startedAt = _replayStart;
    // Capture the swap time on the render thread before queuing it to the GUI thread.
    _replayFrameConnection = connect(window(), &QQuickWindow::frameSwapped, this, [this, startedAt] {
        const qint64 timestamp = monotonicNanoseconds();
        QMetaObject::invokeMethod(this, [this, startedAt, timestamp] {
            if (_replayTimer.isActive() && _replayStart == startedAt)
                _replayFrames.record(timestamp);
        }, Qt::QueuedConnection);
    }, Qt::DirectConnection);
    _replayTimer.start();
    replayStep();
    emit replayTimingChanged();
#endif
}

QString HorizonView::replayTiming() const
{
#ifdef Q_OS_WIN
    if (_replayStart > 0) {
        const auto timing = [this](const ReplayTiming& values) {
            return values.count ? tr("%1 ms avg · %2 ms max")
                                      .arg(values.total / (values.count * 1e6), 0, 'f', 1)
                                      .arg(values.longest / 1e6, 0, 'f', 1)
                                : tr("Waiting for intervals");
        };
        return tr("Samples (20 ms target)   %1\nFrame swaps   %2")
            .arg(timing(_replaySamples), timing(_replayFrames));
    }
#endif
    return {};
}

void HorizonView::handleSensorTimeout()
{
    _hasAttitude = false;
    _attitude.reset();
    updateHeading();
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
    const auto previousStatus = _heading.status();
    const float previousDegrees = _heading.degrees();
    const auto* gravity = _accelerometer.reading();
    const auto* field = _magSensor.reading();
    if (_hasAttitude && _magneticTimeout.isActive() && _magSensor.isActive() && gravity && field) {
        _heading.update({float(gravity->x()), float(gravity->y()), float(gravity->z())},
                        {float(field->x()), float(field->y()), float(field->z())},
                        _headingClock.nsecsElapsed() / 1000);
    } else {
        _heading.reset();
    }
    if (previousStatus != _heading.status() || previousDegrees != _heading.degrees())
        emit headingChanged();
}

void HorizonView::setDiagnosticsVisible(bool visible)
{
    if (_diagnosticsVisible == visible)
        return;

    _diagnosticsVisible = visible;
#ifdef Q_OS_ANDROID
    QSensor* sensors[] = {&_rotationSensor, &_pressureSensor, &_gyroSensor};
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
        if (const auto* reading = _hasAttitude ? _accelerometer.reading() : nullptr) {
            lines << (_accelerometer.accelerationMode() == QAccelerometer::Gravity
                          ? tr("Source: gravity sensor") : tr("Source: accelerometer"));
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
#ifdef Q_OS_WIN
        lines << tr("Manual heading: %1°").arg(magneticHeading(), 0, 'f', 0);
#else
        if (headingAvailable()) {
            lines << (headingHeld() ? tr("Magnetic heading held: %1°") : tr("Magnetic heading: %1°"))
                         .arg((std::lround(magneticHeading() * 10) % 3600) / 10.0, 0, 'f', 1);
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
#ifdef Q_OS_WIN
    case Qt::Key_Z:
    case Qt::Key_X:
        _manualHeading = std::fmod(_manualHeading + (event->key() == Qt::Key_Z ? 355.0f : 5.0f), 360.0f);
        emit headingChanged();
        emit readingsChanged();
        event->accept();
        return;
#endif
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
