#include "cli/parser.h"

#include "card/deck.h"

#include <cctype>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>

namespace poker {
namespace {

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

std::vector<std::string> split_top_level_commas(std::string_view s) {
    std::vector<std::string> parts;
    size_t start = 0;
    int depth = 0;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '{') {
            ++depth;
        } else if (s[i] == '}') {
            --depth;
        } else if (s[i] == ',' && depth == 0) {
            parts.push_back(trim_copy(s.substr(start, i - start)));
            start = i + 1;
        }
    }
    parts.push_back(trim_copy(s.substr(start)));
    return parts;
}

}  // namespace

void print_equity_help() {
    std::cout << "Usage: pokerapp-phh_equity_eval equity [options]\n\n"
              << "Calculate Texas Hold'em hand equities for 2-9 players.\n\n"
              << "Options:\n"
              << "  -h, --hands <list>    Comma-separated hands/ranges/wildcards (2-9 seats)\n"
              << "  -b, --board <cards>   Community cards (0-5), e.g. 5c8s9h\n"
              << "  -f, --file <path>     Batch input file (one task per line)\n"
              << "  -m, --mc <N>          Monte Carlo with N samples (omit for exact enum)\n"
              << "  -c, --call            Output equities only, e.g. 81.946% 18.054%\n"
              << "      --hd-bhd          Hero equity + hand-type distributions (script output)\n"
              << "      --json            Output in JSON format\n"
              << "  -q, --quiet           Suppress non-result messages\n"
              << "      --help            Show this help\n\n"
              << "Examples:\n"
              << "  equity -h AcAs,KkKd -b 5c8s9h\n"
              << "  equity -h AcAs,*,*,*,*,*\n"
              << "  equity -h AcAs,ALL -m 100000\n"
              << "  equity -h AcAs,KcKd -c\n"
              << "  equity -h Ts9d,ALL,ALL,ALL --hd-bhd\n"
              << "  equity -h AcAs,{AA,KK,QQ,AK},*,*,*,*\n";
}

EquityCommandOptions parse_equity_args(int argc, char** argv) {
    EquityCommandOptions opts;
    for (int i = 0; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "equity") {
            continue;
        }
        if (arg == "--help") {
            opts.help = true;
            return opts;
        }
        if (arg == "--json") {
            opts.json = true;
            continue;
        }
        if (arg == "-c" || arg == "--call") {
            opts.call = true;
            continue;
        }
        if (arg == "--hd-bhd") {
            opts.hd_bhd = true;
            continue;
        }
        if (arg == "-q" || arg == "--quiet") {
            opts.quiet = true;
            continue;
        }
        if ((arg == "-h" || arg == "--hands") && i + 1 < argc) {
            opts.hands = split_seat_specs(argv[++i]);
            continue;
        }
        if ((arg == "-b" || arg == "--board") && i + 1 < argc) {
            opts.board = argv[++i];
            continue;
        }
        if ((arg == "-f" || arg == "--file") && i + 1 < argc) {
            opts.batch_file = argv[++i];
            continue;
        }
        if ((arg == "-m" || arg == "--mc") && i + 1 < argc) {
            try {
                opts.mc_samples = std::stoi(argv[++i]);
            } catch (const std::exception&) {
                throw ParseError{"invalid monte carlo sample count", 1};
            }
            if (opts.mc_samples <= 0) {
                throw ParseError{"monte carlo sample count must be positive", 1};
            }
            continue;
        }
        throw ParseError{"unknown or incomplete argument: " + arg, 1};
    }
    if (opts.hd_bhd && opts.call) {
        throw ParseError{"--hd-bhd cannot be combined with --call", 1};
    }
    if (opts.hd_bhd && opts.json) {
        throw ParseError{"--hd-bhd cannot be combined with --json", 1};
    }
    return opts;
}

std::vector<std::string> split_seat_specs(std::string_view hands) {
    const auto parts = split_top_level_commas(hands);
    if (parts.size() < 2 || parts.size() > 9) {
        throw ParseError{"player count must be between 2 and 9", 2};
    }
    return parts;
}

std::vector<BatchTask> parse_batch_file(const std::string& path) {
    std::ifstream in(path);
    if (!in) {
        throw ParseError{"cannot open batch file: " + path, 2};
    }

    std::vector<BatchTask> tasks;
    std::string line;
    int line_no = 0;
    bool header_checked = false;

    while (std::getline(in, line)) {
        ++line_no;
        const std::string trimmed = trim_copy(line);
        if (trimmed.empty() || trimmed[0] == '#') {
            continue;
        }

        BatchTask task;
        task.line_number = line_no;

        if (!header_checked) {
            header_checked = true;
            if (trimmed.rfind("hands,", 0) == 0 || trimmed == "hands,board") {
                continue;
            }
        }

        const size_t space_pos = trimmed.find_first_of(" \t");
        if (space_pos != std::string::npos) {
            task.seat_specs = split_seat_specs(trimmed.substr(0, space_pos));
            task.board = trim_copy(trimmed.substr(space_pos + 1));
        } else {
            const auto comma_parts = split_top_level_commas(trimmed);
            if (comma_parts.size() >= 3) {
                const std::string last = comma_parts.back();
                if (last.size() >= 2 && last.size() <= 10 && last.size() % 2 == 0 && parse_board(last)) {
                    task.board = last;
                    std::string joined;
                    for (size_t i = 0; i + 1 < comma_parts.size(); ++i) {
                        if (i > 0) {
                            joined += ',';
                        }
                        joined += comma_parts[i];
                    }
                    task.seat_specs = split_seat_specs(joined);
                } else {
                    task.seat_specs = split_seat_specs(trimmed);
                }
            } else {
                task.seat_specs = split_seat_specs(trimmed);
            }
        }

        tasks.push_back(std::move(task));
    }

    if (tasks.empty()) {
        throw ParseError{"batch file contains no tasks: " + path, 2};
    }
    return tasks;
}

}  // namespace poker
