#include <iostream>

#include "v2g/Units.h"

int main() {
    std::cout << "V2G scheduling simulator (phase 1 skeleton)\n";
    std::cout << "7 kW charger for 1 hour = " << v2g::energyKWh(7.0, 1.0) << " kWh\n";
    return 0;
}
