#include <gtest/gtest.h>

#include <exception>
#include <functional>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

#include "result_class.cpp"


// ===========================================================================
// Тесты ErrorCode и ToString(ErrorCode)
// ===========================================================================

class ErrorCodeFixture : public ::testing::Test {
protected:
    struct CodeCase {
        ErrorCode code;
        std::string_view text;
        bool declared = true;
    };

    static const std::vector<CodeCase>& Cases() {
        static const std::vector<CodeCase> cases = {
            {ErrorCode::NONE, "NONE"},
            {ErrorCode::INVALID_PARAM, "INVALID_PARAM"},
            {ErrorCode::NOT_SUPPORTED, "NOT_SUPPORTED"},
            {ErrorCode::LOGIC_ERROR, "LOGIC_ERROR"},
            {ErrorCode::RUNTIME_ERROR, "RUNTIME_ERROR"},
            {ErrorCode::EXCEPTION, "EXCEPTION"},
            {ErrorCode::UNKNOWN, "UNKNOWN"},
            {static_cast<ErrorCode>(10), "UNKNOWN", false},
        };
        return cases;
    }
};

TEST_F(ErrorCodeFixture, ToStringReturnsNameOfEveryCode) {
    for (const auto& item : Cases()) {
        EXPECT_EQ(ToString(item.code), item.text)
            << "code=" << static_cast<int>(item.code);
    }
}

TEST_F(ErrorCodeFixture, EveryCodeHasDistinctName) {
    const auto& cases = Cases();
    for (std::size_t i = 0; i < cases.size(); ++i) {
        for (std::size_t j = i + 1; j < cases.size(); ++j) {
            EXPECT_NE(static_cast<int>(cases[i].code), static_cast<int>(cases[j].code));
            if (cases[i].declared && cases[j].declared) {
                EXPECT_NE(cases[i].text, cases[j].text);
            }
        }
    }
}

// ===========================================================================
// Тесты ResultError, ToString(ResultError), operator<<
// ===========================================================================

class ResultErrorFixture : public ::testing::Test {
protected:
    ResultErrorFixture()
        : logic_{ErrorCode::LOGIC_ERROR, "negative size"},
          bare_{ErrorCode::NONE, ""},
          runtime_{ErrorCode::RUNTIME_ERROR, "disk gone"} {}

    ResultError logic_;
    ResultError bare_;
    ResultError runtime_;
};

TEST_F(ResultErrorFixture, ToStringWithDescription) {
    EXPECT_EQ(ToString(logic_), "ERROR: LOGIC_ERROR (3), negative size");
}

TEST_F(ResultErrorFixture, ToStringWithoutDescriptionHasNoTrailingComma) {
    EXPECT_EQ(ToString(bare_), "ERROR: NONE (0)");
}

TEST_F(ResultErrorFixture, ToStringPrintsNumericCodeOfEveryCode) {
    EXPECT_EQ(ToString(ResultError{ErrorCode::NONE, ""}), "ERROR: NONE (0)");
    EXPECT_EQ(ToString(ResultError{ErrorCode::INVALID_PARAM, ""}),
        "ERROR: INVALID_PARAM (1)");
    EXPECT_EQ(ToString(ResultError{ErrorCode::NOT_SUPPORTED, ""}),
        "ERROR: NOT_SUPPORTED (2)");
    EXPECT_EQ(ToString(ResultError{ErrorCode::LOGIC_ERROR, ""}),
        "ERROR: LOGIC_ERROR (3)");
    EXPECT_EQ(ToString(ResultError{ErrorCode::RUNTIME_ERROR, ""}),
        "ERROR: RUNTIME_ERROR (4)");
    EXPECT_EQ(ToString(ResultError{ErrorCode::EXCEPTION, ""}),
        "ERROR: EXCEPTION (5)");
    EXPECT_EQ(ToString(ResultError{ErrorCode::UNKNOWN, ""}), "ERROR: UNKNOWN (6)");
}

TEST_F(ResultErrorFixture, ToStringKeepsDescriptionVerbatim) {
    const ResultError mixed{ErrorCode::INVALID_PARAM, "width=0, height=-1"};
    EXPECT_EQ(ToString(mixed), "ERROR: INVALID_PARAM (1), width=0, height=-1");
}

TEST_F(ResultErrorFixture, StreamOperatorWritesSameTextAsToString) {
    std::ostringstream os;
    os << runtime_;
    EXPECT_EQ(os.str(), ToString(runtime_));
}

TEST_F(ResultErrorFixture, StreamOperatorSupportsChaining) {
    std::ostringstream os;
    os << logic_ << " | " << bare_;
    EXPECT_EQ(os.str(), "ERROR: LOGIC_ERROR (3), negative size | ERROR: NONE (0)");
}

