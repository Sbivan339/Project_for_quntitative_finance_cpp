#include "backtest/strategy.hpp"

#include <cmath>
#include <deque>
#include <stdexcept>

namespace backtest {
namespace {

class MovingAverageCross {
  public:
    MovingAverageCross(std::size_t fast, std::size_t slow) : fast_(fast), slow_(slow) {
        if (fast == 0 || fast >= slow) {
            throw std::invalid_argument("Windows must satisfy 0 < fast < slow");
        }
    }

    Position operator()(double close) {
        // Both sums use the same history; the fast window starts farther to the right.
        if (history_.size() >= fast_) {
            fast_sum_ -= history_[history_.size() - fast_];
        }
        if (history_.size() == slow_) {
            slow_sum_ -= history_.front();
            history_.pop_front();
        }
        history_.push_back(close);
        fast_sum_ += close;
        slow_sum_ += close;
        if (!std::isfinite(fast_sum_) || !std::isfinite(slow_sum_)) {
            throw std::overflow_error("Moving-average window sum exceeds the numeric range");
        }

        if (history_.size() < slow_) {
            return Position::Cash;
        }
        return fast_sum_ / fast_ > slow_sum_ / slow_ ? Position::Long : Position::Cash;
    }

  private:
    std::size_t fast_;
    std::size_t slow_;
    std::deque<double> history_;
    long double fast_sum_ = 0;
    long double slow_sum_ = 0;
};

} // namespace

Strategy moving_average_cross(std::size_t fast_window, std::size_t slow_window) {
    return MovingAverageCross(fast_window, slow_window);
}

Position buy_and_hold(double /*close*/) { return Position::Long; }

} // namespace backtest
