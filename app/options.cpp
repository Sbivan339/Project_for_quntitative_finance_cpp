#include "options.hpp"

#include <charconv>
#include <cmath>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <string_view>

namespace cli {
namespace {

std::size_t parse_window(std::string_view text, const std::string &option) {
    std::size_t value = 0;
    const char *end = text.data() + text.size();
    const auto parsed = std::from_chars(text.data(), end, value);
    if (parsed.ec != std::errc{} || parsed.ptr != end || value == 0) {
        throw std::invalid_argument(option + " requires a positive integer");
    }
    return value;
}

double parse_amount(const std::string &text, const std::string &option) {
    std::istringstream input(text);
    input.imbue(std::locale::classic());
    double value = 0.0;
    if (!(input >> value) || !input.eof() || !std::isfinite(value)) {
        throw std::invalid_argument(option + " requires a finite number");
    }
    return value;
}

} // namespace

Options parse_options(int argc, char *argv[]) {
    Options options;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        const auto next_value = [&]() -> const char * {
            if (i + 1 == argc) {
                throw std::invalid_argument("Missing value for " + arg);
            }
            return argv[++i];
        };
        if (arg == "--help") {
            options.help = true;
            return options;
        }
        if (arg == "--compare") {
            options.compare = true;
        } else if (arg == "--trades") {
            options.trades = true;
        } else if (arg == "--fast") {
            options.config.fast_window = parse_window(next_value(), arg);
        } else if (arg == "--slow") {
            options.config.slow_window = parse_window(next_value(), arg);
        } else if (arg == "--cash") {
            options.config.initial_cash = parse_amount(next_value(), arg);
        } else if (arg == "--fee") {
            options.config.commission_rate = parse_amount(next_value(), arg);
        } else if (arg != "-" && !arg.empty() && arg.front() == '-') {
            throw std::invalid_argument("Unknown option: " + arg);
        } else if (options.input) {
            throw std::invalid_argument("Expected one input file");
        } else {
            options.input = arg;
        }
    }
    return options;
}

} // namespace cli
