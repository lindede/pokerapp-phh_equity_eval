#include "eval/hand_evaluator.h"

#include <pokerstove/peval/Card.h>
#include <pokerstove/peval/CardSet.h>
#include <pokerstove/peval/PokerEvaluation.h>
#include <pokerstove/peval/Rank.h>

namespace poker {
namespace {

uint8_t to_pokerstove_code(Card card) {
    return static_cast<uint8_t>(static_cast<int>(card.rank()) +
                                static_cast<int>(card.suit()) * pokerstove::Rank::NUM_RANK);
}

pokerstove::CardSet to_card_set(const Card* cards, size_t count) {
    pokerstove::CardSet set;
    for (size_t i = 0; i < count; ++i) {
        set.insert(pokerstove::Card(to_pokerstove_code(cards[i])));
    }
    return set;
}

HandScore evaluate_card_set(const pokerstove::CardSet& cards) {
    return static_cast<HandScore>(cards.evaluateHigh().code());
}

}  // namespace

HandScore evaluate_five(const std::array<Card, 5>& cards) {
    return evaluate_card_set(to_card_set(cards.data(), cards.size()));
}

HandScore evaluate_seven(const std::array<Card, 7>& cards) {
    return evaluate_card_set(to_card_set(cards.data(), cards.size()));
}

int compare_hands(HandScore a, HandScore b) {
    if (a < b) {
        return -1;
    }
    if (a > b) {
        return 1;
    }
    return 0;
}

}  // namespace poker
