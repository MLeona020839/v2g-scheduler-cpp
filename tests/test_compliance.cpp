// Compliance suite: one TEST_P per scheduling rule.
// Every rule is checked for every scenario AND every scheduler implementation,
// so a new strategy automatically has to pass the same rules.
//
// The checks are written from the rules, not from the code: the expected
// values are computed here independently (a "test oracle"), so a bug in the
// scheduler cannot hide by also being in the test.

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <string>
#include <tuple>

#include "Scenarios.h"

namespace {

constexpr double kEps = 1e-9;

using Param = std::tuple<testdata::Scenario, std::string>;  // scenario, scheduler kind

class ComplianceTest : public ::testing::TestWithParam<Param> {
protected:
    void SetUp() override {
        scenario_ = std::get<0>(GetParam());
        const auto scheduler = testdata::makeScheduler(std::get<1>(GetParam()));
        result_ = scheduler->schedule(scenario_.session, scenario_.spec, scenario_.charger,
                                      scenario_.prices);
    }

    const v2g::Session& session() const { return scenario_.session; }
    const v2g::VehicleSpec& spec() const { return scenario_.spec; }
    const v2g::Charger& charger() const { return scenario_.charger; }

    testdata::Scenario scenario_{"", {}, {}, {}, v2g::Charger::ac7kW()};
    v2g::SessionResult result_;
};

// Rule 1: the scheduler never pushes the SOC outside [minSoc, maxSoc].
// (A car that arrives outside the band may only move back towards it.)
TEST_P(ComplianceTest, SocNeverLeavesAllowedRange) {
    for (const auto& step : result_.steps) {
        SCOPED_TRACE("hour " + std::to_string(step.hour));
        EXPECT_GE(step.socEnd, std::min(spec().minSoc, step.socStart) - kEps);
        EXPECT_LE(step.socEnd, std::max(spec().maxSoc, step.socStart) + kEps);
    }
}

// Rule 2: grid power never exceeds the charger rating, in either direction.
TEST_P(ComplianceTest, PowerNeverExceedsChargerLimit) {
    for (const auto& step : result_.steps) {
        EXPECT_LE(std::abs(step.gridPowerKw), charger().maxPowerKw() + kEps)
            << "hour " << step.hour;
    }
}

// Rule 3: the required SOC is reached by departure whenever that is physically
// possible, and the result is honestly flagged when it is not.
TEST_P(ComplianceTest, RequiredSocReachedWhenFeasible) {
    int usableHours = 0;
    for (int h = session().arrivalHour; h < session().departureHour; ++h) {
        if (scenario_.prices.has(h)) ++usableHours;
    }
    const double bestPossibleSoc =
        session().arrivalSoc +
        usableHours * charger().maxPowerKw() * charger().chargeEfficiency() / spec().capacityKWh;
    const bool feasible = session().requiredSoc <= spec().maxSoc + kEps &&
                          (session().arrivalSoc >= session().requiredSoc ||
                           bestPossibleSoc >= session().requiredSoc - kEps);

    if (feasible) {
        EXPECT_TRUE(result_.requirementMet);
        EXPECT_GE(result_.finalSoc, session().requiredSoc - kEps);
    } else {
        EXPECT_FALSE(result_.requirementMet);
    }
}

// Rule 4: nothing happens while the car is not plugged in, and hours without a
// price stay idle. Plugged in = [arrivalHour, departureHour).
TEST_P(ComplianceTest, NoActionWhileNotPluggedIn) {
    ASSERT_EQ(static_cast<int>(result_.steps.size()), session().durationHours());
    for (std::size_t i = 0; i < result_.steps.size(); ++i) {
        const auto& step = result_.steps[i];
        EXPECT_EQ(step.hour, session().arrivalHour + static_cast<int>(i));
        EXPECT_GE(step.hour, session().arrivalHour);
        EXPECT_LT(step.hour, session().departureHour);
        if (!scenario_.prices.has(step.hour)) {
            EXPECT_EQ(step.action, v2g::Action::Idle) << "hour " << step.hour;
            EXPECT_DOUBLE_EQ(step.gridPowerKw, 0.0);
        }
    }
}

// Rule 5: a discharge only happens if, compared with the cheapest hour of the
// session, the spread pays for round-trip losses and battery degradation.
TEST_P(ComplianceTest, NoDischargeWithoutProfitableSpread) {
    double cheapest = 1e9;
    for (int h = session().arrivalHour; h < session().departureHour; ++h) {
        if (scenario_.prices.has(h)) cheapest = std::min(cheapest, scenario_.prices.priceAt(h));
    }
    for (const auto& step : result_.steps) {
        if (step.action != v2g::Action::Discharge) continue;
        const double marginPerBatteryKWh = step.priceEurPerKWh * charger().dischargeEfficiency() -
                                           cheapest / charger().chargeEfficiency();
        EXPECT_GT(marginPerBatteryKWh, spec().degradationCostEurPerKWh) << "hour " << step.hour;
    }
}

// Rule 6: energy balance. The SOC change must match grid energy after
// efficiency losses, hour by hour and over the whole session; money must match too.
TEST_P(ComplianceTest, EnergyBalanceIncludesEfficiencyLosses) {
    double totalBatteryChange = 0.0;
    for (const auto& step : result_.steps) {
        const double batteryChange = (step.socEnd - step.socStart) * spec().capacityKWh;
        const double expected = step.gridPowerKw >= 0.0
                                    ? step.gridPowerKw * charger().chargeEfficiency()
                                    : step.gridPowerKw / charger().dischargeEfficiency();
        EXPECT_NEAR(batteryChange, expected, 1e-6) << "hour " << step.hour;
        EXPECT_NEAR(step.cashFlowEur, -step.gridPowerKw * step.priceEurPerKWh, 1e-9);
        totalBatteryChange += batteryChange;
    }
    EXPECT_NEAR((result_.finalSoc - session().arrivalSoc) * spec().capacityKWh,
                totalBatteryChange, 1e-6);
}

std::string paramName(const ::testing::TestParamInfo<Param>& info) {
    return std::get<0>(info.param).name + "_" + std::get<1>(info.param);
}

INSTANTIATE_TEST_SUITE_P(AllScenarios, ComplianceTest,
                         ::testing::Combine(::testing::ValuesIn(testdata::allScenarios()),
                                            ::testing::Values("RuleBased", "ImmediateCharging")),
                         paramName);

}  // namespace
