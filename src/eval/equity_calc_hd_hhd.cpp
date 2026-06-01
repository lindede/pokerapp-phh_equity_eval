#include "eval/equity_calc_internal.h"

#include "card/deck.h"
#include "eval/hand_distribution.h"
#include "range/range.h"

#include <pokerstove/peval/Card.h>
#include <pokerstove/peval/HoldemHandEvaluator.h>
#include <pokerstove/penum/CardDistribution.h>
#include <pokerstove/penum/ShowdownEnumerator.h>

#include <algorithm>
#include <chrono>
#include <cctype>
#include <memory>
#include <random>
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

EquityResult build_equity_output(const EquityRequest& request,
                                 const std::vector<pokerstove::EquityResult>& results,
                                 CalcMethod method, int samples,
                                 std::chrono::steady_clock::time_point start) {
    double total_shares = 0.0;
    for (const pokerstove::EquityResult& result : results) {
        total_shares += result.winShares + result.tieShares;
    }
    if (total_shares <= 0.0) {
        throw std::runtime_error("equity calculation produced no outcomes");
    }

    EquityResult output;
    output.method = method;
    output.mode = detect_mode(request.seat_specs);
    output.hands = request.seat_specs;
    output.samples = samples;
    output.equities.resize(results.size());
    for (size_t i = 0; i < results.size(); ++i) {
        output.equities[i] = (results[i].winShares + results[i].tieShares) / total_shares;
    }
    output.elapsed =
        std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start);
    return output;
}

std::vector<pokerstove::CardDistribution> build_distributions(const EquityRequest& request, CardMask& dead) {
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
    return distributions;
}

enum class SeatKind { Fixed, Range, Wildcard };

struct McSeat {
    SeatKind kind{SeatKind::Fixed};
    HoleCards fixed{};
    std::vector<HoleCards> combos;
};

std::string normalize_spec(std::string spec) {
    for (char& c : spec) {
        c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    }
    return spec;
}

pokerstove::CardSet to_card_set(const HoleCards& hand) {
    return pokerstove::CardSet(hole_cards_to_string(hand));
}

std::vector<McSeat> build_mc_seats(const std::vector<std::string>& seat_specs, CardMask& dead) {
    std::vector<McSeat> seats;
    seats.reserve(seat_specs.size());

    for (const auto& spec : seat_specs) {
        const std::string upper = normalize_spec(spec);
        McSeat seat;

        if (upper == "*" || upper == "ALL") {
            seat.kind = SeatKind::Wildcard;
        } else if (!upper.empty() && upper.front() == '{') {
            seat.kind = SeatKind::Range;
            seat.combos = expand_range_expr(upper, dead);
            if (seat.combos.empty()) {
                throw std::runtime_error("range expanded to empty set: " + spec);
            }
        } else if (upper.size() == 4) {
            const auto parsed = parse_hole_cards(upper);
            if (!parsed) {
                throw std::runtime_error("invalid hole cards: " + upper);
            }
            if (dead.has(parsed->first) || dead.has(parsed->second)) {
                throw std::runtime_error("duplicate card in hand: " + upper);
            }
            seat.kind = SeatKind::Fixed;
            seat.fixed = *parsed;
            dead.add(parsed->first);
            dead.add(parsed->second);
        } else {
            throw std::runtime_error("invalid seat specification: " + spec);
        }

        seats.push_back(std::move(seat));
    }
    return seats;
}

std::vector<Card> build_available_pool(const CardMask& dead) {
    std::vector<Card> pool;
    pool.reserve(52);
    for (const Card& card : all_cards()) {
        if (!dead.has(card)) {
            pool.push_back(card);
        }
    }
    return pool;
}

size_t find_from(const std::vector<Card>& pool, size_t start, Card card) {
    for (size_t i = start; i < pool.size(); ++i) {
        if (pool[i] == card) {
            return i;
        }
    }
    return pool.size();
}

bool take_combo(std::vector<Card>& pool, size_t& index, const HoleCards& combo) {
    size_t i0 = find_from(pool, index, combo.first);
    if (i0 >= pool.size()) {
        return false;
    }
    std::swap(pool[index], pool[i0]);

    const size_t i1 = find_from(pool, index + 1, combo.second);
    if (i1 >= pool.size()) {
        return false;
    }
    std::swap(pool[index + 1], pool[i1]);
    index += 2;
    return true;
}

bool take_wildcard(std::vector<Card>& pool, size_t& index, HoleCards& out) {
    if (index + 2 > pool.size()) {
        return false;
    }
    out = {pool[index], pool[index + 1]};
    index += 2;
    return true;
}

pokerstove::CardSet make_board_card_set(const std::vector<Card>& known_board, const std::vector<Card>& pool,
                                        size_t& index) {
    const int need = 5 - static_cast<int>(known_board.size());
    if (need < 0) {
        throw std::runtime_error("board cannot have more than 5 cards");
    }
    if (static_cast<size_t>(index + need) > pool.size()) {
        return pokerstove::CardSet();
    }

    pokerstove::CardSet board;
    for (const Card& card : known_board) {
        board.insert(pokerstove::Card(static_cast<uint8_t>(static_cast<int>(card.rank()) +
                                                          static_cast<int>(card.suit()) * pokerstove::Rank::NUM_RANK)));
    }
    for (int i = 0; i < need; ++i) {
        const Card& card = pool[index++];
        board.insert(pokerstove::Card(static_cast<uint8_t>(static_cast<int>(card.rank()) +
                                                          static_cast<int>(card.suit()) * pokerstove::Rank::NUM_RANK)));
    }
    return board;
}

