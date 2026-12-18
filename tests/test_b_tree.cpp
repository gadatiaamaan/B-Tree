#include "../BTree.h"

#include <algorithm>
#include <cstddef>
#include <iostream>
#include <limits>
#include <numeric>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace {

int failures = 0;

void check(bool passed, const std::string& name) {
    std::cout << (passed ? "pass  " : "FAIL  ") << name << "\n";
    failures += passed ? 0 : 1;
}

template <std::size_t Order>
std::vector<int> allKeys(const BTree<int, Order>& tree) {
    return tree.findRange(std::numeric_limits<int>::min(), std::numeric_limits<int>::max()).keys;
}

template <std::size_t Order>
bool matches(const BTree<int, Order>& tree, const std::set<int>& expected) {
    return tree.isValid() && tree.size() == expected.size() &&
           allKeys(tree) == std::vector<int>(expected.begin(), expected.end());
}

void testBasics() {
    BTree<int> tree;
    check(tree.isValid() && tree.size() == 0 && tree.levels() == 0 && !tree.contains(1) && !tree.remove(1), "starts empty");
    check(tree.insert(5) && tree.insert(3) && tree.contains(3) && !tree.contains(4), "adds and finds keys");
    check(!tree.insert(5) && tree.size() == 2, "ignores a key that is already there");
    check(tree.remove(5) && !tree.remove(5) && tree.remove(3) && tree.size() == 0 && tree.isValid(), "can be emptied");
    tree.insert(1);
    tree.clear();
    check(tree.size() == 0 && tree.insert(1) && tree.isValid(), "can be cleared and used again");
}

void testSplitting() {
    BTree<int, 5> tree;
    for (int key = 1; key <= 5; ++key) {
        tree.insert(key);
    }
    std::ostringstream out;
    tree.print(out);
    check(out.str() == "[3]\n[1 2] [4 5]\n", "splits a full root and keeps every key");

    for (int key = 6; key <= 100000; ++key) {
        tree.insert(key);
    }
    std::vector<int> expected(100000);
    std::iota(expected.begin(), expected.end(), 1);
    check(tree.isValid() && allKeys(tree) == expected, "keeps 100,000 keys added in order");
}

void testRange() {
    BTree<int> tree;
    for (int key = 0; key < 1000; key += 10) {
        tree.insert(key);
    }
    check(tree.findRange(20, 50).keys == std::vector<int>({20, 30, 40, 50}), "a range includes both ends");
    check(tree.findRange(21, 49).keys == std::vector<int>({30, 40}), "the ends don't have to be in the tree");
    check(tree.findRange(41, 49).keys.empty() && tree.findRange(50, 20).keys.empty() && tree.findRange(2000, 3000).keys.empty(),
          "a range can be empty");
    const auto one = tree.findRange(500, 500);
    check(one.keys == std::vector<int>({500}) && one.nodesRead <= tree.levels(), "a small range reads one path");

    bool passed = true;
    for (int low = -5; low < 1005 && passed; low += 3) {
        for (int high = low; high < 1005; high += 7) {
            std::vector<int> expected;
            for (int key = std::max(0, (low + 9) / 10 * 10); key <= std::min(high, 990); key += 10) {
                expected.push_back(key);
            }
            passed = passed && tree.findRange(low, high).keys == expected;
        }
    }
    check(passed, "finds the right keys for every range");
}

// Adds and removes random keys, comparing the tree with std::set after each change
template <std::size_t Order>
void testRandomChanges() {
    std::mt19937 random(42);
    BTree<int, Order> tree;
    std::set<int> expected;
    std::size_t mostLevels = 0;
    bool passed = true;
    for (int i = 0; i < 12000 && passed; ++i) {
        const int key = static_cast<int>(random() % 600);
        // Mostly adds, then mostly removes, so that the tree grows and shrinks
        if (random() % 10 < (i / 2000 % 2 == 0 ? 8u : 2u)) {
            passed = tree.insert(key) == expected.insert(key).second;
        } else {
            passed = tree.remove(key) == (expected.erase(key) == 1);
        }
        const int other = static_cast<int>(random() % 600);
        passed = passed && matches(tree, expected) && tree.contains(other) == (expected.count(other) == 1);
        mostLevels = std::max(mostLevels, tree.levels());
    }
    for (const int key : std::set<int>(expected)) {
        passed = passed && tree.remove(key);
        expected.erase(key);
        passed = passed && matches(tree, expected);
    }
    check(passed && mostLevels > 1, "agrees with std::set after every change, with up to " + std::to_string(Order) + " children");
}

// Every order of adding 7 keys, then removing them in a mixed order, in the smallest kind of tree
void testEveryOrder() {
    std::vector<int> order = {1, 2, 3, 4, 5, 6, 7};
    bool passed = true;
    do {
        BTree<int, 3> tree;
        std::set<int> expected;
        for (const int key : order) {
            tree.insert(key);
            expected.insert(key);
            passed = passed && matches(tree, expected);
        }
        for (int key = 1; key <= 7; ++key) {
            const int next = order[static_cast<std::size_t>(key * 3 % 7)];
            tree.remove(next);
            expected.erase(next);
            passed = passed && matches(tree, expected);
        }
    } while (passed && std::next_permutation(order.begin(), order.end()));
    check(passed, "agrees with std::set for every order of adding 7 keys");
}

void testText() {
    BTree<std::string, 3> tree;
    for (const char* word : {"pear", "apple", "fig", "lime", "kiwi", "plum"}) {
        tree.insert(word);
    }
    tree.remove("fig");
    check(tree.isValid() && tree.findRange("b", "m").keys == std::vector<std::string>({"kiwi", "lime"}), "works with text");
}

}  // namespace

int main() {
    testBasics();
    testSplitting();
    testRange();
    testRandomChanges<3>();
    testRandomChanges<4>();
    testRandomChanges<5>();
    testRandomChanges<6>();
    testRandomChanges<64>();
    testEveryOrder();
    testText();
    std::cout << (failures == 0 ? "\nAll tests passed\n" : "\nSome tests failed\n");
    return failures == 0 ? 0 : 1;
}
