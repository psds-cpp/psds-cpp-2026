#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include "parse_enum.cpp"

#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <type_traits>
#include <utility>

namespace {

enum class ErrorCode : int32_t {
    INVALID_CMD = 1,
    INVALID_PARAM,
    INVALID_PARAM_VALUE,
    OUT_OF_RESOURCE,
    NOT_READY,
    NOT_SUPPORTED,
    INVALID_STATE,
    ITEM_NOT_FOUND,
    CRYPT,
    STORAGE,
    ALREADY_EXISTS,
    ABORTED,
    ACCESS_DENIED,
    SERVICE,
    UNKNOWN,
    SCM_INVALID_REPLY = -1
};

enum class StorageFlag : uint32_t {
    INTERNAL = (1u << 0),
    READ_ONLY = (1u << 1),
    CYCLIC = (1u << 2),
    ENCRYPT= (1u << 3),
    SIGN = (1u << 4),
    SYSTEM = (1u << 5),
    ALL = INTERNAL | READ_ONLY | CYCLIC | ENCRYPT | SIGN | SYSTEM  // 63
};

enum class CmsResult : uint8_t {
    SIGNATURE_NOT_VERIFIED,
    SIGNATURE_VERIFIED,
    CERTIFICATE_VERIFIED,
    TIME_VERIFIED
};

enum class SmallSigned : int8_t {
    MIN = std::numeric_limits<int8_t>::min(),
    MAX = std::numeric_limits<int8_t>::max()
};

enum class SmallUnsigned : uint8_t {
    MIN = std::numeric_limits<uint8_t>::min(),
    MAX = std::numeric_limits<uint8_t>::max()
};

enum class LargeSigned : int64_t  {
    MIN = std::numeric_limits<int64_t>::min(),
    MAX = std::numeric_limits<int64_t>::max()
};

enum class LargeUnsigned : uint64_t {
    MIN = std::numeric_limits<uint64_t>::min(),
    MAX = std::numeric_limits<uint64_t>::max()
};

}

TEST(StorageFlag, RoundTripIndividualAndCombinations) {
    const auto maxV = StorageFlag::ALL;                // 63
    const auto minV = static_cast<StorageFlag>(0);

    for (uint32_t value = 0; value <= static_cast<uint32_t>(StorageFlag::ALL); ++value) {
        auto result = ParseEnum<StorageFlag>(std::to_string(value), maxV, minV);
        ASSERT_TRUE(result) << "value=" << value;
        EXPECT_EQ(static_cast<uint32_t>(*result), value);
    }
}

TEST(StorageFlag, AboveAllRejected) {
    const auto maxV = StorageFlag::ALL;
    const auto minV = static_cast<StorageFlag>(0);
    for (const char* str : {"64", "100", "1000", "4294967295"}) {
        EXPECT_FALSE(ParseEnum<StorageFlag>(str, maxV, minV)) << "str=" << str;
    }
}

TEST(StorageFlag, NegativeRejected) {
    const auto maxV = StorageFlag::ALL;
    const auto minV = static_cast<StorageFlag>(0);
    EXPECT_FALSE(ParseEnum<StorageFlag>("-1",  maxV, minV));
    EXPECT_FALSE(ParseEnum<StorageFlag>("-63", maxV, minV));
}

TEST(CmsResult, AllValues) {
    const auto maxV = CmsResult::TIME_VERIFIED;
    const auto minV = CmsResult::SIGNATURE_NOT_VERIFIED;
    for (uint8_t v = 0; v <= 3; ++v) {
        auto r = ParseEnum<CmsResult>(std::to_string(v), maxV, minV);
        ASSERT_TRUE(r) << "v=" << static_cast<unsigned>(v);
        EXPECT_EQ(static_cast<uint8_t>(*r), v);
    }
    EXPECT_FALSE(ParseEnum<CmsResult>("4", maxV, minV));
    EXPECT_FALSE(ParseEnum<CmsResult>("5", maxV, minV));
}

