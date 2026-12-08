#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <deque>
#include <functional>
#include <iterator>
#include <numeric>
#include <random>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "deque.hpp"

namespace {

constexpr std::size_t kAcrossChunks = 10000;
constexpr std::size_t kHuge = 100'000;

namespace counters {

int copies = 0;
int copy_assigns = 0;

void Reset() {
    copies = 0;
    copy_assigns = 0;
}

int TotalCopies() { return copies + copy_assigns; }

}  // namespace counters

struct Counted {
    int value = 0;

    Counted() = default;
    explicit Counted(int initial) : value(initial) {}
    Counted(const Counted& other) : value(other.value) { ++counters::copies; }
    Counted(Counted&& other) noexcept : value(other.value) {}
    Counted& operator=(const Counted& other) {
        value = other.value;
        ++counters::copy_assigns;
        return *this;
    }
    Counted& operator=(Counted&& other) noexcept {
        value = other.value;
        return *this;
    }
    ~Counted() = default;
};

struct Point {
    int x = 0;
    int y = 0;

    Point() = default;
    Point(int first, int second) : x(first), y(second) {}

    bool operator==(const Point& other) const { return x == other.x && y == other.y; }
    bool operator<(const Point& other) const {
        return x != other.x ? x < other.x : y < other.y;
    }
};

class DequeTest : public ::testing::Test {
 protected:
    // 1, 2, 3, ..., count pushed to the back.
    void FillBack(std::size_t count) {
        for (std::size_t i = 1; i <= count; ++i) {
            deque_.PushBack(static_cast<int>(i));
        }
    }

    void FillFront(std::size_t count) {
        for (std::size_t i = count; i >= 1; --i) {
            deque_.PushFront(static_cast<int>(i));
        }
    }

    static std::vector<int> Range(std::size_t count) {
        std::vector<int> expected;
        expected.reserve(count);
        for (std::size_t i = 1; i <= count; ++i) {
            expected.push_back(static_cast<int>(i));
        }
        return expected;
    }

    std::vector<int> ToVector() const {
        std::vector<int> result;
        for (int value : deque_) {
            result.push_back(value);
        }
        return result;
    }

    void ExpectContent(const std::vector<int>& expected) {
        ASSERT_EQ(deque_.Size(), expected.size());
        for (std::size_t i = 0; i < expected.size(); ++i) {
            EXPECT_EQ(deque_[i], expected[i]) << "logical index " << i;
        }
    }

    void ExpectRange(std::size_t count) {
        ASSERT_EQ(deque_.Size(), count);
        for (std::size_t i = 0; i < count; ++i) {
            EXPECT_EQ(deque_[i], static_cast<int>(i + 1)) << "logical index " << i;
        }
    }

    void ExpectSparse(std::size_t count) {
        ASSERT_EQ(deque_.Size(), count);
        if (count == 0) {
            return;
        }
        EXPECT_EQ(deque_.Front(), 1);
        EXPECT_EQ(deque_.Back(), static_cast<int>(count));
        EXPECT_EQ(deque_[0], 1);
        EXPECT_EQ(deque_[count / 4], static_cast<int>(count / 4 + 1));
        EXPECT_EQ(deque_[count / 2], static_cast<int>(count / 2 + 1));
        EXPECT_EQ(deque_[count - 1], static_cast<int>(count));
    }

    Deque<int> deque_;
};

class FilledDequeTest : public DequeTest {
 protected:
    void SetUp() override { deque_ = {1, 2, 3, 4, 5}; }
};

class DequeStressTest : public ::testing::Test {
 protected:
    void CheckMatchesModel() {
        ASSERT_EQ(deque_.Size(), model_.size());
        for (std::size_t i = 0; i < model_.size(); ++i) {
            ASSERT_EQ(deque_[i], model_[i]) << "logical index " << i;
        }
    }

    void CheckSpotValues() {
        ASSERT_EQ(deque_.Size(), model_.size());
        if (model_.empty()) {
            EXPECT_EQ(deque_.Begin(), deque_.End());
            return;
        }
        EXPECT_EQ(deque_.Front(), model_.front());
        EXPECT_EQ(deque_.Back(), model_.back());
        EXPECT_EQ(deque_[0], model_.front());
        EXPECT_EQ(deque_[model_.size() - 1], model_.back());
    }

    Deque<int> deque_;
    std::deque<int> model_;
    std::mt19937 generator_{2024};
};

class CountedDequeTest : public ::testing::Test {
 protected:
    void SetUp() override { counters::Reset(); }
    void TearDown() override { counters::Reset(); }

    Deque<Counted> deque_;
};

}  // namespace

// ===========================================================================
// Constructors
// ===========================================================================

TEST_F(DequeTest, DefaultConstructorIsEmpty) {
    EXPECT_TRUE(deque_.Empty());
    EXPECT_EQ(deque_.Size(), 0u);
    EXPECT_EQ(deque_.Begin(), deque_.End());
    EXPECT_EQ(deque_.CBegin(), deque_.CEnd());
    EXPECT_TRUE(ToVector().empty());
}

TEST_F(DequeTest, ConstructorFromCount) {
    Deque<int> deque(5);

    EXPECT_EQ(deque.Size(), 5u);
    EXPECT_FALSE(deque.Empty());
    for (std::size_t i = 0; i < deque.Size(); ++i) {
        EXPECT_EQ(deque[i], 0);
    }
    EXPECT_EQ(deque.Front(), 0);
    EXPECT_EQ(deque.Back(), 0);
}

TEST_F(DequeTest, ConstructorFromCountAcrossChunks) {
    Deque<int> deque(kAcrossChunks);

    ASSERT_EQ(deque.Size(), kAcrossChunks);
    EXPECT_FALSE(deque.Empty());
    EXPECT_EQ(deque.Front(), 0);
    EXPECT_EQ(deque.Back(), 0);
    EXPECT_EQ(deque[kAcrossChunks / 2], 0);
    EXPECT_EQ(static_cast<std::size_t>(deque.End() - deque.Begin()), kAcrossChunks);
}

TEST_F(DequeTest, ConstructorFromCountAndValue) {
    Deque<int> deque(4, 7);

    EXPECT_EQ(deque.Size(), 4u);
    for (int value : deque) {
        EXPECT_EQ(value, 7);
    }
}

