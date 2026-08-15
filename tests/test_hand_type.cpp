#include "eval/hand_type.h"

#include "card/deck.h"

#include <gtest/gtest.h>

#include <string>

namespace poker {
namespace {

HoleCards must_hole(std::string_view s) {
    auto h = parse_hole_cards(s);
    EXPECT_TRUE(h.has_value());
    return *h;
}

std::vector<Card> must_board(std::string_view s) {
    auto b = parse_board(s);
    EXPECT_TRUE(b.has_value());
    return *b;
}

bool has_draw(const HandTypeResult& r, std::string_view code) {
    for (const auto& c : r.draw_codes) {
        if (c == code) {
            return true;
        }
    }
    return false;
}

TEST(HandTypeTest, PairOnFlop) {
    const auto r = evaluate_hand_type(must_hole("AsKh"), must_board("Ah2d9c"));
    EXPECT_EQ(r.made_index, 1u);
    EXPECT_EQ(r.made_name, "一对");
}

TEST(HandTypeTest, FlushOnRiver) {
    // 5 心、无顺：同花
    const auto r = evaluate_hand_type(must_hole("AsKh"), must_board("Ah2h3h7h9c"));
    EXPECT_EQ(r.made_index, 5u);
    EXPECT_EQ(r.made_name, "同花");
    EXPECT_TRUE(r.draws.empty());
}

TEST(HandTypeTest, FlushDrawNotMadeFlush) {
    // 4 心：Kh+Ah+2h+9h → 听花，尚未成同花
    const auto r = evaluate_hand_type(must_hole("AsKh"), must_board("Ah2h9h"));
    EXPECT_NE(r.made_index, 5u);
    EXPECT_TRUE(has_draw(r, "flush_draw"));
    EXPECT_FALSE(has_draw(r, "backdoor_flush"));
}

TEST(HandTypeTest, BackdoorFlushOnFlop) {
    // 3 心：Kh+Ah+2h → 后门花
    const auto r = evaluate_hand_type(must_hole("AsKh"), must_board("Ah2h9c"));
    EXPECT_TRUE(has_draw(r, "backdoor_flush"));
    EXPECT_FALSE(has_draw(r, "flush_draw"));
}

TEST(HandTypeTest, NoFlushHallucinationOnRainbow) {
    const auto r = evaluate_hand_type(must_hole("AsKd"), must_board("2h3c7d"));
    EXPECT_FALSE(has_draw(r, "flush_draw"));
    for (const auto& d : r.draws) {
        EXPECT_NE(d, "听花");
    }
}

TEST(HandTypeTest, FullHouse) {
    const auto r = evaluate_hand_type(must_hole("AsAh"), must_board("AdKcKh2c3d"));
    EXPECT_EQ(r.made_index, 6u);
    EXPECT_EQ(r.made_name, "葫芦");
}

TEST(HandTypeTest, PreflopPair) {
    const auto r = evaluate_hand_type(must_hole("AsAh"), {});
    EXPECT_EQ(r.made_index, 1u);
    EXPECT_TRUE(r.draws.empty());
}

}  // namespace
}  // namespace poker