TEST(CmsResult, UintOverflowPrevented) {
    const auto maxV = CmsResult::TIME_VERIFIED;
    const auto minV = CmsResult::SIGNATURE_NOT_VERIFIED;
    EXPECT_FALSE(ParseEnum<CmsResult>("256",  maxV, minV));
    EXPECT_FALSE(ParseEnum<CmsResult>("300",  maxV, minV));
    EXPECT_FALSE(ParseEnum<CmsResult>("1000", maxV, minV));
}

TEST(SmallSigned, FullRangeRoundTrip) {
    const auto maxV = SmallSigned::MAX;
    const auto minV = SmallSigned::MIN;
    for (int value = -128; value <= 127; ++value) {
        auto result = ParseEnum<SmallSigned>(std::to_string(value), maxV, minV);
        ASSERT_TRUE(result) << "value=" << value;
        EXPECT_EQ(static_cast<int>(*result), value);
    }
}

TEST(SmallSigned, RejectsJustOutsideRange) {
    const auto maxV = SmallSigned::MAX;
    const auto minV = SmallSigned::MIN;
    EXPECT_FALSE(ParseEnum<SmallSigned>("-129", maxV, minV));
    EXPECT_FALSE(ParseEnum<SmallSigned>("128",  maxV, minV));
}

TEST(SmallSigned, PreventsIntOverflow) {
    const auto maxV = SmallSigned::MAX;
    const auto minV = SmallSigned::MIN;
    EXPECT_FALSE(ParseEnum<SmallSigned>("255",  maxV, minV));
    EXPECT_FALSE(ParseEnum<SmallSigned>("256",  maxV, minV));
    EXPECT_FALSE(ParseEnum<SmallSigned>("-255", maxV, minV));
    EXPECT_FALSE(ParseEnum<SmallSigned>("-256", maxV, minV));
    EXPECT_FALSE(ParseEnum<SmallSigned>("999",  maxV, minV));
    EXPECT_FALSE(ParseEnum<SmallSigned>("-999", maxV, minV));
}

TEST(SmallUnsigned, FullRangeRoundTrip) {
    const auto maxV = SmallUnsigned::MAX;
    const auto minV = SmallUnsigned::MIN;
    for (unsigned value = 0; value <= 255; ++value) {
        auto result = ParseEnum<SmallUnsigned>(std::to_string(value), maxV, minV);
        ASSERT_TRUE(result) << "v=" << value;
        EXPECT_EQ(static_cast<unsigned>(*result), value);
    }
}

TEST(SmallUnsigned, PreventsUint8WrapToZero) {
    const auto maxV = SmallUnsigned::MAX;
    const auto minV = SmallUnsigned::MIN;
    EXPECT_FALSE(ParseEnum<SmallUnsigned>("256",  maxV, minV));
    EXPECT_FALSE(ParseEnum<SmallUnsigned>("257",  maxV, minV));
    EXPECT_FALSE(ParseEnum<SmallUnsigned>("512",  maxV, minV));
    EXPECT_FALSE(ParseEnum<SmallUnsigned>("1000", maxV, minV));
}

TEST(SmallUnsigned, NegativeRejected) {
    const auto maxV = SmallUnsigned::MAX;
    const auto minV = SmallUnsigned::MIN;
    EXPECT_FALSE(ParseEnum<SmallUnsigned>("-1",  maxV, minV));
    EXPECT_FALSE(ParseEnum<SmallUnsigned>("-5",  maxV, minV));
    EXPECT_FALSE(ParseEnum<SmallUnsigned>("-255", maxV, minV));
}

TEST(LargeSigned, Int64MinBoundary) {
    const auto result = ParseEnum<LargeSigned>(
        "-9223372036854775808", LargeSigned::MAX, LargeSigned::MIN);
    ASSERT_TRUE(result);
    EXPECT_EQ(static_cast<int64_t>(*result), std::numeric_limits<int64_t>::min());
}

