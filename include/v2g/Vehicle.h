#pragma once

#include "v2g/Charger.h"

namespace v2g {

// Battery settings shared by all cars in a simulation run.
struct VehicleSpec {
    double capacityKWh = 60.0;
    double minSoc = 0.20;  // never discharge below this
    double maxSoc = 0.90;  // never charge above this
    double degradationCostEurPerKWh = 0.05;  // per kWh taken out of the battery

    // Throws std::invalid_argument if the numbers make no sense.
    void validate() const;
};

// The state of one car's battery during a session.
// Vehicle only does the physics; it does NOT stop you from breaking the
// SOC limits. Respecting the limits is the scheduler's job (and the tests check it).
class Vehicle {
public:
    Vehicle(const VehicleSpec& spec, double initialSoc);

    double soc() const { return soc_; }
    double storedKWh() const { return soc_ * spec_.capacityKWh; }
    const VehicleSpec& spec() const { return spec_; }

    // Largest grid energy (kWh) we may charge in `hours` without the SOC going
    // above min(maxSoc, ceilingSoc). ceilingSoc lets the scheduler stop at a target.
    double maxChargeGridKWh(const Charger& charger, double ceilingSoc = 1.0,
                            double hours = 1.0) const;

    // Largest grid energy (kWh) we may deliver in `hours` without the SOC going
    // below max(minSoc, floorSoc). floorSoc lets the scheduler keep a reserve.
    double maxDischargeGridKWh(const Charger& charger, double floorSoc, double hours = 1.0) const;

    // Applies grid energy to the battery: positive = charge, negative = discharge.
    // Returns the change in battery energy (kWh), after efficiency losses.
    double applyGridEnergy(double gridKWh, const Charger& charger);

private:
    VehicleSpec spec_;
    double soc_;
};

}  // namespace v2g
