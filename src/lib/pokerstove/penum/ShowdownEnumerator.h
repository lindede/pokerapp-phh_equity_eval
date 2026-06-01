/**
 * Copyright (c) 2012 Andrew Prock. All rights reserved.
 */
#ifndef PENUM_SHOWDOWNENUMERATOR_H_
#define PENUM_SHOWDOWNENUMERATOR_H_

#include "CardDistribution.h"
#include <functional>
#include <memory>
#include <pokerstove/peval/PokerHandEvaluator.h>
#include <vector>

namespace pokerstove
{
using PostShowdownCallback = std::function<void(const std::vector<PokerHandEvaluation>& evals,
                                                const std::vector<EquityResult>& iteration_results,
                                                double weight)>;

class ShowdownEnumerator
{
public:
    ShowdownEnumerator();

    /**
     * enumerate a poker scenario, with board support
     */
    std::vector<EquityResult>
    calculateEquity(const std::vector<CardDistribution>& dists,
                    const CardSet& board,
                    std::shared_ptr<PokerHandEvaluator> peval,
                    PostShowdownCallback post_showdown = nullptr) const;
};
}  // namespace pokerstove

#endif  // PENUM_SHOWDOWNENUMERATOR_H_