TEST_F(ResultErrorFixture, StreamOperatorReturnsTheSameStream) {
    std::ostringstream os;
    std::ostream& returned = (os << logic_);
    EXPECT_EQ(&returned, &os);
    EXPECT_TRUE(os.good());
}

TEST_F(ResultErrorFixture, FieldsAreAccessibleByNamesFromTask) {
    ResultError error{ErrorCode::NOT_SUPPORTED, "not supported"};
    EXPECT_EQ(error.code, ErrorCode::NOT_SUPPORTED);
    EXPECT_EQ(error.desc, "not supported");
}

// ===========================================================================
// Тесты Result<T>
// ===========================================================================

class ResultTStateFixture : public ::testing::Test {
protected:
    Result<int> ok_{Result<int>::Ok(4)};
    Result<int> failed_{Result<int>::Fail({ErrorCode::INVALID_PARAM, "bad size"})};
    const Result<int> constOk_{Result<int>::Ok(9)};
};

TEST_F(ResultTStateFixture, OkHoldsValue) {
    EXPECT_TRUE(ok_.IsSuccess());
    EXPECT_FALSE(ok_.IsError());
    EXPECT_TRUE(static_cast<bool>(ok_));
}

TEST_F(ResultTStateFixture, FailHoldsError) {
    EXPECT_FALSE(failed_.IsSuccess());
    EXPECT_TRUE(failed_.IsError());
    EXPECT_FALSE(static_cast<bool>(failed_));
}

TEST_F(ResultTStateFixture, StateQueriesWorkOnConstObject) {
    EXPECT_TRUE(constOk_.IsSuccess());
    EXPECT_FALSE(constOk_.IsError());
    EXPECT_TRUE(static_cast<bool>(constOk_));
}

TEST_F(ResultTStateFixture, ConstructorFromValueIsSuccess) {
    Result<int> result(3);
    ASSERT_TRUE(result.IsSuccess());
    EXPECT_EQ(result.Value(), 3);
}

TEST_F(ResultTStateFixture, ConstructorFromErrorIsFailure) {
    Result<int> result{ResultError{ErrorCode::LOGIC_ERROR, "some problem"}};
    ASSERT_TRUE(result.IsError());
    EXPECT_EQ(result.Error().code, ErrorCode::LOGIC_ERROR);
    EXPECT_EQ(result.Error().desc, "some problem");
}

TEST_F(ResultTStateFixture, ErrorPayloadIsKept) {
    ASSERT_TRUE(failed_.IsError());
    EXPECT_EQ(failed_.Error().code, ErrorCode::INVALID_PARAM);
    EXPECT_EQ(failed_.Error().desc, "bad size");
}

TEST_F(ResultTStateFixture, WorksWithNonTrivialPayload) {
    const auto ok = Result<std::string>::Ok("text");
    const auto fail = Result<std::string>::Fail({ErrorCode::NOT_SUPPORTED, "no"});
    ASSERT_TRUE(ok.IsSuccess());
    EXPECT_EQ(ok.Value(), "text");
    ASSERT_TRUE(fail.IsError());
    EXPECT_EQ(fail.Error().code, ErrorCode::NOT_SUPPORTED);
}

TEST_F(ResultTStateFixture, CopyKeepsState) {
    const auto copyOfOk = ok_;
    const auto copyOfFail = failed_;
    EXPECT_TRUE(copyOfOk.IsSuccess());
    EXPECT_EQ(copyOfOk.Value(), 4);
    EXPECT_TRUE(copyOfFail.IsError());
    EXPECT_EQ(copyOfFail.Error().desc, "bad size");
}

TEST_F(ResultTStateFixture, UseInIfStatement) {
    if (ok_) {
        SUCCEED();
    } else {
        ADD_FAILURE() << "Result with value must be true";
    }
    EXPECT_FALSE(static_cast<bool>(failed_));
}

TEST_F(ResultTStateFixture, BoolOperatorIsExplicit) {
    static_assert(!std::is_convertible_v<const Result<int>&, bool>);
    static_assert(std::is_constructible_v<bool, const Result<int>&>);
}

// ===========================================================================
// Тесты Result<T> для перегрузок метода Value()
// ===========================================================================

class ResultTValueFixture : public ::testing::Test {
protected:
    Result<int> ok_{Result<int>::Ok(4)};
    Result<int> failed_{Result<int>::Fail({ErrorCode::UNKNOWN, ""})};
    Result<std::string> text_{Result<std::string>::Ok("payload")};
};

TEST_F(ResultTValueFixture, ReturnsStoredValue) {
    EXPECT_EQ(ok_.Value(), 4);
    EXPECT_EQ(text_.Value(), "payload");
}

TEST_F(ResultTValueFixture, LvalueOverloadAllowsModification) {
    ok_.Value() = 11;
    EXPECT_EQ(ok_.Value(), 11);
}

