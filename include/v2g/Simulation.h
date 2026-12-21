#pragma once

#include <vector>

#include "v2g/Charger.h"
#include "v2g/PriceSeries.h"
#include "v2g/Scheduler.h"
#include "v2g/Session.h"
#include "v2g/SimulationResult.h"
#include "v2g/Vehicle.h"

namespace v2g {

// Runs any Scheduler (passed by reference to the base class) over all sessions.
SimulationResult runSimulation(const Scheduler& scheduler, const std::vector<Session>& sessions,
                               const VehicleSpec& spec, const Charger& charger,
                               const PriceSeries& prices);

}  // namespace v2g
