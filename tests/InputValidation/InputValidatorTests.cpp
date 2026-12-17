#include "InputValidation/InputValidator.hpp"
#include "TreeCore/Events/AnimationEvents.hpp"

#include <gtest/gtest.h>
#include <string>

namespace {

using arboris::DynamicArray;
using arboris::OperationResult;
using arboris::StepKind;
using arboris::isWithinKeyRange;
using arboris::kMaxKeyValue;
using arboris::kMaxVisualNodes;
using arboris::kMinKeyValue;
using arboris::parseIntegerBatch;
using arboris::parseSingleInteger;
using arboris::stepKindToString;

TEST(AnimationEventsTests, StepKindNamesAreValid) {
    EXPECT_STREQ(stepKindToString(StepKind::VisitNode), "VisitNode");
    EXPECT_STREQ(stepKindToString(StepKind::RotateLL), "RotateLL");
    EXPECT_STREQ(stepKindToString(StepKind::RotateRL), "RotateRL");
    EXPECT_STREQ(stepKindToString(StepKind::BalanceTree), "BalanceTree");
}

TEST(InputValidatorTests, TC21_RejectsInvalidTextAndOutOfRange) {
    EXPECT_TRUE(isWithinKeyRange(0));
    EXPECT_TRUE(isWithinKeyRange(kMinKeyValue));
    EXPECT_TRUE(isWithinKeyRange(kMaxKeyValue));
    EXPECT_FALSE(isWithinKeyRange(kMinKeyValue - 1));
    EXPECT_FALSE(isWithinKeyRange(kMaxKeyValue + 1));

    const OperationResult<int> emptySingle = parseSingleInteger("   \t\n ");
    EXPECT_FALSE(emptySingle.ok);
    EXPECT_FALSE(emptySingle.errorMessage.empty());

    const OperationResult<int> alphaSingle = parseSingleInteger("abc");
    EXPECT_FALSE(alphaSingle.ok);
    EXPECT_NE(alphaSingle.errorMessage.find("abc"), std::string::npos);

    const OperationResult<int> mixedSingle = parseSingleInteger("12a");
    EXPECT_FALSE(mixedSingle.ok);
    EXPECT_NE(mixedSingle.errorMessage.find("12a"), std::string::npos);

    const OperationResult<int> tooLarge = parseSingleInteger("1000000");
    EXPECT_FALSE(tooLarge.ok);
    EXPECT_NE(tooLarge.errorMessage.find("-999999"), std::string::npos);

    const OperationResult<int> tooSmall = parseSingleInteger("-1000000");
    EXPECT_FALSE(tooSmall.ok);

    const OperationResult<int> overflow = parseSingleInteger("99999999999999999999");
    EXPECT_FALSE(overflow.ok);

    const OperationResult<DynamicArray<int>> emptyBatch = parseIntegerBatch(" , ; \n ");
    EXPECT_FALSE(emptyBatch.ok);

    const OperationResult<DynamicArray<int>> invalidBatch = parseIntegerBatch("12, x, 3");
    EXPECT_FALSE(invalidBatch.ok);
    EXPECT_NE(invalidBatch.errorMessage.find("x"), std::string::npos);

    std::string overLimitInput;
    for (std::size_t i = 0; i <= kMaxVisualNodes; ++i) {
        if (i > 0) {
            overLimitInput += ", ";
        }
        overLimitInput += std::to_string(i);
    }
    const OperationResult<DynamicArray<int>> overLimitBatch = parseIntegerBatch(overLimitInput);
    EXPECT_FALSE(overLimitBatch.ok);
    EXPECT_NE(overLimitBatch.errorMessage.find("250"), std::string::npos);
}

TEST(InputValidatorTests, TC22_ParsesValidSingleAndMixedBatch) {
    const OperationResult<int> positive = parseSingleInteger("  +42 ");
    ASSERT_TRUE(positive.ok);
    EXPECT_EQ(positive.value, 42);

    const OperationResult<int> minLimit = parseSingleInteger("-999999");
    ASSERT_TRUE(minLimit.ok);
    EXPECT_EQ(minLimit.value, -999999);

    const OperationResult<int> maxLimit = parseSingleInteger("999999");
    ASSERT_TRUE(maxLimit.ok);
    EXPECT_EQ(maxLimit.value, 999999);

    const OperationResult<DynamicArray<int>> batch = parseIntegerBatch("50, 25  75, -10; +5");
    ASSERT_TRUE(batch.ok);
    ASSERT_EQ(batch.value.size(), 5U);
    EXPECT_EQ(batch.value[0], 50);
    EXPECT_EQ(batch.value[1], 25);
    EXPECT_EQ(batch.value[2], 75);
    EXPECT_EQ(batch.value[3], -10);
    EXPECT_EQ(batch.value[4], 5);
}

} // namespace
