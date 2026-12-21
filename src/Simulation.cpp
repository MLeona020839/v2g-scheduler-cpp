#include "v2g/Simulation.h"

namespace v2g {

SimulationResult runSimulation(const Scheduler& scheduler, const std::vector<Session>& sessions,
                               const VehicleSpec& spec, const Charger& charger,
                               const PriceSeries& prices) {
    SimulationResult result(scheduler.name());
    for (const auto& session : sessions) {
        // Virtual call: runs RuleBasedScheduler::schedule or ImmediateChargingScheduler::schedule
        // depending on the real type of `scheduler`.
        result.add(scheduler.schedule(session, spec, charger, prices));
    }
    return result;
}

}  // namespace v2g
