#pragma once

#include <string>

#include "v2g/Charger.h"
#include "v2g/PriceSeries.h"
#include "v2g/Schedule.h"
#include "v2g/Session.h"
#include "v2g/Vehicle.h"

namespace v2g {

// Abstract base class: every scheduling strategy turns one session into an
// hour-by-hour schedule. New strategies (e.g. an optimiser) only need to
// implement these two functions; the rest of the program does not change.
class Scheduler {
public:
    virtual ~Scheduler() = default;

    virtual std::string name() const = 0;

    virtual SessionResult schedule(const Session& session, const VehicleSpec& spec,
                                   const Charger& charger, const PriceSeries& prices) const = 0;

protected:
    // Shared helpers for subclasses (protected: only derived classes can call them).

    // Copies the session details into an empty result.
    static SessionResult startResult(const Session& session);

    // Applies gridKWh (+ charge, - discharge) to the vehicle for one hour and
    // records the step: action, SOC before/after, cash flow and degradation cost.
    static ScheduleStep executeHour(int hour, const PriceSeries& prices, const Charger& charger,
                                    double gridKWh, Vehicle& vehicle);

    // Fills finalSoc and requirementMet once all hours are done.
    static void finishResult(SessionResult& result, const Vehicle& vehicle);
};

}  // namespace v2g
