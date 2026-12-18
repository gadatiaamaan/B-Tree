CXX ?= g++
CXXFLAGS ?= -O2
override CXXFLAGS += -std=c++17 -Wall -Wextra -Wpedantic -Wshadow -Wconversion

.PHONY: all run test sanitize leakcheck clean

all: btree

btree: main.cpp BTree.h
	$(CXX) $(CXXFLAGS) main.cpp -o $@

test_b_tree: tests/test_b_tree.cpp BTree.h
	$(CXX) $(CXXFLAGS) tests/test_b_tree.cpp -o $@

run: btree
	./btree

test: test_b_tree
	./test_b_tree

# Runs the tests with checks for memory errors and undefined behavior
sanitize:
	$(CXX) $(CXXFLAGS) -g -fsanitize=address,undefined -fno-sanitize-recover=all tests/test_b_tree.cpp -o test_sanitize
	./test_sanitize

# Needs Valgrind, which is available on Linux
leakcheck: test_b_tree
	valgrind --leak-check=full --error-exitcode=1 ./test_b_tree

clean:
	rm -f btree test_b_tree test_sanitize