TEST(LargeSigned, Int64MaxBoundary) {
    const auto result = ParseEnum<LargeSigned>(
        "9223372036854775807", LargeSigned::MAX, LargeSigned::MIN);
    ASSERT_TRUE(result);
    EXPECT_EQ(static_cast<int64_t>(*result), std::numeric_limits<int64_t>::max());
}

TEST(LargeSigned, RejectsJustOutsideRange) {
    EXPECT_FALSE(ParseEnum<LargeSigned>(
        "-9223372036854775809", LargeSigned::MAX, LargeSigned::MIN));
    EXPECT_FALSE(ParseEnum<LargeSigned>(
        "9223372036854775808", LargeSigned::MAX, LargeSigned::MIN));
}

TEST(LargeSigned, HugeStringsRejectedWithoutUB) {
    std::string huge(200, '9');
    EXPECT_FALSE(ParseEnum<LargeSigned>( huge, LargeSigned::MAX, LargeSigned::MIN));
    EXPECT_FALSE(ParseEnum<LargeSigned>("-" + huge, LargeSigned::MAX, LargeSigned::MIN));
}

TEST(LargeUnsigned, Uint64MaxBoundary) {
    const auto result = ParseEnum<LargeUnsigned>(
        "18446744073709551615", LargeUnsigned::MAX, LargeUnsigned::MIN);
    ASSERT_TRUE(result);
    EXPECT_EQ(static_cast<uint64_t>(*result), std::numeric_limits<uint64_t>::max());
}

TEST(LargeUnsigned, RejectsJustOutsideRange) {
    EXPECT_FALSE(ParseEnum<LargeUnsigned>(
        "18446744073709551616", LargeUnsigned::MAX, LargeUnsigned::MIN));  // MAX + 1
}

TEST(LargeUnsigned, NegativeRejected) {
    EXPECT_FALSE(ParseEnum<LargeUnsigned>("-1", LargeUnsigned::MAX, LargeUnsigned::MIN));
}

TEST(LargeUnsigned, HugeStringsRejectedWithoutUB) {
    std::string huge(200, '9');
    EXPECT_FALSE(ParseEnum<LargeUnsigned>(huge, LargeUnsigned::MAX, LargeUnsigned::MIN));
}

TEST(UserRange, ErrorCode_NegativeFiftyToFifty) {
    const auto maxV = static_cast<ErrorCode>(50);
    const auto minV = static_cast<ErrorCode>(-50);

    EXPECT_TRUE (ParseEnum<ErrorCode>("0",   maxV, minV));
    EXPECT_TRUE (ParseEnum<ErrorCode>("15",  maxV, minV));
    EXPECT_TRUE (ParseEnum<ErrorCode>("25",  maxV, minV));
    EXPECT_TRUE (ParseEnum<ErrorCode>("-25", maxV, minV));
    EXPECT_TRUE (ParseEnum<ErrorCode>("50",  maxV, minV));
    EXPECT_TRUE (ParseEnum<ErrorCode>("-50", maxV, minV));
    EXPECT_FALSE(ParseEnum<ErrorCode>("51",  maxV, minV));
    EXPECT_FALSE(ParseEnum<ErrorCode>("-51", maxV, minV));
    EXPECT_FALSE(ParseEnum<ErrorCode>("100", maxV, minV));
}

TEST(UserRange, ErrorCode_NegativeFiftyToFifty_CutoffTrace) {
    const auto maxV = static_cast<ErrorCode>(50);
    const auto minV = static_cast<ErrorCode>(-50);

    ASSERT_TRUE (ParseEnum<ErrorCode>("50", maxV, minV));
    EXPECT_FALSE(ParseEnum<ErrorCode>("51",   maxV, minV));
    EXPECT_FALSE(ParseEnum<ErrorCode>("250",  maxV, minV));
    EXPECT_FALSE(ParseEnum<ErrorCode>("2500", maxV, minV));
    EXPECT_FALSE(ParseEnum<ErrorCode>("999999999999999999999", maxV, minV));
}

