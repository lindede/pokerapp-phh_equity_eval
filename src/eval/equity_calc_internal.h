#pragma once

#include "eval/equity_calc.h"

namespace poker {

EquityResult calculate_equity_exact(const EquityRequest& request);
EquityResult calculate_equity_mc(const EquityRequest& request, int samples);
HdHhdResult calculate_equity_hd_hhd_exact(const EquityRequest& request);
HdHhdResult calculate_equity_hd_hhd_mc(const EquityRequest& request, int samples);

}  // namespace poker
