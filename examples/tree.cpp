#include "algomotion.hpp"
#include <iostream>

int main() {
    am::BinaryTree tree = AM_STEP(am::BinaryTree("Tree"));
    auto root = AM_STEP(tree.add_node(40));
    auto left = AM_STEP(tree.add_node(20));
    auto right = AM_STEP(tree.add_node(60));
    auto leaf = AM_STEP(tree.add_node(10));
    AM_STEP(tree.link(root, "left", left));
    AM_STEP(tree.link(root, "right", right));
    AM_STEP(tree.link(left, "left", leaf));
    for (const auto& node : {leaf, left, root, right}) AM_STEP(tree.visit(node));
    AM_STEP(tree.set(right, 70));
    AM_STEP(tree.unlink(root, "left"));
    AM_STEP(tree.link(right, "left", left));
    AM_STEP(tree.delete_subtree(left));
    std::cout << "Moved and deleted a subtree\n";
}
