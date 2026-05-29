#include "eval/equity_calc.h"

#include "card/deck.h"

#include <gtest/gtest.h>

namespace poker {
namespace {

EquityRequest make_request(std::initializer_list<std::string> seats, std::string_view board = "") {
    EquityRequest req;
    req.seat_specs.assign(seats.begin(), seats.end());
    const auto parsed = parse_board(board);
    if (!parsed) {
        throw std::runtime_error("bad board in test");
    }
    req.board = *parsed;
    return req;
}

TEST(EquityCalcTest, AA_vs_KK_Preflop) {
    const auto result = calculate_equity(make_request({"AcAs", "KcKd"}));
    EXPECT_NEAR(result.equities[0], 0.817, 0.02);
    EXPECT_NEAR(result.equities[1], 0.183, 0.02);
    EXPECT_NEAR(result.equities[0] + result.equities[1], 1.0, 1e-6);
}

TEST(EquityCalcTest, AA_vs_KK_On_Flop) {
    const auto result = calculate_equity(make_request({"AcAs", "KcKd"}, "5c8s2d"));
    EXPECT_GT(result.equities[0], result.equities[1]);
    EXPECT_NEAR(result.equities[0] + result.equities[1], 1.0, 1e-6);
}

TEST(EquityCalcTest, CompleteBoard) {
    const auto result = calculate_equity(make_request({"AcAs", "KcQd"}, "5c8s2dKhTs"));
    EXPECT_NEAR(result.equities[0] + result.equities[1], 1.0, 1e-6);
    EXPECT_GT(result.equities[0], 0.99);
}

TEST(EquityCalcTest, RangeSeat) {
    const auto result = calculate_equity(make_request({"AcAs", "{KK,QQ}"}));
    EXPECT_NEAR(result.equities[0] + result.equities[1], 1.0, 1e-6);
    EXPECT_GT(result.equities[0], 0.75);
}

}  // namespace
}  // namespace poker
