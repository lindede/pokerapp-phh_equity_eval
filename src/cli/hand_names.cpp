#include "cli/hand_names.h"
#include "util/console_encoding.h"

#include <iostream>
#include <string>
#include <string_view>
#include <vector>

namespace poker {

std::vector<std::string_view> holdem_hand_distribution_names() {
    return {
        "高牌",
        "一对",
        "两对",
        "三条",
        "顺子",
        "同花",
        "葫芦",
        "四条",
        "同花顺",
        "皇家同花顺",
    };
}

size_t holdem_hand_type_index(const pokerstove::PokerEvaluation& eval) {
    using namespace pokerstove;
    switch (eval.type()) {
        case NO_PAIR:
            return 0;
        case ONE_PAIR:
            return 1;
        case TWO_PAIR:
            return 2;
        case THREE_OF_A_KIND:
            return 3;
        case STRAIGHT:
            return 4;
        case FLUSH:
            return 5;
        case FULL_HOUSE:
            return 6;
        case FOUR_OF_A_KIND:
            return 7;
        case STRAIGHT_FLUSH:
            if (eval.majorRank() == Rank::Ace()) {
                return 9;
            }
            return 8;
        default:
            return 0;
    }
}

namespace {

void print_hd_names_help() {
    std::cout << "Usage: pokerapp-phh_equity_eval hd-names [options]\n\n"
              << "Print Hold'em hand-ranking names (weak to strong).\n\n"
              << "Options:\n"
              << "      --help            Show this help\n";
}

}  // namespace

int run_hd_names_command(int argc, char** argv) {
    for (int i = 0; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "hd-names") {
            continue;
        }
        if (arg == "--help") {
            print_hd_names_help();
            return 0;
        }
        std::cerr << "unknown argument: " << arg << '\n';
        print_hd_names_help();
        return 1;
    }

    const auto names = holdem_hand_distribution_names();
    for (size_t i = 0; i < names.size(); ++i) {
        if (i > 0) {
            write_stdout_text(" ");
        }
        write_stdout_text(names[i]);
    }
    write_stdout_text("\n");
    return 0;
}

}  // namespace poker
