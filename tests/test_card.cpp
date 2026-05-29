#include "card/card.h"
#include "card/deck.h"

#include <gtest/gtest.h>

namespace poker {
namespace {

TEST(CardTest, ParseCard) {
    const auto ac = Card::from_string("Ac");
    ASSERT_TRUE(ac);
    EXPECT_EQ(ac->rank(), Rank::Ace);
    EXPECT_EQ(ac->suit(), Suit::Clubs);
}

TEST(CardTest, ParseHoleCards) {
    const auto hand = parse_hole_cards("AcAs");
    ASSERT_TRUE(hand);
    EXPECT_EQ(hole_cards_to_string(*hand), "AcAs");
}

TEST(DeckTest, ParseBoard) {
    const auto board = parse_board("5c8s9h");
    ASSERT_TRUE(board);
    ASSERT_EQ(board->size(), 3u);
}

TEST(DeckTest, RejectDuplicateBoardCard) {
    EXPECT_FALSE(parse_board("AcAdAh"));
}

TEST(DeckTest, AllHoleCombosCount) {
    CardMask dead;
    const auto combos = all_hole_combos(dead);
    EXPECT_EQ(combos.size(), 1326u);
}

}  // namespace
}  // namespace poker
