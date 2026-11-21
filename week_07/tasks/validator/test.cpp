#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include "validator.cpp"

#include <cctype>
#include <cstddef>
#include <string>
#include <type_traits>
#include <vector>


namespace {

struct NotEmpty {
    static bool Check(const std::string& s) {
        return !s.empty();
    }
};

struct MaxLen4 {
    static bool Check(const std::string& s) {
        return s.size() <= 4;
    }
};

struct OnlyDigits {
    static bool Check(const std::string& s) {
        for (char c : s) {
            if (!std::isdigit(static_cast<unsigned char>(c))) {
                return false;
            }
        }
        return true;
    }
};

struct IsPositive {
    static bool Check(int x) {
        return x > 0;
    }
};

struct IsEven {
    static bool Check(int x) {
        return x % 2 == 0;
    }
};

struct LessThan100 {
    static bool Check(int x) {
        return x < 100;
    }
};

struct Positive {
    template <typename T>
    static bool Check(const T& value) {
        return value > T{};
    }
};

std::vector<int> call_log;

template <int Id, bool Result>
struct Logged {
    template <typename T>
    static bool Check(const T&) {
        call_log.push_back(Id);
        return Result;
    }
};

struct User {
    std::string name;
    int age = 0;
};

struct HasName {
    static bool Check(const User& u) {
        return !u.name.empty();
    }
};

struct IsAdult {
    static bool Check(const User& u) {
        return u.age >= 18;
    }
};

struct NonCopyable {
    int value = 0;

    explicit NonCopyable(int v) : value(v) {}
    NonCopyable(const NonCopyable&) = delete;
    NonCopyable(NonCopyable&&) = delete;
    NonCopyable& operator=(const NonCopyable&) = delete;
    NonCopyable& operator=(NonCopyable&&) = delete;
};

struct NonCopyablePositive {
    static bool Check(const NonCopyable& x) {
        return x.value > 0;
    }
};

const void* seen_address = nullptr;

struct RememberAddress {
    template <typename T>
    static bool Check(const T& value) {
        seen_address = &value;
        return true;
    }
};

}  // namespace


TEST(Validator, AllPassed) {
    using PinValidator = Validator<NotEmpty, MaxLen4, OnlyDigits>;
    EXPECT_EQ(PinValidator::Execute(std::string("1234")), 0u);
    EXPECT_EQ(PinValidator::Execute(std::string("7")), 0u);
}

TEST(Validator, FailedNumber) {
    using PinValidator = Validator<NotEmpty, MaxLen4, OnlyDigits>;
    EXPECT_EQ(PinValidator::Execute(std::string("")), 1u);
    EXPECT_EQ(PinValidator::Execute(std::string("12345")), 2u);
    EXPECT_EQ(PinValidator::Execute(std::string("12a")), 3u);
}

TEST(Validator, Empty) {
    EXPECT_EQ(Validator<>::Execute(42), 0u);
    EXPECT_EQ(Validator<>::Execute(std::string()), 0u);
}

TEST(Validator, SingleCheck) {
    EXPECT_EQ(Validator<IsPositive>::Execute(5), 0u);
    EXPECT_EQ(Validator<IsPositive>::Execute(-5), 1u);
}

TEST(Validator, Int) {
    using V = Validator<IsPositive, IsEven, LessThan100>;
    EXPECT_EQ(V::Execute(42), 0u);
    EXPECT_EQ(V::Execute(-2), 1u);
    EXPECT_EQ(V::Execute(7), 2u);
    EXPECT_EQ(V::Execute(200), 3u);
}

TEST(Validator, UserType) {
    using V = Validator<HasName, IsAdult>;
    EXPECT_EQ(V::Execute(User{"Alice", 20}), 0u);
    EXPECT_EQ(V::Execute(User{"", 20}), 1u);
    EXPECT_EQ(V::Execute(User{"Bob", 10}), 2u);
}

TEST(Validator, CallOrder) {
    call_log.clear();
    using V = Validator<Logged<1, true>, Logged<2, true>, Logged<3, true>>;
    EXPECT_EQ(V::Execute(0), 0u);
    EXPECT_EQ(call_log, (std::vector<int>{1, 2, 3}));
}

