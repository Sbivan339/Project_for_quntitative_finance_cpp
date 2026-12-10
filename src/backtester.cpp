#include "backtest/backtester.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace backtest {
namespace {

double as_double(long double value) {
    if (!std::isfinite(value) || std::abs(value) > std::numeric_limits<double>::max()) {
        throw std::overflow_error("Portfolio value exceeds the double range");
    }
    return static_cast<double>(value);
}

void validate(const ExecutionConfig &config) {
    if (!std::isfinite(config.initial_cash) || config.initial_cash <= 0.0) {
        throw std::invalid_argument("Initial cash must be positive and finite");
    }
    if (!std::isfinite(config.commission_rate) || config.commission_rate < 0.0 ||
        config.commission_rate >= 1.0) {
        throw std::invalid_argument("Commission rate must be in [0, 1)");
    }
}

} // namespace

Result run_strategy(const std::vector<double> &prices, Strategy strategy,
                    const ExecutionConfig &execution) {
    validate(execution);
    if (!strategy) {
        throw std::invalid_argument("A strategy is required");
    }
    Result result;
    result.final_equity = execution.initial_cash;
    result.equity_curve.reserve(prices.size());

    long double cash = execution.initial_cash;
    long double quantity = 0.0L;
    long double peak = cash;
    const long double fee_rate = execution.commission_rate;
    Position target = Position::Cash;

    for (std::size_t i = 0; i < prices.size(); ++i) {
        const long double price = prices[i];
        if (!std::isfinite(price) || price <= 0.0L) {
            throw std::invalid_argument("Every price must be positive and finite");
        }
        // This fill uses the target set at the previous close.
        if (target == Position::Long && quantity == 0.0L) {
            const long double bought = (cash / price) / (1.0L + fee_rate);
            const long double fee = bought * price * fee_rate;
            result.trades.push_back({i, Side::Buy, prices[i], as_double(bought), as_double(fee)});
            quantity = bought;
            cash = 0.0L;
        } else if (target == Position::Cash && quantity > 0.0L) {
            const long double gross = quantity * price;
            const long double fee = gross * fee_rate;
            result.trades.push_back(
                {i, Side::Sell, prices[i], as_double(quantity), as_double(fee)});
            cash = gross - fee;
            quantity = 0.0L;
        }

        const long double equity = cash + quantity * price;
        result.equity_curve.push_back(as_double(equity));
        peak = std::max(peak, equity);
        result.max_drawdown = std::max(result.max_drawdown, as_double((peak - equity) / peak));

        target = strategy(prices[i]);
    }

    if (!result.equity_curve.empty()) {
        result.final_equity = result.equity_curve.back();
    }
    result.total_return =
        as_double(static_cast<long double>(result.final_equity) / execution.initial_cash - 1.0L);
    return result;
}

Result run(const std::vector<double> &prices, const Config &config) {
    return run_strategy(prices, moving_average_cross(config.fast_window, config.slow_window),
                        {config.initial_cash, config.commission_rate});
}

} // namespace backtest
