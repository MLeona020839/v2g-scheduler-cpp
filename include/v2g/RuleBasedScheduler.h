#pragma once

#include "v2g/Scheduler.h"

namespace v2g {

// Simple, explainable V2G rules:
//  1. Mandatory charging: reach the required SOC using the cheapest plugged-in hours.
//  2. Arbitrage: pair the cheapest remaining hour with the most expensive one;
//     charge in the cheap hour and discharge in the expensive hour, but only if
//     the price spread covers efficiency losses and battery degradation.
//  3. Checked every hour while executing the plan:
//     a. if the remaining hours can no longer reach the required SOC, charge now;
//     b. only charge up to what will be used: the departure target plus what the
//        later planned discharge hours can sell;
//     c. when discharging, keep the energy needed for departure and for any
//        better-paid discharge hour that comes before the next charge hour;
//     d. never pass the min/max SOC or the charger power (Vehicle limits).
//  Hours without a price are left idle.
class RuleBasedScheduler : public Scheduler {
public:
    std::string name() const override { return "rule-based V2G"; }

    SessionResult schedule(const Session& session, const VehicleSpec& spec,
                           const Charger& charger, const PriceSeries& prices) const override;

    // True when buying at buyPrice and later selling at sellPrice earns more than
    // the degradation cost, per kWh stored in the battery:
    //   sellPrice * dischargeEff - buyPrice / chargeEff > degradationCost
    static bool spreadCoversDegradation(double buyPrice, double sellPrice, const VehicleSpec& spec,
                                        const Charger& charger);
};

}  // namespace v2g
