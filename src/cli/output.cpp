#include "cli/output.h"

#include <iomanip>
#include <sstream>

namespace poker {

std::string method_to_string(CalcMethod method) {
    switch (method) {
        case CalcMethod::Exact:
            return "exact";
        case CalcMethod::MonteCarlo:
            return "mc";
    }
    return "unknown";
}

std::string mode_to_string(EquityMode mode) {
    switch (mode) {
        case EquityMode::Exact:
            return "exact";
        case EquityMode::Wildcard:
            return "wildcard";
        case EquityMode::Range:
            return "range";
        case EquityMode::Mixed:
            return "mixed";
    }
    return "unknown";
}

std::string board_to_string(const std::vector<Card>& board) {
    std::ostringstream oss;
    for (const Card& c : board) {
        oss << c.to_string();
    }
    return oss.str();
}

void print_equity_call(const EquityResult& result) {
    std::cout << std::fixed << std::setprecision(3);
    for (size_t i = 0; i < result.equities.size(); ++i) {
        if (i > 0) {
            std::cout << ' ';
        }
        std::cout << (result.equities[i] * 100.0) << '%';
    }
    std::cout << '\n';
}

void print_equity_hd_hhd(const HdHhdResult& result) {
    std::cout << std::fixed << std::setprecision(3);
    const EquityResult& equity = result.equity;
    for (size_t i = 0; i < equity.equities.size(); ++i) {
        if (i > 0) {
            std::cout << ' ';
        }
        std::cout << (equity.equities[i] * 100.0) << '%';
    }
    for (size_t i = 0; i < kHoldemHandTypeCount; ++i) {
        std::cout << ' ' << (result.hero_hand_type[i] * 100.0) << '%';
    }
    for (size_t i = 0; i < kHoldemHandTypeCount; ++i) {
        std::cout << ' ' << (result.beats_hero_hand_type[i] * 100.0) << '%';
    }
    std::cout << '\n';
}

void print_equity_text(const EquityResult& result, const std::vector<Card>& board, bool quiet) {
    if (!quiet) {
        std::cout << "method: " << method_to_string(result.method) << '\n';
        std::cout << "mode: " << mode_to_string(result.mode) << '\n';
        if (result.method == CalcMethod::MonteCarlo) {
            std::cout << "samples: " << result.samples << '\n';
        }
        std::cout << "players: " << result.hands.size() << '\n';
        std::cout << "board: " << board_to_string(board) << '\n';
    }
    for (size_t i = 0; i < result.hands.size(); ++i) {
        std::cout << "seat " << (i + 1) << " [" << result.hands[i] << "]: "
                  << std::fixed << std::setprecision(3) << (result.equities[i] * 100.0) << "%\n";
    }
    if (!quiet) {
        std::cout << "elapsed_ms: " << result.elapsed.count() << '\n';
    }
}

void print_equity_json(const EquityResult& result, const std::vector<Card>& board) {
    std::cout << "{\n";
    std::cout << "  \"method\": \"" << method_to_string(result.method) << "\",\n";
    std::cout << "  \"mode\": \"" << mode_to_string(result.mode) << "\",\n";
    if (result.method == CalcMethod::MonteCarlo) {
        std::cout << "  \"samples\": " << result.samples << ",\n";
    }
    std::cout << "  \"players\": " << result.hands.size() << ",\n";
    std::cout << "  \"board\": \"" << board_to_string(board) << "\",\n";
    std::cout << "  \"hands\": [";
    for (size_t i = 0; i < result.hands.size(); ++i) {
        if (i > 0) {
            std::cout << ", ";
        }
        std::cout << '"' << result.hands[i] << '"';
    }
    std::cout << "],\n";
    std::cout << std::fixed << std::setprecision(6);
    std::cout << "  \"equities\": [";
    for (size_t i = 0; i < result.equities.size(); ++i) {
        if (i > 0) {
            std::cout << ", ";
        }
        std::cout << result.equities[i];
    }
    std::cout << "],\n";
    std::cout << "  \"elapsed_ms\": " << result.elapsed.count() << "\n";
    std::cout << "}\n";
}

}  // namespace poker
