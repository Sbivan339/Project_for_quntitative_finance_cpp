#pragma once

#include "backtest/backtester.hpp"

#include <optional>
#include <string>

namespace cli {

struct Options {
    std::optional<std::string> input;
    backtest::Config config;
    bool compare = false;
    bool trades = false;
    bool help = false;
};

Options parse_options(int argc, char *argv[]);

} // namespace cli
