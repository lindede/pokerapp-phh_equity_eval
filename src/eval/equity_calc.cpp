#include "eval/equity_calc_internal.h"

#include "card/deck.h"
#include "range/range.h"

#include <pokerstove/peval/Card.h>
#include <pokerstove/peval/HoldemHandEvaluator.h>
#include <pokerstove/penum/CardDistribution.h>
#include <pokerstove/penum/ShowdownEnumerator.h>

#include <chrono>
#include <cctype>
#include <memory>
#include <sstream>
#include <stdexcept>

namespace poker {
namespace {

std::string board_to_string(const std::vector<Card>& board) {
    std::string out;
    out.reserve(board.size() * 2);
    for (const Card& card : board) {
        out += card.to_string();
    }
    return out;
}

pokerstove::CardDistribution make_card_distribution(const std::string& spec, const CardMask& dead) {
    std::string upper_spec = spec;
    for (char& c : upper_spec) {
        c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    }

    pokerstove::CardDistribution dist;
    if (upper_spec == "*" || upper_spec == "ALL") {
        return dist;
    }

    if (!upper_spec.empty() && upper_spec.front() == '{') {
        const auto combos = expand_range_expr(upper_spec, dead);
        if (combos.empty()) {
            throw std::runtime_error("range expanded to empty set: " + spec);
        }
        std::ostringstream hands;
        for (size_t i = 0; i < combos.size(); ++i) {
            if (i > 0) {
                hands << ',';
            }
            hands << hole_cards_to_string(combos[i]);
        }
        if (!dist.parse(hands.str())) {
            throw std::runtime_error("failed to parse expanded range: " + spec);
        }
        return dist;
    }

    if (upper_spec.size() == 4) {
        const auto parsed = parse_hole_cards(upper_spec);
        if (!parsed) {
            throw std::runtime_error("invalid hole cards: " + upper_spec);
        }
        if (dead.has(parsed->first) || dead.has(parsed->second)) {
            throw std::runtime_error("duplicate card in hand: " + upper_spec);
        }
        return pokerstove::CardDistribution(pokerstove::CardSet(hole_cards_to_string(*parsed)));
    }

    throw std::runtime_error("invalid seat specification: " + spec);
}

pokerstove::CardSet make_pokerstove_board(const std::vector<Card>& board) {
    if (board.empty()) {
        return pokerstove::CardSet();
    }
    return pokerstove::CardSet(board_to_string(board));
}

}  // namespace

EquityMode detect_mode(const std::vector<std::string>& seat_specs) {
    bool has_wild = false;
    bool has_range = false;
    bool has_exact = false;
    for (const auto& spec : seat_specs) {
        std::string upper = spec;
        for (char& c : upper) {
            c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        }
        if (upper == "*" || upper == "ALL") {
            has_wild = true;
        } else if (!upper.empty() && upper.front() == '{') {
            has_range = true;
        } else {
            has_exact = true;
        }
    }
    if (has_wild && !has_range && !has_exact) {
        return EquityMode::Wildcard;
    }
    if (has_range && !has_wild && has_exact) {
        return EquityMode::Range;
    }
    if (!has_wild && !has_range && has_exact) {
        return EquityMode::Exact;
    }
    if (has_wild && has_exact && !has_range) {
        return EquityMode::Wildcard;
    }
    if (has_range) {
        return EquityMode::Mixed;
    }
    return EquityMode::Mixed;
}

EquityResult calculate_equity_exact(const EquityRequest& request) {
    const auto start = std::chrono::steady_clock::now();

    CardMask dead;
    for (const Card& card : request.board) {
        dead.add(card);
    }

    std::vector<pokerstove::CardDistribution> distributions;
    distributions.reserve(request.seat_specs.size());
    for (const auto& spec : request.seat_specs) {
        distributions.push_back(make_card_distribution(spec, dead));
        if (distributions.back().size() == 1) {
            const pokerstove::CardSet& hand = distributions.back()[0];
            for (const pokerstove::Card& card : hand.cards()) {
                dead.add(Card(static_cast<Rank>(card.rank().code()), static_cast<Suit>(card.suit().code())));
            }
        }
    }

    const pokerstove::CardSet board = make_pokerstove_board(request.board);
    const auto evaluator = std::make_shared<pokerstove::HoldemHandEvaluator>();
    const pokerstove::ShowdownEnumerator enumerator;
    const std::vector<pokerstove::EquityResult> results =
        enumerator.calculateEquity(distributions, board, evaluator);

    double total_shares = 0.0;
    for (const pokerstove::EquityResult& result : results) {
        total_shares += result.winShares + result.tieShares;
    }
    if (total_shares <= 0.0) {
        throw std::runtime_error("equity calculation produced no outcomes");
    }

    EquityResult output;
    output.method = CalcMethod::Exact;
    output.mode = detect_mode(request.seat_specs);
    output.hands = request.seat_specs;
    output.samples = 0;
    output.equities.resize(results.size());
    for (size_t i = 0; i < results.size(); ++i) {
        output.equities[i] = (results[i].winShares + results[i].tieShares) / total_shares;
    }
    output.elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start);
    return output;
}

EquityResult calculate_equity(const EquityRequest& request) {
    if (request.seat_specs.size() < 2 || request.seat_specs.size() > 9) {
        throw std::runtime_error("player count must be between 2 and 9");
    }
    if (request.board.size() > 5) {
        throw std::runtime_error("board cannot have more than 5 cards");
    }

    if (request.mc_samples > 0) {
        return calculate_equity_mc(request, request.mc_samples);
    }
    return calculate_equity_exact(request);
}

}  // namespace poker
