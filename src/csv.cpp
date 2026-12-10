#include "backtest/csv.hpp"

#include <charconv>
#include <cmath>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>

namespace backtest {
namespace {

std::string trim(const std::string &value) {
    const auto first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return {};
    }
    const auto last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

bool is_calendar_date(std::string_view text) {
    if (text.size() != 10 || text[4] != '-' || text[7] != '-') {
        return false;
    }
    const auto number = [](std::string_view field) {
        unsigned value = 0;
        const char *end = field.data() + field.size();
        const auto parsed = std::from_chars(field.data(), end, value);
        return parsed.ec == std::errc{} && parsed.ptr == end ? value : 0U;
    };
    const auto year = number(text.substr(0, 4));
    const auto month = number(text.substr(5, 2));
    const auto day = number(text.substr(8, 2));
    if (year == 0 || month == 0 || month > 12 || day == 0) {
        return false;
    }
    constexpr unsigned days_in_month[]{31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    const bool leap = year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
    return day <= days_in_month[month - 1] + (month == 2 && leap);
}

double parse_close(const std::string &field, std::size_t line_number) {
    std::istringstream row(field);
    row.imbue(std::locale::classic());
    double price = 0.0;
    if (!(row >> price) || !std::isfinite(price) || price <= 0.0) {
        throw std::invalid_argument("Invalid price on CSV line " + std::to_string(line_number));
    }
    row >> std::ws;
    if (!row.eof()) {
        throw std::invalid_argument("Extra data on CSV line " + std::to_string(line_number));
    }
    return price;
}

PriceSeries parse_csv(std::istream &input, bool allow_dates) {
    std::string line;
    std::getline(input, line);
    const auto separator = line.find(',');
    const bool dated = allow_dates && separator != std::string::npos &&
                       trim(line.substr(0, separator)) == "date" &&
                       trim(line.substr(separator + 1)) == "close";
    if (!dated && trim(line) != "close") {
        throw std::invalid_argument(allow_dates ? "Expected CSV header 'close' or 'date,close'"
                                                : "Expected CSV header 'close'");
    }
    PriceSeries series;
    std::size_t line_number = 1;
    while (std::getline(input, line)) {
        ++line_number;
        const auto value = trim(line);
        if (value.empty()) {
            continue;
        }
        if (dated) {
            const auto comma = value.find(',');
            const auto date = trim(value.substr(0, comma));
            if (comma == std::string::npos || !is_calendar_date(date)) {
                throw std::invalid_argument("Expected date,close on CSV line " +
                                            std::to_string(line_number));
            }
            if (!series.dates.empty() && date <= series.dates.back()) {
                throw std::invalid_argument("Dates must increase on CSV line " +
                                            std::to_string(line_number));
            }
            series.dates.push_back(date);
            series.closes.push_back(parse_close(value.substr(comma + 1), line_number));
        } else {
            series.closes.push_back(parse_close(value, line_number));
        }
    }
    if (input.bad() || (input.fail() && !input.eof())) {
        throw std::runtime_error("Failed to read CSV stream");
    }
    return series;
}

} // namespace

PriceSeries read_series(std::istream &input) { return parse_csv(input, true); }

std::vector<double> read_prices(std::istream &input) { return parse_csv(input, false).closes; }

} // namespace backtest
