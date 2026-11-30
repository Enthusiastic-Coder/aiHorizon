#pragma once

#include <cstdint>
#include <array>
#include <optional>

class AngleFilter
{
public:
    float update(float degrees, std::uint64_t timestamp);
    void reset();

private:
    std::optional<std::uint64_t> _timestamp;
    float _degrees = 0.0f;
};

class HorizonAttitude
{
public:
    bool update(float x, float y, float z, std::uint64_t timestamp, int screenRotation);
    void reset();

    float pitch() const { return _pitch; }
    float bank() const { return _bank; }
    bool bankAvailable() const { return _bankAvailable; }

private:
    AngleFilter _pitchFilter;
    AngleFilter _bankFilter;
    int _screenRotation = 0;
    float _pitch = 0.0f;
    float _bank = 0.0f;
    bool _bankAvailable = false;
};

class MagneticHeading
{
public:
    enum class Status { Unavailable, Live, Held };

    void update(const std::array<float, 3>& gravity, const std::array<float, 3>& magneticField,
                std::uint64_t timestamp);
    void reset();

    Status status() const { return _status; }
    float degrees() const { return _degrees; }

private:
    AngleFilter _filter;
    Status _status = Status::Unavailable;
    float _degrees = 0.0f;
};
