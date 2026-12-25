// Random inserts and deletes on the red-black tree and the search tree, with
// the rules of both checked after every one.
#include "data_structures/binary_search_tree.hpp"
#include "data_structures/red_black_tree.hpp"
#include <cstdlib>
#include <iostream>
#include <memory>
#include <random>
#include <set>
#include <string>

using RedBlackNode = std::shared_ptr<dsav::RBTreeNode<int>>;
using PlainNode = std::shared_ptr<dsav::TreeNode<int>>;

constexpr int VALUES = 100;
constexpr int ROUNDS = 40;
constexpr int STEPS = 500;

static std::set<int> members;   // what both trees should be holding
static size_t met = 0;          // nodes the walk under way has met
static std::string doing;

static void check(bool holds, const std::string& rule) {
    if (holds) return;
    std::cout << doing << ": " << rule << "\n";
    std::exit(1);
}

static bool isRed(const RedBlackNode& node) {
    return node && node->color == dsav::RBColor::RED;
}

// Returns how many black nodes every path from here down goes through
static int walk(const RedBlackNode& node, const RedBlackNode& parent, int low, int high) {
    if (!node) return 1;
    met++;
    check(node->data > low && node->data < high, "red-black tree out of order");
    check(members.count(node->data), "red-black tree holds a deleted value");
    check(node->parent.lock() == parent, "a node points at the wrong parent");
    check(!isRed(node) || (!isRed(node->left) && !isRed(node->right)), "a red node has a red child");

    int left = walk(node->left, node, low, node->data);
    int right = walk(node->right, node, node->data, high);
    check(left == right, "two paths pass different numbers of black nodes");
    return left + !isRed(node);
}

static void walk(const PlainNode& node, int low, int high) {
    if (!node) return;
    met++;
    check(node->data > low && node->data < high, "search tree out of order");
    check(members.count(node->data), "search tree holds a deleted value");
    walk(node->left, low, node->data);
    walk(node->right, node->data, high);
}

int main() {
    std::mt19937 random(7);
    long steps = 0;

    for (int round = 0; round < ROUNDS; ++round) {
        dsav::RedBlackTree<int> balanced;
        dsav::BinarySearchTree<int> plain;
        members.clear();
        int range = 5 + random() % (VALUES - 5);
        int inserts = 30 + random() % 45;   // out of 100

        for (int i = 0; i < STEPS; ++i, ++steps) {
            int value = random() % range;
            bool present = members.count(value);
            if (static_cast<int>(random() % 100) < inserts) {
                doing = "insert " + std::to_string(value);
                check(balanced.insert(value) != present, "red-black tree took a repeat");
                check(plain.insert(value) != present, "search tree took a repeat");
                members.insert(value);
            } else {
                doing = "delete " + std::to_string(value);
                check(balanced.remove(value) == present, "red-black tree deleted the wrong thing");
                check(plain.remove(value) == present, "search tree deleted the wrong thing");
                members.erase(value);
            }

            met = 0;
            check(!isRed(balanced.root()), "the root is red");
            walk(balanced.root(), nullptr, -1, VALUES);
            check(met == members.size() && balanced.size() == met, "red-black tree lost count");

            met = 0;
            walk(plain.root(), -1, VALUES);
            check(met == members.size() && plain.size() == met, "search tree lost count");
        }

        doing = "clear";
        std::weak_ptr<dsav::RBTreeNode<int>> root = balanced.root();
        balanced.clear();
        check(root.expired(), "the tree's nodes are still in memory");
    }

    std::cout << steps << " random inserts and deletes, and both trees kept their rules after every one\n";
    return 0;
}