TEST_F(ResultTValueFixture, LvalueOverloadReturnsReference) {
    static_assert(std::is_same_v<decltype(std::declval<Result<int>&>().Value()), int&>);
    int& ref = ok_.Value();
    ref = 12;
    EXPECT_EQ(ok_.Value(), 12);
}

TEST_F(ResultTValueFixture, ConstOverloadReturnsConstReference) {
    const auto result = Result<int>::Ok(5);
    static_assert(std::is_same_v<decltype(std::declval<const Result<int>&>().Value()), const int&>);
    EXPECT_EQ(result.Value(), 5);
}

TEST_F(ResultTValueFixture, RvalueOverloadMovesValueOut) {
    auto result = Result<std::string>::Ok("text");
    static_assert(std::is_same_v<decltype(std::declval<Result<std::string>>().Value()),
        std::string&&>);
    std::string taken = std::move(result).Value();
    EXPECT_EQ(taken, "text");
}

TEST_F(ResultTValueFixture, ThrowsExceptionWhenHoldsError) {
    EXPECT_THROW(failed_.Value(), std::exception);
}

TEST_F(ResultTValueFixture, ThrowsOnConstError) {
    const auto failed = Result<int>::Fail({ErrorCode::UNKNOWN, ""});
    EXPECT_THROW(failed.Value(), std::exception);
}

TEST_F(ResultTValueFixture, MoveOnlyPayloadThroughRvalueOverload) {
    auto result = Result<std::unique_ptr<int>>::Ok(std::make_unique<int>(7));
    ASSERT_TRUE(result.IsSuccess());
    auto taken = std::move(result).Value();
    ASSERT_NE(taken, nullptr);
    EXPECT_EQ(*taken, 7);
}

// ===========================================================================
// Тесты Result<T> для перегрузок метода Error()
// ===========================================================================

class ResultTErrorFixture : public ::testing::Test {
protected:
    Result<int> failed_{Result<int>::Fail({ErrorCode::RUNTIME_ERROR, "disk gone"})};
    Result<int> ok_{Result<int>::Ok(1)};
};

TEST_F(ResultTErrorFixture, ReturnsStoredError) {
    EXPECT_EQ(failed_.Error().code, ErrorCode::RUNTIME_ERROR);
    EXPECT_EQ(failed_.Error().desc, "disk gone");
}

TEST_F(ResultTErrorFixture, LvalueOverloadAllowsModification) {
    failed_.Error().desc = "updated";
    EXPECT_EQ(failed_.Error().desc, "updated");
}

TEST_F(ResultTErrorFixture, LvalueOverloadReturnsReference) {
    static_assert(std::is_same_v<decltype(std::declval<Result<int>&>().Error()), ResultError&>);
}

TEST_F(ResultTErrorFixture, ConstOverloadReturnsConstReference) {
    const auto result = Result<int>::Fail({ErrorCode::UNKNOWN, "x"});
    static_assert(std::is_same_v<decltype(std::declval<const Result<int>&>().Error()),
        const ResultError&>);
    EXPECT_EQ(result.Error().code, ErrorCode::UNKNOWN);
}

TEST_F(ResultTErrorFixture, RvalueOverloadMovesErrorOut) {
    auto result = Result<int>::Fail({ErrorCode::LOGIC_ERROR, "late"});
    static_assert(std::is_same_v<decltype(std::declval<Result<int>>().Error()), ResultError&&>);
    ResultError taken = std::move(result).Error();
    EXPECT_EQ(taken.code, ErrorCode::LOGIC_ERROR);
    EXPECT_EQ(taken.desc, "late");
}

TEST_F(ResultTErrorFixture, ThrowsLogicErrorWhenHoldsValue) {
    EXPECT_THROW(ok_.Error(), std::logic_error);
}

TEST_F(ResultTErrorFixture, ThrowsOnConstValue) {
    const auto ok = Result<int>::Ok(2);
    EXPECT_THROW(ok.Error(), std::logic_error);
}

// ===========================================================================
// Тесты Result<T>: типы, категории и хранение значений
// ===========================================================================

class ResultTTypesFixture : public ::testing::Test {
protected:
    struct Point {
        int x = 1;
        int y = 2;
    };
};

TEST_F(ResultTTypesFixture, OverloadsAreDistinct) {
    using R = Result<int>;
    static_assert(std::is_same_v<decltype(std::declval<R&>().Value()), int&>);
    static_assert(std::is_same_v<decltype(std::declval<const R&>().Value()), const int&>);
    static_assert(std::is_same_v<decltype(std::declval<R&&>().Value()), int&&>);
    static_assert(std::is_same_v<decltype(std::declval<R&>().Error()), ResultError&>);
    static_assert(std::is_same_v<decltype(std::declval<const R&>().Error()),
                                 const ResultError&>);
    static_assert(std::is_same_v<decltype(std::declval<R&&>().Error()), ResultError&&>);
}

