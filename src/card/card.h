#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace poker {

constexpr int k_num_ranks = 13;
constexpr int k_num_suits = 4;
constexpr int k_deck_size = 52;

enum class Suit : uint8_t { Clubs = 0, Diamonds = 1, Hearts = 2, Spades = 3 };

enum class Rank : uint8_t {
    Two = 0,
    Three,
    Four,
    Five,
    Six,
    Seven,
    Eight,
    Nine,
    Ten,
    Jack,
    Queen,
    King,
    Ace
};

class Card {
public:
    Card() = default;
    constexpr Card(Rank rank, Suit suit) : index_(static_cast<uint8_t>(rank) * 4 + static_cast<uint8_t>(suit)) {}

    static std::optional<Card> from_string(std::string_view s);
    std::string to_string() const;

    constexpr Rank rank() const { return static_cast<Rank>(index_ / 4); }
    constexpr Suit suit() const { return static_cast<Suit>(index_ % 4); }
    constexpr uint8_t index() const { return index_; }
    constexpr bool operator==(const Card& other) const { return index_ == other.index_; }
    constexpr bool operator!=(const Card& other) const { return index_ != other.index_; }
    constexpr bool operator<(const Card& other) const { return index_ < other.index_; }

private:
    uint8_t index_{0};
};

using HoleCards = std::pair<Card, Card>;

struct CardMask {
    uint64_t bits{0};

    void add(Card c) { bits |= (1ULL << c.index()); }
    bool has(Card c) const { return (bits & (1ULL << c.index())) != 0; }
    bool has_conflict(const CardMask& other) const { return (bits & other.bits) != 0; }
    int count() const;
};

int rank_index(char c);
char rank_char(Rank r);
std::optional<Rank> parse_rank_char(char c);
std::optional<Suit> parse_suit_char(char c);

std::optional<HoleCards> parse_hole_cards(std::string_view s);
std::string hole_cards_to_string(const HoleCards& hand);
std::string hole_cards_to_abbrev(const HoleCards& hand);

}  // namespace poker
