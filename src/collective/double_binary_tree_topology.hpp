#ifndef __DOUBLE_BINARY_TREE_TOPOLOGY_HH__
#define __DOUBLE_BINARY_TREE_TOPOLOGY_HH__

#include "binary_tree.hpp"

namespace madEscape {
  class DoubleBinaryTreeTopology {
  public:
    // Default constructor - creates empty topology
    DoubleBinaryTreeTopology();
    
    // Initialize topology (MUST be called after default construction)
    void init(int total_tree_nodes, int start = 0, int stride = 1);
    
    BinaryTree& getSelectedTree(int tree_id);
    BinaryTree DBMIN;
    BinaryTree DBMAX;
};

}

#endif
