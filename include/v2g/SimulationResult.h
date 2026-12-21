#pragma once

#include <map>
#include <ostream>
#include <string>
#include <vector>

#include "v2g/Schedule.h"

namespace v2g {

// All session results of one run, plus totals.
class SimulationResult {
public:
    explicit SimulationResult(std::string schedulerName) : schedulerName_(std::move(schedulerName)) {}

    void add(const SessionResult& session) { sessions_.push_back(session); }

    const std::string& schedulerName() const { return schedulerName_; }
    const std::vector<SessionResult>& sessions() const { return sessions_; }

    double totalNetEur() const;
    double totalDischargeRevenueEur() const;
    double totalChargingCostEur() const;
    double totalDegradationCostEur() const;
    double energyCycledKWh() const;   // grid energy delivered back to the grid (V2G)
    int sessionsMissingRequirement() const;

    // Net EUR per vehicle id, summed over all its sessions.
    std::map<std::string, double> netEurPerVehicle() const;

    // One row per plugged-in hour.
    void writeScheduleCsv(std::ostream& out) const;
    // Human-readable totals.
    void writeSummary(std::ostream& out) const;

private:
    std::string schedulerName_;
    std::vector<SessionResult> sessions_;
};

}  // namespace v2g