TEST_F(DequeTest, ConstructorFromCountAndValueAcrossChunks) {
    Deque<int> deque(kAcrossChunks, 7);

    ASSERT_EQ(deque.Size(), kAcrossChunks);
    for (std::size_t i = 0; i < kAcrossChunks; i += 997) {
        EXPECT_EQ(deque[i], 7) << "logical index " << i;
    }
    EXPECT_EQ(deque.Front(), 7);
    EXPECT_EQ(deque.Back(), 7);
}

TEST_F(DequeTest, ConstructorFromInitializerList) {
    Deque<int> deque = {10, 20, 30};

    EXPECT_EQ(deque.Size(), 3u);
    EXPECT_EQ(deque[0], 10);
    EXPECT_EQ(deque[1], 20);
    EXPECT_EQ(deque[2], 30);
}

TEST_F(DequeTest, ConstructorFromRange) {
    const std::vector<int> source = {1, 2, 3, 4};
    Deque<int> deque(source.begin(), source.end());

    ASSERT_EQ(deque.Size(), source.size());
    for (std::size_t i = 0; i < source.size(); ++i) {
        EXPECT_EQ(deque[i], source[i]);
    }
}

TEST_F(DequeTest, ConstructorFromEmptyRange) {
    const std::vector<int> source;
    Deque<int> deque(source.begin(), source.end());

    EXPECT_TRUE(deque.Empty());
}

TEST_F(DequeTest, ConstructorFromBigRangeCrossesChunkBoundary) {
    const std::vector<int> source = Range(kAcrossChunks);
    Deque<int> deque(source.begin(), source.end());

    ASSERT_EQ(deque.Size(), source.size());
    for (std::size_t i = 0; i < source.size(); ++i) {
        EXPECT_EQ(deque[i], source[i]) << "logical index " << i;
    }
}

TEST_F(DequeTest, CopyConstructorIsIndependent) {
    FillBack(kAcrossChunks);
    Deque<int> copy(deque_);

    ASSERT_EQ(copy.Size(), deque_.Size());
    EXPECT_EQ(copy, deque_);

    copy[0] = 1000;
    copy[kAcrossChunks / 2] = 1000;
    copy.PushBack(static_cast<int>(kAcrossChunks + 1));
    EXPECT_EQ(deque_[0], 1);
    EXPECT_EQ(deque_[kAcrossChunks / 2], static_cast<int>(kAcrossChunks / 2 + 1));
    EXPECT_EQ(deque_.Size(), kAcrossChunks);
}

TEST_F(DequeTest, MoveConstructorStealsContent) {
    FillBack(kAcrossChunks);
    Deque<int> moved(std::move(deque_));

    EXPECT_EQ(moved.Size(), kAcrossChunks);
    EXPECT_EQ(moved[0], 1);
    EXPECT_EQ(moved[kAcrossChunks - 1], static_cast<int>(kAcrossChunks));
    EXPECT_TRUE(deque_.Empty());
    EXPECT_EQ(deque_.Size(), 0u);

    deque_.PushBack(42);
    EXPECT_EQ(deque_.Size(), 1u);
    EXPECT_EQ(deque_[0], 42);
    EXPECT_EQ(moved.Size(), kAcrossChunks);
}

// ===========================================================================
// Assignment
// ===========================================================================

TEST_F(DequeTest, CopyAssignment) {
    FillBack(kAcrossChunks);
    Deque<int> other = {1, 2, 3};

    other = deque_;

    ASSERT_EQ(other.Size(), kAcrossChunks);
    EXPECT_EQ(other, deque_);
    other[0] = 500;
    EXPECT_EQ(deque_[0], 1);
}

TEST_F(DequeTest, SelfCopyAssignment) {
    FillBack(9);

    Deque<int>& self = deque_;
    deque_ = self;

    EXPECT_EQ(deque_.Size(), 9u);
    ExpectRange(9);
}

TEST_F(DequeTest, MoveAssignment) {
    FillBack(kAcrossChunks);
    Deque<int> other = {1, 2, 3};

    other = std::move(deque_);

    EXPECT_EQ(other.Size(), kAcrossChunks);
    EXPECT_EQ(other[kAcrossChunks - 1], static_cast<int>(kAcrossChunks));
    EXPECT_TRUE(deque_.Empty());

    deque_.PushBack(5);
    EXPECT_EQ(deque_.Size(), 1u);
    EXPECT_EQ(other.Size(), kAcrossChunks);
}

TEST_F(DequeTest, SelfMoveAssignment) {
    FillBack(7);

    Deque<int>& self = deque_;
    deque_ = std::move(self);

    EXPECT_EQ(deque_.Size(), 7u);
    ExpectRange(7);
}

TEST_F(DequeTest, AssignmentFromInitializerList) {
    FillBack(kAcrossChunks);

    deque_ = {4, 5, 6};

    EXPECT_EQ(deque_.Size(), 3u);
    ExpectContent({4, 5, 6});
}

// ===========================================================================
// Push and Pop
// ===========================================================================

TEST_F(DequeTest, PushBackKeepsOrder) {
    FillBack(kAcrossChunks);

    ExpectRange(kAcrossChunks);
    EXPECT_EQ(deque_.Front(), 1);
    EXPECT_EQ(deque_.Back(), static_cast<int>(kAcrossChunks));
}

TEST_F(DequeTest, PushFrontKeepsOrder) {
    FillFront(kAcrossChunks);

    ExpectRange(kAcrossChunks);
    EXPECT_EQ(deque_.Front(), 1);
    EXPECT_EQ(deque_.Back(), static_cast<int>(kAcrossChunks));
}

TEST_F(DequeTest, PushFrontAndPushBackInterleaved) {
    for (std::size_t i = 1; i <= kAcrossChunks / 2; ++i) {
        deque_.PushFront(-static_cast<int>(i));
        deque_.PushBack(static_cast<int>(i));
    }

    ASSERT_EQ(deque_.Size(), kAcrossChunks);
    EXPECT_EQ(deque_.Front(), -static_cast<int>(kAcrossChunks / 2));
    EXPECT_EQ(deque_[kAcrossChunks / 2], 1);
    EXPECT_EQ(deque_.Back(), static_cast<int>(kAcrossChunks / 2));

    for (std::size_t i = 0; i < kAcrossChunks / 2; ++i) {
        EXPECT_EQ(deque_[i], -static_cast<int>(kAcrossChunks / 2 - i)) << "logical index " << i;
        EXPECT_EQ(deque_[kAcrossChunks / 2 + i], static_cast<int>(i + 1))
            << "logical index " << kAcrossChunks / 2 + i;
    }
}