TEST(UserRange, StorageFlag_SixteenToThirtyTwo) {
    const auto maxV = StorageFlag::SYSTEM;   // 32
    const auto minV = StorageFlag::SIGN;     // 16

    EXPECT_TRUE (ParseEnum<StorageFlag>("16", maxV, minV));
    EXPECT_TRUE (ParseEnum<StorageFlag>("32", maxV, minV));

    EXPECT_TRUE (ParseEnum<StorageFlag>("17", maxV, minV));
    EXPECT_TRUE (ParseEnum<StorageFlag>("20", maxV, minV));
    EXPECT_TRUE (ParseEnum<StorageFlag>("31", maxV, minV));
    EXPECT_TRUE (ParseEnum<StorageFlag>("30", maxV, minV));

    EXPECT_FALSE(ParseEnum<StorageFlag>("0",   maxV, minV));
    EXPECT_FALSE(ParseEnum<StorageFlag>("15",  maxV, minV));
    EXPECT_FALSE(ParseEnum<StorageFlag>("33",  maxV, minV));
    EXPECT_FALSE(ParseEnum<StorageFlag>("63",  maxV, minV));
    EXPECT_FALSE(ParseEnum<StorageFlag>("100", maxV, minV));
}

TEST(UserRange, StorageFlag_SixteenToThirtyTwo_CutoffTrace) {
    const auto maxV = StorageFlag::SYSTEM;
    const auto minV = StorageFlag::SIGN;

    ASSERT_TRUE (ParseEnum<StorageFlag>("32", maxV, minV));
    EXPECT_FALSE(ParseEnum<StorageFlag>("33", maxV, minV));
    EXPECT_FALSE(ParseEnum<StorageFlag>("34", maxV, minV));
    EXPECT_FALSE(ParseEnum<StorageFlag>("39", maxV, minV));
    EXPECT_FALSE(ParseEnum<StorageFlag>("40", maxV, minV));
    EXPECT_FALSE(ParseEnum<StorageFlag>("99", maxV, minV));
}

TEST(UserRange, SmallSigned_UserNarrowsToMinusHundredHundred) {
    const auto maxV = static_cast<SmallSigned>(100);
    const auto minV = static_cast<SmallSigned>(-100);

    EXPECT_TRUE (ParseEnum<SmallSigned>("0",    maxV, minV));
    EXPECT_TRUE (ParseEnum<SmallSigned>("100",  maxV, minV));
    EXPECT_TRUE (ParseEnum<SmallSigned>("-100", maxV, minV));
    EXPECT_FALSE(ParseEnum<SmallSigned>("101",  maxV, minV));
    EXPECT_FALSE(ParseEnum<SmallSigned>("-101", maxV, minV));
    EXPECT_FALSE(ParseEnum<SmallSigned>("127",  maxV, minV));
    EXPECT_FALSE(ParseEnum<SmallSigned>("-128", maxV, minV));
}

TEST(UserRange, MinEqualsMax_OnlyThatValueAccepted) {
    const auto value = ErrorCode::INVALID_STATE;  // 7
    ASSERT_TRUE (ParseEnum<ErrorCode>("7", value, value));
    EXPECT_FALSE(ParseEnum<ErrorCode>("6", value, value));
    EXPECT_FALSE(ParseEnum<ErrorCode>("8", value, value));
    EXPECT_FALSE(ParseEnum<ErrorCode>("0", value, value));
}