TEST_F(ResultTTypesFixture, UserTypeIsStoredByValue) {
    const auto result = Result<Point>::Ok(Point{3, 4});
    ASSERT_TRUE(result.IsSuccess());
    EXPECT_EQ(result.Value().x, 3);
    EXPECT_EQ(result.Value().y, 4);
}

TEST_F(ResultTTypesFixture, MoveOnlyTypeIsSupported) {
    static_assert(!std::is_copy_constructible_v<Result<std::unique_ptr<int>>>);
    static_assert(std::is_move_constructible_v<Result<std::unique_ptr<int>>>);
    auto result = Result<std::unique_ptr<int>>::Ok(std::make_unique<int>(1));
    auto moved = std::move(result);
    ASSERT_TRUE(moved.IsSuccess());
    EXPECT_EQ(*moved.Value(), 1);
}

TEST_F(ResultTTypesFixture, ResultOfConstValueIsAllowed) {
    const auto result = Result<const int>::Ok(5);
    EXPECT_EQ(result.Value(), 5);
}

TEST_F(ResultTTypesFixture, ValueAndErrorHaveNoCommonType) {
    static_assert(!std::is_same_v<decltype(std::declval<Result<int>&>().Value()),
        decltype(std::declval<Result<int>&>().Error())>);
}

// ===========================================================================
// Тесты Result<void> для состояния, Ok() и Fail()
// ===========================================================================

class ResultVoidStateFixture : public ::testing::Test {
protected:
    Result<void> success_{};
    Result<void> failed_{Result<void>::Fail({ErrorCode::NOT_SUPPORTED, "nope"})};
};

TEST_F(ResultVoidStateFixture, DefaultConstructedIsSuccess) {
    EXPECT_TRUE(success_.IsSuccess());
    EXPECT_FALSE(success_.IsError());
    EXPECT_TRUE(static_cast<bool>(success_));
}

TEST_F(ResultVoidStateFixture, OkHasNoArguments) {
    const auto ok = Result<void>::Ok();
    EXPECT_TRUE(ok.IsSuccess());
    EXPECT_FALSE(ok.IsError());
    EXPECT_TRUE(static_cast<bool>(ok));
}

TEST_F(ResultVoidStateFixture, FailHoldsError) {
    EXPECT_FALSE(failed_.IsSuccess());
    EXPECT_TRUE(failed_.IsError());
    EXPECT_FALSE(static_cast<bool>(failed_));
    EXPECT_EQ(failed_.Error().code, ErrorCode::NOT_SUPPORTED);
    EXPECT_EQ(failed_.Error().desc, "nope");
}

TEST_F(ResultVoidStateFixture, ConstructorFromErrorIsFailure) {
    Result<void> result{ResultError{ErrorCode::EXCEPTION, "boom"}};
    ASSERT_TRUE(result.IsError());
    EXPECT_EQ(result.Error().desc, "boom");
}

TEST_F(ResultVoidStateFixture, CopyKeepsState) {
    const auto copyOfSuccess = success_;
    const auto copyOfFail = failed_;
    EXPECT_TRUE(copyOfSuccess.IsSuccess());
    EXPECT_TRUE(copyOfFail.IsError());
    EXPECT_EQ(copyOfFail.Error().code, ErrorCode::NOT_SUPPORTED);
}

TEST_F(ResultVoidStateFixture, UseInIfStatement) {
    if (!success_) {
        ADD_FAILURE() << "успешный Result<void> не привёл себя как true";
    }
    EXPECT_FALSE(static_cast<bool>(failed_));
}

TEST_F(ResultVoidStateFixture, BoolOperatorIsExplicit) {
    static_assert(!std::is_convertible_v<const Result<void>&, bool>);
    static_assert(std::is_constructible_v<bool, const Result<void>&>);
}

// ===========================================================================
// Тесты Result<void> для метода Error()
// ===========================================================================

class ResultVoidErrorFixture : public ::testing::Test {
protected:
    Result<void> failed_{Result<void>::Fail({ErrorCode::RUNTIME_ERROR, "disk gone"})};
    Result<void> success_{};
};

TEST_F(ResultVoidErrorFixture, ReturnsStoredError) {
    EXPECT_EQ(failed_.Error().code, ErrorCode::RUNTIME_ERROR);
    EXPECT_EQ(failed_.Error().desc, "disk gone");
}

TEST_F(ResultVoidErrorFixture, LvalueOverloadReturnsReference) {
    static_assert(std::is_same_v<decltype(std::declval<Result<void>&>().Error()), ResultError&>);
    failed_.Error().desc = "updated";
    EXPECT_EQ(failed_.Error().desc, "updated");
}

