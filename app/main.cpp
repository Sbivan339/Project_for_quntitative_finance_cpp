#include "options.hpp"

#include "backtest/backtester.hpp"
#include "backtest/csv.hpp"

#include <exception>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string_view>

namespace {

constexpr std::string_view usage = R"(Usage: backtest_cli [prices.csv | -] [options]

Input: CSV with a close or date,close header. Use - for standard input.
Omit the input to run a built-in example.

  --fast N       Fast moving-average window (default 3)
  --slow N       Slow moving-average window (default 5)
  --cash AMOUNT  Initial cash (default 10000)
  --fee RATE     Fee per fill as a fraction of value (default 0.001)
  --compare      Show moving average and buy-and-hold side by side
  --trades       Print the fills for each reported strategy
  --help         Show this message
)";

backtest::PriceSeries load_prices(const std::optional<std::string> &path) {
    if (!path) {
        return {{100, 101, 102, 103, 104, 105, 106, 105, 103, 101, 100, 102, 104, 106, 108, 110},
                {}};
    }
    if (*path == "-") {
        return backtest::read_series(std::cin);
    }
    std::ifstream input(*path);
    if (!input) {
        throw std::runtime_error("Cannot open price file: " + *path);
    }
    return backtest::read_series(input);
}

void print_summary(const backtest::Result &result) {
    std::cout << "Final equity: " << result.final_equity << '\n'
              << "Total return: " << result.total_return * 100.0 << "%\n"
              << "Maximum drawdown: " << result.max_drawdown * 100.0 << "%\n"
              << "Executed fills: " << result.trades.size() << '\n';
}

void print_comparison(const backtest::Result &moving_average, const backtest::Result &buy_hold) {
    const auto row = [](std::string_view metric, auto first, auto second) {
        std::cout << std::left << std::setw(20) << metric << std::right << std::setw(18) << first
                  << std::setw(18) << second << '\n';
    };
    row("Metric", "Moving average", "Buy and hold");
    row("Final equity", moving_average.final_equity, buy_hold.final_equity);
    row("Total return (%)", moving_average.total_return * 100.0, buy_hold.total_return * 100.0);
    row("Max drawdown (%)", moving_average.max_drawdown * 100.0, buy_hold.max_drawdown * 100.0);
    row("Executed fills", moving_average.trades.size(), buy_hold.trades.size());
}

void print_trades(std::string_view name, const backtest::Result &result,
                  const backtest::PriceSeries &series) {
    std::cout << "\nTrades (" << name << ")\n";
    if (result.trades.empty()) {
        std::cout << "No fills\n";
        return;
    }
    std::cout << (series.dates.empty() ? "step" : "date") << ",side,price,quantity,commission\n"
              << std::defaultfloat << std::setprecision(12);
    for (const auto &fill : result.trades) {
        if (series.dates.empty()) {
            std::cout << fill.index;
        } else {
            std::cout << series.dates[fill.index];
        }
        std::cout << ',' << (fill.side == backtest::Side::Buy ? "BUY" : "SELL") << ',' << fill.price
                  << ',' << fill.quantity << ',' << fill.commission << '\n';
    }
}

} // namespace

int main(int argc, char *argv[]) {
    try {
        const auto options = cli::parse_options(argc, argv);
        if (options.help) {
            std::cout << usage;
            return 0;
        }
        const auto prices = load_prices(options.input);
        const auto moving_average = backtest::run(prices.closes, options.config);
        std::cout << "Prices: " << prices.closes.size() << '\n'
                  << std::fixed << std::setprecision(2);
        if (options.compare) {
            const backtest::ExecutionConfig execution{options.config.initial_cash,
                                                      options.config.commission_rate};
            const auto buy_hold =
                backtest::run_strategy(prices.closes, backtest::buy_and_hold, execution);
            print_comparison(moving_average, buy_hold);
            if (options.trades) {
                print_trades("Moving average", moving_average, prices);
                print_trades("Buy and hold", buy_hold, prices);
            }
        } else {
            print_summary(moving_average);
            if (options.trades) {
                print_trades("Moving average", moving_average, prices);
            }
        }
    } catch (const std::exception &error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
