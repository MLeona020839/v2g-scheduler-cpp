#pragma once

#include <string>

namespace v2g {

// One plug-in session: the car is plugged in from arrivalHour (inclusive)
// until departureHour (exclusive). At departureHour the car is already gone.
struct Session {
    std::string vehicleId;
    int arrivalHour = 0;    // absolute hour
    int departureHour = 0;  // absolute hour, exclusive
    double arrivalSoc = 0.0;   // 0.0 - 1.0
    double requiredSoc = 0.0;  // 0.0 - 1.0, needed at departure

    int durationHours() const { return departureHour - arrivalHour; }
};

}  // namespace v2g
