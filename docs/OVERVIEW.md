# B-Tree at a Glance

**The data structure that databases use to find one record among millions in a few steps. Written from scratch in C++17, with a program to see it work.**

---

## In plain terms

Think of finding a word in a dictionary with the help of the guide words at the top of each page. You skip hundreds of pages at a time, and only read the one you need.

A B-tree stores data in a similar way. Each node holds several keys in order, and they show which node to go to next. Even with a million entries, it takes only a few steps to reach the right one.

The program lets you:

- **Add, remove, and find** numbers, and draw the tree to see how it rearranges itself.
- **Search a range,** such as everything from 100 to 200, and see how little of the tree it had to read.
- **Try it at scale** with up to a million random numbers.

## For engineers

A templated **B-tree** in a single **C++17** header, where the number of children in each node can be chosen at compile time.

- **Complete:** insertion with node splitting, and deletion with borrowing and joining.
- **Range queries that skip:** only nodes that can hold a match are read, and the count is reported.
- **Checks itself:** one function verifies every rule of a B-tree, and the tests call it after each change.
- **Automatic memory management:** nodes are held by `std::unique_ptr`.
- **Tested against the standard library:** compared with `std::set` after each of 12,000 random changes, for five different node sizes.

---

## A two-minute tour

Start it with `make run`, then try these in order:

| Enter | What it shows |
|---|---|
| `add 1 2 3 4` then `show` | One full node |
| `add 5` then `show` | The node splits, and its middle key moves up |
| `remove 5 4` then `show` | Two nodes join, and the tree loses a level |
| `random 100000` | 100,000 random keys, and how many nodes and levels they need |
| `range 5000 5100` | A range search that reads a tiny part of the tree |

---

## Questions and answers

**Why do databases use B-trees?**
Reading from a disk is slow, and it returns a whole block of data at once. A B-tree makes each node about the size of a block, so every read narrows the search as much as possible. In my test with a million keys, nodes with up to 256 children needed 3 levels, and nodes with up to 5 needed 11.

**How does it stay balanced?**
It grows from the top. When a node is too full it splits, which can make its parent too full, and so on up to the root. Only a split of the root adds a level, so every leaf is always on the same level.

**What was the hardest part?**
Removing keys. A key that isn't in a leaf has to be replaced by its neighbor in order. A node left with too few keys then has to borrow from a sibling or join with it, and that can affect every level above.

**Why rebuild it?**
The first version lost nearly all of its data. Whenever the root split, the new root was never connected to the old one: after adding 5,000 keys, the tree held 2. The range search hid this, because it looked through the original list instead of the tree. That's why the tests now check the whole tree after every change.

**What are its limits?**
It keeps its nodes in memory, not on disk. Each key is stored once, with no value attached, and it isn't safe to change from several threads at once.

**What's next?**
Saving nodes to disk, which would turn it into a simple database index.

---

## Key facts

| | |
|---|---|
| **Stack** | C++17 and Make, with no other dependencies |
| **Data structure** | B-tree with a configurable number of children, 5 by default |
| **Operations** | Add, remove, find, and range search |
| **Tests** | 19 checks, including comparisons with `std::set`: `make test` |
| **Setup** | One command: `make run` |

## Links

- **Source code:** [github.com/gadatiaamaan/B-Tree](https://github.com/gadatiaamaan/B-Tree)
- **Run it, and use the tree in your own code:** [README.md](../README.md)
