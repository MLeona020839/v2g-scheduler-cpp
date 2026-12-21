#include <gtest/gtest.h>

#include "v2g/Units.h"

// Smoke test: proves the build, the library and GoogleTest are wired up.
TEST(Units, SevenKwForOneHourIsSevenKwh) {
    EXPECT_DOUBLE_EQ(v2g::energyKWh(7.0, 1.0), 7.0);
}

// Discharging is written as negative power, so the energy is negative too:
// a DC 20 kW charger discharging for half an hour moves -10 kWh.
TEST(Units, DischargingGivesNegativeEnergy) {
    EXPECT_DOUBLE_EQ(v2g::energyKWh(-20.0, 0.5), -10.0);
}
