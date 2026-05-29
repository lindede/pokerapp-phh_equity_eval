#include "range/range.h"

#include "card/deck.h"

#include <algorithm>
#include <cctype>
#include <set>
#include <stdexcept>

namespace poker {
namespace {

std::string upper(std::string s) {
    for (char& c : s) {
        c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    }
    return s;
}

void add_pair_combos(std::vector<HoleCards>& out, Rank rank) {
    for (int s1 = 0; s1 < k_num_suits; ++s1) {
        for (int s2 = s1 + 1; s2 < k_num_suits; ++s2) {
            out.emplace_back(Card(rank, static_cast<Suit>(s1)), Card(rank, static_cast<Suit>(s2)));
        }
    }
}

void add_suited_combos(std::vector<HoleCards>& out, Rank hi, Rank lo) {
    for (int s = 0; s < k_num_suits; ++s) {
        out.emplace_back(Card(hi, static_cast<Suit>(s)), Card(lo, static_cast<Suit>(s)));
    }
}

void add_offsuit_combos(std::vector<HoleCards>& out, Rank hi, Rank lo) {
    for (int s1 = 0; s1 < k_num_suits; ++s1) {
        for (int s2 = 0; s2 < k_num_suits; ++s2) {
            if (s1 == s2) {
                continue;
            }
            out.emplace_back(Card(hi, static_cast<Suit>(s1)), Card(lo, static_cast<Suit>(s2)));
        }
    }
}

void add_unspecified_combos(std::vector<HoleCards>& out, Rank hi, Rank lo) {
    add_suited_combos(out, hi, lo);
    add_offsuit_combos(out, hi, lo);
}

void dedupe_and_filter(std::vector<HoleCards>& combos, const CardMask& dead) {
    std::set<std::pair<uint8_t, uint8_t>> seen;
    std::vector<HoleCards> filtered;
    filtered.reserve(combos.size());
    for (const auto& combo : combos) {
        if (dead.has(combo.first) || dead.has(combo.second)) {
            continue;
        }
        const uint8_t a = combo.first.index();
        const uint8_t b = combo.second.index();
        const auto key = std::make_pair(std::min(a, b), std::max(a, b));
        if (seen.insert(key).second) {
            filtered.push_back(combo);
        }
    }
    combos.swap(filtered);
}

void expand_single_token(const std::string& token, std::vector<HoleCards>& out) {
    if (token == "*" || token == "ALL") {
        return;
    }

    if (!token.empty() && token[0] == '-') {
        const std::string inner = token.substr(1);
        if (inner.size() == 2 && inner[0] == inner[1]) {
            const auto rank = parse_rank_char(inner[0]);
            if (!rank) {
                throw std::runtime_error("invalid exclusion range: " + token);
            }
            for (int r = static_cast<int>(Rank::Two); r <= static_cast<int>(Rank::Ace); ++r) {
                if (r != static_cast<int>(*rank)) {
                    add_pair_combos(out, static_cast<Rank>(r));
                }
            }
            return;
        }
        throw std::runtime_error("invalid exclusion range: " + token);
    }

    const bool plus = !token.empty() && token.back() == '+';
    const std::string core = plus ? token.substr(0, token.size() - 1) : token;

    if (core.size() == 2 && core[0] == core[1]) {
        const auto rank = parse_rank_char(core[0]);
        if (!rank) {
            throw std::runtime_error("invalid pair range: " + token);
        }
        if (plus) {
            for (int r = static_cast<int>(*rank); r <= static_cast<int>(Rank::Ace); ++r) {
                add_pair_combos(out, static_cast<Rank>(r));
            }
        } else {
            add_pair_combos(out, *rank);
        }
        return;
    }

    if (core.size() == 3) {
        const auto r1 = parse_rank_char(core[0]);
        const auto r2 = parse_rank_char(core[1]);
        if (!r1 || !r2) {
            throw std::runtime_error("invalid hand range: " + token);
        }
        Rank hi = *r1 >= *r2 ? *r1 : *r2;
        Rank lo = *r1 >= *r2 ? *r2 : *r1;
        const char suffix = core[2];
        if (suffix == 's') {
            if (plus) {
                for (int r = static_cast<int>(lo); r <= static_cast<int>(hi) - 1; ++r) {
                    add_suited_combos(out, hi, static_cast<Rank>(r));
                }
            } else {
                add_suited_combos(out, hi, lo);
            }
        } else if (suffix == 'o') {
            if (plus) {
                for (int r = static_cast<int>(lo); r >= static_cast<int>(Rank::Two); --r) {
                    if (static_cast<Rank>(r) == hi) {
                        continue;
                    }
                    add_offsuit_combos(out, hi, static_cast<Rank>(r));
                }
            } else {
                add_offsuit_combos(out, hi, lo);
            }
        } else {
            throw std::runtime_error("invalid hand range suffix: " + token);
        }
        return;
    }

    if (core.size() == 2) {
        const auto r1 = parse_rank_char(core[0]);
        const auto r2 = parse_rank_char(core[1]);
        if (!r1 || !r2) {
            throw std::runtime_error("invalid hand range: " + token);
        }
        Rank hi = *r1 >= *r2 ? *r1 : *r2;
        Rank lo = *r1 >= *r2 ? *r2 : *r1;
        add_unspecified_combos(out, hi, lo);
        return;
    }

    throw std::runtime_error("unsupported range token: " + token);
}

std::vector<std::string> split_commas(std::string_view s) {
    std::vector<std::string> parts;
    size_t start = 0;
    int depth = 0;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '{') {
            ++depth;
        } else if (s[i] == '}') {
            --depth;
        } else if (s[i] == ',' && depth == 0) {
            parts.emplace_back(s.substr(start, i - start));
            start = i + 1;
        }
    }
    parts.emplace_back(s.substr(start));
    return parts;
}

