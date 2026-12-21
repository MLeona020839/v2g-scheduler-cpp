#include "v2g/PriceSeries.h"

#include <stdexcept>
#include <string>

namespace v2g {

void PriceSeries::add(int hour, double priceEurPerKWh) {
    // insert() returns {iterator, bool}; the bool is false if the key already existed.
    const bool inserted = pricesByHour_.insert({hour, priceEurPerKWh}).second;
    if (!inserted) {
        throw std::invalid_argument("duplicate price for hour " + std::to_string(hour));
    }
}

bool PriceSeries::has(int hour) const {
    return pricesByHour_.count(hour) > 0;
}

double PriceSeries::priceAt(int hour) const {
    const auto it = pricesByHour_.find(hour);
    if (it == pricesByHour_.end()) {
        throw std::out_of_range("no price for hour " + std::to_string(hour));
    }
    return it->second;
}

std::size_t PriceSeries::size() const {
    return pricesByHour_.size();
}

bool PriceSeries::empty() const {
    return pricesByHour_.empty();
}

}  // namespace v2g
