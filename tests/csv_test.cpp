#include "backtest/csv.hpp"

#include <gtest/gtest.h>

#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

TEST(Csv, ReadsPricesAndPreservesOrder) {
    std::istringstream input("close\n100\n101.5\n99\n");
    EXPECT_EQ(backtest::read_prices(input), (std::vector<double>{100, 101.5, 99}));
}

TEST(Csv, SupportsWhitespaceBlankRowsAndWindowsLineEndings) {
    std::istringstream input(" close\r\n 100 \r\n\r\n 1.5e2\r\n");
    EXPECT_EQ(backtest::read_prices(input), (std::vector<double>{100, 150}));
}

TEST(Csv, HeaderOnlyIsAnEmptySeries) {
    std::istringstream input("close\n");
    EXPECT_TRUE(backtest::read_prices(input).empty());
}

TEST(Csv, RejectsMissingOrIncorrectHeader) {
    for (const auto &text : {"", "price\n100\n", "100\n", "date,close\n"}) {
        std::istringstream input(text);
        EXPECT_THROW(backtest::read_prices(input), std::invalid_argument);
    }
}

TEST(Csv, RejectsBadPricesAndExtraColumns) {
    for (const auto &value :
         {"0", "-1", "nan", "inf", "oops", "100abc", "100,200", "100 200", "1e9999"}) {
        std::istringstream input(std::string("close\n") + value + '\n');
        EXPECT_THROW(backtest::read_prices(input), std::invalid_argument);
    }
}

TEST(Csv, DetectsStreamFailure) {
    std::istringstream input("close\n100\n");
    input.setstate(std::ios::badbit);
    EXPECT_THROW(backtest::read_prices(input), std::invalid_argument);
}

TEST(Csv, ReadsDatedTradingDaysAcrossCalendarGaps) {
    std::istringstream input("date, close\r\n2024-02-29,100\r\n\r\n 2024-03-04, 105.5\r\n");
    const auto series = backtest::read_series(input);
    EXPECT_EQ(series.dates, (std::vector<std::string>{"2024-02-29", "2024-03-04"}));
    EXPECT_EQ(series.closes, (std::vector<double>{100, 105.5}));
}

TEST(Csv, DatesAreOptional) {
    std::istringstream input("close\n100\n");
    const auto series = backtest::read_series(input);
    EXPECT_TRUE(series.dates.empty());
    EXPECT_EQ(series.closes, (std::vector<double>{100}));
}

TEST(Csv, RejectsDuplicateAndOutOfOrderDates) {
    for (const auto &date : {"2024-03-01", "2024-02-29"}) {
        std::istringstream input(std::string("date,close\n2024-03-01,10\n") + date + ",20\n");
        EXPECT_THROW(backtest::read_series(input), std::invalid_argument);
    }
}

TEST(Csv, RejectsInvalidDatesAndMalformedDatedRows) {
    for (const auto &row :
         {"2023-02-29,10", "1900-02-29,10", "2024-04-31,10", "2024-00-15,10", "2024-1-01,10",
          "2024-01-00,10", "2024-01-01", "2024-01-01,", "2024-01-01,1,2"}) {
        std::istringstream input(std::string("date,close\n") + row);
        EXPECT_THROW(backtest::read_series(input), std::invalid_argument) << row;
    }
}

} // namespace
