#include "v2g/Schedule.h"

namespace v2g {

std::string toString(Action action) {
    switch (action) {
        case Action::Charge:
            return "charge";
        case Action::Discharge:
            return "discharge";
        case Action::Idle:
            break;
    }
    return "idle";
}

double SessionResult::chargingCostEur() const {
    double total = 0.0;
    for (const auto& step : steps) {
        if (step.action == Action::Charge) {
            total -= step.cashFlowEur;  // cash flow is negative when we pay
        }
    }
    return total;
}

double SessionResult::dischargeRevenueEur() const {
    double total = 0.0;
    for (const auto& step : steps) {
        if (step.action == Action::Discharge) {
            total += step.cashFlowEur;
        }
    }
    return total;
}

double SessionResult::degradationCostEur() const {
    double total = 0.0;
    for (const auto& step : steps) {
        total += step.degradationCostEur;
    }
    return total;
}

double SessionResult::netEur() const {
    return dischargeRevenueEur() - chargingCostEur() - degradationCostEur();
}

double SessionResult::gridChargedKWh() const {
    double total = 0.0;
    for (const auto& step : steps) {
        if (step.gridPowerKw > 0.0) {
            total += step.gridPowerKw;  // 1-hour steps: kW == kWh
        }
    }
    return total;
}

double SessionResult::gridDischargedKWh() const {
    double total = 0.0;
    for (const auto& step : steps) {
        if (step.gridPowerKw < 0.0) {
            total -= step.gridPowerKw;
        }
    }
    return total;
}

}  // namespace v2g
