#pragma once

#include <string>

namespace v2g {

// A bidirectional charger. Power is measured on the grid side.
// Efficiencies describe the losses between grid and battery:
//   charging:    battery gains  gridKWh * chargeEfficiency
//   discharging: battery loses  gridKWh / dischargeEfficiency
class Charger {
public:
    // Throws std::invalid_argument if power <= 0 or an efficiency is not in (0, 1].
    Charger(std::string name, double maxPowerKw, double chargeEfficiency,
            double dischargeEfficiency);

    // Common chargers from the internship study.
    static Charger ac7kW(double efficiency = 0.92);
    static Charger dc11kW(double efficiency = 0.94);
    static Charger dc20kW(double efficiency = 0.94);

    const std::string& name() const { return name_; }
    double maxPowerKw() const { return maxPowerKw_; }
    double chargeEfficiency() const { return chargeEfficiency_; }
    double dischargeEfficiency() const { return dischargeEfficiency_; }

    // Most energy (kWh) the battery can gain in the given hours at full power.
    double maxBatteryGainKWh(double hours) const;

private:
    std::string name_;
    double maxPowerKw_;
    double chargeEfficiency_;
    double dischargeEfficiency_;
};

}  // namespace v2g