HdHhdResult make_hd_hhd_result(EquityResult equity, const HandDistributionState& dist) {
    HdHhdResult out;
    out.equity = std::move(equity);
    out.hero_hand_type = dist.normalized_hero();
    out.beats_hero_hand_type = dist.normalized_beats_hero();
    return out;
}

}  // namespace

HdHhdResult calculate_equity_hd_hhd_exact(const EquityRequest& request) {
    const auto start = std::chrono::steady_clock::now();

    CardMask dead;
    for (const Card& card : request.board) {
        dead.add(card);
    }

    const std::vector<pokerstove::CardDistribution> distributions = build_distributions(request, dead);
    const pokerstove::CardSet board = make_pokerstove_board(request.board);
    const auto evaluator = std::make_shared<pokerstove::HoldemHandEvaluator>();
    const pokerstove::ShowdownEnumerator enumerator;

    HandDistributionState dist;
    dist.hero_index = 0;

    const std::vector<pokerstove::EquityResult> results = enumerator.calculateEquity(
        distributions, board, evaluator,
        [&dist](const std::vector<pokerstove::PokerHandEvaluation>& evals,
                const std::vector<pokerstove::EquityResult>& iteration, double weight) {
            dist.record(evals, iteration, weight);
        });

    EquityResult equity = build_equity_output(request, results, CalcMethod::Exact, 0, start);
    return make_hd_hhd_result(std::move(equity), dist);
}

HdHhdResult calculate_equity_hd_hhd_mc(const EquityRequest& request, int samples) {
    if (samples <= 0) {
        throw std::runtime_error("monte carlo samples must be positive");
    }

    const auto start = std::chrono::steady_clock::now();

    CardMask dead;
    for (const Card& card : request.board) {
        dead.add(card);
    }

    const std::vector<McSeat> seats = build_mc_seats(request.seat_specs, dead);
    const std::vector<Card> base_pool = build_available_pool(dead);

    std::mt19937 rng(std::random_device{}());
    const auto evaluator = std::make_shared<pokerstove::HoldemHandEvaluator>();

    const size_t player_count = seats.size();
    std::vector<double> accum(player_count, 0.0);
    std::vector<pokerstove::CardSet> ps_hands(player_count);
    std::vector<pokerstove::PokerHandEvaluation> evals(player_count);
    std::vector<pokerstove::EquityResult> ps_results(player_count);

    HandDistributionState dist;
    dist.hero_index = 0;

    int completed = 0;
    while (completed < samples) {
        std::vector<Card> pool = base_pool;
        std::shuffle(pool.begin(), pool.end(), rng);
        size_t pool_index = 0;

        bool valid = true;
        for (size_t seat_index = 0; seat_index < seats.size(); ++seat_index) {
            const McSeat& seat = seats[seat_index];
            switch (seat.kind) {
                case SeatKind::Fixed:
                    ps_hands[seat_index] = to_card_set(seat.fixed);
                    break;
                case SeatKind::Range: {
                    const size_t pick = static_cast<size_t>(rng()) % seat.combos.size();
                    if (!take_combo(pool, pool_index, seat.combos[pick])) {
                        valid = false;
                    } else {
                        ps_hands[seat_index] = to_card_set(seat.combos[pick]);
                    }
                    break;
                }
                case SeatKind::Wildcard: {
                    HoleCards dealt;
                    if (!take_wildcard(pool, pool_index, dealt)) {
                        valid = false;
                    } else {
                        ps_hands[seat_index] = to_card_set(dealt);
                    }
                    break;
                }
            }
            if (!valid) {
                break;
            }
        }

        if (!valid) {
            continue;
        }

        const pokerstove::CardSet ps_board = make_board_card_set(request.board, pool, pool_index);
        if (ps_board.size() != 5) {
            continue;
        }

        for (auto& result : ps_results) {
            result.winShares = 0.0;
            result.tieShares = 0.0;
        }

        evaluator->evaluateShowdown(ps_hands, ps_board, evals, ps_results, 1.0);

        double total = 0.0;
        for (const auto& result : ps_results) {
            total += result.winShares + result.tieShares;
        }
        if (total <= 0.0) {
            continue;
        }

        for (size_t i = 0; i < player_count; ++i) {
            accum[i] += (ps_results[i].winShares + ps_results[i].tieShares) / total;
        }
        dist.record(evals, ps_results, 1.0);
        ++completed;
    }

    std::vector<pokerstove::EquityResult> pseudo_results(player_count);
    for (size_t i = 0; i < player_count; ++i) {
        pseudo_results[i].winShares = accum[i];
        pseudo_results[i].tieShares = 0.0;
    }

    EquityResult equity = build_equity_output(request, pseudo_results, CalcMethod::MonteCarlo, samples, start);
    return make_hd_hhd_result(std::move(equity), dist);
}

HdHhdResult calculate_equity_hd_hhd(const EquityRequest& request) {
    if (request.seat_specs.size() < 2 || request.seat_specs.size() > 9) {
        throw std::runtime_error("player count must be between 2 and 9");
    }
    if (request.board.size() > 5) {
        throw std::runtime_error("board cannot have more than 5 cards");
    }

    if (request.mc_samples > 0) {
        return calculate_equity_hd_hhd_mc(request, request.mc_samples);
    }
    return calculate_equity_hd_hhd_exact(request);
}

}  // namespace poker