TEST_F(ResultVoidErrorFixture, ConstOverloadReturnsConstReference) {
    const auto result = Result<void>::Fail({ErrorCode::UNKNOWN, "x"});
    static_assert(std::is_same_v<decltype(std::declval<const Result<void>&>().Error()),
        const ResultError&>);
    EXPECT_EQ(result.Error().code, ErrorCode::UNKNOWN);
}

TEST_F(ResultVoidErrorFixture, RvalueOverloadMovesErrorOut) {
    auto result = Result<void>::Fail({ErrorCode::LOGIC_ERROR, "late"});
    static_assert(std::is_same_v<decltype(std::declval<Result<void>>().Error()), ResultError&&>);
    ResultError taken = std::move(result).Error();
    EXPECT_EQ(taken.code, ErrorCode::LOGIC_ERROR);
    EXPECT_EQ(taken.desc, "late");
}

TEST_F(ResultVoidErrorFixture, ThrowsLogicErrorOnSuccess) {
    EXPECT_THROW(success_.Error(), std::logic_error);
    EXPECT_THROW(Result<void>::Ok().Error(), std::logic_error);
}

// ===========================================================================
// Тесты Execute
// ===========================================================================

namespace {

int Add(int a, int b) { return a + b; }

struct Bucket {
    int size = 5;
    int Size() const noexcept { return size; }
    int Grow(int count) { return size += count; }
};

struct Multiplier {
    int factor = 3;
    int operator()(int value) const { return value * factor; }
};

struct NetworkError : std::exception {
    const char* what() const noexcept override { return "socket closed"; }
};

struct NotAStdException {};

struct ThrowingCopy {
    ThrowingCopy() = default;
    ThrowingCopy(const ThrowingCopy&) { throw std::runtime_error("copy failed"); }
};

struct ThrowingNullary {
    int operator()() const { throw std::runtime_error("x"); }
};

struct VoidThrowingNullary {
    void operator()() const { throw std::logic_error("x"); }
};

}  // namespace


class ExecuteValueFixture : public ::testing::Test {};

TEST_F(ExecuteValueFixture, NoArguments) {
    const auto result = Execute([] { return 2 + 2; });
    static_assert(std::is_same_v<decltype(result), const Result<int>>);
    ASSERT_TRUE(result.IsSuccess());
    EXPECT_EQ(result.Value(), 4);
}

TEST_F(ExecuteValueFixture, TwoArguments) {
    const auto result = Execute([](int a, int b) { return a + b; }, 2, 3);
    ASSERT_TRUE(result.IsSuccess());
    EXPECT_EQ(result.Value(), 5);
}

TEST_F(ExecuteValueFixture, ArgumentsOfDifferentTypes) {
    const auto result = Execute([](const std::string& prefix, int value) {
            return prefix + std::to_string(value); }, std::string("n="), 7);
    static_assert(std::is_same_v<decltype(result), const Result<std::string>>);
    ASSERT_TRUE(result.IsSuccess());
    EXPECT_EQ(result.Value(), "n=7");
}

TEST_F(ExecuteValueFixture, LvalueReferenceArgumentIsNotCopied) {
    int box = 10;
    const auto result = Execute([](int& value) { return ++value; }, box);
    ASSERT_TRUE(result.IsSuccess());
    EXPECT_EQ(result.Value(), 11);
    EXPECT_EQ(box, 11);
}

TEST_F(ExecuteValueFixture, ReturnedReferenceDecaysToValue) {
    std::string source = "shared";
    const auto result = Execute([&source]() -> std::string& { return source; });
    static_assert(std::is_same_v<decltype(result), const Result<std::string>>);
    ASSERT_TRUE(result.IsSuccess());
    EXPECT_EQ(result.Value(), "shared");
}

TEST_F(ExecuteValueFixture, MoveOnlyValuePassesThrough) {
    const auto result = Execute([] { return std::make_unique<int>(11); });
    static_assert(
        std::is_same_v<decltype(result), const Result<std::unique_ptr<int>>>);
    ASSERT_TRUE(result.IsSuccess());
    ASSERT_NE(result.Value(), nullptr);
    EXPECT_EQ(*result.Value(), 11);
}

TEST_F(ExecuteValueFixture, ResultIsUsableAsCondition) {
    if (const auto result = Execute([](int v) { return v; }, 3); result) {
        EXPECT_EQ(result.Value(), 3);
    } else {
        ADD_FAILURE() << "failed";
    }
}

class ExecuteVoidFixture : public ::testing::Test {};

TEST_F(ExecuteVoidFixture, NoArguments) {
    int counter = 0;
    const auto result = Execute([&counter] { ++counter; });
    static_assert(std::is_same_v<decltype(result), const Result<void>>);
    EXPECT_TRUE(result.IsSuccess());
    EXPECT_EQ(counter, 1);
}

