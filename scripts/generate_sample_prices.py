"""Generate a small synthetic week of hourly day-ahead prices (EUR/kWh).

The shape imitates a typical Dutch day: cheap at night, a morning peak,
a solar dip around midday (sometimes negative) and a high evening peak.
Weekends are cheaper. Deterministic, so the sample file never changes.

Usage: python3 scripts/generate_sample_prices.py > data/prices_sample.csv
"""

# Base shape for hours 0..23, EUR/kWh
BASE = [
    0.085, 0.080, 0.076, 0.074, 0.075, 0.082,   # 00-05 night
    0.105, 0.150, 0.185, 0.160, 0.115, 0.075,   # 06-11 morning peak
    0.040, 0.020, 0.030, 0.060, 0.110, 0.190,   # 12-17 solar dip, ramp
    0.265, 0.280, 0.230, 0.160, 0.120, 0.095,   # 18-23 evening peak
]
DAY_FACTOR = [1.00, 1.05, 0.95, 1.10, 1.00, 0.80, 0.70]  # Mon..Sun

print("day,hour,price_eur_per_kwh")
for day, factor in enumerate(DAY_FACTOR):
    for hour, base in enumerate(BASE):
        price = base * factor
        if day == 6 and hour == 13:  # sunny Sunday: negative price
            price = -0.010
        print(f"{day},{hour},{price:.4f}")