TEST_F(DequeTest, PushFromElementOfItself) {
    deque_ = {1, 2, 3};

    const int& front = deque_.Front();
    deque_.PushBack(front);
    ExpectContent({1, 2, 3, 1});

    const int& back = deque_.Back();
    deque_.PushFront(back);
    ExpectContent({1, 1, 2, 3, 1});
}

TEST_F(DequeTest, PopBackRemovesLast) {
    FillBack(5);

    deque_.PopBack();
    EXPECT_EQ(deque_.Size(), 4u);
    EXPECT_EQ(deque_.Back(), 4);
    ExpectContent({1, 2, 3, 4});
}

TEST_F(DequeTest, PopFrontRemovesFirst) {
    FillBack(5);

    deque_.PopFront();
    EXPECT_EQ(deque_.Size(), 4u);
    EXPECT_EQ(deque_.Front(), 2);
    ExpectContent({2, 3, 4, 5});
}

TEST_F(DequeTest, PopOnEmptyDequeIsNoOp) {
    EXPECT_NO_THROW(deque_.PopBack());
    EXPECT_NO_THROW(deque_.PopFront());
    EXPECT_NO_THROW(deque_.Clear());
    EXPECT_EQ(deque_.Size(), 0u);
}

TEST_F(DequeTest, PopsAcrossChunkBoundaries) {
    FillBack(kAcrossChunks);

    const std::size_t pops_per_side = kAcrossChunks / 4;
    for (std::size_t i = 0; i < pops_per_side; ++i) {
        deque_.PopFront();
        deque_.PopBack();
    }

    const std::size_t remaining = kAcrossChunks - 2 * pops_per_side;
    ASSERT_EQ(deque_.Size(), remaining);
    EXPECT_EQ(deque_.Front(), static_cast<int>(pops_per_side + 1));
    EXPECT_EQ(deque_.Back(), static_cast<int>(kAcrossChunks - pops_per_side));
    for (std::size_t i = 0; i < remaining; i += 97) {
        EXPECT_EQ(deque_[i], static_cast<int>(pops_per_side + 1 + i)) << "logical index " << i;
    }
}

TEST_F(DequeTest, ReuseAfterFullDrain) {
    FillBack(kAcrossChunks);
    for (std::size_t i = 0; i < kAcrossChunks; ++i) {
        deque_.PopFront();
    }
    ASSERT_TRUE(deque_.Empty());

    FillBack(kAcrossChunks);
    ExpectRange(kAcrossChunks);

    for (std::size_t i = 0; i < kAcrossChunks; ++i) {
        deque_.PopBack();
    }
    ASSERT_TRUE(deque_.Empty());

    FillFront(kAcrossChunks);
    ExpectRange(kAcrossChunks);
}

TEST_F(DequeTest, ClearEmptiesDeque) {
    FillBack(kAcrossChunks);

    deque_.Clear();

    EXPECT_TRUE(deque_.Empty());
    EXPECT_EQ(deque_.Size(), 0u);
    EXPECT_EQ(deque_.Begin(), deque_.End());

    FillBack(3);
    deque_.PushFront(0);
    ExpectContent({0, 1, 2, 3});
}

TEST_F(DequeTest, ContentAcrossHugeDeque) {
    FillBack(kHuge);
    ExpectRange(kHuge);

    deque_.Clear();
    FillFront(kHuge);
    ExpectRange(kHuge);
}

TEST_F(DequeTest, AlternatingClearAndFill) {
    for (int round = 0; round < 5; ++round) {
        FillBack(kAcrossChunks);
        ExpectSparse(kAcrossChunks);
        deque_.Clear();
        EXPECT_TRUE(deque_.Empty());
    }
}

// ===========================================================================
// Element access
// ===========================================================================

TEST_F(DequeTest, OperatorIndexReadsAndWrites) {
    FillBack(kAcrossChunks);

    EXPECT_EQ(deque_[0], 1);
    EXPECT_EQ(deque_[kAcrossChunks - 1], static_cast<int>(kAcrossChunks));

    deque_[kAcrossChunks - 1] = 200;
    EXPECT_EQ(deque_.Back(), 200);
    EXPECT_EQ(deque_[kAcrossChunks - 1], 200);
}

TEST_F(DequeTest, OperatorIndexVisitsEveryElement) {
    FillBack(kAcrossChunks);

    for (std::size_t i = 0; i < kAcrossChunks; ++i) {
        ASSERT_EQ(deque_[i], static_cast<int>(i + 1)) << "logical index " << i;
    }
}

TEST_F(DequeTest, OperatorIndexAfterPushFrontSequence) {
    FillFront(kAcrossChunks);

    for (std::size_t i = 0; i < kAcrossChunks; ++i) {
        ASSERT_EQ(deque_[i], static_cast<int>(i + 1)) << "logical index " << i;
    }
}

TEST_F(DequeTest, ConstOperatorIndex) {
    FillBack(kAcrossChunks);
    const Deque<int>& constant = deque_;

    EXPECT_EQ(constant[0], 1);
    EXPECT_EQ(constant[kAcrossChunks - 1], static_cast<int>(kAcrossChunks));
}

TEST_F(DequeTest, AtReturnsElement) {
    FillBack(3);
    const Deque<int>& constant = deque_;

    EXPECT_EQ(deque_.At(0), 1);
    EXPECT_EQ(constant.At(2), 3);
    EXPECT_NO_THROW(deque_.At(2));
}

TEST_F(DequeTest, AtThrowsOutOfRange) {
    EXPECT_THROW(deque_.At(0), std::out_of_range);

    FillBack(kAcrossChunks);
    EXPECT_THROW(deque_.At(kAcrossChunks), std::out_of_range);
    EXPECT_THROW(deque_.At(kAcrossChunks * 10), std::out_of_range);

    const Deque<int>& constant = deque_;
    EXPECT_THROW(constant.At(kAcrossChunks), std::out_of_range);
}