TEST(Validator, StopsOnFirstFailure) {
    call_log.clear();
    using V = Validator<Logged<1, true>, Logged<2, false>, Logged<3, true>>;
    EXPECT_EQ(V::Execute(0), 2u);
    EXPECT_EQ(call_log, (std::vector<int>{1, 2}));
}

TEST(Validator, FirstFails) {
    call_log.clear();
    using V = Validator<Logged<1, false>, Logged<2, true>, Logged<3, true>>;
    EXPECT_EQ(V::Execute(0), 1u);
    EXPECT_EQ(call_log, (std::vector<int>{1}));
}

TEST(Validator, LastFails) {
    call_log.clear();
    using V = Validator<Logged<1, true>, Logged<2, true>, Logged<3, false>>;
    EXPECT_EQ(V::Execute(0), 3u);
    EXPECT_EQ(call_log, (std::vector<int>{1, 2, 3}));
}

TEST(Validator, FirstOfSeveralFailures) {
    call_log.clear();
    using V = Validator<Logged<1, true>, Logged<2, false>, Logged<3, false>>;
    EXPECT_EQ(V::Execute(0), 2u);
    EXPECT_EQ(call_log, (std::vector<int>{1, 2}));
}

TEST(Validator, SameCheckTwice) {
    call_log.clear();
    EXPECT_EQ((Validator<Logged<7, true>, Logged<7, true>>::Execute(0)), 0u);
    EXPECT_EQ(call_log, (std::vector<int>{7, 7}));
}

TEST(Validator, LongChain) {
    call_log.clear();
    using V = Validator<Logged<1, true>, Logged<2, true>, Logged<3, true>,
        Logged<4, true>, Logged<5, true>, Logged<6, true>, Logged<7, true>,
        Logged<8, true>, Logged<9, false>, Logged<10, true>>;
    EXPECT_EQ(V::Execute(0), 9u);
    EXPECT_EQ(call_log, (std::vector<int>{1, 2, 3, 4, 5, 6, 7, 8, 9}));
}

TEST(Validator, ReuseIsIndependent) {
    using V = Validator<NotEmpty, MaxLen4, OnlyDigits>;
    EXPECT_EQ(V::Execute(std::string("12a")), 3u);
    EXPECT_EQ(V::Execute(std::string("12")), 0u);
    EXPECT_EQ(V::Execute(std::string("")), 1u);
    EXPECT_EQ(V::Execute(std::string("99")), 0u);
    EXPECT_EQ(V::Execute(std::string("123456")), 2u);
}

TEST(Validator, ObjectCanBeCreated) {
    Validator<IsPositive, IsEven> v;
    EXPECT_EQ(v.Execute(4), 0u);
    EXPECT_EQ(v.Execute(3), 2u);
}

TEST(Validator, TemplateCheck) {
    using V = Validator<Positive>;
    EXPECT_EQ(V::Execute(1), 0u);
    EXPECT_EQ(V::Execute(-1.5), 1u);
    EXPECT_EQ(V::Execute(0L), 1u);
    EXPECT_EQ(V::Execute(2.5f), 0u);
}

TEST(Validator, NoCopy) {
    NonCopyable x(5);
    EXPECT_EQ(Validator<NonCopyablePositive>::Execute(x), 0u);
    NonCopyable y(-5);
    EXPECT_EQ(Validator<NonCopyablePositive>::Execute(y), 1u);
}

TEST(Validator, PassesSameObject) {
    std::string s = "abc";
    seen_address = nullptr;
    Validator<RememberAddress>::Execute(s);
    EXPECT_EQ(seen_address, &s);
}

TEST(Validator, ReturnType) {
    static_assert(std::is_same_v<decltype(Validator<IsPositive>::Execute(1)), std::size_t>);
    static_assert(std::is_same_v<decltype(Validator<>::Execute(1)), std::size_t>);
}

TEST(Validator, Size) {
    static_assert(Validator<>::Size() == 0);
    static_assert(Validator<IsPositive>::Size() == 1);
    static_assert(Validator<NotEmpty, MaxLen4, OnlyDigits>::Size() == 3);
    EXPECT_EQ((Validator<IsPositive, IsEven>::Size()), 2u);
}
