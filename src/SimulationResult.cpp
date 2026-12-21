#include "v2g/SimulationResult.h"

#include <iomanip>

namespace v2g {

double SimulationResult::totalNetEur() const {
    double total = 0.0;
    for (const auto& s : sessions_) total += s.netEur();
    return total;
}

double SimulationResult::totalDischargeRevenueEur() const {
    double total = 0.0;
    for (const auto& s : sessions_) total += s.dischargeRevenueEur();
    return total;
}

double SimulationResult::totalChargingCostEur() const {
    double total = 0.0;
    for (const auto& s : sessions_) total += s.chargingCostEur();
    return total;
}

double SimulationResult::totalDegradationCostEur() const {
    double total = 0.0;
    for (const auto& s : sessions_) total += s.degradationCostEur();
    return total;
}

double SimulationResult::energyCycledKWh() const {
    double total = 0.0;
    for (const auto& s : sessions_) total += s.gridDischargedKWh();
    return total;
}

int SimulationResult::sessionsMissingRequirement() const {
    int count = 0;
    for (const auto& s : sessions_) {
        if (!s.requirementMet) ++count;
    }
    return count;
}

std::map<std::string, double> SimulationResult::netEurPerVehicle() const {
    std::map<std::string, double> perVehicle;
    for (const auto& s : sessions_) {
        perVehicle[s.vehicleId] += s.netEur();  // operator[] starts missing keys at 0.0
    }
    return perVehicle;
}

void SimulationResult::writeScheduleCsv(std::ostream& out) const {
    out << "vehicle_id,hour,day,hour_of_day,action,grid_power_kw,price_eur_per_kwh,"
           "soc_start,soc_end,cash_flow_eur,degradation_cost_eur\n";
    out << std::fixed << std::setprecision(4);
    for (const auto& session : sessions_) {
        for (const auto& step : session.steps) {
            out << session.vehicleId << ',' << step.hour << ',' << step.hour / 24 << ','
                << step.hour % 24 << ',' << toString(step.action) << ',' << step.gridPowerKw << ',';
            if (step.hasPrice) {
                out << step.priceEurPerKWh;  // leave empty when the price is missing
            }
            out << ',' << step.socStart << ',' << step.socEnd << ',' << step.cashFlowEur << ','
                << step.degradationCostEur << '\n';
        }
    }
}

void SimulationResult::writeSummary(std::ostream& out) const {
    out << std::fixed << std::setprecision(2);
    out << "Scheduler:              " << schedulerName_ << '\n'
        << "Sessions:               " << sessions_.size() << '\n'
        << "Charging cost:          EUR " << totalChargingCostEur() << '\n'
        << "Discharge revenue:      EUR " << totalDischargeRevenueEur() << '\n'
        << "Degradation cost:       EUR " << totalDegradationCostEur() << '\n'
        << "Net (revenue - costs):  EUR " << totalNetEur() << '\n'
        << "Energy sent to grid:    " << energyCycledKWh() << " kWh\n"
        << "Sessions missing SOC:   " << sessionsMissingRequirement() << '\n'
        << "Net per vehicle:\n";
    for (const auto& [vehicleId, net] : netEurPerVehicle()) {
        out << "  " << vehicleId << ": EUR " << net << '\n';
    }
}

}  // namespace v2g