TEST(UserRange, MinGreaterThanMax_EmptyRange) {
    const auto maxV = static_cast<ErrorCode>(-50);
    const auto minV = static_cast<ErrorCode>(50);

    EXPECT_FALSE(ParseEnum<ErrorCode>("0",   maxV, minV));
    EXPECT_FALSE(ParseEnum<ErrorCode>("5",   maxV, minV));
    EXPECT_FALSE(ParseEnum<ErrorCode>("-50", maxV, minV));
    EXPECT_FALSE(ParseEnum<ErrorCode>("50",  maxV, minV));
}

TEST(Cutoff, ErrorCode_RejectsAtTwoDigitStage) {
    const auto maxV = ErrorCode::UNKNOWN;
    const auto minV = ErrorCode::SCM_INVALID_REPLY;

    ASSERT_TRUE(ParseEnum<ErrorCode>("15", maxV, minV));
    EXPECT_FALSE(ParseEnum<ErrorCode>("16",   maxV, minV));
    EXPECT_FALSE(ParseEnum<ErrorCode>("25",   maxV, minV));
    EXPECT_FALSE(ParseEnum<ErrorCode>("250",  maxV, minV));
    EXPECT_FALSE(ParseEnum<ErrorCode>("2500", maxV, minV));
    EXPECT_FALSE(ParseEnum<ErrorCode>(std::string(200, '9'), maxV, minV));
}

TEST(Cutoff, SmallUnsigned_PreventsWrapToZero) {
    const auto maxV = SmallUnsigned::MAX;
    const auto minV = SmallUnsigned::MIN;
    ASSERT_TRUE (ParseEnum<SmallUnsigned>("255", maxV, minV));
    EXPECT_FALSE(ParseEnum<SmallUnsigned>("256", maxV, minV));
}

TEST(Cutoff, LeadingZerosDoNotDefeatCutoff) {
    const auto maxV = ErrorCode::UNKNOWN;
    const auto minV = ErrorCode::SCM_INVALID_REPLY;

    ASSERT_TRUE (ParseEnum<ErrorCode>("000000015",  maxV, minV));
    EXPECT_FALSE(ParseEnum<ErrorCode>("0000000250", maxV, minV));
    EXPECT_FALSE(ParseEnum<ErrorCode>("00000000016", maxV, minV));
}

TEST(Contract, DereferencesToEnumType) {
    auto result = ParseEnum<ErrorCode>("5", ErrorCode::UNKNOWN, ErrorCode::SCM_INVALID_REPLY);
    static_assert(
        std::is_same_v<std::remove_reference_t<decltype(*result)>, ErrorCode>,
        "operator* must yield ErrorCode&, not int& — caller switches on enum");
    ASSERT_TRUE(result);
    switch (*result) {
        case ErrorCode::NOT_READY: break;
        default: FAIL() << "expected NOT_READY";
    }
}

TEST(Contract, InvalidInputReturnsEmptyOptional) {
    const auto maxV = ErrorCode::UNKNOWN;
    const auto minV = ErrorCode::SCM_INVALID_REPLY;
    EXPECT_FALSE(ParseEnum<ErrorCode>("abc", maxV, minV));
    EXPECT_FALSE(ParseEnum<ErrorCode>("", maxV, minV));
    EXPECT_FALSE(ParseEnum<ErrorCode>("-", maxV, minV));
    EXPECT_FALSE(ParseEnum<ErrorCode>("16", maxV, minV));
}

TEST(NoThrow, NeverThrowsOnAnyInput) {
    const auto maxV = ErrorCode::UNKNOWN;
    const auto minV = ErrorCode::SCM_INVALID_REPLY;
    for (const char* str : {"", "-", "abc", "+5", " 5", "5 ", "1-2", "--5", "0x10", "1e5"}) {
        EXPECT_NO_THROW(ParseEnum<ErrorCode>(str, maxV, minV)) << "s=" << str;
    }
    EXPECT_NO_THROW(ParseEnum<ErrorCode>(std::string(500, 'x'), maxV, minV));

    const auto smaxV = StorageFlag::ALL;
    const auto sminV = static_cast<StorageFlag>(0);
    EXPECT_NO_THROW(ParseEnum<StorageFlag>("4294967296", smaxV, sminV));

    const auto lmaxV = LargeSigned::MAX;
    const auto lminV = LargeSigned::MIN;
    EXPECT_NO_THROW(ParseEnum<LargeSigned>("999999999999999999999999999", lmaxV, lminV));
}