TEST_F(FilledDequeTest, FrontAndBack) {
    EXPECT_EQ(deque_.Front(), 1);
    EXPECT_EQ(deque_.Back(), 5);

    const Deque<int>& constant = deque_;
    EXPECT_EQ(constant.Front(), 1);
    EXPECT_EQ(constant.Back(), 5);
}

TEST_F(FilledDequeTest, FrontAndBackAllowWrite) {
    deque_.Front() = 10;
    deque_.Back() = 50;

    ExpectContent({10, 2, 3, 4, 50});
}

// ===========================================================================
// Iterators and algorithms
// ===========================================================================

TEST_F(DequeTest, IteratorsOnEmptyDeque) {
    EXPECT_EQ(deque_.Begin(), deque_.End());
    EXPECT_EQ(std::distance(deque_.Begin(), deque_.End()), 0);

    int visited = 0;
    for (int value : deque_) {
        (void)value;
        ++visited;
    }
    EXPECT_EQ(visited, 0);
}

TEST_F(FilledDequeTest, IteratorArithmetic) {
    auto it = deque_.Begin();

    EXPECT_EQ(*it, 1);
    EXPECT_EQ(*(it + 2), 3);
    EXPECT_EQ(*(2 + it), 3);
    EXPECT_EQ(it[3], 4);

    ++it;
    EXPECT_EQ(*it, 2);
    it += 2;
    EXPECT_EQ(*it, 4);
    it -= 1;
    EXPECT_EQ(*it, 3);
    --it;
    EXPECT_EQ(*it, 2);
    EXPECT_EQ(*(it++), 2);
    EXPECT_EQ(*(it--), 3);

    EXPECT_EQ(deque_.End() - deque_.Begin(), 5);
    EXPECT_EQ(std::distance(deque_.Begin(), deque_.End()), 5);
    EXPECT_LT(deque_.Begin(), deque_.End());
    EXPECT_GT(deque_.End(), deque_.Begin());
    EXPECT_LE(deque_.Begin(), deque_.Begin());
    EXPECT_GE(deque_.End(), deque_.Begin());
    EXPECT_NE(deque_.Begin(), deque_.End());
}

TEST_F(DequeTest, IteratorArithmeticAcrossChunks) {
    FillBack(kAcrossChunks);

    auto it = deque_.Begin();
    EXPECT_EQ(*it, 1);
    EXPECT_EQ(*(it + static_cast<std::ptrdiff_t>(kAcrossChunks) - 1),
              static_cast<int>(kAcrossChunks));
    EXPECT_EQ(deque_.End() - deque_.Begin(), static_cast<std::ptrdiff_t>(kAcrossChunks));

    const std::ptrdiff_t middle = static_cast<std::ptrdiff_t>(kAcrossChunks / 2);
    EXPECT_EQ(it[middle], static_cast<int>(kAcrossChunks / 2 + 1));

    it += middle;
    EXPECT_EQ(*it, static_cast<int>(kAcrossChunks / 2 + 1));
    it -= middle;
    EXPECT_EQ(it, deque_.Begin());
    EXPECT_TRUE(it < deque_.End());
    EXPECT_TRUE(deque_.End() > it);

    std::size_t position = 0;
    for (auto walker = deque_.Begin(); walker != deque_.End(); ++walker, ++position) {
        ASSERT_EQ(*walker, static_cast<int>(position + 1)) << "logical index " << position;
    }
    EXPECT_EQ(position, kAcrossChunks);
}

TEST_F(DequeTest, IteratorDistanceMatchesSize) {
    FillBack(kAcrossChunks);

    EXPECT_EQ(std::distance(deque_.Begin(), deque_.End()),
              static_cast<std::ptrdiff_t>(kAcrossChunks));

    auto from = deque_.Begin() + 100;
    auto to = deque_.End() - 100;
    EXPECT_EQ(std::distance(from, to), static_cast<std::ptrdiff_t>(kAcrossChunks - 200));
}

TEST_F(DequeTest, IteratorArrowOperator) {
    Deque<std::string> strings = {"a", "bb", "ccc"};

    auto it = strings.Begin();
    EXPECT_EQ(it->size(), 1u);
    ++it;
    EXPECT_EQ(it->size(), 2u);
}

TEST_F(FilledDequeTest, ConstIteratorFromIterator) {
    Deque<int>::const_iterator constant = deque_.Begin();

    EXPECT_EQ(*constant, 1);
    EXPECT_EQ(constant + 5, deque_.CEnd());
    EXPECT_EQ(deque_.CBegin(), deque_.Begin());
}

TEST_F(FilledDequeTest, RangeBasedForAllowsModification) {
    for (int& value : deque_) {
        value *= 2;
    }

    ExpectContent({2, 4, 6, 8, 10});
}

TEST_F(DequeTest, RangeBasedForOverConstDeque) {
    FillBack(kAcrossChunks);
    const Deque<int>& constant = deque_;

    long long sum = 0;
    for (int value : constant) {
        sum += value;
    }
    const long long n = static_cast<long long>(kAcrossChunks);
    EXPECT_EQ(sum, n * (n + 1) / 2);
}

TEST_F(DequeTest, StlAlgorithmsWork) {
    FillBack(kAcrossChunks);

    std::reverse(deque_.Begin(), deque_.End());
    EXPECT_EQ(deque_.Front(), static_cast<int>(kAcrossChunks));
    EXPECT_EQ(deque_.Back(), 1);

    std::sort(deque_.Begin(), deque_.End());
    EXPECT_TRUE(std::is_sorted(deque_.Begin(), deque_.End()));
    ExpectRange(kAcrossChunks);

    const auto found = std::find(deque_.Begin(), deque_.End(), 42);
    ASSERT_NE(found, deque_.End());
    EXPECT_EQ(*found, 42);

    const long long n = static_cast<long long>(kAcrossChunks);
    EXPECT_EQ(std::accumulate(deque_.Begin(), deque_.End(), 0LL), n * (n + 1) / 2);

    std::vector<int> copied;
    copied.reserve(kAcrossChunks);
    std::copy(deque_.Begin(), deque_.End(), std::back_inserter(copied));
    EXPECT_TRUE(std::equal(copied.begin(), copied.end(), deque_.Begin()));
}

