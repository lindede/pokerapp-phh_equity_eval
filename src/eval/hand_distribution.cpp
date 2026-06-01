#include "eval/hand_distribution.h"

namespace poker {

void HandDistributionState::record(const std::vector<pokerstove::PokerHandEvaluation>& evals,
                                   const std::vector<pokerstove::EquityResult>& iteration, double weight) {
    if (hero_index >= evals.size() || hero_index >= iteration.size()) {
        return;
    }

    const size_t hero_type = holdem_hand_type_index(evals[hero_index].high());
    hero_type_weight[hero_type] += weight;
    hero_total_weight += weight;

    const double hero_share = iteration[hero_index].winShares + iteration[hero_index].tieShares;
    if (hero_share > 0.0) {
        return;
    }

    beats_hero_total_weight += weight;
    for (size_t i = 0; i < iteration.size(); ++i) {
        if (i == hero_index) {
            continue;
        }
        const double share = iteration[i].winShares + iteration[i].tieShares;
        if (share <= 0.0) {
            continue;
        }
        const size_t winner_type = holdem_hand_type_index(evals[i].high());
        beats_hero_type_weight[winner_type] += weight * share;
    }
}

std::array<double, kHoldemHandTypeCount> HandDistributionState::normalized_hero() const {
    std::array<double, kHoldemHandTypeCount> out{};
    if (hero_total_weight <= 0.0) {
        return out;
    }
    for (size_t i = 0; i < kHoldemHandTypeCount; ++i) {
        out[i] = hero_type_weight[i] / hero_total_weight;
    }
    return out;
}

std::array<double, kHoldemHandTypeCount> HandDistributionState::normalized_beats_hero() const {
    std::array<double, kHoldemHandTypeCount> out{};
    if (beats_hero_total_weight <= 0.0) {
        return out;
    }
    for (size_t i = 0; i < kHoldemHandTypeCount; ++i) {
        out[i] = beats_hero_type_weight[i] / beats_hero_total_weight;
    }
    return out;
}

}  // namespace poker
