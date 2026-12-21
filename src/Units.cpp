#include "v2g/Units.h"

namespace v2g {

double energyKWh(double powerKw, double hours) {
    return powerKw * hours;
}

int absoluteHour(int day, int hourOfDay) {
    return day * kHoursPerDay + hourOfDay;
}

}  // namespace v2g