TEST_F(ExecuteVoidFixture, WithArguments) {
    int sink = 0;
    const auto result = Execute([&sink](int value) { sink += value; }, 7);
    static_assert(std::is_same_v<decltype(result), const Result<void>>);
    EXPECT_TRUE(result.IsSuccess());
    EXPECT_EQ(sink, 7);
}

TEST_F(ExecuteVoidFixture, ExplicitVoidReturnType) {
    const auto result = Execute([](int) -> void {}, 3);
    static_assert(std::is_same_v<decltype(result), const Result<void>>);
    EXPECT_TRUE(result.IsSuccess());
    EXPECT_FALSE(result.IsError());
}

TEST_F(ExecuteVoidFixture, PredicateMutatesByReferenceArgument) {
    std::string target = "text";
    const auto result = Execute([](std::string& value) { value.clear(); }, target);
    static_assert(std::is_same_v<decltype(result), const Result<void>>);
    EXPECT_TRUE(result.IsSuccess());
    EXPECT_TRUE(target.empty());
}

class ExecuteReadyResultFixture : public ::testing::Test {};

TEST_F(ExecuteReadyResultFixture, ReadyResultIsNotWrappedTwice) {
    const auto result = Execute([] { return Result<int>::Ok(7); });
    static_assert(std::is_same_v<decltype(result), const Result<int>>);
    ASSERT_TRUE(result.IsSuccess());
    EXPECT_EQ(result.Value(), 7);
}

TEST_F(ExecuteReadyResultFixture, ReadyErrorKeepsCodeAndDesc) {
    const auto result = Execute(
        [] { return Result<int>::Fail(ResultError{ErrorCode::INVALID_PARAM, "bad size"}); });
    static_assert(std::is_same_v<decltype(result), const Result<int>>);
    ASSERT_TRUE(result.IsError());
    EXPECT_EQ(result.Error().code, ErrorCode::INVALID_PARAM);
    EXPECT_EQ(result.Error().desc, "bad size");
}

TEST_F(ExecuteReadyResultFixture, ReadyNotSupportedCodeSurvives) {
    const auto result = Execute(
        [] { return Result<std::string>::Fail({ErrorCode::NOT_SUPPORTED, "no"}); });
    ASSERT_TRUE(result.IsError());
    EXPECT_EQ(result.Error().code, ErrorCode::NOT_SUPPORTED);
}

TEST_F(ExecuteReadyResultFixture, ReadyVoidResult) {
    const auto result = Execute([] { return Result<void>::Ok(); });
    static_assert(std::is_same_v<decltype(result), const Result<void>>);
    EXPECT_TRUE(result.IsSuccess());
}

TEST_F(ExecuteReadyResultFixture, ReadyVoidFailure) {
    const auto result = Execute(
        [] { return Result<void>::Fail({ErrorCode::NOT_SUPPORTED, "nope"}); });
    static_assert(std::is_same_v<decltype(result), const Result<void>>);
    ASSERT_TRUE(result.IsError());
    EXPECT_EQ(result.Error().code, ErrorCode::NOT_SUPPORTED);
}

TEST_F(ExecuteReadyResultFixture, ReadyResultWithArguments) {
    const auto result = Execute([](int value) { return Result<int>::Ok(value * 2); }, 21);
    static_assert(std::is_same_v<decltype(result), const Result<int>>);
    EXPECT_EQ(result.Value(), 42);
}

TEST_F(ExecuteReadyResultFixture, ReadyMoveOnlyResultIsNotCopied) {
    const auto result = Execute(
        [] { return Result<std::unique_ptr<int>>::Ok(std::make_unique<int>(5)); });
    static_assert(
        std::is_same_v<decltype(result), const Result<std::unique_ptr<int>>>);
    ASSERT_TRUE(result.IsSuccess());
    ASSERT_NE(result.Value(), nullptr);
    EXPECT_EQ(*result.Value(), 5);
}

class ExecuteInvocableFixture : public ::testing::Test {
protected:
    Bucket bucket_;
};

TEST_F(ExecuteInvocableFixture, FunctionByName) {
    const auto result = Execute(Add, 40, 2);
    ASSERT_TRUE(result.IsSuccess());
    EXPECT_EQ(result.Value(), 42);
}

TEST_F(ExecuteInvocableFixture, FunctionPointer) {
    static int (*add)(int, int) = Add;
    const auto result = Execute(add, 40, 2);
    ASSERT_TRUE(result.IsSuccess());
    EXPECT_EQ(result.Value(), 42);
}

TEST_F(ExecuteInvocableFixture, MemberFunctionPointerOnObject) {
    const auto result = Execute(&Bucket::Size, bucket_);
    ASSERT_TRUE(result.IsSuccess());
    EXPECT_EQ(result.Value(), 5);
}

