#pragma once

#include "eval/equity_calc.h"

#include <iostream>
#include <string>

namespace poker {

void print_equity_call(const EquityResult& result);
void print_equity_hd_hhd(const HdHhdResult& result);
void print_equity_text(const EquityResult& result, const std::vector<Card>& board, bool quiet);
void print_equity_json(const EquityResult& result, const std::vector<Card>& board);
std::string method_to_string(CalcMethod method);
std::string mode_to_string(EquityMode mode);
std::string board_to_string(const std::vector<Card>& board);

}  // namespace poker
