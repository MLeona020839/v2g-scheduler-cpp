# V2G scheduling simulator (C++17)

[![CI](https://github.com/MLeona020839/v2g-scheduler-cpp/actions/workflows/ci.yml/badge.svg)](https://github.com/MLeona020839/v2g-scheduler-cpp/actions/workflows/ci.yml)

A small, rule-based simulator that decides when parked electric cars should
charge or send energy back to the grid, plus a test suite that checks the
schedule never breaks the rules.

## For recruiters: what this is

**Vehicle-to-grid (V2G)** means an electric car does not only take power from
the grid, it can also give power back. While a car is parked and plugged in, it
can charge when electricity is cheap and sell some energy back when electricity
is expensive. The owner earns money, and the grid gets help at peak times.

There is a catch: the car must still have enough charge when the driver leaves,
and every extra charge/discharge cycle wears the battery a little.

**What the simulator does.** It reads hourly electricity prices and a list of
parking sessions (when each car arrives and leaves, how full the battery is, how
full it must be at departure). For every hour it decides: charge, discharge or
wait. It then reports the money earned and the energy moved, and compares two
kinds of cars:

* a **workplace car**, parked at the office about 09:00 to 17:00 on weekdays;
* a **pool car**, parked most of the day with a few short trips.

This rebuilds, in a simpler and fully explainable form, a study from my
internship: V2G value depends mostly on *how long cars are parked* and *how much
energy they need for driving*.

**What the tests guarantee.** The schedule is checked like a compliance audit.
For every test scenario, and for every scheduling strategy, the tests prove that:

1. the battery never goes below its minimum or above its maximum charge level;
2. the charger power limit is never exceeded;
3. the car always has the charge it needs at departure (and the result says so
   honestly when that is physically impossible);
4. nothing happens while the car is not plugged in;
5. the car only sells energy when the price difference pays for battery wear;
6. the energy and money add up, including conversion losses.

Three realistic bugs were planted to show that the tests catch them; see
[DEFECT_REPORT.md](DEFECT_REPORT.md). CI re-introduces each bug on every push
and fails if the tests stop catching it.

## Results on the sample week

Synthetic Dutch-style prices, 5 cars per scenario, 60 kWh battery, SOC 20-90 %,
92 % efficiency, EUR 0.05 degradation per kWh discharged. "V2G value" is the
money V2G earns or saves per car per week compared with plain "charge on arrival".

| Scenario | Charger | Plugged in (h/week) | V2G value (EUR/car/week) | Sent to grid (kWh/car) |
|----------|---------|--------------------:|-------------------------:|-----------------------:|
| Workplace car | 7 kW  |  40 | 10.37 |  34 |
| Workplace car | 11 kW |  40 | 14.86 |  61 |
| Workplace car | 20 kW |  40 | 18.33 |  90 |
| Pool car      | 7 kW  | 152 | 20.24 | 228 |
| Pool car      | 11 kW | 152 | 23.61 | 270 |
| Pool car      | 20 kW | 152 | 25.67 | 319 |

Pool cars earn more because they are plugged in almost four times longer and
need little energy for short trips, so more of their battery is free for trading.
A faster charger helps workplace cars most, because their window is short.
All sessions reached their required SOC.

## Technical overview

### Build, run and test

Requirements: a C++17 compiler, CMake 3.16+, git (GoogleTest is downloaded automatically).

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure      # 173 tests

# One scenario: summary on screen, hourly schedule to CSV
./build/v2g_sim run --prices data/prices_sample.csv \
                    --sessions data/sessions_workplace.csv --charger-kw 11 --out schedule.csv

# Workplace vs pool car, for 7, 11 and 20 kW
./build/v2g_sim compare --prices data/prices_sample.csv \
                        --workplace data/sessions_workplace.csv --pool data/sessions_pool.csv

# Prove the tests catch the planted defects
scripts/check_defects.sh build
```

Options: `--capacity 60 --min-soc 0.2 --max-soc 0.9 --efficiency 0.92 --degradation 0.05`.

### Input files

`prices.csv`: `day,hour,price_eur_per_kwh` (day 0 = Monday, hour 0-23, prices may be
negative). Day-ahead prices are usually published in EUR/MWh: divide by 1000.
Missing hours are allowed; the car stays idle in those hours.

`sessions.csv`:
`vehicle_id,arrival_day,arrival_hour,departure_day,departure_hour,arrival_soc,required_soc`.
The car is plugged in from the arrival hour up to, but **not including**, the departure hour.

### Design

```
PriceSeries      hourly prices, may have gaps
Session          one plug-in period of one car
Charger          power limit and conversion efficiency
Vehicle          battery state; computes how much may be charged/discharged
Scheduler        abstract base class: schedule(session, ...) -> SessionResult
 ├─ RuleBasedScheduler          the V2G rules below
 └─ ImmediateChargingScheduler  baseline: charge on arrival, no V2G
SimulationResult totals, per-vehicle revenue, CSV output
```

Rule-based strategy, per session:

1. **Mandatory charging**: put the energy needed for departure into the cheapest hours.
2. **Arbitrage**: pair the cheapest remaining hour with the most expensive one;
   charge in one and discharge in the other, only if
   `sell x discharge_eff - buy / charge_eff > degradation cost`.
3. **Safety while executing, hour by hour**: charge immediately if the remaining
   hours could no longer reach the target; only buy energy that will be used; when
   discharging, keep the departure reserve and energy for a better-paid hour that
   comes before the next charging hour; never pass SOC or power limits.

It is a heuristic, not an optimiser: it is simple to explain and to test, but it
does not always find the best possible schedule. A linear-programming scheduler
could be added as another `Scheduler` subclass and would have to pass the same
compliance tests.

Simplifications: 1-hour steps with constant power, one battery size per run,
each session starts from its own arrival SOC, efficiency does not depend on power.

### Tests

| File | What it checks |
|------|----------------|
| `test_compliance.cpp` | The 6 rules above, as parameterised tests over 11 scenarios x 2 schedulers |
| `test_scheduler_behaviour.cpp` | Edge cases (full on arrival, 1-hour session, impossible request, missing prices, negative prices) and strategy behaviour |
| `test_vehicle_charger.cpp` | Battery physics and limits, with hand-calculated numbers |
| `test_csv_loader.cpp` | File reading and input validation |
| `scripts/check_defects.sh` | Mutation-style check: every planted defect must make the suite fail |

### Regenerating sample data

```bash
python3 scripts/generate_sample_prices.py > data/prices_sample.csv
python3 scripts/generate_scenarios.py data
```
