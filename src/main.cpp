// Command-line entry point.
//
//   v2g_sim run --prices P.csv --sessions S.csv [options] [--out schedule.csv]
//   v2g_sim compare --prices P.csv --workplace W.csv --pool C.csv [options]
//
// Options (defaults in brackets):
//   --charger-kw 7|11|20 [11]   --capacity kWh [60]
//   --min-soc [0.2]  --max-soc [0.9]  --efficiency [0.92]  --degradation EUR/kWh [0.05]

#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

#include "v2g/Charger.h"
#include "v2g/CsvLoader.h"
#include "v2g/ImmediateChargingScheduler.h"
#include "v2g/RuleBasedScheduler.h"
#include "v2g/Simulation.h"

namespace {

using Options = std::map<std::string, std::string>;

// Turns "--key value" pairs into a map.
Options parseOptions(int argc, char* argv[]) {
    Options options;
    for (int i = 2; i < argc; i += 2) {
        const std::string key = argv[i];
        if (key.rfind("--", 0) != 0 || i + 1 >= argc) {
            throw std::invalid_argument("expected '--name value', got '" + key + "'");
        }
        options[key.substr(2)] = argv[i + 1];
    }
    return options;
}

std::string required(const Options& options, const std::string& key) {
    const auto it = options.find(key);
    if (it == options.end()) {
        throw std::invalid_argument("missing --" + key);
    }
    return it->second;
}

double number(const Options& options, const std::string& key, double fallback) {
    const auto it = options.find(key);
    return it == options.end() ? fallback : std::stod(it->second);
}

v2g::VehicleSpec vehicleSpecFrom(const Options& options) {
    v2g::VehicleSpec spec;
    spec.capacityKWh = number(options, "capacity", 60.0);
    spec.minSoc = number(options, "min-soc", 0.2);
    spec.maxSoc = number(options, "max-soc", 0.9);
    spec.degradationCostEurPerKWh = number(options, "degradation", 0.05);
    spec.validate();
    return spec;
}

v2g::Charger chargerFrom(const Options& options, double powerKw) {
    const double efficiency = number(options, "efficiency", 0.92);
    return v2g::Charger(std::to_string(static_cast<int>(powerKw)) + " kW", powerKw, efficiency,
                        efficiency);
}

int runCommand(const Options& options) {
    const auto prices = v2g::loadPrices(required(options, "prices"));
    const auto sessions = v2g::loadSessions(required(options, "sessions"));
    const auto spec = vehicleSpecFrom(options);
    const auto charger = chargerFrom(options, number(options, "charger-kw", 11.0));

    const v2g::RuleBasedScheduler scheduler;
    const auto result = v2g::runSimulation(scheduler, sessions, spec, charger, prices);
    result.writeSummary(std::cout);

    const std::string outPath = options.count("out") ? options.at("out") : "schedule.csv";
    std::ofstream out(outPath);
    if (!out) {
        throw std::runtime_error("cannot write " + outPath);
    }
    result.writeScheduleCsv(out);
    std::cout << "Hourly schedule written to " << outPath << '\n';
    return 0;
}

// V2G value = what V2G earns or saves compared with plain "charge on arrival".
int compareCommand(const Options& options) {
    const auto prices = v2g::loadPrices(required(options, "prices"));
    const auto spec = vehicleSpecFrom(options);
    const std::vector<std::pair<std::string, std::string>> scenarios = {
        {"workplace car", required(options, "workplace")},
        {"pool car", required(options, "pool")},
    };

    const v2g::RuleBasedScheduler v2gScheduler;
    const v2g::ImmediateChargingScheduler baseline;

    std::cout << std::fixed << std::setprecision(2);
    std::cout << "Scenario        Charger  Plugged h/veh  Baseline EUR  V2G EUR  V2G value EUR/veh"
                 "  To grid kWh/veh  SOC missed\n";
    for (const auto& [label, path] : scenarios) {
        const auto sessions = v2g::loadSessions(path);
        std::map<std::string, int> pluggedHours;
        for (const auto& s : sessions) pluggedHours[s.vehicleId] += s.durationHours();
        const double vehicles = static_cast<double>(pluggedHours.size());
        double totalPlugged = 0.0;
        for (const auto& entry : pluggedHours) totalPlugged += entry.second;

        for (const double powerKw : {7.0, 11.0, 20.0}) {
            const auto charger = chargerFrom(options, powerKw);
            const auto base = v2g::runSimulation(baseline, sessions, spec, charger, prices);
            const auto smart = v2g::runSimulation(v2gScheduler, sessions, spec, charger, prices);
            std::cout << std::left << std::setw(16) << label << std::setw(9) << charger.name()
                      << std::right << std::setw(13) << totalPlugged / vehicles << std::setw(14)
                      << base.totalNetEur() << std::setw(9) << smart.totalNetEur() << std::setw(19)
                      << (smart.totalNetEur() - base.totalNetEur()) / vehicles << std::setw(17)
                      << smart.energyCycledKWh() / vehicles << std::setw(12)
                      << smart.sessionsMissingRequirement() << '\n';
        }
    }
    return 0;
}

void printUsage() {
    std::cerr << "usage:\n"
                 "  v2g_sim run --prices P.csv --sessions S.csv [--charger-kw 11] [--out file]\n"
                 "  v2g_sim compare --prices P.csv --workplace W.csv --pool C.csv\n"
                 "options: --capacity 60 --min-soc 0.2 --max-soc 0.9 --efficiency 0.92 "
                 "--degradation 0.05\n";
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc < 2) {
        printUsage();
        return 1;
    }
    try {
        const std::string command = argv[1];
        const Options options = parseOptions(argc, argv);
        if (command == "run") return runCommand(options);
        if (command == "compare") return compareCommand(options);
        printUsage();
        return 1;
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << '\n';
        return 1;
    }
}
