#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include "print_containers.cpp"

#include <array>
#include <deque>
#include <list>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <tuple>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>


template <typename T>
std::string PrintToString(const T& value) {
    std::ostringstream os;
    os << value;
    return os.str();
}


TEST(PrintContainers, Vector) {
    EXPECT_EQ(PrintToString(std::vector<int>{1, 2, 3}), "[1, 2, 3]");
    EXPECT_EQ(PrintToString(std::vector<double>{1.5, -2}), "[1.5, -2]");
}

TEST(PrintContainers, SequenceContainers) {
    EXPECT_EQ(PrintToString(std::list<int>{4, 5}), "[4, 5]");
    EXPECT_EQ(PrintToString(std::deque<int>{-1, 0}), "[-1, 0]");
}

TEST(PrintContainers, Array) {
    EXPECT_EQ(PrintToString(std::array<int, 3>{7, 8, 9}), "[7, 8, 9]");
    EXPECT_EQ(PrintToString(std::array<std::string, 2>{"a", "b"}), "[\"a\", \"b\"]");
}

TEST(PrintContainers, Set) {
    EXPECT_EQ(PrintToString(std::set<int>{3, 1, 2}), "[1, 2, 3]");
    EXPECT_EQ(PrintToString(std::multiset<int>{2, 1, 2}), "[1, 2, 2]");
    EXPECT_EQ(PrintToString(std::set<char>{'y', 'x'}), "['x', 'y']");
}

TEST(PrintContainers, Unordered) {
    EXPECT_EQ(PrintToString(std::unordered_set<int>{5}), "[5]");
    EXPECT_EQ(PrintToString(std::unordered_map<int, int>{{1, 2}}), "[(1, 2)]");
}

TEST(PrintContainers, Strings) {
    EXPECT_EQ(PrintToString(std::vector<std::string>{"a", "b"}), "[\"a\", \"b\"]");
    EXPECT_EQ(PrintToString(std::vector<std::string>{"", "a b"}), "[\"\", \"a b\"]");
}

TEST(PrintContainers, Chars) {
    EXPECT_EQ(PrintToString(std::vector<char>{'a', 'b'}), "['a', 'b']");
    EXPECT_EQ(PrintToString(std::vector<char>{'a', ' '}), "['a', ' ']");
}

TEST(PrintContainers, PlainString) {
    EXPECT_EQ(PrintToString(std::string("hello")), "hello");
    EXPECT_EQ(PrintToString(std::string()), "");
    EXPECT_EQ(PrintToString(std::string("a, b")), "a, b");
}

TEST(PrintContainers, Pair) {
    EXPECT_EQ(PrintToString(std::pair<int, double>{1, 2.5}), "(1, 2.5)");
    EXPECT_EQ(PrintToString(std::pair<std::string, char>{"k", 'v'}), "(\"k\", 'v')");
}

TEST(PrintContainers, Tuple) {
    EXPECT_EQ(PrintToString(std::tuple<int, char, std::string>{1, 'c', "str"}),
              "(1, 'c', \"str\")");
    EXPECT_EQ(PrintToString(std::tuple<int, int, int, int>{1, 2, 3, 4}), "(1, 2, 3, 4)");
}

TEST(PrintContainers, Map) {
    EXPECT_EQ(PrintToString(std::map<int, char>{{1, 'a'}, {2, 'b'}}), "[(1, 'a'), (2, 'b')]");
    EXPECT_EQ(PrintToString(std::map<std::string, int>{{"one", 1}}), "[(\"one\", 1)]");
    EXPECT_EQ(PrintToString(std::multimap<int, int>{{1, 1}, {1, 2}}), "[(1, 1), (1, 2)]");
}

TEST(PrintContainers, Empty) {
    EXPECT_EQ(PrintToString(std::vector<int>{}), "[]");
    EXPECT_EQ(PrintToString(std::map<int, int>{}), "[]");
    EXPECT_EQ(PrintToString(std::list<std::string>{}), "[]");
    EXPECT_EQ(PrintToString(std::array<int, 0>{}), "[]");
    EXPECT_EQ(PrintToString(std::tuple<>{}), "()");
    EXPECT_EQ(PrintToString(std::vector<std::vector<int>>{{}, {}}), "[[], []]");
}

TEST(PrintContainers, SingleElement) {
    EXPECT_EQ(PrintToString(std::vector<int>{42}), "[42]");
    EXPECT_EQ(PrintToString(std::tuple<int>{1}), "(1)");
    EXPECT_EQ(PrintToString(std::list<std::string>{"x"}), "[\"x\"]");
    EXPECT_EQ(PrintToString(std::array<char, 1>{'z'}), "['z']");
}

TEST(PrintContainers, Nested) {
    EXPECT_EQ(PrintToString(std::vector<std::vector<int>>{{1}, {2, 3}}), "[[1], [2, 3]]");
    std::vector<std::vector<std::vector<int>>> v{{{1}, {2, 3}}, {}};
    EXPECT_EQ(PrintToString(v), "[[[1], [2, 3]], []]");
}

TEST(PrintContainers, MixedNesting) {
    std::vector<std::pair<std::string, std::vector<int>>> v{{"a", {1, 2}}, {"b", {}}};
    EXPECT_EQ(PrintToString(v), "[(\"a\", [1, 2]), (\"b\", [])]");

    std::tuple<std::pair<int, char>, std::vector<std::string>, std::string> t{
        {1, 'x'}, {"y"}, "z"};
    EXPECT_EQ(PrintToString(t), "((1, 'x'), [\"y\"], \"z\")");

    std::map<std::string, std::vector<int>> m{{"k", {1}}};
    EXPECT_EQ(PrintToString(m), "[(\"k\", [1])]");

    std::array<std::vector<int>, 2> a{{{1}, {2, 3}}};
    EXPECT_EQ(PrintToString(a), "[[1], [2, 3]]");

    std::vector<std::array<int, 2>> va{{1, 2}, {3, 4}};
    EXPECT_EQ(PrintToString(va), "[[1, 2], [3, 4]]");

    std::pair<std::tuple<int, int>, std::set<int>> pt{{1, 2}, {3}};
    EXPECT_EQ(PrintToString(pt), "((1, 2), [3])");

    std::vector<std::tuple<int, std::string>> vt{{1, "a"}, {2, "b"}};
    EXPECT_EQ(PrintToString(vt), "[(1, \"a\"), (2, \"b\")]");
}

TEST(PrintContainers, Chaining) {
    std::ostringstream os;
    os << std::vector<int>{1} << ' ' << std::pair<int, int>{2, 3} << ' ' << std::string("s")
       << ' ' << std::tuple<int>{4} << ' ' << std::array<int, 1>{5};
    EXPECT_EQ(os.str(), "[1] (2, 3) s (4) [5]");
}

TEST(PrintContainers, OrdinaryOutputStillWorks) {
    std::ostringstream os;
    os << 1 << ' ' << 2.5 << ' ' << 'c' << ' ' << "text";
    EXPECT_EQ(os.str(), "1 2.5 c text");
}
