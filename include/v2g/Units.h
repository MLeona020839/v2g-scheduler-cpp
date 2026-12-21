#pragma once

namespace v2g {

// Energy (kWh) moved when a constant power (kW) is applied for some hours.
// Positive power = charging, negative power = discharging.
double energyKWh(double powerKw, double hours);

}  // namespace v2g
