#include "v2g/Scheduler.h"

namespace v2g {

namespace {
constexpr double kTolerance = 1e-9;
}

SessionResult Scheduler::startResult(const Session& session) {
    SessionResult result;
    result.vehicleId = session.vehicleId;
    result.arrivalHour = session.arrivalHour;
    result.departureHour = session.departureHour;
    result.arrivalSoc = session.arrivalSoc;
    result.requiredSoc = session.requiredSoc;
    result.finalSoc = session.arrivalSoc;
    return result;
}

ScheduleStep Scheduler::executeHour(int hour, const PriceSeries& prices, const Charger& charger,
                                    double gridKWh, Vehicle& vehicle) {
    ScheduleStep step;
    step.hour = hour;
    step.hasPrice = prices.has(hour);
    step.priceEurPerKWh = step.hasPrice ? prices.priceAt(hour) : 0.0;
    step.socStart = vehicle.soc();

    if (gridKWh > kTolerance) {
        step.action = Action::Charge;
    } else if (gridKWh < -kTolerance) {
        step.action = Action::Discharge;
    } else {
        gridKWh = 0.0;  // treat tiny rounding leftovers as "do nothing"
    }

    const double batteryDeltaKWh = vehicle.applyGridEnergy(gridKWh, charger);
    step.gridPowerKw = gridKWh;  // one-hour step, so kWh == kW
    step.socEnd = vehicle.soc();
    // Paying for charging is negative cash flow, selling energy is positive.
    step.cashFlowEur = gridKWh == 0.0 ? 0.0 : -gridKWh * step.priceEurPerKWh;
    if (batteryDeltaKWh < 0.0) {
        step.degradationCostEur = -batteryDeltaKWh * vehicle.spec().degradationCostEurPerKWh;
    }
    return step;
}

void Scheduler::finishResult(SessionResult& result, const Vehicle& vehicle) {
    result.finalSoc = vehicle.soc();
    result.requirementMet = vehicle.soc() >= result.requiredSoc - kTolerance;
}

}  // namespace v2g