TEST(MalformedInput, Rejected) {
    const auto maxV = ErrorCode::UNKNOWN;
    const auto minV = ErrorCode::SCM_INVALID_REPLY;
    for (const char* str : {"", "-", "+5", " 5", "5 ", "1-2", "--5", "abc", "12a", "a12", "0x10",
        "1e5", "1.5", "\t5", "5\n", "1/", "1:", "/", ":", "-+5", "- 5", "5-"}) {
        EXPECT_FALSE(ParseEnum<ErrorCode>(str, maxV, minV)) << "input=\"" << str << '\"';
    }
}

TEST(MalformedInput, NegativeZeroIsValid) {
    const auto maxV = ErrorCode::UNKNOWN;
    const auto minV = ErrorCode::SCM_INVALID_REPLY;
    auto result = ParseEnum<ErrorCode>("-0", maxV, minV);
    ASSERT_TRUE(result);
    EXPECT_EQ(static_cast<int32_t>(*result), 0);
}

TEST(MalformedInput, AcceptsStdStringAndLiteral) {
    const auto maxV = ErrorCode::UNKNOWN;
    const auto minV = ErrorCode::SCM_INVALID_REPLY;
    const std::string str = "3";
    auto from_string = ParseEnum<ErrorCode>(str, maxV, minV);
    auto from_literal = ParseEnum<ErrorCode>("3", maxV, minV);
    ASSERT_TRUE(from_string);
    ASSERT_TRUE(from_literal);
    EXPECT_EQ(*from_string, ErrorCode::INVALID_PARAM_VALUE);
    EXPECT_EQ(*from_literal, ErrorCode::INVALID_PARAM_VALUE);
}

TEST(Contract, ReturnType) {
    static_assert(std::is_same_v<decltype(ParseEnum<ErrorCode>(std::string("1"),
        ErrorCode::UNKNOWN, ErrorCode::SCM_INVALID_REPLY)), std::optional<ErrorCode>>);
    static_assert(std::is_same_v<decltype(ParseEnum<SmallUnsigned>("1", SmallUnsigned::MAX,
        SmallUnsigned::MIN)), std::optional<SmallUnsigned>>);
}

TEST(StorageFlag, FullUint32RangeNoWrap) {
    const auto maxV = static_cast<StorageFlag>(std::numeric_limits<uint32_t>::max());
    const auto minV = static_cast<StorageFlag>(0);
    auto top = ParseEnum<StorageFlag>("4294967295", maxV, minV);
    ASSERT_TRUE(top);
    EXPECT_EQ(static_cast<uint32_t>(*top), std::numeric_limits<uint32_t>::max());
    EXPECT_FALSE(ParseEnum<StorageFlag>("4294967296", maxV, minV));   // would wrap to 0
    EXPECT_FALSE(ParseEnum<StorageFlag>("4294967297", maxV, minV));   // would wrap to 1
    EXPECT_FALSE(ParseEnum<StorageFlag>("8589934592", maxV, minV));   // 2^33
}

TEST(LargeSigned, NegativeZeroAndLeadingZeros) {
    auto zero = ParseEnum<LargeSigned>("-0", LargeSigned::MAX, LargeSigned::MIN);
    ASSERT_TRUE(zero);
    EXPECT_EQ(static_cast<int64_t>(*zero), 0);
    auto min = ParseEnum<LargeSigned>("-0009223372036854775808", LargeSigned::MAX, LargeSigned::MIN);
    ASSERT_TRUE(min);
    EXPECT_EQ(static_cast<int64_t>(*min), std::numeric_limits<int64_t>::min());
}