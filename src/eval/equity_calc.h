#pragma once

#include "card/card.h"

#include <chrono>
#include <string>
#include <vector>

namespace poker {

enum class EquityMode { Exact, Wildcard, Range, Mixed };

enum class CalcMethod { Exact, MonteCarlo };

struct EquityRequest {
    std::vector<std::string> seat_specs;
    std::vector<Card> board;
    int mc_samples{0};
};

struct EquityResult {
    CalcMethod method{CalcMethod::Exact};
    EquityMode mode{EquityMode::Exact};
    std::vector<std::string> hands;
    std::vector<double> equities;
    int samples{0};
    std::chrono::milliseconds elapsed{0};
};

struct EquityError {
    std::string message;
};

EquityResult calculate_equity(const EquityRequest& request);
EquityMode detect_mode(const std::vector<std::string>& seat_specs);

}  // namespace poker
