#pragma once

#include "cli/hand_names.h"

#include <array>
#include <pokerstove/peval/PokerHandEvaluation.h>
#include <pokerstove/peval/PokerHandEvaluator.h>
#include <vector>

namespace poker {

struct HandDistributionState {
    size_t hero_index = 0;
    std::array<double, kHoldemHandTypeCount> hero_type_weight{};
    std::array<double, kHoldemHandTypeCount> beats_hero_type_weight{};
    double hero_total_weight = 0.0;
    double beats_hero_total_weight = 0.0;

    void record(const std::vector<pokerstove::PokerHandEvaluation>& evals,
                const std::vector<pokerstove::EquityResult>& iteration, double weight);

    std::array<double, kHoldemHandTypeCount> normalized_hero() const;
    std::array<double, kHoldemHandTypeCount> normalized_beats_hero() const;
};

}  // namespace poker
