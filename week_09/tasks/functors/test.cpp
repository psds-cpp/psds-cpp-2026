#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <functional>
#include <iterator>
#include <memory>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "functors.cpp"


namespace {

template <typename T, typename Pred>
std::vector<T> Kept(const std::vector<T>& data, Pred pred) {
    std::vector<T> kept;
    std::copy_if(data.begin(), data.end(), std::back_inserter(kept), pred);
    return kept;
}

template <typename T, typename Pred>
std::size_t CountOf(const std::vector<T>& data, Pred pred) {
    return static_cast<std::size_t>(std::count_if(data.begin(), data.end(), pred));
}

std::vector<int> Numbers() {
    return {1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
}

struct Point {
    int x = 0;
    int y = 0;
};

bool IsLongerThanOne(const std::string& text) {
    return text.size() > 1;
}

int Twice(int value) {
    return value * 2;
}

int PlusOne(int value) {
    return value + 1;
}

}  // namespace

// ===========================================================================
// Take
// ===========================================================================

class TakeFixture : public ::testing::Test {
protected:
    std::vector<int> numbers_{Numbers()};
    std::vector<std::string> words_{"a", "bb", "ccc", "dddd"};
    std::vector<double> reals_{0.5, 1.5, 2.5, 3.5};
};

TEST_F(TakeFixture, KeepsFirstElementsOfInts) {
    EXPECT_EQ(Kept(numbers_, Take(3)), std::vector<int>({1, 2, 3}));
}

TEST_F(TakeFixture, KeepsNothingWhenCountIsZero) {
    EXPECT_TRUE(Kept(numbers_, Take(0)).empty());
}

TEST_F(TakeFixture, KeepsEverythingWhenCountMatchesSize) {
    EXPECT_EQ(Kept(numbers_, Take(numbers_.size())), numbers_);
}

TEST_F(TakeFixture, KeepsEverythingWhenCountIsGreaterThanSize) {
    EXPECT_EQ(Kept(numbers_, Take(1000)), numbers_);
}

TEST_F(TakeFixture, KeepsFirstElementsOfDoubles) {
    EXPECT_EQ(Kept(reals_, Take(2)), std::vector<double>({0.5, 1.5}));
}

TEST_F(TakeFixture, KeepsFirstElementsOfStrings) {
    EXPECT_EQ(Kept(words_, Take(2)), std::vector<std::string>({"a", "bb"}));
}

TEST_F(TakeFixture, WorksWithUserType) {
    const std::vector<Point> points{{1, 1}, {2, 2}, {3, 3}};
    std::size_t kept = 0;
    Take take(2);
    for (const Point& point : points) {
        if (take(point)) {
            ++kept;
        }
    }
    EXPECT_EQ(kept, 2u);
}

TEST_F(TakeFixture, WorksWithMoveOnlyType) {
    std::vector<std::unique_ptr<int>> items;
    items.push_back(std::make_unique<int>(1));
    items.push_back(std::make_unique<int>(2));
    items.push_back(std::make_unique<int>(3));

    Take take(2);
    std::size_t kept = 0;
    for (const std::unique_ptr<int>& item : items) {
        if (take(item)) {
            ++kept;
        }
    }
    EXPECT_EQ(kept, 2u);
}

TEST_F(TakeFixture, ReturnsTrueExactlyCountTimes) {
    Take take(2);
    EXPECT_TRUE(take(0));
    EXPECT_TRUE(take(0));
    EXPECT_FALSE(take(0));
    EXPECT_FALSE(take(0));
    EXPECT_FALSE(take(0));
}

TEST_F(TakeFixture, CountsCallsNotValues) {
    // Одинаковые значения не должны обнулять счётчик.
    Take take(2);
    EXPECT_TRUE(take(7));
    EXPECT_TRUE(take(7));
    EXPECT_FALSE(take(7));
}

TEST_F(TakeFixture, InstancesAreIndependent) {
    Take first(1);
    Take second(3);
    EXPECT_TRUE(first(0));
    EXPECT_FALSE(first(0));
    EXPECT_TRUE(second(0));
    EXPECT_TRUE(second(0));
    EXPECT_TRUE(second(0));
    EXPECT_FALSE(second(0));
}

TEST_F(TakeFixture, CountIfGivesTheSameResult) {
    EXPECT_EQ(CountOf(numbers_, Take(4)), 4u);
}

TEST_F(TakeFixture, DoesNotModifyTheSource) {
    const std::vector<int> before = numbers_;
    EXPECT_EQ(Kept(numbers_, Take(2)).size(), 2u);
    EXPECT_EQ(numbers_, before);
}

// ===========================================================================
// EveryNth
// ===========================================================================

class EveryNthFixture : public ::testing::Test {
protected:
    std::vector<int> numbers_{Numbers()};
    std::vector<std::string> words_{"a", "bb", "ccc", "dddd", "eeeee"};
    std::vector<double> reals_{0.5, 1.5, 2.5, 3.5, 4.5, 5.5};
};

TEST_F(EveryNthFixture, ThirdKeepsFirstAndEveryThird) {
    EXPECT_EQ(Kept(numbers_, EveryNth(3)), std::vector<int>({1, 4, 7, 10}));
}

TEST_F(EveryNthFixture, SecondKeepsEveryOtherStartingFromFirst) {
    EXPECT_EQ(Kept(numbers_, EveryNth(2)), std::vector<int>({1, 3, 5, 7, 9}));
}

TEST_F(EveryNthFixture, StepOneKeepsEverything) {
    EXPECT_EQ(Kept(numbers_, EveryNth(1)), numbers_);
}

TEST_F(EveryNthFixture, StepGreaterThanSizeKeepsOnlyFirst) {
    EXPECT_EQ(Kept(numbers_, EveryNth(20)), std::vector<int>({1}));
}

TEST_F(EveryNthFixture, SingleElementAlwaysKept) {
    EXPECT_EQ(Kept(std::vector<int>{42}, EveryNth(5)), std::vector<int>({42}));
}

TEST_F(EveryNthFixture, WorksWithStrings) {
    EXPECT_EQ(Kept(words_, EveryNth(2)),
              std::vector<std::string>({"a", "ccc", "eeeee"}));
}

TEST_F(EveryNthFixture, WorksWithDoubles) {
    EXPECT_EQ(Kept(reals_, EveryNth(3)), std::vector<double>({0.5, 3.5}));
}

TEST_F(EveryNthFixture, ReturnsTrueEveryStepCalls) {
    EveryNth every(3);
    EXPECT_TRUE(every(0));
    EXPECT_FALSE(every(0));
    EXPECT_FALSE(every(0));
    EXPECT_TRUE(every(0));
    EXPECT_FALSE(every(0));
    EXPECT_FALSE(every(0));
    EXPECT_TRUE(every(0));
}

TEST_F(EveryNthFixture, CountsCallsEvenWhenReturningFalse) {
    EveryNth every(2);
    EXPECT_TRUE(every(0));
    EXPECT_FALSE(every(0));
    EXPECT_TRUE(every(0));
    EXPECT_FALSE(every(0));
    EXPECT_TRUE(every(0));
}

TEST_F(EveryNthFixture, CountIfGivesTheSameResult) {
    EXPECT_EQ(CountOf(numbers_, EveryNth(3)), 4u);
}

TEST_F(EveryNthFixture, InstancesAreIndependent) {
    EveryNth third(3);
    EveryNth second(2);
    EXPECT_TRUE(third(0));    // 1
    EXPECT_TRUE(second(0));   // 1
    EXPECT_FALSE(third(0));   // 2
    EXPECT_FALSE(second(0));  // 2
    EXPECT_FALSE(third(0));   // 3
    EXPECT_TRUE(second(0));   // 3
    EXPECT_TRUE(third(0));    // 4
    EXPECT_FALSE(second(0));  // 4
}

// ===========================================================================
// InRange
// ===========================================================================

class InRangeFixture : public ::testing::Test {
protected:
    std::vector<int> numbers_{Numbers()};
    std::vector<double> reals_{0.5, 1.5, 2.5, 3.5, 4.5};
    std::vector<int> negatives_{-5, -3, -1, 0, 1, 3, 5};
};

TEST_F(InRangeFixture, IntervalIsClosed) {
    EXPECT_EQ(Kept(numbers_, InRange<int>(3, 7)), std::vector<int>({3, 4, 5, 6, 7}));
}

TEST_F(InRangeFixture, ExcludesValuesOutside) {
    const auto kept = Kept(numbers_, InRange<int>(3, 7));
    EXPECT_EQ(kept.front(), 3);
    EXPECT_EQ(kept.back(), 7);
    EXPECT_EQ(CountOf(numbers_, InRange<int>(3, 7)), 5u);
}

TEST_F(InRangeFixture, NothingPassesWhenRangeMissesData) {
    EXPECT_TRUE(Kept(numbers_, InRange<int>(100, 200)).empty());
}

TEST_F(InRangeFixture, SinglePointRangeKeepsEqualValues) {
    EXPECT_EQ(Kept(numbers_, InRange<int>(5, 5)), std::vector<int>({5}));
}

TEST_F(InRangeFixture, WorksWithDoubles) {
    EXPECT_EQ(Kept(reals_, InRange<double>(1.5, 3.5)),
              std::vector<double>({1.5, 2.5, 3.5}));
}

TEST_F(InRangeFixture, WorksWithFractions) {
    EXPECT_EQ(Kept(reals_, InRange<double>(0.6, 2.4)), std::vector<double>({1.5}));
}

TEST_F(InRangeFixture, WorksWithNegativeBounds) {
    EXPECT_EQ(Kept(negatives_, InRange<int>(-3, 1)), std::vector<int>({-3, -1, 0, 1}));
}

TEST_F(InRangeFixture, IntegerBoundsWorkForDoubleValues) {
    EXPECT_EQ(Kept(reals_, InRange<int>(1, 3)), std::vector<double>({1.5, 2.5}));
}

TEST_F(InRangeFixture, WorksWithUnsignedValues) {
    const std::vector<unsigned> values{1u, 2u, 3u, 4u, 5u};
    EXPECT_EQ(Kept(values, InRange<unsigned>(2u, 4u)),
              std::vector<unsigned>({2u, 3u, 4u}));
}

TEST_F(InRangeFixture, CountIfGivesTheSameResult) {
    EXPECT_EQ(CountOf(numbers_, InRange<int>(1, 10)), 10u);
    EXPECT_EQ(CountOf(numbers_, InRange<int>(0, 0)), 0u);
}

TEST_F(InRangeFixture, KeepsSourceOrder) {
    const std::vector<int> shuffled{9, 2, 7, 4};
    EXPECT_EQ(Kept(shuffled, InRange<int>(4, 8)), std::vector<int>({7, 4}));
}

TEST_F(InRangeFixture, InstancesAreIndependent) {
    InRange<int> low(1, 3);
    InRange<int> high(8, 10);
    EXPECT_TRUE(low(2));
    EXPECT_FALSE(low(5));
    EXPECT_TRUE(high(9));
    EXPECT_FALSE(high(2));
}

// ===========================================================================
// Accumulate
// ===========================================================================

class AccumulateFixture : public ::testing::Test {
protected:
    std::vector<int> numbers_{Numbers()};
    std::vector<double> reals_{0.5, 1.5, 2.5};
    std::vector<int> negatives_{-5, -3, -1};
};

TEST_F(AccumulateFixture, SumsInts) {
    Accumulate<int> total;
    std::for_each(numbers_.begin(), numbers_.end(), [&total](int value) { total(value); });
    EXPECT_EQ(total.Total(), 55);
}

TEST_F(AccumulateFixture, SumsDoubles) {
    Accumulate<double> total;
    std::for_each(reals_.begin(), reals_.end(), [&total](double value) { total(value); });
    EXPECT_DOUBLE_EQ(total.Total(), 4.5);
}

TEST_F(AccumulateFixture, SumsNegatives) {
    Accumulate<int> total;
    std::for_each(negatives_.begin(), negatives_.end(),
                  [&total](int value) { total(value); });
    EXPECT_EQ(total.Total(), -9);
}

TEST_F(AccumulateFixture, EmptyTotalIsZero) {
    Accumulate<int> total;
    EXPECT_EQ(total.Total(), 0);
}

TEST_F(AccumulateFixture, EmptyDoubleTotalIsZero) {
    Accumulate<double> total;
    EXPECT_DOUBLE_EQ(total.Total(), 0.0);
}

TEST_F(AccumulateFixture, SumsLongLong) {
    const std::vector<long long> values{1000000000LL, 2000000000LL, 3LL};
    Accumulate<long long> total;
    std::for_each(values.begin(), values.end(),
                  [&total](long long value) { total(value); });
    EXPECT_EQ(total.Total(), 3000000003LL);
}

TEST_F(AccumulateFixture, WorksWithUserTypeArithmetic) {
    const std::vector<unsigned> values{1u, 2u, 3u};
    Accumulate<unsigned> total;
    std::for_each(values.begin(), values.end(),
                  [&total](unsigned value) { total(value); });
    EXPECT_EQ(total.Total(), 6u);
}

TEST_F(AccumulateFixture, TotalGrowsAfterEveryCall) {
    Accumulate<int> total;
    total(1);
    EXPECT_EQ(total.Total(), 1);
    total(2);
    EXPECT_EQ(total.Total(), 3);
    total(3);
    EXPECT_EQ(total.Total(), 6);
}

TEST_F(AccumulateFixture, TotalDoesNotResetAfterReading) {
    Accumulate<int> total;
    total(4);
    total(5);
    EXPECT_EQ(total.Total(), 9);
    EXPECT_EQ(total.Total(), 9);
    total(1);
    EXPECT_EQ(total.Total(), 10);
}

TEST_F(AccumulateFixture, SingleValueIsItselfTheTotal) {
    Accumulate<double> total;
    total(2.25);
    EXPECT_DOUBLE_EQ(total.Total(), 2.25);
}

TEST_F(AccumulateFixture, InstancesAreIndependent) {
    Accumulate<int> first;
    Accumulate<int> second;
    first(10);
    second(1);
    second(2);
    EXPECT_EQ(first.Total(), 10);
    EXPECT_EQ(second.Total(), 3);
}

// ===========================================================================
// MinMaxAvg
// ===========================================================================

class MinMaxAvgFixture : public ::testing::Test {
protected:
    std::vector<int> numbers_{Numbers()};
    std::vector<double> reals_{2.5, 0.5, 4.0};
    std::vector<int> negatives_{-5, -3, -1};
};

TEST_F(MinMaxAvgFixture, MinAndMaxOfInts) {
    MinMaxAvg<int> stats;
    std::for_each(numbers_.begin(), numbers_.end(),
                  [&stats](int value) { stats(value); });
    EXPECT_EQ(stats.Min(), 1);
    EXPECT_EQ(stats.Max(), 10);
}

TEST_F(MinMaxAvgFixture, AverageOfIntsIsFivePointFive) {
    MinMaxAvg<int> stats;
    std::for_each(numbers_.begin(), numbers_.end(),
                  [&stats](int value) { stats(value); });
    EXPECT_DOUBLE_EQ(stats.Avg(), 5.5);
}

TEST_F(MinMaxAvgFixture, AverageOfIntsIsNotIntegerDivision) {
    MinMaxAvg<int> stats;
    stats(1);
    stats(2);
    EXPECT_DOUBLE_EQ(stats.Avg(), 1.5);
}

TEST_F(MinMaxAvgFixture, AverageOfThird) {
    MinMaxAvg<int> stats;
    stats(1);
    stats(2);
    stats(2);
    EXPECT_DOUBLE_EQ(stats.Avg(), 5.0 / 3.0);
}

TEST_F(MinMaxAvgFixture, SingleValueGivesItself) {
    MinMaxAvg<int> stats;
    stats(7);
    EXPECT_EQ(stats.Min(), 7);
    EXPECT_EQ(stats.Max(), 7);
    EXPECT_DOUBLE_EQ(stats.Avg(), 7.0);
}

TEST_F(MinMaxAvgFixture, HandlesNegatives) {
    MinMaxAvg<int> stats;
    std::for_each(negatives_.begin(), negatives_.end(),
                  [&stats](int value) { stats(value); });
    EXPECT_EQ(stats.Min(), -5);
    EXPECT_EQ(stats.Max(), -1);
    EXPECT_DOUBLE_EQ(stats.Avg(), -3.0);
}

TEST_F(MinMaxAvgFixture, WorksWithDoubles) {
    MinMaxAvg<double> stats;
    std::for_each(reals_.begin(), reals_.end(),
                  [&stats](double value) { stats(value); });
    EXPECT_DOUBLE_EQ(stats.Min(), 0.5);
    EXPECT_DOUBLE_EQ(stats.Max(), 4.0);
    EXPECT_DOUBLE_EQ(stats.Avg(), 7.0 / 3.0);
}

TEST_F(MinMaxAvgFixture, DoesNotDependOnOrder) {
    const std::vector<int> descending{9, 5, 3, 1};
    MinMaxAvg<int> stats;
    std::for_each(descending.begin(), descending.end(),
                  [&stats](int value) { stats(value); });
    EXPECT_EQ(stats.Min(), 1);
    EXPECT_EQ(stats.Max(), 9);
}

TEST_F(MinMaxAvgFixture, HandlesDuplicates) {
    MinMaxAvg<int> stats;
    stats(3);
    stats(3);
    stats(3);
    EXPECT_EQ(stats.Min(), 3);
    EXPECT_EQ(stats.Max(), 3);
    EXPECT_DOUBLE_EQ(stats.Avg(), 3.0);
}

TEST_F(MinMaxAvgFixture, ValueTypesAreAsDescribed) {
    using Stats = MinMaxAvg<int>;
    static_assert(std::is_same_v<std::decay_t<decltype(std::declval<Stats&>().Min())>, int>);
    static_assert(std::is_same_v<std::decay_t<decltype(std::declval<Stats&>().Max())>, int>);
    static_assert(
        std::is_same_v<std::decay_t<decltype(std::declval<Stats&>().Avg())>, double>);
    static_assert(std::is_same_v<
                  std::decay_t<decltype(std::declval<MinMaxAvg<double>&>().Min())>, double>);
}

TEST_F(MinMaxAvgFixture, WorksWithUnsigned) {
    const std::vector<unsigned> values{4u, 9u, 2u};
    MinMaxAvg<unsigned> stats;
    std::for_each(values.begin(), values.end(),
                  [&stats](unsigned value) { stats(value); });
    EXPECT_EQ(stats.Min(), 2u);
    EXPECT_EQ(stats.Max(), 9u);
    EXPECT_DOUBLE_EQ(stats.Avg(), 5.0);
}

TEST_F(MinMaxAvgFixture, InstancesAreIndependent) {
    MinMaxAvg<int> first;
    MinMaxAvg<int> second;
    first(1);
    first(9);
    second(2);
    second(4);
    EXPECT_EQ(first.Min(), 1);
    EXPECT_EQ(second.Min(), 2);
    EXPECT_EQ(first.Max(), 9);
    EXPECT_EQ(second.Max(), 4);
    EXPECT_DOUBLE_EQ(first.Avg(), 5.0);
    EXPECT_DOUBLE_EQ(second.Avg(), 3.0);
}

// ===========================================================================
// Negate
// ===========================================================================

class NegateFixture : public ::testing::Test {
protected:
    std::vector<int> numbers_{Numbers()};
    std::vector<std::string> words_{"a", "bb", "ccc"};
};

TEST_F(NegateFixture, InvertsInRange) {
    EXPECT_EQ(Kept(numbers_, Negate(InRange<int>(3, 7))),
              std::vector<int>({1, 2, 8, 9, 10}));
}

TEST_F(NegateFixture, InvertsLambda) {
    EXPECT_EQ(Kept(numbers_, Negate([](int value) { return value % 2 == 0; })),
              std::vector<int>({1, 3, 5, 7, 9}));
}

TEST_F(NegateFixture, AlwaysTrueBecomesAlwaysFalse) {
    EXPECT_TRUE(Kept(numbers_, Negate([](int) { return true; })).empty());
}

TEST_F(NegateFixture, AlwaysFalseBecomesAlwaysTrue) {
    EXPECT_EQ(Kept(numbers_, Negate([](int) { return false; })), numbers_);
}

TEST_F(NegateFixture, DoubleNegationIsIdentity) {
    // Вывод типа из аргумента-однотипца выбрал бы копирующий кандидат,
    // поэтому вложенный тип задаём явно.
    using Inside = Negate<InRange<int>>;
    Negate<Inside> twice(Inside(InRange<int>(3, 7)));
    EXPECT_EQ(Kept(numbers_, twice), std::vector<int>({3, 4, 5, 6, 7}));
}

TEST_F(NegateFixture, InvertsStatefulPredicate) {
    EXPECT_EQ(Kept(numbers_, Negate(EveryNth(2))),
              std::vector<int>({2, 4, 6, 8, 10}));
}

TEST_F(NegateFixture, InvertsFunctionByName) {
    EXPECT_EQ(Kept(words_, Negate(IsLongerThanOne)), std::vector<std::string>({"a"}));
}

TEST_F(NegateFixture, WorksWithUserType) {
    const std::vector<Point> points{{1, 1}, {2, 2}};
    std::size_t kept = 0;
    Negate notFirstPoint([](const Point& point) { return point.x == 1; });
    for (const Point& point : points) {
        if (notFirstPoint(point)) {
            ++kept;
        }
    }
    EXPECT_EQ(kept, 1u);
}

TEST_F(NegateFixture, CountIfGivesTheSameResult) {
    EXPECT_EQ(CountOf(numbers_, Negate(InRange<int>(1, 4))), 6u);
}

TEST_F(NegateFixture, DoesNotChangeTheInnerPredicateResultType) {
    Negate alwaysTrue([](int) { return true; });
    static_assert(std::is_same_v<decltype(alwaysTrue(1)), bool>);
}

// ===========================================================================
// Compose
// ===========================================================================

class ComposeFixture : public ::testing::Test {
protected:
    std::vector<int> numbers_{Numbers()};
};

TEST_F(ComposeFixture, AppliesInnerThenOuter) {
    auto computed = Compose(Twice, PlusOne);
    EXPECT_EQ(computed(4), 10);   // (4 + 1) * 2
}

TEST_F(ComposeFixture, OrderMatters) {
    auto innerFirst = Compose(Twice, PlusOne);
    auto outerFirst = Compose(PlusOne, Twice);
    EXPECT_EQ(innerFirst(4), 10);
    EXPECT_EQ(outerFirst(4), 9);
}

TEST_F(ComposeFixture, ResultTypeIsDecayed) {
    auto computed = Compose([](int value) { return value * 2; },
                            [](int value) { return value + 1; });
    static_assert(std::is_same_v<std::decay_t<decltype(computed(1))>, int>);
}

TEST_F(ComposeFixture, ChangesTypeBetweenSteps) {
    auto describe = Compose([](const std::string& text) { return text.size(); },
                            [](int value) { return std::to_string(value); });
    static_assert(std::is_same_v<std::decay_t<decltype(describe(1))>, std::size_t>);
    EXPECT_EQ(describe(123), 3u);
}

TEST_F(ComposeFixture, WorksAsPredicate) {
    // Отбираем чётные значения до умножения на три.
    auto filter = Compose([](int value) { return value % 2 == 0; },
                          [](int value) { return value * 3; });
    EXPECT_EQ(Kept(numbers_, filter), std::vector<int>({2, 4, 6, 8, 10}));
}

TEST_F(ComposeFixture, WorksWithFunctionByName) {
    auto computed = Compose(PlusOne, Twice);
    EXPECT_EQ(computed(5), 11);
}

TEST_F(ComposeFixture, WorksWithStdFunction) {
    const std::function<int(int)> triple = [](int value) { return value * 3; };
    auto computed = Compose(triple, PlusOne);
    EXPECT_EQ(computed(2), 9);
}

TEST_F(ComposeFixture, WorksWithFunctorObject) {
    struct Multiplier {
        int factor = 5;
        int operator()(int value) const { return value * factor; }
    };
    auto computed = Compose(Multiplier{}, PlusOne);
    EXPECT_EQ(computed(1), 10);
}

TEST_F(ComposeFixture, NestedCompose) {
    auto computed = Compose(PlusOne, Compose(Twice, Twice));
    EXPECT_EQ(computed(3), 13);   // 3 * 2 * 2 + 1
}

TEST_F(ComposeFixture, ComposesWithInRange) {
    auto shifted = Compose(InRange<int>(3, 7), [](int value) { return value + 1; });
    EXPECT_EQ(Kept(numbers_, shifted), std::vector<int>({2, 3, 4, 5, 6}));
}

TEST_F(ComposeFixture, ComposesWithNegate) {
    auto outside = Compose(Negate(InRange<int>(3, 7)),
                           [](int value) { return value; });
    EXPECT_EQ(Kept(numbers_, outside), std::vector<int>({1, 2, 8, 9, 10}));
}

TEST_F(ComposeFixture, CountIfGivesTheSameResult) {
    auto filter = Compose([](int value) { return value > 5; },
                          [](int value) { return value * 2; });
    EXPECT_EQ(CountOf(numbers_, filter), 8u);   // 3..10
}

// ===========================================================================
// AllOf
// ===========================================================================

class AllOfFixture : public ::testing::Test {
protected:
    std::vector<int> numbers_{Numbers()};
    std::vector<std::string> words_{"a", "bb", "ccc", "dddd"};
};

TEST_F(AllOfFixture, SinglePredicateBehavesAsItself) {
    AllOf filter(InRange<int>(3, 7));
    EXPECT_EQ(Kept(numbers_, filter), std::vector<int>({3, 4, 5, 6, 7}));
}

TEST_F(AllOfFixture, ConjunctionOfThree) {
    AllOf filter(Take(4), EveryNth(2), InRange<int>(0, 100));
    EXPECT_EQ(Kept(numbers_, filter), std::vector<int>({1, 3}));
}

TEST_F(AllOfFixture, ConjunctionOfTwo) {
    AllOf filter(InRange<int>(3, 7), Negate(EveryNth(2)));
    EXPECT_EQ(Kept(numbers_, filter), std::vector<int>({4, 6}));
}

TEST_F(AllOfFixture, OneFalsePredicateRejectsEverything) {
    AllOf filter(InRange<int>(1, 10), [](int) { return false; });
    EXPECT_TRUE(Kept(numbers_, filter).empty());
}

TEST_F(AllOfFixture, AllTruePredicatesKeepEverything) {
    AllOf filter([](int) { return true; }, [](int) { return true; });
    EXPECT_EQ(Kept(numbers_, filter), numbers_);
}

TEST_F(AllOfFixture, NoShortCircuitKeepsStatefulPredicateHonest) {
    AllOf filter(InRange<int>(5, 10), Take(3));
    EXPECT_TRUE(Kept(numbers_, filter).empty());
}

TEST_F(AllOfFixture, NoShortCircuitAfterFirstFalse) {
    int calls = 0;
    AllOf filter([](int) { return false; }, [&calls](int) { ++calls; return true; });
    EXPECT_TRUE(Kept(numbers_, filter).empty());
    EXPECT_EQ(calls, static_cast<int>(numbers_.size()));
}

TEST_F(AllOfFixture, StatefulPredicateCountsAllElements) {
    AllOf filter(Take(2), [](int) { return true; });
    EXPECT_EQ(Kept(numbers_, filter), std::vector<int>({1, 2}));
}

TEST_F(AllOfFixture, WorksWithStrings) {
    AllOf filter(Negate(EveryNth(2)), IsLongerThanOne);
    EXPECT_EQ(Kept(words_, filter), std::vector<std::string>({"bb", "dddd"}));
}

TEST_F(AllOfFixture, WorksWithDoubles) {
    const std::vector<double> reals{0.5, 1.5, 2.5, 3.5};
    AllOf filter(InRange<double>(1.0, 3.0), Negate(EveryNth(2)));
    EXPECT_EQ(Kept(reals, filter), std::vector<double>({1.5}));
}

TEST_F(AllOfFixture, CountIfGivesTheSameResult) {
    AllOf filter(EveryNth(2), InRange<int>(0, 7));
    EXPECT_EQ(CountOf(numbers_, filter), 4u);   // 1, 3, 5, 7
}

TEST_F(AllOfFixture, FourPredicates) {
    AllOf filter(InRange<int>(2, 9), Negate(EveryNth(3)),
                 [](int value) { return value % 2 == 1; },
                 [](int value) { return value != 5; });
    EXPECT_EQ(Kept(numbers_, filter), std::vector<int>({3, 9}));
}

TEST_F(AllOfFixture, CopiesAreIndependent) {
    AllOf filter(Take(2), [](int) { return true; });
    AllOf copy = filter;
    EXPECT_EQ(Kept(numbers_, copy), std::vector<int>({1, 2}));
    EXPECT_EQ(Kept(numbers_, filter), std::vector<int>({1, 2}));
}

TEST_F(AllOfFixture, StateIsExhaustedAfterFirstPass) {
    AllOf filter(Take(3), [](int) { return true; });
    std::size_t first = 0;
    for (int value : numbers_) {
        if (filter(value)) {
            ++first;
        }
    }
    std::size_t second = 0;
    for (int value : numbers_) {
        if (filter(value)) {
            ++second;
        }
    }
    EXPECT_EQ(first, 3u);
    EXPECT_EQ(second, 0u);
}

TEST_F(AllOfFixture, TakeWithCompose) {
    auto doubleValue = Compose([](int value) { return value * 2; },
                               [](int value) { return value; });
    AllOf filter(InRange<int>(1, 10), Negate(EveryNth(3)));
    EXPECT_EQ(Kept(numbers_, filter), std::vector<int>({2, 3, 5, 6, 8, 9}));
    EXPECT_EQ(doubleValue(21), 42);
}

TEST_F(AllOfFixture, NegatedAllOf) {
    AllOf both(InRange<int>(3, 7), Negate(EveryNth(2)));
    EXPECT_EQ(Kept(numbers_, Negate(both)),
              std::vector<int>({1, 2, 3, 5, 7, 8, 9, 10}));
}

TEST_F(AllOfFixture, AccumulateOverFilteredData) {
    AllOf filter(InRange<int>(3, 7), Negate(EveryNth(2)));
    Accumulate<int> total;
    const auto kept = Kept(numbers_, filter);
    std::for_each(kept.begin(), kept.end(), [&total](int value) { total(value); });
    EXPECT_EQ(total.Total(), 10);   // 4 + 6
}

TEST_F(AllOfFixture, MinMaxAvgOverFilteredData) {
    AllOf filter(InRange<int>(3, 7), Negate(EveryNth(2)));
    MinMaxAvg<int> stats;
    const auto kept = Kept(numbers_, filter);
    std::for_each(kept.begin(), kept.end(), [&stats](int value) { stats(value); });
    EXPECT_EQ(stats.Min(), 4);
    EXPECT_EQ(stats.Max(), 6);
    EXPECT_DOUBLE_EQ(stats.Avg(), 5.0);
}
