"""Generate the two comparison scenarios for one week (day 0 = Monday).

Workplace cars: plugged in at the office on weekdays, about 09:00-17:00.
  They arrive after a commute (SOC ~0.45-0.55) and need 0.80 to drive home.
Pool cars: company cars parked most of the day, two short trips per weekday,
  parked all weekend. Each trip uses ~5 % SOC; they need 0.60 at departure.

Deterministic, so the sample files never change.
Usage: python3 scripts/generate_scenarios.py data/
"""
import sys
from pathlib import Path

HEADER = "vehicle_id,arrival_day,arrival_hour,departure_day,departure_hour,arrival_soc,required_soc"
CARS = 5


def workplace():
    rows = []
    for car in range(CARS):
        for day in range(5):  # Mon-Fri
            arrive = 8 + (car + day) % 3          # 08, 09 or 10
            depart = 16 + (car + 2 * day) % 3     # 16, 17 or 18
            soc = 0.45 + 0.025 * ((car + day) % 5)
            rows.append(f"work_{car + 1},{day},{arrive},{day},{depart},{soc:.3f},0.80")
    return rows


def pool():
    rows = []
    for car in range(CARS):
        vid = f"pool_{car + 1}"
        first_trip = 9 + car % 3                 # 09, 10 or 11
        rows.append(f"{vid},0,0,0,{first_trip},0.600,0.60")
        for day in range(5):
            t1 = 9 + (car + day) % 3              # first trip starts
            t2 = 14 + (car + day) % 2             # second trip starts
            rows.append(f"{vid},{day},{t1 + 1},{day},{t2},0.550,0.60")   # back after 1 h trip
            back = t2 + 2                          # second trip takes 2 h
            if day < 4:
                next_t1 = 9 + (car + day + 1) % 3
                rows.append(f"{vid},{day},{back},{day + 1},{next_t1},0.550,0.60")
            else:
                rows.append(f"{vid},{day},{back},6,23,0.550,0.60")  # parked all weekend
    return rows


def main():
    out = Path(sys.argv[1] if len(sys.argv) > 1 else "data")
    (out / "sessions_workplace.csv").write_text("\n".join([HEADER] + workplace()) + "\n")
    (out / "sessions_pool.csv").write_text("\n".join([HEADER] + pool()) + "\n")


if __name__ == "__main__":
    main()
