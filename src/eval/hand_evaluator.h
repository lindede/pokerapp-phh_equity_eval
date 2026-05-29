#pragma once

#include "card/card.h"

#include <array>
#include <cstdint>

namespace poker {

using HandScore = uint64_t;

HandScore evaluate_five(const std::array<Card, 5>& cards);
HandScore evaluate_seven(const std::array<Card, 7>& cards);
int compare_hands(HandScore a, HandScore b);

}  // namespace poker
