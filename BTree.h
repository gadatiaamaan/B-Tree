#ifndef B_TREE_H
#define B_TREE_H

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <memory>
#include <ostream>
#include <utility>
#include <vector>

// A set of keys in a B-tree, where each node holds several keys and has up to
// Order children. Databases and file systems use this design, because a tree
// with many keys in each node needs very few levels.
//
// The rules that keep it balanced:
//   - Every leaf is on the same level.
//   - A node has at most Order - 1 keys.
//   - Every node except the root has at least half of that, rounded down.
//   - A node with n keys has n + 1 children, unless it's a leaf.
//
// Keys only need the < operator and must be copyable.
template <typename Key, std::size_t Order = 5>
class BTree {
    static_assert(Order >= 3, "A B-tree node needs room for at least 3 children");

public:
    BTree() = default;
    BTree(const BTree&) = delete;
    BTree& operator=(const BTree&) = delete;

    std::size_t size() const { return size_; }

    std::size_t levels() const {
        std::size_t count = 0;
        for (const Node* node = root_.get(); node != nullptr; node = firstChild(*node)) {
            ++count;
        }
        return count;
    }

    std::size_t nodes() const { return root_ ? countNodes(*root_) : 0; }

    void clear() {
        root_.reset();
        size_ = 0;
    }

    // Returns false if the key was already there
    bool insert(Key key) {
        if (!root_) {
            root_ = std::make_unique<Node>();
        }
        if (!insert(*root_, key)) {
            return false;
        }
        ++size_;
        if (root_->keys.size() > kMaxKeys) {
            // The only way to gain a level: the old root becomes the first child of a new one
            auto root = std::make_unique<Node>();
            root->children.push_back(std::move(root_));
            root_ = std::move(root);
            splitChild(*root_, 0);
        }
        return true;
    }

    // Returns false if the key wasn't there
    bool remove(Key key) {
        if (!root_ || !remove(*root_, key)) {
            return false;
        }
        --size_;
        if (root_->keys.empty()) {
            // The only way to lose a level: the root's last child takes its place
            std::unique_ptr<Node> child = root_->isLeaf() ? nullptr : std::move(root_->children[0]);
            root_ = std::move(child);
        }
        return true;
    }

    bool contains(const Key& key) const {
        const Node* node = root_.get();
        while (node != nullptr) {
            const std::size_t i = findPosition(*node, key);
            if (node->hasKeyAt(i, key)) {
                return true;
            }
            node = node->isLeaf() ? nullptr : node->children[i].get();
        }
        return false;
    }

    struct Range {
        std::vector<Key> keys;      // In order
        std::size_t nodesRead = 0;  // How much of the tree had to be looked at
    };

    // Every key from low to high, including both. Skips the parts of the tree
    // that can't hold any of them.
    Range findRange(const Key& low, const Key& high) const {
        Range range;
        if (root_ && !(high < low)) {
            collect(*root_, low, high, range);
        }
        return range;
    }

    // Writes one line for each level, with a pair of brackets for each node
    void print(std::ostream& out) const {
        std::vector<const Node*> level;
        if (root_) {
            level.push_back(root_.get());
        }
        while (!level.empty()) {
            std::vector<const Node*> next;
            for (std::size_t i = 0; i < level.size(); ++i) {
                out << (i == 0 ? "[" : " [");
                for (std::size_t j = 0; j < level[i]->keys.size(); ++j) {
                    out << (j == 0 ? "" : " ") << level[i]->keys[j];
                }
                out << "]";
                for (const auto& child : level[i]->children) {
                    next.push_back(child.get());
                }
            }
            out << "\n";
            level = std::move(next);
        }
    }

    // Whether the tree follows all of the rules above. Used by the tests.
    bool isValid() const {
        return root_ ? countValid(*root_, nullptr, nullptr, levels(), true) == size_ : size_ == 0;
    }

private:
    static constexpr std::size_t kMaxKeys = Order - 1;
    static constexpr std::size_t kMinKeys = kMaxKeys / 2;

    struct Node {
        std::vector<Key> keys;
        std::vector<std::unique_ptr<Node>> children;  // Child i holds the keys before key i

        bool isLeaf() const { return children.empty(); }
        bool hasKeyAt(std::size_t i, const Key& key) const { return i < keys.size() && !(key < keys[i]); }
    };

    static const Node* firstChild(const Node& node) { return node.isLeaf() ? nullptr : node.children[0].get(); }

    // The position of the first key that isn't smaller. This is where the key
    // is, or which child to look in.
    static std::size_t findPosition(const Node& node, const Key& key) {
        return static_cast<std::size_t>(std::lower_bound(node.keys.begin(), node.keys.end(), key) - node.keys.begin());
    }

    template <typename T>
    static T takeAt(std::vector<T>& values, std::size_t i) {
        T value = std::move(values[i]);
        values.erase(values.begin() + static_cast<std::ptrdiff_t>(i));
        return value;
    }

    template <typename T>
    static void putAt(std::vector<T>& values, std::size_t i, T value) {
        values.insert(values.begin() + static_cast<std::ptrdiff_t>(i), std::move(value));
    }

    static bool insert(Node& node, Key& key) {
        const std::size_t i = findPosition(node, key);
        if (node.hasKeyAt(i, key)) {
            return false;
        }
        if (node.isLeaf()) {
            putAt(node.keys, i, std::move(key));
            return true;
        }
        if (!insert(*node.children[i], key)) {
            return false;
        }
        if (node.children[i]->keys.size() > kMaxKeys) {
            splitChild(node, i);
        }
        return true;
    }

