# B-Tree

[![CI](https://github.com/gadatiaamaan/B-Tree/actions/workflows/ci.yml/badge.svg)](https://github.com/gadatiaamaan/B-Tree/actions/workflows/ci.yml)

A B-tree in C++17, the data structure behind many databases and file systems, with a small program to explore it. It supports adding, removing, finding, and range searches, and has no dependencies.

**The short version:** the [Overview](docs/OVERVIEW.md) covers what it does and how it's built, in two minutes.

```
> add 10 20 30 40 50 60 70 80 90 100 110 120
> show
[30 60 90]
[10 20] [40 50] [70 80] [100 110 120]
Keys: 12, nodes: 5, levels: 2

> range 35 75
40 50 60 70
Found 4 from 35 to 75, reading 3 of 5 nodes
```

Each line of the drawing is a level of the tree, and each pair of brackets is a node.

## Run it

You need `make` and a C++17 compiler.

```sh
make run        # build and start the program
make test       # run the tests
make sanitize   # run the tests with memory and undefined behavior checks
make leakcheck  # run the tests under Valgrind (Linux)
```

Enter `random 5000` to fill the tree with random keys, or `help` to see every command.

## Use the tree

`BTree.h` is all you need. Choose how many children a node can have, which is 5 by default.

```cpp
#include "BTree.h"

BTree<int, 64> tree;

tree.insert(20);
tree.insert(10);
tree.contains(10);            // true
tree.findRange(5, 15).keys;   // {10}
tree.remove(20);
```

## Why not a binary tree?

Databases keep their trees on disk, where each step down means a slow read. A B-tree puts many keys in each node, so there are fewer steps. I measured this with a million random keys:

| Children in a node | Levels | Nodes read to find 354 keys in a range |
| --- | --- | --- |
| Up to 5 | 11 | 142 |
| Up to 256 | 3 | 5 |

This version keeps its nodes in memory. The structure is the same.

## Design

- **Adding:** a key goes into a leaf. If the node gets too full, it splits in two and its middle key moves up. Only a split of the root adds a level, so every leaf stays on the same level.
- **Removing:** a node that gets too empty borrows a key from a neighbor, or joins with it if neither neighbor can spare one.
- **Range search:** skips every part of the tree that can't contain a match.
- **Memory:** nodes are owned by `std::unique_ptr`, so they're deleted automatically.

## Files

| File | Contents |
| --- | --- |
| `BTree.h` | The tree |
| `main.cpp` | The program for exploring it |
| `tests/test_b_tree.cpp` | The tests |
