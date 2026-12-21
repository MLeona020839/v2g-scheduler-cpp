#pragma once
// Shared test data: small, hand-made scenarios that cover normal days and edge cases.

#include <memory>
#include <ostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "v2g/Charger.h"
#include "v2g/ImmediateChargingScheduler.h"
#include "v2g/PriceSeries.h"
#include "v2g/RuleBasedScheduler.h"
#include "v2g/Session.h"
#include "v2g/Vehicle.h"

namespace testdata {

struct Scenario {
    std::string name;  // letters/digits/_ only: GoogleTest uses it in the test name
    v2g::Session session;
    v2g::PriceSeries prices;
    v2g::VehicleSpec spec;
    v2g::Charger charger;
};

// Prices for hours start, start+1, ... (one value per hour).
// Tells GoogleTest to print a scenario by its name (instead of raw bytes).
inline void PrintTo(const Scenario& scenario, std::ostream* os) { *os << scenario.name; }

inline v2g::PriceSeries pricesFrom(int startHour, const std::vector<double>& values) {
    v2g::PriceSeries prices;
    for (std::size_t i = 0; i < values.size(); ++i) {
        prices.add(startHour + static_cast<int>(i), values[i]);
    }
    return prices;
}

// A typical Dutch-looking day (EUR/kWh) for hours 0-23.
inline std::vector<double> duckCurveDay() {
    return {0.085, 0.080, 0.076, 0.074, 0.075, 0.082, 0.105, 0.150, 0.185, 0.160, 0.115, 0.075,
            0.040, 0.020, 0.030, 0.060, 0.110, 0.190, 0.265, 0.280, 0.230, 0.160, 0.120, 0.095};
}

inline v2g::VehicleSpec defaultSpec() {
    v2g::VehicleSpec spec;
    spec.capacityKWh = 60.0;
    spec.minSoc = 0.2;
    spec.maxSoc = 0.9;
    spec.degradationCostEurPerKWh = 0.05;
    return spec;
}

inline v2g::Session session(int arrival, int departure, double arrivalSoc, double requiredSoc) {
    return v2g::Session{"car", arrival, departure, arrivalSoc, requiredSoc};
}

inline std::vector<Scenario> allScenarios() {
    std::vector<double> twoDays = duckCurveDay();
    const auto day2 = duckCurveDay();
    twoDays.insert(twoDays.end(), day2.begin(), day2.end());

    // Hours 2, 3 and 5 have no price.
    v2g::PriceSeries withGaps;
    const std::vector<double> gapValues = {0.10, 0.09, 0.0, 0.0, 0.07, 0.0, 0.25, 0.30};
    for (int h = 0; h < 8; ++h) {
        if (h != 2 && h != 3 && h != 5) withGaps.add(h, gapValues[h]);
    }

    return {
        {"WorkplaceDay", session(9, 17, 0.4, 0.8), pricesFrom(0, duckCurveDay()), defaultSpec(),
         v2g::Charger::dc11kW()},
        {"PoolCarOvernight", session(18, 31, 0.5, 0.7), pricesFrom(0, twoDays), defaultSpec(),
         v2g::Charger::ac7kW()},
        {"ArrivesAlreadyFull", session(9, 21, 0.9, 0.6), pricesFrom(0, duckCurveDay()),
         defaultSpec(), v2g::Charger::dc20kW()},
        {"ArrivesBelowMinimum", session(9, 17, 0.1, 0.5), pricesFrom(0, duckCurveDay()),
         defaultSpec(), v2g::Charger::dc11kW()},
        {"VeryShortSession", session(12, 13, 0.5, 0.55), pricesFrom(0, duckCurveDay()),
         defaultSpec(), v2g::Charger::ac7kW()},
        {"ImpossibleRequest", session(9, 11, 0.2, 0.9), pricesFrom(0, duckCurveDay()),
         defaultSpec(), v2g::Charger::ac7kW()},
        {"MissingPriceHours", session(0, 8, 0.3, 0.6), withGaps, defaultSpec(),
         v2g::Charger::dc11kW()},
        {"NegativePrices", session(10, 16, 0.5, 0.6),
         pricesFrom(10, {0.05, -0.02, -0.05, 0.01, 0.25, 0.30}), defaultSpec(),
         v2g::Charger::dc11kW()},
        // Discharges right down to the minimum with lossy conversion.
        {"DeepDischargeLowEfficiency", session(0, 4, 0.3, 0.2),
         pricesFrom(0, {0.40, 0.40, 0.40, 0.02}), defaultSpec(),
         v2g::Charger("20 kW lossy", 20.0, 0.85, 0.85)},
        // The most expensive hour is exactly the departure hour (car already gone).
        {"PeakAtDepartureHour", session(10, 14, 0.5, 0.5),
         pricesFrom(10, {0.05, 0.10, 0.10, 0.12, 0.60}), defaultSpec(), v2g::Charger::dc11kW()},
        // Price spread (0.20 -> 0.24) is too small to pay for 0.05 EUR/kWh degradation.
        {"SpreadBelowDegradation", session(0, 6, 0.6, 0.5),
         pricesFrom(0, {0.20, 0.24, 0.20, 0.24, 0.20, 0.24}), defaultSpec(),
         v2g::Charger("11 kW efficient", 11.0, 0.95, 0.95)},
    };
}

inline std::unique_ptr<v2g::Scheduler> makeScheduler(const std::string& kind) {
    if (kind == "RuleBased") return std::make_unique<v2g::RuleBasedScheduler>();
    if (kind == "ImmediateCharging") return std::make_unique<v2g::ImmediateChargingScheduler>();
    throw std::invalid_argument("unknown scheduler " + kind);
}

}  // namespace testdata
