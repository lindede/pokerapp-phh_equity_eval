#pragma once

#include "eval/equity_calc.h"

namespace poker {

EquityResult calculate_equity_exact(const EquityRequest& request);
EquityResult calculate_equity_mc(const EquityRequest& request, int samples);

}  // namespace poker
