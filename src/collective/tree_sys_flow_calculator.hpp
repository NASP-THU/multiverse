
#ifndef __TREE_SYS_FLOW_CALCULATOR_HH__
#define __TREE_SYS_FLOW_CALCULATOR_HH__

#include "double_binary_tree_topology.hpp"
#include "../types/llm_sys_types.hpp"
#include <stdint.h>

namespace madEscape {

class TreeSysFlowCalculator {
    private:
        DoubleBinaryTreeTopology& topology;
        BinaryTree& getTreeForTreeId(int tree_id);
        int generateSysFlowsForTree(int filter_rank, int tree_id, uint64_t comm_size, madEscape::TreeSysFlow* sysflows_out);

    public:
        TreeSysFlowCalculator(DoubleBinaryTreeTopology& topo);
        int computeSelectedTreeSysFlows(int node_id, uint64_t comm_size, int64_t comm_flow_id, madEscape::TreeSysFlow* sysflows_out);
};

}

#endif
