#pragma once

#include "card/card.h"

#include <string>
#include <string_view>
#include <vector>

namespace poker {

struct RangeParseError {
    std::string message;
};

std::vector<HoleCards> expand_range_expr(std::string_view expr, const CardMask& dead);
std::vector<HoleCards> expand_range_brace(std::string_view inner, const CardMask& dead);

}  // namespace poker