TEST_F(ExecuteInvocableFixture, MemberFunctionPointerOnPointer) {
    // std::invoke умеет и (obj->*pmf)() - при ручном вызове эта форма теряется.
    const auto result = Execute(&Bucket::Size, &bucket_);
    ASSERT_TRUE(result.IsSuccess());
    EXPECT_EQ(result.Value(), 5);
}

TEST_F(ExecuteInvocableFixture, MemberFunctionWithExtraArgument) {
    const auto result = Execute(&Bucket::Grow, bucket_, 2);
    ASSERT_TRUE(result.IsSuccess());
    EXPECT_EQ(result.Value(), 7);
    EXPECT_EQ(bucket_.size, 7);
}

TEST_F(ExecuteInvocableFixture, MemberDataPointer) {
    const auto result = Execute(&Bucket::size, bucket_);
    static_assert(std::is_same_v<decltype(result), const Result<int>>);
    ASSERT_TRUE(result.IsSuccess());
    EXPECT_EQ(result.Value(), 5);
}

TEST_F(ExecuteInvocableFixture, StdFunction) {
    const std::function<int(int, int)> mul = [](int a, int b) { return a * b; };
    const auto result = Execute(mul, 6, 7);
    ASSERT_TRUE(result.IsSuccess());
    EXPECT_EQ(result.Value(), 42);
}

TEST_F(ExecuteInvocableFixture, FunctorObject) {
    const auto result = Execute(Multiplier{4}, 5);
    ASSERT_TRUE(result.IsSuccess());
    EXPECT_EQ(result.Value(), 20);
}

TEST_F(ExecuteInvocableFixture, MutableLambda) {
    const auto result = Execute([count = 0](int add) mutable { return count += add; }, 3);
    ASSERT_TRUE(result.IsSuccess());
    EXPECT_EQ(result.Value(), 3);
}

TEST_F(ExecuteInvocableFixture, LambdaCapturingByReference) {
    int threshold = 10;
    const auto result = Execute([&threshold](int value) { return value > threshold; }, 15);
    ASSERT_TRUE(result.IsSuccess());
    EXPECT_TRUE(result.Value());
}

TEST_F(ExecuteInvocableFixture, SeveralArgumentsOfMixedKinds) {
    struct Pair {
        std::string name;
        int count;
    };
    const auto result = Execute(
        [](std::string prefix, const Pair& pair, bool flag) {
            return prefix + pair.name + (flag ? "!" : "?") + std::to_string(pair.count);
        },
        std::string("x/"), Pair{"a", 2}, true);
    static_assert(std::is_same_v<decltype(result), const Result<std::string>>);
    ASSERT_TRUE(result.IsSuccess());
    EXPECT_EQ(result.Value(), "x/a!2");
}

class ExecuteExceptionFixture : public ::testing::Test {};

TEST_F(ExecuteExceptionFixture, LogicError) {
    const auto result = Execute([]() -> int { throw std::logic_error("negative size"); });
    ASSERT_TRUE(result.IsError());
    EXPECT_EQ(result.Error().code, ErrorCode::LOGIC_ERROR);
    EXPECT_EQ(result.Error().desc, "negative size");
}

TEST_F(ExecuteExceptionFixture, InvalidArgumentIsLogicError) {
    const auto result = Execute([]() -> int { throw std::invalid_argument("bad arg"); });
    ASSERT_TRUE(result.IsError());
    EXPECT_EQ(result.Error().code, ErrorCode::LOGIC_ERROR);
    EXPECT_EQ(result.Error().desc, "bad arg");
}

TEST_F(ExecuteExceptionFixture, OutOfRangeIsLogicError) {
    const auto result = Execute([]() -> int { throw std::out_of_range("index"); });
    ASSERT_TRUE(result.IsError());
    EXPECT_EQ(result.Error().code, ErrorCode::LOGIC_ERROR);
}

TEST_F(ExecuteExceptionFixture, RuntimeError) {
    const auto result = Execute([]() -> int { throw std::runtime_error("disk gone"); });
    ASSERT_TRUE(result.IsError());
    EXPECT_EQ(result.Error().code, ErrorCode::RUNTIME_ERROR);
    EXPECT_EQ(result.Error().desc, "disk gone");
}

TEST_F(ExecuteExceptionFixture, RangeErrorIsRuntimeError) {
    const auto result = Execute([]() -> int { throw std::range_error("overflow"); });
    ASSERT_TRUE(result.IsError());
    EXPECT_EQ(result.Error().code, ErrorCode::RUNTIME_ERROR);
}

TEST_F(ExecuteExceptionFixture, PlainStdException) {
    const auto result = Execute([]() -> int { throw NetworkError{}; });
    ASSERT_TRUE(result.IsError());
    EXPECT_EQ(result.Error().code, ErrorCode::EXCEPTION);
    EXPECT_EQ(result.Error().desc, "socket closed");
}

