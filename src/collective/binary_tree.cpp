#include "binary_tree.hpp"
#include <cassert>

using namespace madEscape;

/* Btree which alternates leaves and nodes.


 Source code from NCCL official website https://github.com/NVIDIA/nccl/blob/v2.19/src/graph/trees.cc

 * Assumes root is 0, which conveniently builds a tree on powers of two,
 * (because we have pow2-1 ranks) which lets us manipulate bits.
 * Find first non-zero bit, then :
 * Find the parent :
 *   xx01[0] -> xx10[0] (1,5,9 below) or xx00[0] if xx10[0] is out of bounds (13 below)
 *   xx11[0] -> xx10[0] (3,7,11 below)
 * Find the children :
 *   xx10[0] -> xx01[0] (2,4,6,8,10,12) or -1 (1,3,5,7,9,11,13)
 *   xx10[0] -> xx11[0] (2,4,6,8,10) or xx101[0] (12) or xx1001[0] ... or -1 (1,3,5,7,9,11,13)
 *
 * Illustration :
 * 0---------------8
 *          ______/ \______
 *         4               12
 *       /   \            /  \
 *     2       6       10     \
 *    / \     / \     /  \     \
 *   1   3   5   7   9   11    13
 */
void  getBtree(int nranks, int rank, int* u, int* d0, int* d1, int* parentChildType) {
  int up, down0, down1;
  int bit;
  for (bit=1; bit<nranks; bit<<=1) {
    if (bit & rank) break;
  }

  if (rank == 0) {
    *u = -1;
    *d0 = -1;
    // Child rank is > 0 so it has to be our child 1, not 0.
    *d1 = nranks > 1 ? bit >> 1 : -1;
    return ;
  }

  up = (rank ^ bit) | (bit << 1);
  // if smaller than the parent, we are his first child, otherwise we're his second
  if (up >= nranks) up = (rank ^ bit);
  *parentChildType = (rank < up) ? 0 : 1;
  *u = up;

  int lowbit = bit >> 1;
  // down0 is always within bounds
  down0 = lowbit == 0 ? -1 : rank-lowbit;

  down1 = lowbit == 0 ? -1 : rank+lowbit;
  // Make sure down1 is within bounds
  while (down1 >= nranks) {
    down1 = lowbit == 0 ? -1 : rank+lowbit;
    lowbit >>= 1;
  }
  *d0 = down0; *d1 = down1;

}


BinaryTree::BinaryTree() 
    : tree_type(TreeType::RootMin), 
      total_tree_nodes(0),
      start(0),
      stride(1) {
}

void BinaryTree::init(TreeType type, int num_nodes, int start_id, int stride_val) {
    // Validate parameters
    assert(stride_val > 0 && "stride must be positive");
    assert(num_nodes > 0 && "total_tree_nodes must be positive");
    assert(start_id >= 0 && "start must be non-negative");
    
    this->total_tree_nodes = num_nodes;
    this->tree_type = type;
    this->start = start_id;
    this->stride = stride_val;
}

BinaryTree::NodeRelations BinaryTree::compute_node_relations(int node_id) const {
    NodeRelations relations;
    
    // Validate node_id is within the tree's ID space
    if (node_id < start || (node_id - start) % stride != 0) {
        relations.parent = -1;
        relations.left_child = -1;
        relations.right_child = -1;
        return relations;
    }
    
    // Convert node_id to rank for computation
    int nranks = total_tree_nodes;
    int rank = (node_id - start) / stride;

    if (rank < 0 || rank >= total_tree_nodes) {
        relations.parent = -1;
        relations.left_child = -1;
        relations.right_child = -1;
        return relations;
    }
    int parent, child0, child1, parentChildType;
    if(tree_type == TreeType::RootMin) {
        // First tree ... use a btree
        getBtree(nranks, rank, &parent, &child0, &child1, &parentChildType);
    } else {
        // Second tree ... mirror or shift
        if (nranks % 2 == 1) {
            // shift
            int shiftrank = (rank-1+nranks) % nranks;
            int u, d0, d1;
            getBtree(nranks, shiftrank, &u, &d0, &d1, &parentChildType);
            parent = u == -1 ? -1 : (u+1) % nranks;
            child0 = d0 == -1 ? -1 : (d0+1) % nranks;
            child1 = d1 == -1 ? -1 : (d1+1) % nranks;
        } else {
            // mirror
            int u, d0, d1;
            getBtree(nranks, nranks-1-rank, &u, &d0, &d1, &parentChildType);
            parent = u == -1 ? -1 : nranks-1-u;
            child0 = d0 == -1 ? -1 : nranks-1-d0;
            child1 = d1 == -1 ? -1 : nranks-1-d1;
        }
    }

    // Convert logical IDs back to global IDs
    relations.parent = (parent == -1) ? -1 : logical_to_global(parent);
    relations.left_child = (child0 == -1) ? -1 : logical_to_global(child0);
    relations.right_child = (child1 == -1) ? -1 : logical_to_global(child1);
    
    return relations;
}

int BinaryTree::get_parent_id(int id) {
    NodeRelations relations = compute_node_relations(id);
    return relations.parent;
}

int BinaryTree::get_right_child_id(int id) {
    NodeRelations relations = compute_node_relations(id);
    return relations.right_child;
}

int BinaryTree::get_left_child_id(int id) {
    NodeRelations relations = compute_node_relations(id);
    return relations.left_child;
}

int BinaryTree::get_self_id(int id) {
    if (id < start || (id - start) % stride != 0) {
        return -1;  // id is not in tree's physical space
    }
    int logical_id = (id - start) / stride;
    if (logical_id < 0 || logical_id >= total_tree_nodes) {
        return -1;  // Out of bounds
    }
    return start + logical_id * stride;
}

BinaryTree::Type BinaryTree::get_node_type(int id) {
    // Validate that id is within the tree's global ID space
    if (id < start || (id - start) % stride != 0) {
        return Type::Leaf;  // Error case
    }
    
    int logical_id = (id - start) / stride;
    if (logical_id < 0 || logical_id >= total_tree_nodes) {
        return Type::Leaf;  // Error case
    }
    
    NodeRelations relations = compute_node_relations(id);
    
    if (relations.parent == -1) {
        return Type::Root;
    } else if (relations.left_child == -1 && relations.right_child == -1) {
        return Type::Leaf;
    } else {
        return Type::Intermediate;
    }
}

// Convert logical_id to global_id for external use
int BinaryTree::logical_to_global(int logical_id) const {
    assert(logical_id >= 0 && logical_id < total_tree_nodes && "logical_id out of bounds");
    
    return start + logical_id * stride;
}

