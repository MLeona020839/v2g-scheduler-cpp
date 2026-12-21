#include "v2g/RuleBasedScheduler.h"

#include <algorithm>
#include <map>
#include <vector>

namespace v2g {

namespace {
constexpr double kTolerance = 1e-9;
}

bool RuleBasedScheduler::spreadCoversDegradation(double buyPrice, double sellPrice,
                                                 const VehicleSpec& spec, const Charger& charger) {
    // Per kWh stored in the battery:
    //   it cost buyPrice / chargeEff to put it in,
    //   it earns sellPrice * dischargeEff when it comes out,
    //   and it wears the battery by degradationCost.
    const double earned = sellPrice * charger.dischargeEfficiency();
    const double paid = buyPrice / charger.chargeEfficiency();
    return earned - paid > spec.degradationCostEurPerKWh;
}

SessionResult RuleBasedScheduler::schedule(const Session& session, const VehicleSpec& spec,
                                           const Charger& charger,
                                           const PriceSeries& prices) const {
    SessionResult result = startResult(session);
    Vehicle vehicle(spec, session.arrivalSoc);

    // ---- Which plugged-in hours can be used? (only hours with a known price) ----
    std::vector<int> usableHours;
    for (int hour = session.arrivalHour; hour < session.departureHour; ++hour) {
        if (prices.has(hour)) {
            usableHours.push_back(hour);
        }
    }

    // Same hours, cheapest first. stable_sort keeps earlier hours first on equal prices.
    std::vector<int> byPrice = usableHours;
    std::stable_sort(byPrice.begin(), byPrice.end(), [&prices](int a, int b) {
        return prices.priceAt(a) < prices.priceAt(b);
    });

    std::map<int, Action> plan;  // hours not in the map stay Idle
    const double batteryGainPerHour = charger.maxBatteryGainKWh(1.0);

    // ---- Rule 1: mandatory charging in the cheapest hours ----
    double neededKWh = std::max(0.0, (session.requiredSoc - session.arrivalSoc) * spec.capacityKWh);
    std::size_t cheap = 0;
    while (neededKWh > kTolerance && cheap < byPrice.size()) {
        plan[byPrice[cheap]] = Action::Charge;
        neededKWh -= batteryGainPerHour;
        ++cheap;
    }

    // ---- Rule 2: arbitrage pairs (cheapest remaining <-> most expensive remaining) ----
    std::size_t expensive = byPrice.size();  // one past the last element
    while (cheap + 1 < expensive) {
        const int buyHour = byPrice[cheap];
        const int sellHour = byPrice[expensive - 1];
        if (!spreadCoversDegradation(prices.priceAt(buyHour), prices.priceAt(sellHour), spec,
                                     charger)) {
            break;  // spreads only get smaller from here on
        }
        plan[buyHour] = Action::Charge;
        plan[sellHour] = Action::Discharge;
        ++cheap;
        --expensive;
    }

    // ---- Execute the plan hour by hour, with the safety rules ----
    for (int hour = session.arrivalHour; hour < session.departureHour; ++hour) {
        double gridKWh = 0.0;
        if (prices.has(hour)) {
            // How much could still be charged in the usable hours AFTER this one?
            const auto laterHours = static_cast<double>(
                usableHours.end() - std::upper_bound(usableHours.begin(), usableHours.end(), hour));
            const double laterGainKWh = laterHours * batteryGainPerHour;
            const double stillNeededKWh = (session.requiredSoc - vehicle.soc()) * spec.capacityKWh;

            Action action = plan.count(hour) ? plan[hour] : Action::Idle;
            // Rule 3a: running out of time -> charge now, whatever the plan says.
            if (stillNeededKWh > laterGainKWh + kTolerance) {
                action = Action::Charge;
            }

            if (action == Action::Charge) {
                gridKWh = vehicle.maxChargeGridKWh(charger);
            } else if (action == Action::Discharge) {
                // Rule 3b: keep enough energy that later hours can still reach the target.
                const double reserveSoc = session.requiredSoc - laterGainKWh / spec.capacityKWh;
                gridKWh = -vehicle.maxDischargeGridKWh(charger, reserveSoc);
            }
        }
        result.steps.push_back(executeHour(hour, prices, charger, gridKWh, vehicle));
    }

    finishResult(result, vehicle);
    return result;
}

}  // namespace v2g