TEST_F(DequeTest, SortAfterManyPushFront) {
    for (std::size_t i = kAcrossChunks; i >= 1; --i) {
        deque_.PushFront(static_cast<int>(i));
    }

    std::sort(deque_.Begin(), deque_.End());
    EXPECT_TRUE(std::is_sorted(deque_.Begin(), deque_.End()));
    EXPECT_EQ(deque_.Front(), 1);
    EXPECT_EQ(deque_.Back(), static_cast<int>(kAcrossChunks));
}

// ===========================================================================
// Insert
// ===========================================================================

TEST_F(FilledDequeTest, InsertAtBegin) {
    auto inserted = deque_.Insert(deque_.Begin(), 0);

    EXPECT_EQ(*inserted, 0);
    EXPECT_EQ(inserted - deque_.Begin(), 0);
    ExpectContent({0, 1, 2, 3, 4, 5});
}

TEST_F(FilledDequeTest, InsertInMiddle) {
    auto inserted = deque_.Insert(deque_.Begin() + 2, 99);

    EXPECT_EQ(*inserted, 99);
    EXPECT_EQ(inserted - deque_.Begin(), 2);
    ExpectContent({1, 2, 99, 3, 4, 5});
}

TEST_F(FilledDequeTest, InsertAtEnd) {
    auto inserted = deque_.Insert(deque_.End(), 6);

    EXPECT_EQ(*inserted, 6);
    EXPECT_EQ(inserted, deque_.Begin() + 5);
    ExpectContent({1, 2, 3, 4, 5, 6});
}

TEST_F(DequeTest, InsertIntoEmptyDeque) {
    auto inserted = deque_.Insert(deque_.End(), 7);

    EXPECT_EQ(deque_.Size(), 1u);
    EXPECT_EQ(*inserted, 7);
    EXPECT_EQ(deque_.Front(), 7);
}

TEST_F(DequeTest, InsertInMiddleOfBigDeque) {
    FillBack(kAcrossChunks);

    auto inserted = deque_.Insert(deque_.CBegin() + static_cast<std::ptrdiff_t>(kAcrossChunks / 2), -1);

    EXPECT_EQ(*inserted, -1);
    EXPECT_EQ(inserted - deque_.CBegin(), static_cast<std::ptrdiff_t>(kAcrossChunks / 2));
    ASSERT_EQ(deque_.Size(), kAcrossChunks + 1);
    EXPECT_EQ(deque_[kAcrossChunks / 2 - 1], static_cast<int>(kAcrossChunks / 2));
    EXPECT_EQ(deque_[kAcrossChunks / 2], -1);
    EXPECT_EQ(deque_[kAcrossChunks / 2 + 1], static_cast<int>(kAcrossChunks / 2 + 1));
}

TEST_F(DequeTest, InsertManyTimesAcrossChunkBoundaries) {
    const std::size_t count = 2048;
    for (std::size_t i = 0; i < count; ++i) {
        deque_.Insert(deque_.CBegin() + static_cast<std::ptrdiff_t>(i), static_cast<int>(i));
    }

    ASSERT_EQ(deque_.Size(), count);
    for (std::size_t i = 0; i < count; ++i) {
        EXPECT_EQ(deque_[i], static_cast<int>(i)) << "logical index " << i;
    }
}

TEST_F(DequeTest, InsertAtFrontOfBigDeque) {
    FillBack(kAcrossChunks);

    deque_.Insert(deque_.Begin(), 0);

    ASSERT_EQ(deque_.Size(), kAcrossChunks + 1);
    EXPECT_EQ(deque_.Front(), 0);
    EXPECT_EQ(deque_[1], 1);
    EXPECT_EQ(deque_.Back(), static_cast<int>(kAcrossChunks));
}

TEST_F(DequeTest, InsertReusesSlotsInPlace) {
    FillBack(3);
    const int* storage = &deque_[0];

    deque_.Insert(deque_.Begin(), 100);

    EXPECT_EQ(&deque_[0], storage);
    EXPECT_EQ(*storage, 100);
}

// ===========================================================================
// Erase
// ===========================================================================

TEST_F(FilledDequeTest, EraseFirst) {
    auto next = deque_.Erase(deque_.Begin());

    EXPECT_EQ(*next, 2);
    ExpectContent({2, 3, 4, 5});
}

TEST_F(FilledDequeTest, EraseInMiddle) {
    auto next = deque_.Erase(deque_.Begin() + 2);

    EXPECT_EQ(*next, 4);
    EXPECT_EQ(next - deque_.Begin(), 2);
    ExpectContent({1, 2, 4, 5});
}

TEST_F(FilledDequeTest, EraseLast) {
    auto next = deque_.Erase(deque_.Begin() + 4);

    EXPECT_EQ(next, deque_.End());
    ExpectContent({1, 2, 3, 4});
}

TEST_F(FilledDequeTest, EraseRange) {
    auto next = deque_.Erase(deque_.Begin() + 1, deque_.Begin() + 3);

    EXPECT_EQ(*next, 4);
    EXPECT_EQ(next - deque_.Begin(), 1);
    ExpectContent({1, 4, 5});
}

TEST_F(FilledDequeTest, EraseEmptyRangeChangesNothing) {
    auto next = deque_.Erase(deque_.Begin() + 2, deque_.Begin() + 2);

    EXPECT_EQ(*next, 3);
    ExpectContent({1, 2, 3, 4, 5});
}

TEST_F(FilledDequeTest, EraseWholeDeque) {
    auto next = deque_.Erase(deque_.Begin(), deque_.End());

    EXPECT_EQ(next, deque_.End());
    EXPECT_TRUE(deque_.Empty());
}

TEST_F(DequeTest, EraseFromBigDeque) {
    FillBack(kAcrossChunks);

    const std::size_t erased = kAcrossChunks / 4;
    for (std::size_t i = 0; i < erased; ++i) {
        deque_.Erase(deque_.CBegin());
    }

    ASSERT_EQ(deque_.Size(), kAcrossChunks - erased);
    EXPECT_EQ(deque_.Front(), static_cast<int>(erased + 1));
    EXPECT_EQ(deque_.Back(), static_cast<int>(kAcrossChunks));
    EXPECT_EQ(deque_[0], static_cast<int>(erased + 1));
    EXPECT_EQ(deque_[kAcrossChunks - erased - 1], static_cast<int>(kAcrossChunks));
}

