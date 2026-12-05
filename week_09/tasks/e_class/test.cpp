#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <exception>
#include <functional>
#include <stdexcept>
#include <string>
#include <type_traits>

#include "e_class.cpp"


using ::testing::HasSubstr;

namespace {

void ExpectReported(const std::string& err, const std::string& message) {
    EXPECT_THAT(err, HasSubstr("Run"))
        << "std::cerr has no function name Run.\n"
        << "  std::cerr: \"" << err << "\"";
    EXPECT_THAT(err, HasSubstr(message))
        << "std::cerr has no exception message \"" << message << "\".\n"
        << "  std::cerr: \"" << err << "\"";
}

class EmptyKeyError : public NotFoundError {
public:
    using NotFoundError::NotFoundError;
};

class NetworkError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

struct FunctorTrow {
    void operator()() const { throw std::invalid_argument("functor failed"); }
};

}  // namespace

TEST(ToStringTest, ReturnsTextForEveryCategory) {
    EXPECT_EQ(std::string(ToString(Error::NONE)), "NONE");
    EXPECT_EQ(std::string(ToString(Error::OVERFLOW)), "OVERFLOW");
    EXPECT_EQ(std::string(ToString(Error::NOT_FOUND)), "NOT_FOUND");
    EXPECT_EQ(std::string(ToString(Error::BAD_FORMAT)), "BAD_FORMAT");
    EXPECT_EQ(std::string(ToString(Error::OTHER)), "OTHER");
}

TEST(NotFoundErrorTest, IsStdExceptionWithMessage) {
    static_assert(std::is_base_of_v<std::exception, NotFoundError>,
        "NotFoundError must be derived from std::exception or his inheritors");

    const NotFoundError error("key is missing");
    EXPECT_EQ(std::string(error.what()), "key is missing");

    EXPECT_THROW(throw NotFoundError(std::string("from string")), std::runtime_error);
}

TEST(RunTest, ReturnsNoneAndSaysNothingWhenBodySucceeds) {
    testing::internal::CaptureStderr();
    // Run вызывается с :: - внутри TEST имя Run скрыто приватным testing::Test::Run()
    const Error error = ::Run([] {});
    const std::string err = testing::internal::GetCapturedStderr();

    EXPECT_EQ(error, Error::NONE);
    EXPECT_TRUE(err.empty());
}

TEST(RunTest, ClassifiesOutOfRangeAsOverflow) {
    testing::internal::CaptureStderr();
    const Error error = ::Run([] { throw std::out_of_range("count 7 is over the limit"); });
    const std::string err = testing::internal::GetCapturedStderr();

    EXPECT_EQ(error, Error::OVERFLOW);
    ExpectReported(err, "count 7 is over the limit");
}

TEST(RunTest, ClassifiesNotFoundErrorAsNotFound) {
    testing::internal::CaptureStderr();
    const Error error = ::Run([] { throw NotFoundError("no such user 42"); });
    const std::string err = testing::internal::GetCapturedStderr();

    EXPECT_EQ(error, Error::NOT_FOUND);
    ExpectReported(err, "no such user 42");
}

TEST(RunTest, ClassifiesInvalidArgumentAsBadFormat) {
    testing::internal::CaptureStderr();
    const Error error = ::Run([] { throw std::invalid_argument("expected a number"); });
    const std::string err = testing::internal::GetCapturedStderr();

    EXPECT_EQ(error, Error::BAD_FORMAT);
    ExpectReported(err, "expected a number");
}

TEST(RunTest, KeepsNotFoundErrorAheadOfBaseClass) {
    testing::internal::CaptureStderr();
    const Error error = ::Run([] { throw EmptyKeyError("empty key"); });
    const std::string err = testing::internal::GetCapturedStderr();

    EXPECT_EQ(error, Error::NOT_FOUND);
    ExpectReported(err, "empty key");
}

TEST(RunTest, SeparatesInvalidArgumentFromOtherLogicErrors) {
    testing::internal::CaptureStderr();
    const Error error = ::Run([] { throw std::logic_error("just a logic error"); });
    const std::string err = testing::internal::GetCapturedStderr();

    EXPECT_EQ(error, Error::OTHER);
    ExpectReported(err, "just a logic error");
}

TEST(RunTest, ClassifiesRuntimeErrorAsOther) {
    testing::internal::CaptureStderr();
    const Error error = ::Run([] { throw NetworkError("connection reset"); });
    const std::string err = testing::internal::GetCapturedStderr();

    EXPECT_EQ(error, Error::OTHER);
    ExpectReported(err, "connection reset");
}

TEST(RunTest, DoesNotLetAnythingOut) {
    testing::internal::CaptureStderr();
    Error error = Error::NONE;
    EXPECT_NO_THROW(error = ::Run([] { throw 42; }));
    testing::internal::GetCapturedStderr();

    EXPECT_EQ(error, Error::OTHER);
}

TEST(RunTest, AcceptsLambdaFunctorAndFunction) {
    testing::internal::CaptureStderr();
    const Error fromLambda = ::Run([] { throw NotFoundError("lambda"); });
    const Error fromFunctor = ::Run(FunctorTrow{});
    const std::function<void()> function = [] { throw std::out_of_range("function"); };
    const Error fromFunction = ::Run(function);
    testing::internal::GetCapturedStderr();

    EXPECT_EQ(fromLambda, Error::NOT_FOUND);
    EXPECT_EQ(fromFunctor, Error::BAD_FORMAT);
    EXPECT_EQ(fromFunction, Error::OVERFLOW);
}

TEST(RunTest, ClassifiesEachThrowIndependently) {
    testing::internal::CaptureStderr();
    const Error first = ::Run([] {});
    const Error second = ::Run([] { throw std::invalid_argument("first"); });
    const Error third = ::Run([] {});
    const Error fourth = ::Run([] { throw NotFoundError("second"); });
    testing::internal::GetCapturedStderr();

    EXPECT_EQ(first, Error::NONE);
    EXPECT_EQ(second, Error::BAD_FORMAT);
    EXPECT_EQ(third, Error::NONE);
    EXPECT_EQ(fourth, Error::NOT_FOUND);
}
