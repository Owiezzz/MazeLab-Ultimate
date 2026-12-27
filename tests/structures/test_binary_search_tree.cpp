#include "check.hpp"
#include "structures/binary_search_tree.hpp"

using namespace mazelab;

int main() {
    BinarySearchTree<int, int> tree;
    CHECK(!tree.find(1) && !tree.erase(1));
    for (int key : {5, 3, 10, 1, 7, 8, 12}) CHECK(tree.insert(key, key));
    CHECK(!tree.insert(5, 42) && *tree.find(5) == 5);
    CHECK(tree.erase(5) && !tree.find(5));
    CHECK(tree.erase(3) && tree.erase(1));
    CHECK(tree.size() == 4);
    for (int key : {7, 8, 10, 12}) CHECK(*tree.find(key) == key);
    tree.clear();
    for (int i = 0; i < 2000; ++i) CHECK(tree.insert(i, i));
    CHECK(*tree.find(1999) == 1999);
    tree.clear();
    CHECK(tree.empty());
}