TEST_F(DequeTest, EraseRangeFromBigDeque) {
    FillBack(kAcrossChunks);

    const auto from = deque_.CBegin() + static_cast<std::ptrdiff_t>(kAcrossChunks / 4);
    const auto to = deque_.CBegin() + static_cast<std::ptrdiff_t>(kAcrossChunks / 2);
    auto next = deque_.Erase(from, to);

    ASSERT_EQ(deque_.Size(), kAcrossChunks - kAcrossChunks / 4);
    EXPECT_EQ(*next, static_cast<int>(kAcrossChunks / 2 + 1));
    EXPECT_EQ(deque_[kAcrossChunks / 4 - 1], static_cast<int>(kAcrossChunks / 4));
    EXPECT_EQ(deque_[kAcrossChunks / 4], static_cast<int>(kAcrossChunks / 2 + 1));
}

// ===========================================================================
// Emplace and perfect forwarding
// ===========================================================================

TEST_F(DequeTest, EmplaceBackConstructsInPlace) {
    Deque<Point> points;

    Point& first = points.EmplaceBack(1, 2);
    EXPECT_EQ(first.x, 1);
    EXPECT_EQ(first.y, 2);
    EXPECT_EQ(points.Size(), 1u);

    points.EmplaceBack(3, 4);
    EXPECT_EQ(points.Back(), Point(3, 4));

    EXPECT_EQ(&points.Front(), &first);
}

TEST_F(DequeTest, EmplaceFrontConstructsInPlace) {
    Deque<Point> points = {Point(5, 5)};

    Point& front = points.EmplaceFront(1, 1);

    EXPECT_EQ(front, Point(1, 1));
    EXPECT_EQ(points.Front(), Point(1, 1));
    EXPECT_EQ(points.Size(), 2u);
}

TEST_F(DequeTest, EmplaceInMiddle) {
    Deque<Point> points = {Point(1, 1), Point(2, 2), Point(3, 3)};

    auto inserted = points.Emplace(points.Begin() + 1, 9, 9);

    EXPECT_EQ(*inserted, Point(9, 9));
    EXPECT_EQ(inserted - points.Begin(), 1);
    EXPECT_EQ(points.Size(), 4u);
    EXPECT_EQ(points[0], Point(1, 1));
    EXPECT_EQ(points[1], Point(9, 9));
    EXPECT_EQ(points[2], Point(2, 2));
    EXPECT_EQ(points[3], Point(3, 3));
}

TEST_F(DequeTest, EmplaceAcrossChunks) {
    Deque<Point> points;

    for (std::size_t i = 0; i < kAcrossChunks / 2; ++i) {
        points.EmplaceBack(static_cast<int>(i), -static_cast<int>(i));
        points.EmplaceFront(-static_cast<int>(i), static_cast<int>(i));
    }

    ASSERT_EQ(points.Size(), kAcrossChunks);
    EXPECT_EQ(points.Front(), Point(-static_cast<int>(kAcrossChunks / 2 - 1),
                                    static_cast<int>(kAcrossChunks / 2 - 1)));
    EXPECT_EQ(points.Back(), Point(static_cast<int>(kAcrossChunks / 2 - 1),
                                   -static_cast<int>(kAcrossChunks / 2 - 1)));
    EXPECT_EQ(points[kAcrossChunks / 2], Point(0, 0));
}

TEST_F(CountedDequeTest, EmplaceBackDoesNotCopy) {
    deque_.EmplaceBack(42);

    ASSERT_EQ(deque_.Size(), 1u);
    EXPECT_EQ(deque_.Back().value, 42);
    EXPECT_EQ(counters::TotalCopies(), 0);
}

TEST_F(CountedDequeTest, EmplaceBackWithLvalueCopiesOnce) {
    const Counted source(7);

    deque_.EmplaceBack(source);

    EXPECT_EQ(deque_.Back().value, 7);
    EXPECT_EQ(counters::TotalCopies(), 1);
}

TEST_F(CountedDequeTest, EmplaceFrontDoesNotCopy) {
    deque_.EmplaceFront(11);

    ASSERT_EQ(deque_.Size(), 1u);
    EXPECT_EQ(deque_.Front().value, 11);
    EXPECT_EQ(counters::TotalCopies(), 0);
}

// ===========================================================================
// Assign
// ===========================================================================

TEST_F(FilledDequeTest, AssignCountAndValue) {
    deque_.Assign(4, 7);

    EXPECT_EQ(deque_.Size(), 4u);
    ExpectContent({7, 7, 7, 7});
}

TEST_F(FilledDequeTest, AssignFromRange) {
    const std::vector<int> source = {9, 8, 7};

    deque_.Assign(source.begin(), source.end());

    EXPECT_EQ(deque_.Size(), 3u);
    ExpectContent({9, 8, 7});
}

TEST_F(FilledDequeTest, AssignFromInitializerList) {
    deque_.Assign({1, 2});

    EXPECT_EQ(deque_.Size(), 2u);
    ExpectContent({1, 2});
}

TEST_F(DequeTest, AssignShrinksBigDeque) {
    FillBack(kAcrossChunks);

    deque_.Assign(3, 0);

    EXPECT_EQ(deque_.Size(), 3u);
    ExpectContent({0, 0, 0});
}

TEST_F(DequeTest, AssignGrowsSmallDequeAcrossChunks) {
    FillBack(3);

    deque_.Assign(kAcrossChunks, 5);

    ASSERT_EQ(deque_.Size(), kAcrossChunks);
    EXPECT_EQ(deque_.Front(), 5);
    EXPECT_EQ(deque_.Back(), 5);
    EXPECT_EQ(deque_[kAcrossChunks / 2], 5);
    EXPECT_EQ(deque_[kAcrossChunks - 1], 5);
}

TEST_F(DequeTest, AssignCountOfCharsUsesCountOverload) {
    Deque<char> symbols;

    symbols.Assign(3, 'a');

    EXPECT_EQ(symbols.Size(), 3u);
    EXPECT_EQ(symbols[0], 'a');
    EXPECT_EQ(symbols[2], 'a');
}

// ===========================================================================
// Swap
// ===========================================================================

