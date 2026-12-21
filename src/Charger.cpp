#include "v2g/Charger.h"

#include <stdexcept>
#include <utility>

namespace v2g {

namespace {
void requireEfficiency(double value, const char* what) {
    if (value <= 0.0 || value > 1.0) {
        throw std::invalid_argument(std::string(what) + " must be in (0, 1]");
    }
}
}  // namespace

Charger::Charger(std::string name, double maxPowerKw, double chargeEfficiency,
                 double dischargeEfficiency)
    : name_(std::move(name)),
      maxPowerKw_(maxPowerKw),
      chargeEfficiency_(chargeEfficiency),
      dischargeEfficiency_(dischargeEfficiency) {
    if (maxPowerKw_ <= 0.0) {
        throw std::invalid_argument("charger power must be positive");
    }
    requireEfficiency(chargeEfficiency_, "charge efficiency");
    requireEfficiency(dischargeEfficiency_, "discharge efficiency");
}

Charger Charger::ac7kW(double efficiency) { return Charger("AC 7 kW", 7.0, efficiency, efficiency); }
Charger Charger::dc11kW(double efficiency) { return Charger("DC 11 kW", 11.0, efficiency, efficiency); }
Charger Charger::dc20kW(double efficiency) { return Charger("DC 20 kW", 20.0, efficiency, efficiency); }

double Charger::maxBatteryGainKWh(double hours) const {
    return maxPowerKw_ * hours * chargeEfficiency_;
}

}  // namespace v2g
