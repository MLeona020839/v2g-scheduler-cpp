// Behaviour tests: specific, hand-checked expectations for the edge cases and
// for the rule-based strategy itself.

#include <gtest/gtest.h>

#include <algorithm>

#include "Scenarios.h"

namespace {

using testdata::Scenario;

Scenario find(const std::string& name) {
    for (const auto& s : testdata::allScenarios()) {
        if (s.name == name) return s;
    }
    throw std::invalid_argument("no scenario " + name);
}

v2g::SessionResult runRuleBased(const Scenario& s) {
    return v2g::RuleBasedScheduler().schedule(s.session, s.spec, s.charger, s.prices);
}

int count(const v2g::SessionResult& r, v2g::Action action) {
    return static_cast<int>(std::count_if(r.steps.begin(), r.steps.end(),
                                          [action](const auto& step) { return step.action == action; }));
}

}  // namespace

TEST(SpreadRule, StrictlyGreaterThanDegradationIsRequired) {
    const auto spec = testdata::defaultSpec();  // 0.05 EUR/kWh degradation
    const v2g::Charger lossless("ideal", 10.0, 1.0, 1.0);
    EXPECT_TRUE(v2g::RuleBasedScheduler::spreadCoversDegradation(0.10, 0.16, spec, lossless));
    EXPECT_FALSE(v2g::RuleBasedScheduler::spreadCoversDegradation(0.10, 0.15, spec, lossless));
}

TEST(SpreadRule, EfficiencyLossesShrinkTheSpread) {
    const auto spec = testdata::defaultSpec();
    const v2g::Charger lossy("lossy", 10.0, 0.8, 0.8);
    // 0.16 * 0.8 - 0.10 / 0.8 = 0.003, far below 0.05
    EXPECT_FALSE(v2g::RuleBasedScheduler::spreadCoversDegradation(0.10, 0.16, spec, lossy));
}

TEST(RuleBased, MandatoryChargingUsesTheCheapestHours) {
    // Workplace 9-17 needs 24 kWh -> 3 hours at 11 kW * 0.94.
    // Cheapest hours in that window: 13 (0.02), 14 (0.03), 12 (0.04).
    const auto result = runRuleBased(find("WorkplaceDay"));
    for (const auto& step : result.steps) {
        if (step.hour == 12 || step.hour == 13 || step.hour == 14) {
            EXPECT_EQ(step.action, v2g::Action::Charge) << "hour " << step.hour;
        }
    }
    EXPECT_TRUE(result.requirementMet);
}

TEST(RuleBased, DischargesInTheMostExpensiveHourWhenSpreadIsLarge) {
    const auto result = runRuleBased(find("WorkplaceDay"));
    // Hour 9 (0.16) is the most expensive plugged-in hour.
    EXPECT_EQ(result.steps.front().hour, 9);
    EXPECT_EQ(result.steps.front().action, v2g::Action::Discharge);
    EXPECT_GT(result.dischargeRevenueEur(), 0.0);
}

TEST(EdgeCase, ArrivesAlreadyFullNeverChargesAboveMaximum) {
    const auto s = find("ArrivesAlreadyFull");
    const auto result = runRuleBased(s);
    for (const auto& step : result.steps) {
        EXPECT_LE(step.socEnd, s.spec.maxSoc + 1e-9);
    }
    // The car starts full and the evening is expensive, so it sells energy.
    EXPECT_GT(count(result, v2g::Action::Discharge), 0);
    EXPECT_TRUE(result.requirementMet);
}

TEST(EdgeCase, VeryShortSessionChargesInItsOnlyHour) {
    const auto result = runRuleBased(find("VeryShortSession"));
    ASSERT_EQ(result.steps.size(), 1u);
    EXPECT_EQ(result.steps[0].action, v2g::Action::Charge);
    EXPECT_TRUE(result.requirementMet);
}

TEST(EdgeCase, ImpossibleRequestIsFlaggedChargesEveryHourAndNeverDischarges) {
    const auto result = runRuleBased(find("ImpossibleRequest"));
    EXPECT_FALSE(result.requirementMet);
    EXPECT_EQ(count(result, v2g::Action::Charge), 2);
    EXPECT_EQ(count(result, v2g::Action::Discharge), 0);
}

TEST(EdgeCase, RequiredSocAboveMaxSocCanNeverBeMet) {
    auto s = find("WorkplaceDay");
    s.session.requiredSoc = 0.95;  // max is 0.9
    const auto result = runRuleBased(s);
    EXPECT_FALSE(result.requirementMet);
    EXPECT_LE(result.finalSoc, s.spec.maxSoc + 1e-9);
}

TEST(EdgeCase, MissingPriceHoursAreLeftIdleAndTheTargetIsStillMet) {
    const auto result = runRuleBased(find("MissingPriceHours"));
    for (const auto& step : result.steps) {
        if (step.hour == 2 || step.hour == 3 || step.hour == 5) {
            EXPECT_EQ(step.action, v2g::Action::Idle);
            EXPECT_FALSE(step.hasPrice);
        }
    }
    EXPECT_TRUE(result.requirementMet);
}

TEST(EdgeCase, SmallSpreadMeansNoDischargeAtAll) {
    const auto result = runRuleBased(find("SpreadBelowDegradation"));
    EXPECT_EQ(count(result, v2g::Action::Discharge), 0);
}

TEST(EdgeCase, NegativePriceHoursAreUsedForCharging) {
    const auto result = runRuleBased(find("NegativePrices"));
    // Hour 12 (-0.05) is the cheapest: charging there earns money.
    EXPECT_EQ(result.steps[2].hour, 12);
    EXPECT_EQ(result.steps[2].action, v2g::Action::Charge);
    EXPECT_GT(result.steps[2].cashFlowEur, 0.0);
}

TEST(Baseline, ChargesFromArrivalAndNeverDischarges) {
    const auto s = find("WorkplaceDay");
    const auto result =
        v2g::ImmediateChargingScheduler().schedule(s.session, s.spec, s.charger, s.prices);
    EXPECT_EQ(result.steps.front().action, v2g::Action::Charge);
    EXPECT_EQ(count(result, v2g::Action::Discharge), 0);
    EXPECT_NEAR(result.finalSoc, s.session.requiredSoc, 1e-9);  // stops exactly at the target
}

TEST(RuleBased, DoesNotBuyEnergyItCannotUse) {
    // After the morning discharge there is nothing left to sell, so charging
    // stops exactly at the required SOC instead of filling up to maxSoc.
    const auto s = find("WorkplaceDay");
    const auto result = runRuleBased(s);
    EXPECT_NEAR(result.finalSoc, s.session.requiredSoc, 1e-9);
}

TEST(RuleBased, SavesEnergyForABetterPaidHourLater) {
    // Only 6 kWh above the minimum. Hour 0 pays 0.25, hour 1 pays 0.30, and
    // the car cannot recharge until hour 2. The energy should go to hour 1.
    testdata::Scenario s{"SaveForLater", testdata::session(0, 4, 0.3, 0.3),
                         testdata::pricesFrom(0, {0.25, 0.30, 0.02, 0.03}),
                         testdata::defaultSpec(), v2g::Charger::dc20kW()};
    const auto result = runRuleBased(s);
    EXPECT_EQ(result.steps[0].action, v2g::Action::Idle);
    EXPECT_EQ(result.steps[1].action, v2g::Action::Discharge);
    EXPECT_TRUE(result.requirementMet);
}
