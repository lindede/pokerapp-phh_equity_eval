#include "eval/hand_type.h"

#include "card/deck.h"
#include "util/console_encoding.h"

#include <pokerstove/peval/CardSet.h>
#include <pokerstove/peval/HoldemHandEvaluator.h>
#include <pokerstove/peval/PokerEvaluation.h>

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace poker {
namespace {

std::string cards_to_ps_string(const std::vector<Card>& cards) {
    std::string out;
    out.reserve(cards.size() * 2);
    for (const Card& c : cards) {
        out += c.to_string();
    }
    return out;
}

bool has_duplicate_cards(const HoleCards& hole, const std::vector<Card>& board) {
    CardMask seen;
    seen.add(hole.first);
    if (seen.has(hole.second)) {
        return true;
    }
    seen.add(hole.second);
    for (const Card& c : board) {
        if (seen.has(c)) {
            return true;
        }
        seen.add(c);
    }
    return false;
}

void append_draw(HandTypeResult& out, std::string_view zh, std::string_view code) {
    out.draws.emplace_back(zh);
    out.draw_codes.emplace_back(code);
}

void detect_draws(HandTypeResult& out, const pokerstove::CardSet& combined,
                  size_t made_index, size_t board_len) {
    // 成牌已是同花及以上：不再标听花
    const bool made_flush_or_better = made_index >= 5;
    // 成牌已是顺子 / 同花顺 / 皇家：不再标听顺
    const bool made_straight_or_better =
        made_index == 4 || made_index == 8 || made_index == 9;

    if (board_len == 3 || board_len == 4) {
        size_t max_suit = 0;
        for (int s = 0; s < 4; ++s) {
            max_suit = std::max(max_suit, combined.count(pokerstove::Suit(static_cast<uint8_t>(s))));
        }
        if (!made_flush_or_better) {
            if (max_suit >= 4) {
                append_draw(out, "听花", "flush_draw");
            } else if (board_len == 3 && max_suit == 3) {
                append_draw(out, "后门花", "backdoor_flush");
            }
        }
    }

    if ((board_len == 3 || board_len == 4) && !made_straight_or_better) {
        const int outs = combined.evaluateStraightOuts();
        if (outs == 8) {
            append_draw(out, "两头顺", "oesd");
        } else if (outs == 4) {
            append_draw(out, "卡顺", "gutshot");
        } else if (outs == 1 && board_len == 3) {
            append_draw(out, "后门顺", "backdoor_straight");
        }
    }
}

std::string trim_copy(std::string_view s) {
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

void print_hand_type_help() {
    std::cout
        << "Usage: pokerapp-phh_equity_eval hand-type [options]\n\n"
        << "Deterministic current made hand (+ optional draws) for one hole + board.\n"
        << "Intended for commentary fact injection / hallucination checks.\n\n"
        << "Options:\n"
        << "  -h, --hole <cards>   Hero hole, exactly 2 cards, e.g. AsKh\n"
        << "  -b, --board <cards>  Board 0-5 cards, e.g. Ah2h9c (omit = preflop)\n"
        << "  -c, --call           Script: print made_index only (0-9)\n"
        << "      --with-draws     Include draw labels in text / JSON\n"
        << "      --json           JSON object output\n"
        << "      --help           Show this help\n\n"
        << "Examples:\n"
        << "  hand-type -h AsKh -b Ah2h9c\n"
        << "  hand-type -h AsKh -b Ah2h9c --with-draws\n"
        << "  hand-type -h AsKh -b Ah2h9cTc --json --with-draws\n"
        << "  hand-type -h AsKh -b Ah2h3h7h9c -c\n";
}

void print_text(const HandTypeResult& r, bool with_draws) {
    write_stdout_text(r.made_name);
    if (with_draws && !r.draws.empty()) {
        for (const std::string& d : r.draws) {
            write_stdout_text(" ");
            write_stdout_text(d);
        }
    }
    write_stdout_text("\n");
}

void print_json(const HandTypeResult& r, bool with_draws) {
    std::ostringstream oss;
    oss << '{';
    oss << "\"made\":\"" << r.made_name << "\",";
    oss << "\"made_index\":" << r.made_index << ',';
    oss << "\"hole\":\"" << r.hole << "\",";
    oss << "\"board\":\"" << r.board << "\",";
    oss << "\"board_len\":" << r.board_len;
    if (with_draws) {
        oss << ",\"draws\":[";
        for (size_t i = 0; i < r.draws.size(); ++i) {
            if (i) {
                oss << ',';
            }
            oss << '"' << r.draws[i] << '"';
        }
        oss << "],\"draw_codes\":[";
        for (size_t i = 0; i < r.draw_codes.size(); ++i) {
            if (i) {
                oss << ',';
            }
            oss << '"' << r.draw_codes[i] << '"';
        }
        oss << ']';
    }
    oss << "}\n";
    write_stdout_text(oss.str());
}

}  // namespace

std::vector<std::string_view> holdem_draw_names() {
    return {"听花", "后门花", "两头顺", "卡顺", "后门顺"};
}

HandTypeResult evaluate_hand_type(const HoleCards& hole, const std::vector<Card>& board) {
    if (board.size() > 5) {
        throw std::invalid_argument("board must have 0-5 cards");
    }
    if (has_duplicate_cards(hole, board)) {
        throw std::invalid_argument("duplicate card between hole and board");
    }

    HandTypeResult out;
    out.hole = hole_cards_to_string(hole);
    out.board = cards_to_ps_string(board);
    out.board_len = board.size();

    const pokerstove::CardSet hole_cs(out.hole);
    const pokerstove::CardSet board_cs(out.board);
    const pokerstove::HoldemHandEvaluator evaluator;
    const pokerstove::PokerEvaluation eval = evaluator.evaluateHand(hole_cs, board_cs).high();
    out.made_index = holdem_hand_type_index(eval);
    const auto names = holdem_hand_distribution_names();
    out.made_name = names[out.made_index];

    pokerstove::CardSet combined = hole_cs;
    combined.insert(board_cs);
    detect_draws(out, combined, out.made_index, out.board_len);
    return out;
}

int run_hand_type_command(int argc, char** argv) {
    std::string hole_str;
    std::string board_str;
    bool call = false;
    bool with_draws = false;
    bool json = false;

    for (int i = 0; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "hand-type") {
            continue;
        }
        if (arg == "--help") {
            print_hand_type_help();
            return 0;
        }
        if (arg == "-c" || arg == "--call") {
            call = true;
            continue;
        }
        if (arg == "--with-draws") {
            with_draws = true;
            continue;
        }
        if (arg == "--json") {
            json = true;
            continue;
        }
        if ((arg == "-h" || arg == "--hole" || arg == "--hands") && i + 1 < argc) {
            hole_str = trim_copy(argv[++i]);
            continue;
        }
        if ((arg == "-b" || arg == "--board") && i + 1 < argc) {
            board_str = trim_copy(argv[++i]);
            continue;
        }
        std::cerr << "unknown or incomplete argument: " << arg << '\n';
        print_hand_type_help();
        return 1;
    }

    if (hole_str.empty()) {
        std::cerr << "missing required -h/--hole\n";
        print_hand_type_help();
        return 1;
    }

    // 允许 AsKh 或 As,Kh
    if (hole_str.size() == 5 && hole_str[2] == ',') {
        hole_str = hole_str.substr(0, 2) + hole_str.substr(3);
    }
    const auto hole = parse_hole_cards(hole_str);
    if (!hole) {
        std::cerr << "invalid hole cards: " << hole_str << " (expect e.g. AsKh)\n";
        return 2;
    }
    const auto board = parse_board(board_str);
    if (!board) {
        std::cerr << "invalid board: " << board_str << '\n';
        return 2;
    }

    try {
        const HandTypeResult result = evaluate_hand_type(*hole, *board);
        if (call && !json) {
            write_stdout_text(std::to_string(result.made_index));
            write_stdout_text("\n");
            return 0;
        }
        if (json) {
            print_json(result, with_draws);
            return 0;
        }
        print_text(result, with_draws);
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "error: " << ex.what() << '\n';
        return 2;
    }
}

}  // namespace poker
