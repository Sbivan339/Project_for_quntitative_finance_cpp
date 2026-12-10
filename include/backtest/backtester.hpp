#pragma once

#include "backtest/strategy.hpp"

#include <cstddef>
#include <vector>

/** @file backtester.hpp
 * @brief Single-instrument backtesting, execution and portfolio accounting.
 */

/** @brief Strategies, price input and portfolio simulation. */
namespace backtest {

/** @brief Execution settings shared by all strategies. */
struct ExecutionConfig {
    double initial_cash = 10000.0;  ///< Positive starting balance.
    double commission_rate = 0.001; ///< Fee as a fraction of traded value, in [0, 1).
};

/** @brief Settings for the convenience overload that runs a moving-average crossover. */
struct Config {
    double initial_cash = ExecutionConfig{}.initial_cash;       ///< Positive starting balance.
    double commission_rate = ExecutionConfig{}.commission_rate; ///< Fee per fill, in [0, 1).
    std::size_t fast_window = 3;                                ///< Short moving-average window.
    std::size_t slow_window = 5; ///< Long window; must exceed fast_window.
};

/** @brief Direction of an executed fill. */
enum class Side { Buy, Sell };

/** @brief One order execution at a historical price. */
struct Trade {
    std::size_t index; ///< Index of the execution price, starting at zero.
    Side side;         ///< Buy or sell.
    double price;      ///< Execution price.
    double quantity;   ///< Fractional units; short selling is not supported.
    double commission; ///< Cash paid as the fee for this fill.
};

/** @brief Portfolio statistics and the complete history of a run. */
struct Result {
    double final_equity = 0.0;        ///< Cash plus the final marked-to-market position.
    double total_return = 0.0;        ///< final_equity / initial_cash - 1, as a fraction.
    double max_drawdown = 0.0;        ///< Largest peak-to-trough loss, as a fraction.
    std::vector<double> equity_curve; ///< Portfolio value after each price step.
    std::vector<Trade> trades;        ///< Executed fills; not closed round trips.
};

/**
 * @brief Simulate a strategy on consecutive closes.
 * @param prices Positive, finite closes in chronological order.
 * @param strategy Called once per close after accounting for the previous decision.
 * @param execution Starting balance and commission per fill.
 * @return Equity at each close, fills and summary metrics. A final open position is
 * marked to the last close. An empty series leaves the account in cash.
 * @throws std::invalid_argument For invalid prices, settings or an empty strategy.
 * @throws std::overflow_error If an accounting result cannot fit in a double.
 */
Result run_strategy(const std::vector<double> &prices, Strategy strategy,
                    const ExecutionConfig &execution = {});

/**
 * @brief Run a moving-average crossover strategy in O(n) time.
 *
 * The strategy requests a long position if the fast average is strictly above
 * the slow average, and cash otherwise. No signal is produced before the slow
 * window is full. A signal at index i executes at price i+1, never at price i.
 * Buys invest all cash, including fees. Sells liquidate the complete position.
 * Any position remaining at the end is marked to market without a forced sale.
 * Empty input returns the initial cash and an empty history.
 *
 * @param prices Positive, finite closes in chronological order. Each close is one observation.
 * @param config Windows, starting balance, and commission rate.
 * @return Equity history, fills, total return, and maximum drawdown.
 * @throws std::invalid_argument If prices or configuration are invalid.
 * @throws std::overflow_error If an accounting result cannot fit in a double.
 */
Result run(const std::vector<double> &prices, const Config &config = {});

} // namespace backtest