TEST_F(DequeTest, MemberSwap) {
    Deque<int> first = {1, 2, 3};
    Deque<int> second = {4, 5};

    first.Swap(second);

    EXPECT_EQ(first.Size(), 2u);
    EXPECT_EQ(second.Size(), 3u);
    EXPECT_EQ(first[0], 4);
    EXPECT_EQ(second[2], 3);
}

TEST_F(DequeTest, FreeSwap) {
    Deque<int> first = {1, 2, 3};
    Deque<int> second = {4, 5};

    swap(first, second);

    EXPECT_EQ(first.Size(), 2u);
    EXPECT_EQ(second.Size(), 3u);
    EXPECT_EQ(first.Front(), 4);
    EXPECT_EQ(second.Front(), 1);
}

TEST_F(DequeTest, SwapWithEmpty) {
    Deque<int> first = {1, 2, 3};
    Deque<int> second;

    first.Swap(second);

    EXPECT_TRUE(first.Empty());
    EXPECT_EQ(second.Size(), 3u);

    second.PushBack(4);
    second.PushFront(0);
    EXPECT_EQ(second.Size(), 5u);
    EXPECT_EQ(second.Front(), 0);
    EXPECT_EQ(second.Back(), 4);
}

TEST_F(DequeTest, SwapBigDequeWithSmall) {
    FillBack(kAcrossChunks);
    Deque<int> small = {1, 2};

    deque_.Swap(small);

    EXPECT_EQ(small.Size(), kAcrossChunks);
    EXPECT_EQ(deque_.Size(), 2u);
    ExpectContent({1, 2});

    small.PushFront(0);
    EXPECT_EQ(small.Front(), 0);
    EXPECT_EQ(small.Back(), static_cast<int>(kAcrossChunks));
}

// ===========================================================================
// Comparison
// ===========================================================================

TEST_F(DequeTest, EqualityOperators) {
    Deque<int> first = {1, 2, 3};
    Deque<int> second = {1, 2, 3};
    Deque<int> shorter = {1, 2};
    Deque<int> other = {1, 2, 4};

    EXPECT_TRUE(first == second);
    EXPECT_FALSE(first != second);

    EXPECT_FALSE(first == shorter);
    EXPECT_TRUE(first != shorter);

    EXPECT_FALSE(first == other);
    EXPECT_TRUE(first != other);

    EXPECT_TRUE(Deque<int>() == Deque<int>());
}

TEST_F(DequeTest, EqualityOnBigDeques) {
    FillBack(kAcrossChunks);
    Deque<int> copy(deque_);

    EXPECT_TRUE(copy == deque_);
    EXPECT_FALSE(copy != deque_);

    copy[kAcrossChunks - 1] = -1;
    EXPECT_FALSE(copy == deque_);
    EXPECT_TRUE(copy != deque_);
}

TEST_F(DequeTest, LexicographicalComparison) {
    const Deque<int> one_two = {1, 2};
    const Deque<int> one_two_three = {1, 2, 3};
    const Deque<int> one_three = {1, 3};
    const Deque<int> empty;

    EXPECT_TRUE(one_two < one_two_three);
    EXPECT_TRUE(one_two_three > one_two);
    EXPECT_TRUE(one_two <= one_two_three);
    EXPECT_TRUE(one_two_three >= one_two);

    EXPECT_TRUE(one_two < one_three);
    EXPECT_TRUE(one_three > one_two);

    EXPECT_TRUE(empty < one_two);
    EXPECT_FALSE(empty > one_two);

    Deque<int> copy(one_two);
    EXPECT_TRUE(copy <= one_two);
    EXPECT_TRUE(copy >= one_two);
    EXPECT_FALSE(copy < one_two);
    EXPECT_FALSE(copy > one_two);
}

TEST_F(DequeTest, LexicographicalComparisonOnBigDeques) {
    FillBack(kAcrossChunks);
    Deque<int> same(deque_);
    Deque<int> extended(deque_);
    extended.PushBack(0);
    Deque<int> modified(deque_);
    modified[kAcrossChunks / 2] = 0;

    EXPECT_TRUE(deque_ < extended);
    EXPECT_TRUE(extended > deque_);
    EXPECT_FALSE(deque_ < same);
    EXPECT_TRUE(modified < deque_);
    EXPECT_TRUE(deque_ > modified);
}

// ===========================================================================
// References and pointers validation
// ===========================================================================

TEST_F(DequeTest, ReferencesStayValidOnPushAtBothEnds) {
    deque_.PushBack(42);
    int* back_pointer = &deque_.Back();
    int* front_pointer = &deque_.Front();

    for (std::size_t i = 1; i <= kAcrossChunks / 2; ++i) {
        deque_.PushFront(-static_cast<int>(i));
        deque_.PushBack(static_cast<int>(i));
    }

    ASSERT_EQ(deque_.Size(), kAcrossChunks + 1);
    EXPECT_EQ(*back_pointer, 42);
    EXPECT_EQ(*front_pointer, 42);
    EXPECT_EQ(&deque_[kAcrossChunks / 2], back_pointer);
    EXPECT_EQ(&deque_[kAcrossChunks / 2], front_pointer);
}

TEST_F(DequeTest, ReferencesStayValidOnPushFrontOnly) {
    FillBack(3);
    int* first_element = &deque_[0];

    for (std::size_t i = 0; i < kAcrossChunks; ++i) {
        deque_.PushFront(static_cast<int>(i));
    }

    EXPECT_EQ(*first_element, 1);
    EXPECT_EQ(&deque_[kAcrossChunks], first_element);
}

TEST_F(DequeTest, ReferencesStayValidOnHugeGrowth) {
    deque_.PushBack(7);
    deque_.PushBack(8);
    int* first = &deque_[0];
    int* second = &deque_[1];

    for (std::size_t i = 0; i < kHuge; ++i) {
        deque_.PushBack(static_cast<int>(i));
        deque_.PushFront(static_cast<int>(i));
    }

    ASSERT_EQ(deque_.Size(), 2 * kHuge + 2);
    EXPECT_EQ(*first, 7);
    EXPECT_EQ(*second, 8);
    EXPECT_EQ(&deque_[kHuge], first);
    EXPECT_EQ(&deque_[kHuge + 1], second);
    EXPECT_EQ(deque_.Front(), static_cast<int>(kHuge - 1));
    EXPECT_EQ(deque_.Back(), static_cast<int>(kHuge - 1));
}

