#pragma once

#include <string>
#include <vector>

namespace v2g {

enum class Action { Idle, Charge, Discharge };

std::string toString(Action action);

// What happened in one plugged-in hour.
struct ScheduleStep {
    int hour = 0;
    Action action = Action::Idle;
    bool hasPrice = false;
    double priceEurPerKWh = 0.0;   // 0 when the price is missing
    double gridPowerKw = 0.0;      // + charging, - discharging (grid side, 1-hour steps)
    double socStart = 0.0;
    double socEnd = 0.0;
    double cashFlowEur = 0.0;      // + money received, - money paid
    double degradationCostEur = 0.0;
};

// The full schedule and outcome for one plug-in session.
struct SessionResult {
    std::string vehicleId;
    int arrivalHour = 0;
    int departureHour = 0;
    double arrivalSoc = 0.0;
    double requiredSoc = 0.0;
    double finalSoc = 0.0;
    bool requirementMet = false;
    std::vector<ScheduleStep> steps;

    double chargingCostEur() const;        // money paid for charging (positive number)
    double dischargeRevenueEur() const;    // money received for discharging
    double degradationCostEur() const;
    double netEur() const;                 // revenue - charging cost - degradation
    double gridChargedKWh() const;
    double gridDischargedKWh() const;
};

}  // namespace v2g
