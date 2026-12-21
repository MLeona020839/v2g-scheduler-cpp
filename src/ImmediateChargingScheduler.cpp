#include "v2g/ImmediateChargingScheduler.h"

#include <algorithm>

namespace v2g {

SessionResult ImmediateChargingScheduler::schedule(const Session& session, const VehicleSpec& spec,
                                                   const Charger& charger,
                                                   const PriceSeries& prices) const {
    SessionResult result = startResult(session);
    Vehicle vehicle(spec, session.arrivalSoc);

    for (int hour = session.arrivalHour; hour < session.departureHour; ++hour) {
        double gridKWh = 0.0;
        if (prices.has(hour)) {
            // Only charge what is still missing, never more than the charger or battery allows.
            const double missingBatteryKWh =
                std::max(0.0, (session.requiredSoc - vehicle.soc()) * spec.capacityKWh);
            gridKWh = std::min(vehicle.maxChargeGridKWh(charger),
                               missingBatteryKWh / charger.chargeEfficiency());
        }
        result.steps.push_back(executeHour(hour, prices, charger, gridKWh, vehicle));
    }

    finishResult(result, vehicle);
    return result;
}

}  // namespace v2g
