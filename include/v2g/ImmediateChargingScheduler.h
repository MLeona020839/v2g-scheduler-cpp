#pragma once

#include "v2g/Scheduler.h"

namespace v2g {

// Baseline without V2G ("plug in and charge"): charge at full power from
// arrival until the required SOC is reached, never discharge.
// Used to measure how much value V2G adds on top of normal charging.
class ImmediateChargingScheduler : public Scheduler {
public:
    std::string name() const override { return "immediate charging"; }

    SessionResult schedule(const Session& session, const VehicleSpec& spec,
                           const Charger& charger, const PriceSeries& prices) const override;
};

}  // namespace v2g