TEST_F(DequeTest, PointersToSpreadOutElementsStayValid) {
    FillBack(kAcrossChunks);
    std::vector<int*> pointers;
    for (std::size_t i = 0; i < kAcrossChunks; i += kAcrossChunks / 8) {
        pointers.push_back(&deque_[i]);
    }

    for (std::size_t i = 0; i < kAcrossChunks; ++i) {
        deque_.PushFront(static_cast<int>(i));
    }

    for (std::size_t k = 0; k < pointers.size(); ++k) {
        const std::size_t index = k * (kAcrossChunks / 8);
        EXPECT_EQ(pointers[k], &deque_[kAcrossChunks + index]);
        EXPECT_EQ(*pointers[k], static_cast<int>(index + 1));
    }
}

// ===========================================================================
// Nontrivial type
// ===========================================================================

TEST_F(DequeTest, StringDeque) {
    Deque<std::string> strings;

    strings.PushBack("b");
    strings.PushFront("a");
    strings.EmplaceBack("d");
    strings.EmplaceFront("0");
    strings.Insert(strings.Begin() + 3, std::string("c"));

    ASSERT_EQ(strings.Size(), 5u);
    EXPECT_EQ(strings[0], "0");
    EXPECT_EQ(strings[1], "a");
    EXPECT_EQ(strings[2], "b");
    EXPECT_EQ(strings[3], "c");
    EXPECT_EQ(strings[4], "d");

    strings.Erase(strings.Begin());
    EXPECT_EQ(strings.Front(), "a");

    std::sort(strings.Begin(), strings.End());
    EXPECT_EQ(strings.Front(), "a");
    EXPECT_EQ(strings.Back(), "d");
}

TEST_F(DequeTest, StringDequeAcrossChunks) {
    Deque<std::string> strings;

    for (std::size_t i = 0; i < kAcrossChunks / 100; ++i) {
        strings.PushBack(std::string(50, 'a'));
        strings.PushFront(std::string(50, 'b'));
    }

    ASSERT_EQ(strings.Size(), 2 * (kAcrossChunks / 100));
    EXPECT_EQ(strings.Front().size(), 50u);
    EXPECT_EQ(strings.Front()[0], 'b');
    EXPECT_EQ(strings.Back()[0], 'a');
    EXPECT_EQ(strings[strings.Size() / 2].size(), 50u);
}

// ===========================================================================
// Stress: compare with std::deque on random operations
// ===========================================================================

TEST_F(DequeStressTest, MatchesStdDequeOnRandomOperations) {
    constexpr std::size_t kMaxSize = 3000;
    constexpr int kSteps = 20000;

    for (int step = 0; step < kSteps; ++step) {
        const int operation = static_cast<int>(generator_() % 7);
        const int value = static_cast<int>(generator_() % 1000);

        switch (operation) {
            case 0:
                deque_.PushBack(value);
                model_.push_back(value);
                break;
            case 1:
                deque_.PushFront(value);
                model_.push_front(value);
                break;
            case 2:
                deque_.PopBack();
                if (!model_.empty()) {
                    model_.pop_back();
                }
                break;
            case 3:
                deque_.PopFront();
                if (!model_.empty()) {
                    model_.pop_front();
                }
                break;
            case 4: {
                const std::size_t index =
                    model_.empty() ? 0 : generator_() % (model_.size() + 1);
                const std::ptrdiff_t offset = static_cast<std::ptrdiff_t>(index);
                deque_.Insert(deque_.CBegin() + offset, value);
                model_.insert(model_.begin() + offset, value);
                break;
            }
            case 5: {
                if (model_.empty()) {
                    break;
                }
                const std::size_t index = generator_() % model_.size();
                const std::ptrdiff_t offset = static_cast<std::ptrdiff_t>(index);
                deque_.Erase(deque_.CBegin() + offset);
                model_.erase(model_.begin() + offset);
                break;
            }
            default:
                if (step % 500 == 0) {
                    deque_.Clear();
                    model_.clear();
                }
                break;
        }

        CheckSpotValues();

        if (step % 500 == 0) {
            CheckMatchesModel();
        }

        if (model_.size() > kMaxSize) {
            for (int i = 0; i < 500; ++i) {
                deque_.PopFront();
                model_.pop_front();
            }
        }
    }

    CheckMatchesModel();
    EXPECT_FALSE(model_.empty());
}

TEST_F(DequeStressTest, MatchesStdDequeAfterAssignAndBigPushes) {
    for (std::size_t i = 0; i < kAcrossChunks; ++i) {
        deque_.PushBack(static_cast<int>(i));
        model_.push_back(static_cast<int>(i));
    }
    CheckMatchesModel();

    deque_.Assign(model_.begin() + 100, model_.begin() + 200);
    model_.assign(model_.begin() + 100, model_.begin() + 200);
    CheckMatchesModel();

    for (std::size_t i = 0; i < kAcrossChunks; ++i) {
        deque_.PushFront(-static_cast<int>(i));
        model_.push_front(-static_cast<int>(i));
    }
    CheckMatchesModel();

    std::sort(deque_.Begin(), deque_.End());
    std::sort(model_.begin(), model_.end());
    CheckMatchesModel();
}

TEST_F(DequeStressTest, RepeatedGrowAndShrink) {
    for (int round = 0; round < 6; ++round) {
        for (std::size_t i = 0; i < kAcrossChunks; ++i) {
            deque_.PushBack(static_cast<int>(i));
            model_.push_back(static_cast<int>(i));
        }
        CheckMatchesModel();

        while (!model_.empty()) {
            deque_.PopFront();
            model_.pop_front();
            if (model_.size() % 1000 == 0) {
                CheckMatchesModel();
            }
        }
        EXPECT_EQ(deque_.Size(), 0u);

        for (std::size_t i = 0; i < kAcrossChunks; ++i) {
            deque_.PushFront(static_cast<int>(i));
            model_.push_front(static_cast<int>(i));
        }
        CheckMatchesModel();

        while (!model_.empty()) {
            deque_.PopBack();
            model_.pop_back();
        }
        EXPECT_EQ(deque_.Size(), 0u);
    }
}
