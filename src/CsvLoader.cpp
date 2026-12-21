#include "v2g/CsvLoader.h"

#include <fstream>
#include <sstream>
#include <stdexcept>

#include "v2g/Units.h"

namespace v2g {

namespace {  // helpers only visible inside this file

std::string trim(const std::string& text) {
    const char* whitespace = " \t\r\n";
    const auto first = text.find_first_not_of(whitespace);
    if (first == std::string::npos) {
        return "";
    }
    const auto last = text.find_last_not_of(whitespace);
    return text.substr(first, last - first + 1);
}

// Builds an error message that tells the user exactly where the problem is.
std::runtime_error rowError(const std::string& path, std::size_t row, const std::string& what) {
    return std::runtime_error(path + ", data row " + std::to_string(row) + ": " + what);
}

double toDouble(const std::string& cell, const std::string& path, std::size_t row) {
    try {
        std::size_t used = 0;
        const double value = std::stod(cell, &used);
        if (used != cell.size()) {
            throw std::invalid_argument("trailing characters");
        }
        return value;
    } catch (const std::exception&) {
        throw rowError(path, row, "'" + cell + "' is not a number");
    }
}

int toInt(const std::string& cell, const std::string& path, std::size_t row) {
    try {
        std::size_t used = 0;
        const int value = std::stoi(cell, &used);
        if (used != cell.size()) {
            throw std::invalid_argument("trailing characters");
        }
        return value;
    } catch (const std::exception&) {
        throw rowError(path, row, "'" + cell + "' is not a whole number");
    }
}

void requireColumns(const std::vector<std::string>& cells, std::size_t expected,
                    const std::string& path, std::size_t row) {
    if (cells.size() != expected) {
        throw rowError(path, row, "expected " + std::to_string(expected) + " columns, got " +
                                      std::to_string(cells.size()));
    }
}

void requireHourOfDay(int hour, const std::string& path, std::size_t row) {
    if (hour < 0 || hour >= kHoursPerDay) {
        throw rowError(path, row, "hour must be 0-23, got " + std::to_string(hour));
    }
}

void requireFraction(double soc, const std::string& name, const std::string& path,
                     std::size_t row) {
    if (soc < 0.0 || soc > 1.0) {
        throw rowError(path, row, name + " must be between 0 and 1");
    }
}

}  // namespace

std::vector<std::vector<std::string>> readCsvRows(const std::string& path) {
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error("cannot open file: " + path);
    }

    std::vector<std::vector<std::string>> rows;
    std::string line;
    bool isHeader = true;
    while (std::getline(file, line)) {
        if (isHeader) {
            isHeader = false;
            continue;
        }
        if (trim(line).empty()) {
            continue;
        }
        std::vector<std::string> cells;
        std::stringstream lineStream(line);
        std::string cell;
        while (std::getline(lineStream, cell, ',')) {
            cells.push_back(trim(cell));
        }
        rows.push_back(cells);
    }
    return rows;
}

PriceSeries loadPrices(const std::string& path) {
    PriceSeries prices;
    const auto rows = readCsvRows(path);
    for (std::size_t i = 0; i < rows.size(); ++i) {
        const std::size_t rowNumber = i + 1;
        const auto& cells = rows[i];
        requireColumns(cells, 3, path, rowNumber);

        const int day = toInt(cells[0], path, rowNumber);
        const int hour = toInt(cells[1], path, rowNumber);
        const double price = toDouble(cells[2], path, rowNumber);  // may be negative
        if (day < 0) {
            throw rowError(path, rowNumber, "day must be 0 or more");
        }
        requireHourOfDay(hour, path, rowNumber);

        try {
            prices.add(absoluteHour(day, hour), price);
        } catch (const std::invalid_argument& e) {
            throw rowError(path, rowNumber, e.what());
        }
    }
    return prices;
}

std::vector<Session> loadSessions(const std::string& path) {
    std::vector<Session> sessions;
    const auto rows = readCsvRows(path);
    for (std::size_t i = 0; i < rows.size(); ++i) {
        const std::size_t rowNumber = i + 1;
        const auto& cells = rows[i];
        requireColumns(cells, 7, path, rowNumber);

        const int arrivalHourOfDay = toInt(cells[2], path, rowNumber);
        const int departureHourOfDay = toInt(cells[4], path, rowNumber);
        requireHourOfDay(arrivalHourOfDay, path, rowNumber);
        requireHourOfDay(departureHourOfDay, path, rowNumber);

        Session session;
        session.vehicleId = cells[0];
        session.arrivalHour = absoluteHour(toInt(cells[1], path, rowNumber), arrivalHourOfDay);
        session.departureHour = absoluteHour(toInt(cells[3], path, rowNumber), departureHourOfDay);
        session.arrivalSoc = toDouble(cells[5], path, rowNumber);
        session.requiredSoc = toDouble(cells[6], path, rowNumber);

        if (session.vehicleId.empty()) {
            throw rowError(path, rowNumber, "vehicle_id is empty");
        }
        requireFraction(session.arrivalSoc, "arrival_soc", path, rowNumber);
        requireFraction(session.requiredSoc, "required_soc", path, rowNumber);
        if (session.departureHour <= session.arrivalHour) {
            throw rowError(path, rowNumber, "departure must be after arrival");
        }
        sessions.push_back(session);
    }
    return sessions;
}

}  // namespace v2g