TEST_F(ExecuteExceptionFixture, ForeignExceptionBecomesUnknown) {
    const auto result = Execute([]() -> int { throw 42; });
    ASSERT_TRUE(result.IsError());
    EXPECT_EQ(result.Error().code, ErrorCode::UNKNOWN);
}

TEST_F(ExecuteExceptionFixture, ForeignClassTypeBecomesUnknown) {
    const auto result = Execute([]() -> int { throw NotAStdException{}; });
    ASSERT_TRUE(result.IsError());
    EXPECT_EQ(result.Error().code, ErrorCode::UNKNOWN);
}

TEST_F(ExecuteExceptionFixture, ExceptionFromVoidPredicate) {
    const auto result = Execute([] { throw std::runtime_error("boom"); });
    static_assert(std::is_same_v<decltype(result), const Result<void>>);
    ASSERT_TRUE(result.IsError());
    EXPECT_EQ(result.Error().code, ErrorCode::RUNTIME_ERROR);
    EXPECT_EQ(result.Error().desc, "boom");
}

TEST_F(ExecuteExceptionFixture, ExceptionFromReadyResultKeepsType) {
    const auto result = Execute([]() -> Result<int> { throw std::logic_error("late"); });
    static_assert(std::is_same_v<decltype(result), const Result<int>>);
    ASSERT_TRUE(result.IsError());
    EXPECT_EQ(result.Error().code, ErrorCode::LOGIC_ERROR);
    EXPECT_EQ(result.Error().desc, "late");
}

TEST_F(ExecuteExceptionFixture, ExceptionFromReadyVoidResultKeepsType) {
    const auto result = Execute([]() -> Result<void> { throw std::runtime_error("late"); });
    static_assert(std::is_same_v<decltype(result), const Result<void>>);
    ASSERT_TRUE(result.IsError());
    EXPECT_EQ(result.Error().code, ErrorCode::RUNTIME_ERROR);
}

TEST_F(ExecuteExceptionFixture, ExceptionWhilePassingArgument) {
    const auto result = Execute([](ThrowingCopy) { return 1; }, ThrowingCopy{});
    ASSERT_TRUE(result.IsError());
    EXPECT_EQ(result.Error().code, ErrorCode::RUNTIME_ERROR);
    EXPECT_EQ(result.Error().desc, "copy failed");
}

TEST_F(ExecuteExceptionFixture, EmptyWhatGivesEmptyDescription) {
    const auto result = Execute([]() -> int { throw std::logic_error(""); });
    ASSERT_TRUE(result.IsError());
    EXPECT_EQ(result.Error().code, ErrorCode::LOGIC_ERROR);
    EXPECT_TRUE(result.Error().desc.empty());
}

class ExecuteContractFixture : public ::testing::Test {};

TEST_F(ExecuteContractFixture, IsNoexcept) {
    static_assert(noexcept(Execute(ThrowingNullary{})));
    static_assert(noexcept(Execute(VoidThrowingNullary{})));
    static_assert(noexcept(Execute(Add, 1, 2)));
    EXPECT_TRUE(noexcept(Execute(Add, 1, 2)));
}

TEST_F(ExecuteContractFixture, NothingEscapesToTheCaller) {
    const auto result = Execute([]() -> int { throw NotAStdException{}; });
    EXPECT_TRUE(result.IsError());
}

TEST_F(ExecuteContractFixture, PredicateIsCalledExactlyOnce) {
    int calls = 0;
    const auto result = Execute([&calls](int value) { ++calls; return value; }, 5);
    EXPECT_TRUE(result.IsSuccess());
    EXPECT_EQ(calls, 1);
}

TEST_F(ExecuteContractFixture, PredicateIsCalledExactlyOnceOnReadyResult) {
    int calls = 0;
    const auto result = Execute([&calls] { ++calls; return Result<void>::Ok(); });
    EXPECT_TRUE(result.IsSuccess());
    EXPECT_EQ(calls, 1);
}

TEST_F(ExecuteContractFixture, SuccessfulCallDoesNotCreateError) {
    const auto result = Execute(Add, 1, 2);
    ASSERT_TRUE(result.IsSuccess());
    EXPECT_FALSE(result.IsError());
    EXPECT_TRUE(static_cast<bool>(result));
}

TEST_F(ExecuteContractFixture, FailureHasNoValue) {
    const auto result = Execute([]() -> int { throw std::logic_error("x"); });
    ASSERT_TRUE(result.IsError());
    EXPECT_THROW(result.Value(), std::logic_error);
}

TEST_F(ExecuteContractFixture, ReadyFailureHasNoValue) {
    const auto result =
        Execute([] { return Result<int>::Fail({ErrorCode::INVALID_PARAM, "bad"}); });
    ASSERT_TRUE(result.IsError());
    EXPECT_THROW(result.Value(), std::logic_error);
}
