#include "eval/hand_evaluator.h"

#include <gtest/gtest.h>

namespace poker {
namespace {

TEST(HandEvaluatorTest, PairBeatsHighCard) {
    const std::array<Card, 5> pair{
        Card(Rank::Ace, Suit::Spades), Card(Rank::Ace, Suit::Hearts), Card(Rank::King, Suit::Clubs),
        Card(Rank::Queen, Suit::Diamonds), Card(Rank::Jack, Suit::Spades)};
    const std::array<Card, 5> high{
        Card(Rank::Ace, Suit::Clubs), Card(Rank::King, Suit::Spades), Card(Rank::Queen, Suit::Hearts),
        Card(Rank::Jack, Suit::Diamonds), Card(Rank::Nine, Suit::Clubs)};
    EXPECT_GT(evaluate_five(pair), evaluate_five(high));
}

TEST(HandEvaluatorTest, WheelStraight) {
    const std::array<Card, 5> wheel{
        Card(Rank::Ace, Suit::Clubs), Card(Rank::Two, Suit::Diamonds), Card(Rank::Three, Suit::Hearts),
        Card(Rank::Four, Suit::Spades), Card(Rank::Five, Suit::Clubs)};
    const std::array<Card, 7> seven{
        Card(Rank::Ace, Suit::Clubs), Card(Rank::King, Suit::Diamonds), Card(Rank::Two, Suit::Hearts),
        Card(Rank::Three, Suit::Spades), Card(Rank::Four, Suit::Clubs), Card(Rank::Five, Suit::Diamonds),
        Card(Rank::Nine, Suit::Hearts)};
    const HandScore score = evaluate_seven(seven);
    EXPECT_GT(score, 0u);
    EXPECT_GT(score, evaluate_five(wheel));
}

TEST(HandEvaluatorTest, FlushBeatsStraight) {
    const std::array<Card, 5> flush{
        Card(Rank::Ace, Suit::Hearts), Card(Rank::Nine, Suit::Hearts), Card(Rank::Seven, Suit::Hearts),
        Card(Rank::Four, Suit::Hearts), Card(Rank::Two, Suit::Hearts)};
    const std::array<Card, 5> straight{
        Card(Rank::Six, Suit::Clubs), Card(Rank::Five, Suit::Diamonds), Card(Rank::Four, Suit::Spades),
        Card(Rank::Three, Suit::Hearts), Card(Rank::Two, Suit::Clubs)};
    EXPECT_GT(evaluate_five(flush), evaluate_five(straight));
}

}  // namespace
}  // namespace poker
