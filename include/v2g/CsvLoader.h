#pragma once

#include <string>
#include <vector>

#include "v2g/PriceSeries.h"
#include "v2g/Session.h"

namespace v2g {

// Reads a CSV file into rows of text cells. The first line (header) is skipped,
// blank lines are ignored and Windows line endings (\r\n) are handled.
// Throws std::runtime_error if the file cannot be opened.
std::vector<std::vector<std::string>> readCsvRows(const std::string& path);

// Expected columns: day,hour,price_eur_per_kwh
// day starts at 0 (Monday of the first week), hour is 0-23.
PriceSeries loadPrices(const std::string& path);

// Expected columns:
// vehicle_id,arrival_day,arrival_hour,departure_day,departure_hour,arrival_soc,required_soc
std::vector<Session> loadSessions(const std::string& path);

}  // namespace v2g
