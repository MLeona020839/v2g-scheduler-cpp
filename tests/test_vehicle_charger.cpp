#include <gtest/gtest.h>

#include <stdexcept>

#include "v2g/Charger.h"
#include "v2g/Vehicle.h"

namespace {

v2g::VehicleSpec spec60() {
    v2g::VehicleSpec spec;
    spec.capacityKWh = 60.0;
    spec.minSoc = 0.2;
    spec.maxSoc = 0.9;
    return spec;
}

// A made-up charger with round numbers, so expected values are easy to check by hand.
const v2g::Charger kCharger("test 10 kW", 10.0, 0.8, 0.8);

}  // namespace

TEST(Charger, RejectsZeroPower) {
    EXPECT_THROW(v2g::Charger("bad", 0.0, 0.9, 0.9), std::invalid_argument);
}

TEST(Charger, RejectsEfficiencyAboveOne) {
    EXPECT_THROW(v2g::Charger("bad", 7.0, 1.2, 0.9), std::invalid_argument);
}

TEST(Charger, PresetsHaveExpectedPower) {
    EXPECT_DOUBLE_EQ(v2g::Charger::ac7kW().maxPowerKw(), 7.0);
    EXPECT_DOUBLE_EQ(v2g::Charger::dc11kW().maxPowerKw(), 11.0);
    EXPECT_DOUBLE_EQ(v2g::Charger::dc20kW().maxPowerKw(), 20.0);
}

TEST(VehicleSpec, RejectsMinAboveMax) {
    auto spec = spec60();
    spec.minSoc = 0.95;
    EXPECT_THROW(spec.validate(), std::invalid_argument);
}

TEST(Vehicle, ChargingLosesEnergyToEfficiency) {
    v2g::Vehicle car(spec60(), 0.5);
    const double gained = car.applyGridEnergy(10.0, kCharger);  // 10 kWh from grid
    EXPECT_DOUBLE_EQ(gained, 8.0);                           // only 8 kWh reach the battery
    EXPECT_NEAR(car.soc(), 0.5 + 8.0 / 60.0, 1e-12);
}

TEST(Vehicle, DischargingCostsMoreBatteryEnergyThanDelivered) {
    v2g::Vehicle car(spec60(), 0.5);
    const double change = car.applyGridEnergy(-8.0, kCharger);  // deliver 8 kWh to grid
    EXPECT_DOUBLE_EQ(change, -10.0);                          // battery loses 10 kWh
}

TEST(Vehicle, MaxChargeIsLimitedByChargerPower) {
    v2g::Vehicle car(spec60(), 0.2);  // lots of room
    EXPECT_DOUBLE_EQ(car.maxChargeGridKWh(kCharger), 10.0);
}

TEST(Vehicle, MaxChargeIsLimitedByMaxSoc) {
    v2g::Vehicle car(spec60(), 0.85);  // 0.05 * 60 = 3 kWh of room in the battery
    EXPECT_NEAR(car.maxChargeGridKWh(kCharger), 3.0 / 0.8, 1e-12);  // 3.75 kWh from grid
}

TEST(Vehicle, MaxDischargeIsLimitedByMinSocAfterLosses) {
    v2g::Vehicle car(spec60(), 0.25);  // 0.05 * 60 = 3 kWh above minimum
    const double grid = car.maxDischargeGridKWh(kCharger, 0.0);
    EXPECT_NEAR(grid, 3.0 * 0.8, 1e-12);  // grid only receives 2.4 kWh
    car.applyGridEnergy(-grid, kCharger);
    EXPECT_NEAR(car.soc(), 0.2, 1e-12);  // lands exactly on the minimum
}

TEST(Vehicle, MaxDischargeRespectsReserveFloor) {
    v2g::Vehicle car(spec60(), 0.5);
    // Keep at least 45 %: only 0.05 * 60 = 3 kWh may leave the battery.
    EXPECT_NEAR(car.maxDischargeGridKWh(kCharger, 0.45), 2.4, 1e-12);
}

TEST(Vehicle, NothingToDischargeWhenBelowMinimum) {
    v2g::Vehicle car(spec60(), 0.1);
    EXPECT_DOUBLE_EQ(car.maxDischargeGridKWh(kCharger, 0.0), 0.0);
}

TEST(Vehicle, MaxChargeStopsAtCeilingSoc) {
    v2g::Vehicle car(spec60(), 0.5);
    // Stop at 55 %: 0.05 * 60 = 3 kWh into the battery = 3.75 kWh from the grid.
    EXPECT_NEAR(car.maxChargeGridKWh(kCharger, 0.55), 3.75, 1e-12);
}
