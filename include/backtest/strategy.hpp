#pragma once

#include <cstddef>
#include <functional>

/** @file strategy.hpp
 * @brief Trading decisions for a single instrument.
 */

namespace backtest {

/** @brief Desired portfolio position at the next close. */
enum class Position { Cash, Long };

/** @brief Takes the current close and returns the position for the next step.
 * A strategy can keep its own price history. Each run takes its strategy by value.
 */
using Strategy = std::function<Position(double)>;

/** @brief Build a strategy that goes long when the fast mean exceeds the slow mean.
 * A running sum outside the numeric range raises std::overflow_error during a run.
 * @param fast_window Number of observations in the fast mean.
 * @param slow_window Number of observations in the slow mean.
 * @return A fresh strategy, initially in cash until the slow window fills.
 * @throws std::invalid_argument Unless 0 < fast_window < slow_window.
 */
Strategy moving_average_cross(std::size_t fast_window, std::size_t slow_window);

/** @brief Request a long position at every step, starting with the first observation. */
Position buy_and_hold(double close);

} // namespace backtest
