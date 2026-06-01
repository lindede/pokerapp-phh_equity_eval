#pragma once

#include <pokerstove/peval/PokerEvaluation.h>

#include <cstddef>
#include <string_view>
#include <vector>

namespace poker {

inline constexpr size_t kHoldemHandTypeCount = 10;

std::vector<std::string_view> holdem_hand_distribution_names();

size_t holdem_hand_type_index(const pokerstove::PokerEvaluation& eval);

int run_hd_names_command(int argc, char** argv);

}  // namespace poker