std::string trim(std::string_view s) {
    size_t b = 0;
    while (b < s.size() && std::isspace(static_cast<unsigned char>(s[b]))) {
        ++b;
    }
    size_t e = s.size();
    while (e > b && std::isspace(static_cast<unsigned char>(s[e - 1]))) {
        --e;
    }
    return std::string(s.substr(b, e - b));
}

}  // namespace

std::vector<HoleCards> expand_range_brace(std::string_view inner, const CardMask& dead) {
    std::vector<HoleCards> combos;
    const auto parts = split_commas(inner);
    for (const auto& part_raw : parts) {
        const std::string part = upper(trim(part_raw));
        if (part.empty()) {
            continue;
        }
        if (part.front() == '{' && part.back() == '}') {
            const auto nested = expand_range_brace(part.substr(1, part.size() - 2), dead);
            combos.insert(combos.end(), nested.begin(), nested.end());
            continue;
        }
        expand_single_token(part, combos);
    }
    dedupe_and_filter(combos, dead);
    return combos;
}

std::vector<HoleCards> expand_range_expr(std::string_view expr, const CardMask& dead) {
    const std::string trimmed = upper(trim(expr));
    if (trimmed.empty()) {
        throw std::runtime_error("empty range expression");
    }
    if (trimmed == "*" || trimmed == "ALL") {
        return all_hole_combos(dead);
    }
    if (trimmed.front() == '{' && trimmed.back() == '}') {
        auto combos = expand_range_brace(trimmed.substr(1, trimmed.size() - 2), dead);
        if (combos.empty()) {
            throw std::runtime_error("range expanded to empty set: " + std::string(expr));
        }
        return combos;
    }
    std::vector<HoleCards> combos;
    expand_single_token(trimmed, combos);
    dedupe_and_filter(combos, dead);
    if (combos.empty()) {
        throw std::runtime_error("range expanded to empty set: " + std::string(expr));
    }
    return combos;
}

}  // namespace poker
