#pragma once

#include "eval/equity_calc.h"

#include <string>
#include <vector>

namespace poker {

struct EquityCommandOptions {
    std::vector<std::string> hands;
    std::string board;
    std::string batch_file;
    int mc_samples{0};
    bool json{false};
    bool call{false};
    bool hd_bhd{false};
    bool quiet{false};
    bool help{false};
};

struct BatchTask {
    std::vector<std::string> seat_specs;
    std::string board;
    int line_number{0};
};

struct ParseError {
    std::string message;
    int exit_code{1};
};

void print_equity_help();
EquityCommandOptions parse_equity_args(int argc, char** argv);
std::vector<BatchTask> parse_batch_file(const std::string& path);
std::vector<std::string> split_seat_specs(std::string_view hands);

}  // namespace poker
