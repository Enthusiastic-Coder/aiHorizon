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
    return failures == 0 ? 0 : 1;
}
