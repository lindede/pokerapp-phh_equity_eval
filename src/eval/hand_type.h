#pragma once

#include "card/card.h"
#include "cli/hand_names.h"

#include <string>
#include <string_view>
#include <vector>

namespace poker {

struct HandTypeResult {
    size_t made_index{0};
    std::string_view made_name;
    std::string hole;
    std::string board;
    size_t board_len{0};
    /** 中文听牌标签：听花 / 后门花 / 两头顺 / 卡顺 / 后门顺 */
    std::vector<std::string> draws;
    /** 稳定英文码：flush_draw / backdoor_flush / oesd / gutshot / backdoor_straight */
    std::vector<std::string> draw_codes;
};

/** 确定性评估当前成牌（含 0–5 张公共牌）；可选听牌标签。 */
HandTypeResult evaluate_hand_type(const HoleCards& hole, const std::vector<Card>& board);

std::vector<std::string_view> holdem_draw_names();

int run_hand_type_command(int argc, char** argv);

}  // namespace poker
