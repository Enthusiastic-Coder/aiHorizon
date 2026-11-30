#include "HorizonAttitude.h"

#include <cmath>
#include <iostream>
#include <limits>

int main()
{
    int failures = 0;
    const auto expect = [&failures](bool condition, const char* description) {
        if (!condition) {
            std::cerr << description << '\n';
            ++failures;
        }
    };
    const auto near = [](float a, float b) { return std::abs(a - b) < 0.1f; };

    HorizonAttitude attitude;
    expect(attitude.update(0, 9.8f, 0, 1000, 0), "Accept level portrait sample");
    expect(near(attitude.pitch(), 0) && near(attitude.bank(), 0), "Level portrait");
    expect(attitude.update(-9.8f, 0, 0, 2000, 90) && near(attitude.bank(), 0), "Level landscape");
    expect(attitude.update(9.8f, 0, 0, 3000, 270) && near(attitude.bank(), 0), "Level reverse landscape");
    expect(attitude.update(0, -9.8f, 0, 4000, 180) && near(attitude.bank(), 0), "Level inverted portrait");

    expect(attitude.update(6.93f, -6.93f, 0, 5000, 0) && near(attitude.bank(), 135),
           "Bank past 90 degrees");
    expect(attitude.update(0, 0, 9.8f, 800000, 0) && near(attitude.pitch(), 90)
               && !attitude.bankAvailable() && near(attitude.bank(), 135),
           "Face-up pitch with last known bank and unavailable indicator");
    expect(attitude.update(0, 6.93f, -6.93f, 1600000, 0) && near(attitude.pitch(), -45)
               && near(attitude.bank(), 0) && attitude.bankAvailable(),
           "Attitude recovers after a pause");
    expect(!attitude.update(0, 0, 0, 1600001, 0), "Reject zero acceleration");
    expect(!attitude.update(std::numeric_limits<float>::quiet_NaN(), 0, 0, 1600002, 0),
           "Reject non-finite acceleration");

    AngleFilter filter;
    expect(near(filter.update(359, 100000), 359), "Seed heading from first sample");
    const float acrossNorth = filter.update(1, 200000);
    expect(std::abs(std::remainder(acrossNorth, 360.0f)) < 1.1f, "Heading takes shortest path through north");
    filter.reset();
    filter.update(179, 100000);
    const float acrossInverted = filter.update(-179, 200000);
    expect(std::abs(acrossInverted) > 178.9f, "Bank takes shortest path through 180 degrees");
    filter.reset();
    filter.update(0, 100000);
    const float step = filter.update(20, 200000);
    expect(step > 0 && step < 20, "Filter smooths a step without overshooting");
    expect(near(filter.update(30, 900000), 30), "Filter reseeds after a long pause");
    expect(near(filter.update(5, 1000), 5), "Filter reseeds when timestamps restart");

    MagneticHeading heading;
    using Status = MagneticHeading::Status;
    heading.update({0, 9.8f, 0}, {0, -20e-6f, -40e-6f}, 1000000);
    expect(heading.status() == Status::Live && near(heading.degrees(), 0),
           "Facing north with the phone upright");
    heading.update({0, 9.8f, 0}, {-40e-6f, -20e-6f, 0}, 2000000);
    expect(heading.status() == Status::Live && near(heading.degrees(), 90),
           "Facing east with the phone upright");
    heading.update({0, 8.487f, -4.9f}, {0, -37.32e-6f, -24.64e-6f}, 3000000);
    expect(heading.status() == Status::Live && near(heading.degrees(), 0),
           "Facing north with 30 degrees of upward pitch");
    heading.update({8.487f, 0, -4.9f}, {-37.32e-6f, 0, -24.64e-6f}, 4000000);
    expect(heading.status() == Status::Live && near(heading.degrees(), 0),
           "Banking the pitched phone leaves heading unchanged");
    heading.update({0, 9.8f, 0}, {40e-6f, -20e-6f, 0}, 5000000);
    expect(heading.status() == Status::Live && near(heading.degrees(), 270),
           "Facing west with the phone upright");
    heading.update({0, 0, -9.8f}, {0, 40e-6f, 20e-6f}, 5100000);
    expect(heading.status() == Status::Held && near(heading.degrees(), 270),
           "Pointing straight up holds the last heading");
    heading.update({0, 0.8f, -9.8f}, {0, 40e-6f, 20e-6f}, 5200000);
    expect(heading.status() == Status::Held, "Small motion near vertical keeps heading held");
    heading.update({0, 9.8f, 0}, {0, 0, 40e-6f}, 5300000);
    expect(heading.status() == Status::Live && near(heading.degrees(), 180),
           "Facing south restores live heading");
    heading.update({0, 9.8f, 0}, {0, 40e-6f, 0}, 5400000);
    expect(heading.status() == Status::Unavailable, "Magnetic field parallel to gravity is unusable");
    heading.update({0, 0, 9.8f}, {0, 40e-6f, 20e-6f}, 5500000);
    expect(heading.status() == Status::Unavailable, "Straight down before a valid heading stays unavailable");
    return failures == 0 ? 0 : 1;
}
