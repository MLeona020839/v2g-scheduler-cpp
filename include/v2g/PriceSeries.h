#pragma once

#include <cstddef>
#include <map>

namespace v2g {

// Hourly electricity prices in EUR/kWh, keyed by absolute hour.
// Hours may be missing (gaps in the data); callers must check has() first.
class PriceSeries {
public:
    // Adds the price for one hour. Throws std::invalid_argument if the hour already exists.
    void add(int hour, double priceEurPerKWh);

    bool has(int hour) const;

    // Throws std::out_of_range if the hour is missing.
    double priceAt(int hour) const;

    std::size_t size() const;
    bool empty() const;

private:
    std::map<int, double> pricesByHour_;
};

}  // namespace v2g
