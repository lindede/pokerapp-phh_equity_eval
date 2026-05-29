#pragma once

#include "card/card.h"

#include <optional>
#include <string_view>
#include <vector>

namespace poker {

std::vector<Card> all_cards();
std::vector<HoleCards> all_hole_combos(const CardMask& dead);
std::optional<std::vector<Card>> parse_board(std::string_view s);

}  // namespace poker