    // Splits a child that has one key too many. Its middle key moves up, and
    // the keys after it go to a new node on its right.
    static void splitChild(Node& parent, std::size_t i) {
        Node& left = *parent.children[i];
        auto right = std::make_unique<Node>();
        const std::size_t middle = left.keys.size() / 2;
        moveTail(left.keys, middle + 1, right->keys);
        if (!left.isLeaf()) {
            moveTail(left.children, middle + 1, right->children);
        }
        Key key = std::move(left.keys.back());
        left.keys.pop_back();
        putAt(parent.keys, i, std::move(key));
        putAt(parent.children, i + 1, std::move(right));
    }

    template <typename T>
    static void moveTail(std::vector<T>& from, std::size_t start, std::vector<T>& to) {
        const auto first = from.begin() + static_cast<std::ptrdiff_t>(start);
        to.insert(to.end(), std::make_move_iterator(first), std::make_move_iterator(from.end()));
        from.erase(first, from.end());
    }

    static bool remove(Node& node, const Key& key) {
        const std::size_t i = findPosition(node, key);
        const bool found = node.hasKeyAt(i, key);
        if (node.isLeaf()) {
            if (found) {
                takeAt(node.keys, i);
            }
            return found;
        }
        if (found) {
            // Replace it with the next smaller key, which is always in a leaf
            node.keys[i] = takeLargest(*node.children[i]);
        } else if (!remove(*node.children[i], key)) {
            return false;
        }
        refillChild(node, i);
        return true;
    }

    static Key takeLargest(Node& node) {
        if (node.isLeaf()) {
            return takeAt(node.keys, node.keys.size() - 1);
        }
        Key key = takeLargest(*node.children.back());
        refillChild(node, node.children.size() - 1);
        return key;
    }

    // If a child has too few keys after a removal, borrows one from a sibling.
    // If neither sibling can spare one, joins two children together.
    static void refillChild(Node& parent, std::size_t i) {
        Node& child = *parent.children[i];
        if (child.keys.size() >= kMinKeys) {
            return;
        }
        if (i > 0 && parent.children[i - 1]->keys.size() > kMinKeys) {
            // The keys move around through the parent, which keeps them in order
            Node& left = *parent.children[i - 1];
            putAt(child.keys, 0, std::exchange(parent.keys[i - 1], takeAt(left.keys, left.keys.size() - 1)));
            if (!left.isLeaf()) {
                putAt(child.children, 0, takeAt(left.children, left.children.size() - 1));
            }
        } else if (i + 1 < parent.children.size() && parent.children[i + 1]->keys.size() > kMinKeys) {
            Node& right = *parent.children[i + 1];
            child.keys.push_back(std::exchange(parent.keys[i], takeAt(right.keys, 0)));
            if (!right.isLeaf()) {
                child.children.push_back(takeAt(right.children, 0));
            }
        } else {
            joinChildren(parent, i > 0 ? i - 1 : i);
        }
    }

    // Joins child i, the key after it, and the next child into one node
    static void joinChildren(Node& parent, std::size_t i) {
        Node& left = *parent.children[i];
        const std::unique_ptr<Node> right = takeAt(parent.children, i + 1);
        left.keys.push_back(takeAt(parent.keys, i));
        moveTail(right->keys, 0, left.keys);
        moveTail(right->children, 0, left.children);
    }

    static void collect(const Node& node, const Key& low, const Key& high, Range& range) {
        ++range.nodesRead;
        std::size_t i = findPosition(node, low);
        while (true) {
            // Child i only holds keys before key i, so if key i is equal to low there's nothing in it to find
            const bool startsAtLow = node.hasKeyAt(i, low);
            if (!node.isLeaf() && !startsAtLow) {
                collect(*node.children[i], low, high, range);
            }
            if (i == node.keys.size() || high < node.keys[i]) {
                return;
            }
            range.keys.push_back(node.keys[i]);
            ++i;
        }
    }

    static std::size_t countNodes(const Node& node) {
        std::size_t count = 1;
        for (const auto& child : node.children) {
            count += countNodes(*child);
        }
        return count;
    }

    // The number of keys in this part of the tree, or kInvalid if it breaks a
    // rule. All of its keys must be between the two limits, where there are any.
    static constexpr std::size_t kInvalid = static_cast<std::size_t>(-1);

    static std::size_t countValid(const Node& node, const Key* above, const Key* below, std::size_t levels, bool isRoot) {
        const std::size_t keys = node.keys.size();
        if (keys > kMaxKeys || keys < (isRoot ? 1 : kMinKeys) || node.isLeaf() != (levels == 1) ||
            (!node.isLeaf() && node.children.size() != keys + 1)) {
            return kInvalid;
        }
        for (std::size_t i = 0; i < keys; ++i) {
            const Key* const previous = i == 0 ? above : &node.keys[i - 1];
            if ((previous != nullptr && !(*previous < node.keys[i])) || (below != nullptr && !(node.keys[i] < *below))) {
                return kInvalid;
            }
        }
        std::size_t total = keys;
        for (std::size_t i = 0; i < node.children.size(); ++i) {
            const std::size_t count = countValid(*node.children[i], i == 0 ? above : &node.keys[i - 1],
                                                 i == keys ? below : &node.keys[i], levels - 1, false);
            if (count == kInvalid) {
                return kInvalid;
            }
            total += count;
        }
        return total;
    }

    std::unique_ptr<Node> root_;
    std::size_t size_ = 0;
};

#endif
