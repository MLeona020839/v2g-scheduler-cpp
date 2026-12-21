# Defect report

Three realistic defects were planted in the scheduler to show that the test
suite catches them. Each one is kept as a patch in [`defects/`](defects/), so
anyone can re-introduce it and watch the tests fail:

```bash
scripts/check_defects.sh build   # applies each patch in a temp copy, builds, runs ctest
```

The script fails if any defect survives the tests. CI runs it on every push
(step "Check that planted defects are caught"), so the suite cannot silently lose its power to catch
these bugs.

| ID | Summary | Severity | Caught by |
|----|---------|----------|-----------|
| D-01 | SOC limit checked before efficiency losses | High (battery protection) | `SocNeverLeavesAllowedRange`, `Vehicle.MaxDischargeIsLimitedByMinSocAfterLosses` |
| D-02 | Off-by-one hour at departure | High (acts on a car that is gone) | `NoActionWhileNotPluggedIn`, `EdgeCase.VeryShortSessionChargesInItsOnlyHour` |
| D-03 | Degradation cost ignored in the spread check | Medium (loses money, wears battery) | `NoDischargeWithoutProfitableSpread`, `EdgeCase.SmallSpreadMeansNoDischargeAtAll` |

---

## D-01: SOC limit checked before efficiency losses

**Summary.** When discharging, the scheduler lets the SOC drop below the minimum.

**Steps to reproduce.**
1. `git apply defects/01-soc-limit-before-efficiency-losses.patch`
2. Build and run `ctest`, or run scenario `DeepDischargeLowEfficiency`:
   60 kWh battery, min SOC 0.20, arrives at 0.30, charger 20 kW with 85 % discharge
   efficiency, prices 0.40 / 0.40 / 0.40 / 0.02 EUR/kWh.

**Expected.** The car discharges down to exactly SOC 0.200 and stops
(6 kWh leaves the battery, 5.1 kWh reaches the grid).

**Actual.** SOC ends at **0.182** after hour 2, below the 0.20 limit:
```
test_compliance.cpp:46: Failure
Expected: (step.socEnd) >= (std::min(spec().minSoc, step.socStart) - kEps),
  actual: 0.18235294117647061 vs 0.19999999900000001
hour 2
```

**Root cause.** `Vehicle::maxDischargeGridKWh` computed the energy available in
the *battery* (6 kWh above the minimum) and returned it as the energy the *grid*
may receive. But delivering 6 kWh to the grid takes 6 / 0.85 = 7.06 kWh out of the
battery. The limit was checked before the efficiency losses were applied, i.e.
in the wrong unit (battery kWh vs grid kWh).

**Fix.** Convert battery energy to grid energy before applying the limit:
`availableGridKWh = availableBatteryKWh * dischargeEfficiency`.

**Why the tests catch it.** The compliance test checks the SOC *after* every hour
against the limit, independent of how the scheduler computed it, and the
`DeepDischargeLowEfficiency` scenario uses low efficiency on purpose so the
difference is large. A unit test on `Vehicle` also checks the exact number.

---

## D-02: Off-by-one hour at departure

**Summary.** The scheduler plans and executes an action in the departure hour,
when the car has already left.

**Steps to reproduce.**
1. `git apply defects/02-off-by-one-at-departure.patch`
2. Run scenario `PeakAtDepartureHour`: plugged in 10:00 to 14:00, prices
   0.05 / 0.10 / 0.10 / 0.12 and **0.60 at 14:00**.

**Expected.** 4 schedule rows (hours 10, 11, 12, 13). Nothing at 14:00.

**Actual.** 5 rows. The car "discharges" 9.3 kW at 14:00 and books EUR 5.59 of
revenue that can never happen:
```
car,14,0,14,discharge,-9.3104,0.6000,0.6687,0.5000,5.5862,0.5060
```

**Root cause.** The plugged-in window is half-open: `[arrival, departure)`.
The departure hour is the first hour the car is *gone*. The loops used
`hour <= departureHour` instead of `hour < departureHour`.

**Fix.** Use `<` in both loops, and document the convention on `Session`.

**Why the tests catch it.** `NoActionWhileNotPluggedIn` checks that the number
of rows equals the session length and that every hour is inside the window. The
`PeakAtDepartureHour` scenario puts the most attractive price exactly on the
boundary, the classic place for off-by-one errors (boundary value analysis).

---

## D-03: Degradation cost ignored in the spread check

**Summary.** The car discharges even when the price spread does not pay for
battery wear.

**Steps to reproduce.**
1. `git apply defects/03-degradation-cost-ignored.patch`
2. Run scenario `SpreadBelowDegradation`: prices alternate 0.20 / 0.24 EUR/kWh,
   95 % efficiency, degradation cost 0.05 EUR/kWh.

**Expected.** No discharge. Margin per kWh is 0.24 x 0.95 - 0.20 / 0.95 = 0.017 EUR,
which is less than the 0.05 EUR degradation cost.

**Actual.** 3 discharge hours (1, 3, 5):
```
Expected: (marginPerBatteryKWh) > (spec().degradationCostEurPerKWh),
  actual: 0.01747368421052628 vs 0.05
```

**Root cause.** `spreadCoversDegradation` returned `earned > paid`, comparing
only the energy prices after losses. The degradation term was dropped, so every
spread larger than the efficiency losses looked profitable.

**Fix.** `return earned - paid > spec.degradationCostEurPerKWh;`

**Why the tests catch it.** The test computes the margin itself from the prices
(an independent oracle) instead of calling `spreadCoversDegradation`, so the bug
cannot hide inside both the code and the test. The scenario is chosen so the
spread is positive but below the degradation cost, exactly the case the bug
gets wrong.
