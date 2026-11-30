#include "HorizonAttitude.h"

#include <cmath>
#include <utility>

namespace {
constexpr float degreesPerRadian = 57.2957795f;
constexpr double smoothingSeconds = 0.18;
constexpr std::uint64_t resetAfterMicroseconds = 500000;
}

float AngleFilter::update(float degrees, std::uint64_t timestamp)
{
    if (!_timestamp || timestamp < *_timestamp || timestamp - *_timestamp > resetAfterMicroseconds) {
        _degrees = degrees;
    } else {
        const double seconds = (timestamp - *_timestamp) / 1000000.0;
        const double alpha = -std::expm1(-seconds / smoothingSeconds);
        const float delta = std::remainder(degrees - _degrees, 360.0f);
        _degrees = std::remainder(_degrees + static_cast<float>(alpha) * delta, 360.0f);
    }

    _timestamp = timestamp;
    return _degrees;
}

void AngleFilter::reset()
{
    _timestamp.reset();
}

bool HorizonAttitude::update(float x, float y, float z, std::uint64_t timestamp, int screenRotation)
{
    const float magnitude = std::hypot(x, y, z);
    if (!std::isfinite(magnitude) || magnitude < 0.5f)
        return false;

    if (screenRotation != _screenRotation) {
        reset();
        _screenRotation = screenRotation;
        _bank = 0.0f;
    }

    // Map the fixed sensor axes onto the current display's right and up axes.
    switch (screenRotation) {
    case 90:
        std::swap(x, y);
        y = -y;
        break;
    case 180:
        x = -x;
        y = -y;
        break;
    case 270:
        std::swap(x, y);
        x = -x;
        break;
    }

    const float projectedGravity = std::hypot(x, y);
    _pitch = _pitchFilter.update(std::atan2(z, projectedGravity) * degreesPerRadian, timestamp);

    // Near face-up or face-down, gravity provides no reliable bank reference.
    _bankAvailable = projectedGravity >= 0.05f * magnitude;
    if (_bankAvailable)
        _bank = _bankFilter.update(std::atan2(x, y) * degreesPerRadian, timestamp);
    else
        _bankFilter.reset();
    return true;
}

void HorizonAttitude::reset()
{
    _pitchFilter.reset();
    _bankFilter.reset();
    _bankAvailable = false;
}

void MagneticHeading::update(const std::array<float, 3>& gravity,
                             const std::array<float, 3>& magneticField, std::uint64_t timestamp)
{
    const auto [gx, gy, gz] = gravity;
    const auto [mx, my, mz] = magneticField;
    const float gravityLength = std::hypot(gx, gy, gz);
    const float magneticLength = std::hypot(mx, my, mz);
    if (!std::isfinite(gravityLength) || gravityLength < 0.5f
        || !std::isfinite(magneticLength) || magneticLength <= 0.0f) {
        reset();
        return;
    }

    const float ux = gx / gravityLength;
    const float uy = gy / gravityLength;
    const float uz = gz / gravityLength;
    // Magnetic field crossed with up gives east. Up crossed with east gives north.
    const float ex = (my * uz - mz * uy) / magneticLength;
    const float ey = (mz * ux - mx * uz) / magneticLength;
    const float ez = (mx * uy - my * ux) / magneticLength;
    if (std::hypot(ex, ey, ez) < 0.05f) {
        reset();
        return;
    }

    // The device's -Z axis points through the screen, away from the viewer.
    const float horizontal = std::hypot(ux, uy);
    const float threshold = _status == Status::Held ? 0.10f : 0.07f;
    if (horizontal < threshold) {
        if (_status == Status::Live) {
            _status = Status::Held;
            _filter.reset();
        }
        return;
    }

    const float northZ = ux * ey - uy * ex;
    _degrees = _filter.update(std::atan2(-ez, -northZ) * degreesPerRadian, timestamp);
    if (_degrees < 0.0f)
        _degrees += 360.0f;
    _status = Status::Live;
}

void MagneticHeading::reset()
{
    _filter.reset();
    _status = Status::Unavailable;
    _degrees = 0.0f;
}
