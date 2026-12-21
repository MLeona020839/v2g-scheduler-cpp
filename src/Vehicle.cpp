#include "v2g/Vehicle.h"

#include <algorithm>
#include <stdexcept>

namespace v2g {

void VehicleSpec::validate() const {
    if (capacityKWh <= 0.0) {
        throw std::invalid_argument("battery capacity must be positive");
    }
    if (minSoc < 0.0 || maxSoc > 1.0 || minSoc >= maxSoc) {
        throw std::invalid_argument("need 0 <= minSoc < maxSoc <= 1");
    }
    if (degradationCostEurPerKWh < 0.0) {
        throw std::invalid_argument("degradation cost cannot be negative");
    }
}

Vehicle::Vehicle(const VehicleSpec& spec, double initialSoc) : spec_(spec), soc_(initialSoc) {
    spec_.validate();
    if (initialSoc < 0.0 || initialSoc > 1.0) {
        throw std::invalid_argument("initial SOC must be between 0 and 1");
    }
}

double Vehicle::maxChargeGridKWh(const Charger& charger, double ceilingSoc, double hours) const {
    const double highestSoc = std::min(spec_.maxSoc, ceilingSoc);
    // Room left in the battery, measured inside the battery.
    const double headroomBatteryKWh = std::max(0.0, (highestSoc - soc_) * spec_.capacityKWh);
    // To put X kWh into the battery we must take X / efficiency from the grid.
    const double headroomGridKWh = headroomBatteryKWh / charger.chargeEfficiency();
    return std::min(charger.maxPowerKw() * hours, headroomGridKWh);
}

double Vehicle::maxDischargeGridKWh(const Charger& charger, double floorSoc, double hours) const {
    const double lowestSoc = std::max(spec_.minSoc, floorSoc);
    // Energy we may take out of the battery, measured inside the battery.
    const double availableBatteryKWh = std::max(0.0, (soc_ - lowestSoc) * spec_.capacityKWh);
    // Taking X kWh out of the battery only delivers X * efficiency to the grid.
    const double availableGridKWh = availableBatteryKWh * charger.dischargeEfficiency();
    return std::min(charger.maxPowerKw() * hours, availableGridKWh);
}

double Vehicle::applyGridEnergy(double gridKWh, const Charger& charger) {
    const double batteryDeltaKWh = gridKWh >= 0.0 ? gridKWh * charger.chargeEfficiency()
                                                  : gridKWh / charger.dischargeEfficiency();
    soc_ += batteryDeltaKWh / spec_.capacityKWh;
    return batteryDeltaKWh;
}

}  // namespace v2g
