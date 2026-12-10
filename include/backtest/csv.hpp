#pragma once

#include <istream>
#include <string>
#include <vector>

/** @file csv.hpp
 * @brief Import closing prices and optional trading dates.
 */

namespace backtest {

/** @brief Closes in input order, optionally labelled by trading date. */
struct PriceSeries {
    std::vector<double> closes;     ///< Positive, finite closes in observation order.
    std::vector<std::string> dates; ///< ISO dates, one per close when present in the input.
};

/**
 * @brief Read a CSV stream with the header `close` or `date,close`.
 * @param input CSV text. Blank data rows and whitespace around fields are allowed.
 * @return Observations in input order. Dates must be strictly increasing calendar
 * dates in YYYY-MM-DD format; gaps between observations are allowed.
 * @throws std::invalid_argument For an invalid header, price, date or row.
 * @throws std::runtime_error On an input stream failure after a valid header.
 */
PriceSeries read_series(std::istream &input);

/**
 * @brief Read a CSV stream with the header `close` and one price per row.
 * @param input CSV text; surrounding whitespace and blank rows are permitted.
 * @return Positive finite prices, preserving row order.
 * @throws std::invalid_argument If the header or a nonblank data row is invalid.
 * @throws std::runtime_error On an input stream failure after a valid header.
 */
std::vector<double> read_prices(std::istream &input);

} // namespace backtest
