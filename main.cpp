#include "BTree.h"

#include <charconv>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <system_error>
#include <vector>

namespace {

using Tree = BTree<long long, 5>;

constexpr long long kMaxRandom = 1000000;
constexpr std::size_t kMaxShown = 200;  // Larger trees and results are summarized

void showHelp() {
    std::cout << "  add 5 3 8       add keys\n"
              << "  remove 5        remove keys\n"
              << "  find 5          check whether a key is in the tree\n"
              << "  range 10 20     list the keys from 10 to 20\n"
              << "  random 1000     start again with 1000 random keys from 0 to 3000\n"
              << "  show            draw the tree\n"
              << "  clear           remove everything\n"
              << "  help            show this list\n"
              << "  quit            stop\n";
}

void showSummary(const Tree& tree) {
    std::cout << "Keys: " << tree.size() << ", nodes: " << tree.nodes() << ", levels: " << tree.levels() << "\n";
}

void show(const Tree& tree) {
    if (tree.size() == 0) {
        std::cout << "The tree is empty.\n";
        return;
    }
    if (tree.size() <= kMaxShown) {
        tree.print(std::cout);
    }
    showSummary(tree);
}

// Reads the rest of the line as whole numbers. Explains the problem and returns
// nothing if any of them isn't one, or if there aren't as many as expected.
// Expecting 0 accepts any number of them.
std::vector<long long> readNumbers(std::istringstream& words, std::size_t expected, const std::string& example) {
    std::vector<long long> numbers;
    std::string word;
    while (words >> word) {
        long long number = 0;
        const char* const end = word.data() + word.size();
        const auto [stop, error] = std::from_chars(word.data(), end, number);
        if (error == std::errc::result_out_of_range) {
            std::cout << word << " is too large.\n";
            return {};
        }
        if (error != std::errc() || stop != end) {
            std::cout << word << " isn't a whole number.\n";
            return {};
        }
        numbers.push_back(number);
    }
    if (numbers.empty() || (expected != 0 && numbers.size() != expected)) {
        std::cout << "Please enter it like this: " << example << "\n";
        return {};
    }
    return numbers;
}

void showRange(const Tree& tree, long long low, long long high) {
    if (high < low) {
        std::swap(low, high);
    }
    const Tree::Range range = tree.findRange(low, high);
    for (std::size_t i = 0; i < range.keys.size() && i < kMaxShown; ++i) {
        std::cout << (i == 0 ? "" : " ") << range.keys[i];
    }
    if (range.keys.size() > kMaxShown) {
        std::cout << " ...";
    }
    std::cout << (range.keys.empty() ? "" : "\n") << "Found " << range.keys.size() << " from " << low << " to " << high
              << ", reading " << range.nodesRead << " of " << tree.nodes() << " nodes\n";
}

void fillRandomly(Tree& tree, long long count, std::mt19937_64& random) {
    if (count < 1 || count > kMaxRandom) {
        std::cout << "Please choose from 1 to " << kMaxRandom << " keys.\n";
        return;
    }
    tree.clear();
    std::uniform_int_distribution<long long> key(0, 3 * count);
    while (tree.size() < static_cast<std::size_t>(count)) {
        tree.insert(key(random));  // Has no effect if the key is already there
    }
    showSummary(tree);
}

}  // namespace

int main() {
    std::cout << "B-tree with up to 4 keys in each node\n";
    showHelp();

    Tree tree;
    std::mt19937_64 random(std::random_device{}());
    std::string line;
    while (std::cout << "\n> " << std::flush && std::getline(std::cin, line)) {
        std::istringstream words(line);
        std::string command;
        words >> command;

        if (command == "quit") {
            return 0;
        } else if (command == "add") {
            for (const long long key : readNumbers(words, 0, "add 5 3 8")) {
                std::cout << (tree.insert(key) ? "Added " : "Already there: ") << key << "\n";
            }
        } else if (command == "remove") {
            for (const long long key : readNumbers(words, 0, "remove 5")) {
                std::cout << (tree.remove(key) ? "Removed " : "Not in the tree: ") << key << "\n";
            }
        } else if (command == "find") {
            for (const long long key : readNumbers(words, 0, "find 5")) {
                std::cout << (tree.contains(key) ? "In the tree: " : "Not in the tree: ") << key << "\n";
            }
        } else if (command == "range") {
            const std::vector<long long> limits = readNumbers(words, 2, "range 10 20");
            if (!limits.empty()) {
                showRange(tree, limits[0], limits[1]);
            }
        } else if (command == "random") {
            const std::vector<long long> count = readNumbers(words, 1, "random 1000");
            if (!count.empty()) {
                fillRandomly(tree, count[0], random);
            }
        } else if (command == "show") {
            show(tree);
        } else if (command == "clear") {
            tree.clear();
            std::cout << "The tree is empty.\n";
        } else if (command == "help") {
            showHelp();
        } else if (!command.empty()) {
            std::cout << "Unknown command: " << command << ". Enter help to see the list.\n";
        }
    }
    std::cout << "\n";
    return 0;
}
