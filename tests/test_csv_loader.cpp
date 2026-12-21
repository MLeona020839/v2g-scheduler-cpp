#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>

#include "v2g/CsvLoader.h"

namespace {

// Writes text to a temporary file and returns its path.
std::string writeTempFile(const std::string& name, const std::string& content) {
    const auto path = std::filesystem::temp_directory_path() / name;
    std::ofstream out(path, std::ios::binary);
    out << content;
    return path.string();
}

}  // namespace

TEST(LoadPrices, ReadsDayAndHourIntoAbsoluteHour) {
    const auto path = writeTempFile("prices_ok.csv",
                                    "day,hour,price_eur_per_kwh\n"
                                    "0,0,0.10\n"
                                    "1,3,0.25\n");
    const auto prices = v2g::loadPrices(path);
    EXPECT_EQ(prices.size(), 2u);
    EXPECT_DOUBLE_EQ(prices.priceAt(0), 0.10);
    EXPECT_DOUBLE_EQ(prices.priceAt(27), 0.25);  // day 1, hour 3
}

TEST(LoadPrices, AcceptsNegativePrices) {
    const auto path = writeTempFile("prices_negative.csv", "day,hour,price\n0,13,-0.01\n");
    EXPECT_DOUBLE_EQ(v2g::loadPrices(path).priceAt(13), -0.01);
}

TEST(LoadPrices, HandlesWindowsLineEndings) {
    const auto path = writeTempFile("prices_crlf.csv", "day,hour,price\r\n0,1,0.12\r\n");
    EXPECT_DOUBLE_EQ(v2g::loadPrices(path).priceAt(1), 0.12);
}

TEST(LoadPrices, MissingHoursAreReportedAsMissing) {
    const auto path = writeTempFile("prices_gap.csv", "day,hour,price\n0,0,0.1\n0,2,0.1\n");
    const auto prices = v2g::loadPrices(path);
    EXPECT_TRUE(prices.has(0));
    EXPECT_FALSE(prices.has(1));
    EXPECT_THROW(prices.priceAt(1), std::out_of_range);
}

TEST(LoadPrices, MissingFileThrows) {
    EXPECT_THROW(v2g::loadPrices("does_not_exist.csv"), std::runtime_error);
}

TEST(LoadPrices, NonNumericPriceThrows) {
    const auto path = writeTempFile("prices_bad.csv", "day,hour,price\n0,0,abc\n");
    EXPECT_THROW(v2g::loadPrices(path), std::runtime_error);
}

TEST(LoadPrices, HourOutOfRangeThrows) {
    const auto path = writeTempFile("prices_hour.csv", "day,hour,price\n0,24,0.1\n");
    EXPECT_THROW(v2g::loadPrices(path), std::runtime_error);
}

TEST(LoadPrices, DuplicateHourThrows) {
    const auto path = writeTempFile("prices_dup.csv", "day,hour,price\n0,5,0.1\n0,5,0.2\n");
    EXPECT_THROW(v2g::loadPrices(path), std::runtime_error);
}

TEST(LoadSessions, ReadsAllColumns) {
    const auto path = writeTempFile(
        "sessions_ok.csv",
        "vehicle_id,arrival_day,arrival_hour,departure_day,departure_hour,arrival_soc,required_soc\n"
        "car_1,0,9,0,17,0.4,0.8\n");
    const auto sessions = v2g::loadSessions(path);
    ASSERT_EQ(sessions.size(), 1u);  // ASSERT stops the test here if it fails
    EXPECT_EQ(sessions[0].vehicleId, "car_1");
    EXPECT_EQ(sessions[0].arrivalHour, 9);
    EXPECT_EQ(sessions[0].departureHour, 17);
    EXPECT_EQ(sessions[0].durationHours(), 8);
    EXPECT_DOUBLE_EQ(sessions[0].arrivalSoc, 0.4);
    EXPECT_DOUBLE_EQ(sessions[0].requiredSoc, 0.8);
}

TEST(LoadSessions, OvernightSessionCrossesMidnight) {
    const auto path = writeTempFile("sessions_night.csv", "h\ncar_2,0,18,1,7,0.3,0.9\n");
    const auto sessions = v2g::loadSessions(path);
    EXPECT_EQ(sessions[0].arrivalHour, 18);
    EXPECT_EQ(sessions[0].departureHour, 31);  // day 1, hour 7
}

TEST(LoadSessions, DepartureBeforeArrivalThrows) {
    const auto path = writeTempFile("sessions_back.csv", "h\ncar_1,0,17,0,9,0.4,0.8\n");
    EXPECT_THROW(v2g::loadSessions(path), std::runtime_error);
}

TEST(LoadSessions, SocOutsideZeroToOneThrows) {
    const auto path = writeTempFile("sessions_soc.csv", "h\ncar_1,0,9,0,17,40,0.8\n");
    EXPECT_THROW(v2g::loadSessions(path), std::runtime_error);
}

TEST(LoadSessions, WrongNumberOfColumnsThrows) {
    const auto path = writeTempFile("sessions_cols.csv", "h\ncar_1,0,9,0,17,0.4\n");
    EXPECT_THROW(v2g::loadSessions(path), std::runtime_error);
}
