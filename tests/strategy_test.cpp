#include "backtest/backtester.hpp"

#include <gtest/gtest.h>

#include <limits>
#include <numeric>
#include <stdexcept>
#include <vector>

namespace {

using backtest::Position;

TEST(Strategy, MovingAverageMatchesDirectWindowCalculation) {
    const std::vector<double> closes{12, 12, 12, 12, 12, 15, 16, 3, 10, 11, 12, 13, 14};
    for (std::size_t fast = 1; fast < 5; ++fast) {
        for (std::size_t slow = fast + 1; slow <= 5; ++slow) {
            auto signal = backtest::moving_average_cross(fast, slow);
            for (std::size_t i = 0; i < closes.size(); ++i) {
                auto expected = Position::Cash;
                if (i + 1 >= slow) {
                    const auto end = closes.begin() + i + 1;
                    const auto fast_mean = std::accumulate(end - fast, end, 0.0) / fast;
                    const auto slow_mean = std::accumulate(end - slow, end, 0.0) / slow;
                    expected = fast_mean > slow_mean ? Position::Long : Position::Cash;
                }
                EXPECT_EQ(signal(closes[i]), expected)
                    << "fast=" << fast << ", slow=" << slow << ", step=" << i;
            }
        }
    }
}

TEST(Strategy, ShortSeriesWithLargeWindowStaysInCash) {
    const auto strategy =
        backtest::moving_average_cross(1, std::numeric_limits<std::size_t>::max());
    EXPECT_TRUE(backtest::run_strategy({10, 20, 30}, strategy).trades.empty());
}

TEST(Strategy, LargePricesNeverProduceASignalFromAnInfiniteSum) {
    auto strategy = backtest::moving_average_cross(1, 2);
    const double price = std::numeric_limits<double>::max();
    EXPECT_EQ(strategy(price), Position::Cash);
    if (std::numeric_limits<long double>::max_exponent ==
        std::numeric_limits<double>::max_exponent) {
        EXPECT_THROW(strategy(price), std::overflow_error);
    } else {
        EXPECT_EQ(strategy(price), Position::Cash);
    }
}

TEST(Strategy, ReusingStrategyStartsRunsFromSameState) {
    const auto strategy = backtest::moving_average_cross(1, 2);
    const std::vector<double> closes{100, 110, 200, 220};
    const auto first = backtest::run_strategy(closes, strategy);
    const auto second = backtest::run_strategy(closes, strategy);
    EXPECT_EQ(first.equity_curve, second.equity_curve);
    ASSERT_EQ(second.trades.size(), 1U);
    EXPECT_EQ(second.trades.front().index, 2U);
}

TEST(Strategy, BuyAndHoldUsesNextCloseAndPaysOneFee) {
    const auto result =
        backtest::run_strategy({100, 110, 200, 220}, backtest::buy_and_hold, {1000, 0.01});
    ASSERT_EQ(result.trades.size(), 1U);
    const auto &buy = result.trades.front();
    EXPECT_EQ(buy.index, 1U);
    EXPECT_EQ(buy.side, backtest::Side::Buy);
    EXPECT_DOUBLE_EQ(buy.price, 110);
    EXPECT_NEAR(buy.commission, 1000 - 1000 / 1.01, 1e-10);
    EXPECT_NEAR(result.final_equity, 2000 / 1.01, 1e-9);
    EXPECT_NEAR(result.max_drawdown, 1 - 1 / 1.01, 1e-12);
}

TEST(Strategy, SingleCloseLeavesBuyAndHoldInCash) {
    const auto result = backtest::run_strategy({100}, backtest::buy_and_hold, {1000, 0});
    EXPECT_TRUE(result.trades.empty());
    EXPECT_DOUBLE_EQ(result.final_equity, 1000);
}

TEST(Strategy, CustomSignalUsesSameExecutionAndAccounting) {
    const auto below_100 = [](double close) {
        return close < 100 ? Position::Long : Position::Cash;
    };
    const auto result = backtest::run_strategy({90, 100, 150}, below_100, {1000, 0});
    ASSERT_EQ(result.trades.size(), 2U);
    EXPECT_EQ(result.trades[0].index, 1U);
    EXPECT_EQ(result.trades[1].index, 2U);
    EXPECT_EQ(result.equity_curve, (std::vector<double>{1000, 1000, 1500}));
    EXPECT_DOUBLE_EQ(result.total_return, 0.5);
}

TEST(Strategy, RejectsEmptyCallbackAndInvalidExecution) {
    EXPECT_THROW(backtest::run_strategy({}, {}), std::invalid_argument);
    EXPECT_THROW(backtest::run_strategy({}, backtest::buy_and_hold, {1000, 1}),
                 std::invalid_argument);
}

} // namespace
