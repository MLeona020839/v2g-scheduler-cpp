#include <gtest/gtest.h>

#include "v2g/Units.h"

// Smoke test: proves the build, the library and GoogleTest are wired up.
TEST(Units, SevenKwForOneHourIsSevenKwh) {
    EXPECT_DOUBLE_EQ(v2g::energyKWh(7.0, 1.0), 7.0);
}

// TODO (Ming): add a test called DischargingGivesNegativeEnergy.
//   - Use a DC 20 kW charger discharging for half an hour.
//   - Hint 1: discharging is written as a negative power.
//   - Hint 2: compare doubles with EXPECT_DOUBLE_EQ, not EXPECT_EQ.
