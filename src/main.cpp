#include "cli/hand_names.h"
#include "cli/output.h"
#include "cli/parser.h"
#include "card/deck.h"
#include "eval/equity_calc.h"
#include "eval/hand_type.h"
#include "util/console_encoding.h"

#include <iostream>
#include <stdexcept>

namespace {

int run_equity_task(const poker::EquityCommandOptions& opts, const std::vector<std::string>& seat_specs,
                    const std::string& board_str) {
    const auto board = poker::parse_board(board_str);
    if (!board) {
        std::cerr << "invalid board: " << board_str << '\n';
        return 2;
    }

    poker::EquityRequest request;
    request.seat_specs = seat_specs;
    request.board = *board;
    request.mc_samples = opts.mc_samples;

    try {
        if (opts.hd_bhd) {
            const poker::HdHhdResult result = poker::calculate_equity_hd_hhd(request);
            poker::print_equity_hd_hhd(result);
            return 0;
        }

        const poker::EquityResult result = poker::calculate_equity(request);
        if (opts.call) {
            poker::print_equity_call(result);
        } else if (opts.json) {
            poker::print_equity_json(result, *board);
        } else {
            poker::print_equity_text(result, *board, opts.quiet);
        }
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "error: " << ex.what() << '\n';
        return 2;
    }
}

int run_equity_command(int argc, char** argv) {
    try {
        const poker::EquityCommandOptions opts = poker::parse_equity_args(argc, argv);
        if (opts.help) {
            poker::print_equity_help();
            return 0;
        }

        if (!opts.batch_file.empty()) {
            const auto tasks = poker::parse_batch_file(opts.batch_file);
            for (size_t i = 0; i < tasks.size(); ++i) {
                if (!opts.call && !opts.quiet && !opts.json && !opts.hd_bhd && tasks.size() > 1) {
                    std::cout << "# task line " << tasks[i].line_number << '\n';
                }
                const int code = run_equity_task(opts, tasks[i].seat_specs, tasks[i].board);
                if (code != 0) {
                    std::cerr << "failed at batch line " << tasks[i].line_number << '\n';
                    return code;
                }
                if (opts.json && !opts.call && i + 1 < tasks.size()) {
                    std::cout << '\n';
                }
            }
            return 0;
        }

        if (opts.hands.empty()) {
            std::cerr << "missing required -h/--hands or -f/--file\n";
            poker::print_equity_help();
            return 1;
        }

        return run_equity_task(opts, opts.hands, opts.board);
    } catch (const poker::ParseError& err) {
        std::cerr << err.message << '\n';
        return err.exit_code;
    }
}

void print_top_help() {
    std::cout << "Usage: pokerapp-phh_equity_eval <command> [options]\n\n"
              << "Commands:\n"
              << "  equity      Calculate Texas Hold'em equities\n"
              << "  hd-names    List hand-ranking names (高牌 ... 皇家同花顺)\n"
              << "  hand-type   Current made hand (+ optional draws) for one hole+board\n\n"
              << "Run 'pokerapp-phh_equity_eval equity --help' for more information.\n"
              << "Run 'pokerapp-phh_equity_eval hand-type --help' for hand-type usage.\n";
}

}  // namespace

int main(int argc, char** argv) {
    poker::init_console_encoding();

    if (argc < 2) {
        print_top_help();
        return 1;
    }

    const std::string command = argv[1];
    if (command == "equity") {
        return run_equity_command(argc - 1, argv + 1);
    }
    if (command == "hd-names") {
        return poker::run_hd_names_command(argc - 1, argv + 1);
    }
    if (command == "hand-type") {
        return poker::run_hand_type_command(argc - 1, argv + 1);
    }
    if (command == "--help" || command == "-h") {
        print_top_help();
        return 0;
    }

    std::cerr << "unknown command: " << command << '\n';
    print_top_help();
    return 1;
}
