#include "v2g/ImmediateChargingScheduler.h"

namespace v2g {

SessionResult ImmediateChargingScheduler::schedule(const Session& session, const VehicleSpec& spec,
                                                   const Charger& charger,
                                                   const PriceSeries& prices) const {
    SessionResult result = startResult(session);
    Vehicle vehicle(spec, session.arrivalSoc);

    for (int hour = session.arrivalHour; hour < session.departureHour; ++hour) {
        double gridKWh = 0.0;
        if (prices.has(hour)) {
            // Full power, but stop at the required SOC (and never above maxSoc).
            gridKWh = vehicle.maxChargeGridKWh(charger, session.requiredSoc);
        }
        result.steps.push_back(executeHour(hour, prices, charger, gridKWh, vehicle));
    }

    finishResult(result, vehicle);
    return result;
}

}  // namespace v2g
