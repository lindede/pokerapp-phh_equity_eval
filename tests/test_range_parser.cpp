#include "range/range.h"

#include <gtest/gtest.h>

namespace poker {
namespace {

TEST(RangeParserTest, ExpandPair) {
    CardMask dead;
    const auto combos = expand_range_expr("AA", dead);
    EXPECT_EQ(combos.size(), 6u);
}

TEST(RangeParserTest, ExpandBraceList) {
    CardMask dead;
    const auto combos = expand_range_expr("{AA,KK,QQ,AK}", dead);
    EXPECT_EQ(combos.size(), 6u + 6u + 6u + 16u);
}

TEST(RangeParserTest, ExpandSuitedPlus) {
    CardMask dead;
    const auto combos = expand_range_expr("A2s+", dead);
    EXPECT_EQ(combos.size(), 12u * 4u);
}

TEST(RangeParserTest, ExpandPairPlus) {
    CardMask dead;
    const auto combos = expand_range_expr("33+", dead);
    EXPECT_EQ(combos.size(), 6u * 12u);
}

TEST(RangeParserTest, ExcludePair) {
    CardMask dead;
    const auto combos = expand_range_expr("-22", dead);
    EXPECT_EQ(combos.size(), 6u * 12u);
}

}  // namespace
}  // namespace poker
