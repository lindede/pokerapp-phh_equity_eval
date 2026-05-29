#include "card/deck.h"

#include <cctype>

namespace poker {

int rank_index(char c) {
    const char u = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    switch (u) {
        case '2': return 0;
        case '3': return 1;
        case '4': return 2;
        case '5': return 3;
        case '6': return 4;
        case '7': return 5;
        case '8': return 6;
        case '9': return 7;
        case 'T': return 8;
        case 'J': return 9;
        case 'Q': return 10;
        case 'K': return 11;
        case 'A': return 12;
        default: return -1;
    }
}

char rank_char(Rank r) {
    static constexpr char k_chars[] = "23456789TJQKA";
    return k_chars[static_cast<int>(r)];
}

std::optional<Rank> parse_rank_char(char c) {
    const int idx = rank_index(c);
    if (idx < 0) {
        return std::nullopt;
    }
    return static_cast<Rank>(idx);
}

std::optional<Suit> parse_suit_char(char c) {
    const char u = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    switch (u) {
        case 'c': return Suit::Clubs;
        case 'd': return Suit::Diamonds;
        case 'h': return Suit::Hearts;
        case 's': return Suit::Spades;
        default: return std::nullopt;
    }
}

std::optional<Card> Card::from_string(std::string_view s) {
    if (s.size() != 2) {
        return std::nullopt;
    }
    const auto rank = parse_rank_char(s[0]);
    const auto suit = parse_suit_char(s[1]);
    if (!rank || !suit) {
        return std::nullopt;
    }
    return Card(*rank, *suit);
}

std::string Card::to_string() const {
    std::string out;
    out += rank_char(rank());
    switch (suit()) {
        case Suit::Clubs: out += 'c'; break;
        case Suit::Diamonds: out += 'd'; break;
        case Suit::Hearts: out += 'h'; break;
        case Suit::Spades: out += 's'; break;
    }
    return out;
}

int CardMask::count() const {
    int n = 0;
    uint64_t b = bits;
    while (b) {
        n += static_cast<int>(b & 1);
        b >>= 1;
    }
    return n;
}

std::optional<HoleCards> parse_hole_cards(std::string_view s) {
    if (s.size() != 4) {
        return std::nullopt;
    }
    const auto c1 = Card::from_string(s.substr(0, 2));
    const auto c2 = Card::from_string(s.substr(2, 2));
    if (!c1 || !c2 || *c1 == *c2) {
        return std::nullopt;
    }
    if (*c1 < *c2) {
        return HoleCards{*c2, *c1};
    }
    return HoleCards{*c1, *c2};
}

std::string hole_cards_to_string(const HoleCards& hand) {
    Card hi = hand.first;
    Card lo = hand.second;
    if (lo.index() > hi.index()) {
        std::swap(hi, lo);
    }
    return hi.to_string() + lo.to_string();
}

std::string hole_cards_to_abbrev(const HoleCards& hand) {
    const Rank r1 = hand.first.rank();
    const Rank r2 = hand.second.rank();
    const bool suited = hand.first.suit() == hand.second.suit();
    const Rank hi = r1 >= r2 ? r1 : r2;
    const Rank lo = r1 >= r2 ? r2 : r1;
    if (hi == lo) {
        return std::string{rank_char(hi), rank_char(hi)};
    }
    std::string out{rank_char(hi), rank_char(lo)};
    out += suited ? 's' : 'o';
    return out;
}

std::vector<Card> all_cards() {
    std::vector<Card> cards;
    cards.reserve(k_deck_size);
    for (int r = 0; r < k_num_ranks; ++r) {
        for (int s = 0; s < k_num_suits; ++s) {
            cards.emplace_back(static_cast<Rank>(r), static_cast<Suit>(s));
        }
    }
    return cards;
}

std::vector<HoleCards> all_hole_combos(const CardMask& dead) {
    std::vector<HoleCards> combos;
    combos.reserve(1326);
    const auto cards = all_cards();
    for (size_t i = 0; i < cards.size(); ++i) {
        if (dead.has(cards[i])) {
            continue;
        }
        for (size_t j = i + 1; j < cards.size(); ++j) {
            if (dead.has(cards[j])) {
                continue;
            }
            combos.emplace_back(cards[i], cards[j]);
        }
    }
    return combos;
}

std::optional<std::vector<Card>> parse_board(std::string_view s) {
    if (s.empty()) {
        return std::vector<Card>{};
    }
    if (s.size() % 2 != 0 || s.size() > 10) {
        return std::nullopt;
    }
    std::vector<Card> board;
    CardMask seen;
    for (size_t i = 0; i < s.size(); i += 2) {
        const auto card = Card::from_string(s.substr(i, 2));
        if (!card || seen.has(*card)) {
            return std::nullopt;
        }
        seen.add(*card);
        board.push_back(*card);
    }
    return board;
}

}  // namespace poker
