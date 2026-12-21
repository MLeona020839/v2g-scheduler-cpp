#pragma once

namespace v2g {

constexpr int kHoursPerDay = 24;

// Energy (kWh) moved when a constant power (kW) is applied for some hours.
// Positive power = charging, negative power = discharging.
double energyKWh(double powerKw, double hours);

// Converts (day, hour of day) into one running hour number.
// Day 0 hour 0 is hour 0; day 1 hour 3 is hour 27.
int absoluteHour(int day, int hourOfDay);

}  // namespace v2g
