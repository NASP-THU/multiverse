#include "double_binary_tree_topology.hpp"

using namespace madEscape;

// Creates empty topology that will be initialized later via init()
DoubleBinaryTreeTopology::DoubleBinaryTreeTopology() {}

void DoubleBinaryTreeTopology::init(int total_tree_nodes, int start, int stride) {
    DBMIN.init(BinaryTree::TreeType::RootMin, total_tree_nodes, start, stride);
    DBMAX.init(BinaryTree::TreeType::RootMax, total_tree_nodes, start, stride);
}

BinaryTree& DoubleBinaryTreeTopology::getSelectedTree(int tree_id) {
    return tree_id == 0 ? DBMIN : DBMAX;
}
