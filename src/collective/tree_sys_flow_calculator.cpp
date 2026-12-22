
#include "tree_sys_flow_calculator.hpp"

using namespace madEscape;

TreeSysFlowCalculator::TreeSysFlowCalculator(DoubleBinaryTreeTopology& topo) : topology(topo) {}

BinaryTree& TreeSysFlowCalculator::getTreeForTreeId(int tree_id) {
    if (tree_id == 0) {
        return topology.DBMIN;
    } else {
        return topology.DBMAX;
    }
}

// Generate TreeSysFlow for a single tree
int TreeSysFlowCalculator::generateSysFlowsForTree(int node_id, int tree_id, uint64_t comm_size, madEscape::TreeSysFlow* sysflows_out) {
    BinaryTree& tree = getTreeForTreeId(tree_id);
    int sysflow_count = 0;
    
    int self_id = tree.get_self_id(node_id);
    int parent_id = tree.get_parent_id(node_id);
    int left_child_id = tree.get_left_child_id(node_id);
    int right_child_id = tree.get_right_child_id(node_id);
    
    if (parent_id != -1) {
        {
            sysflows_out[sysflow_count].comm_size = comm_size;
            sysflows_out[sysflow_count].comm_src = (uint64_t)self_id;
            sysflows_out[sysflow_count].comm_dst = (uint64_t)parent_id;
            sysflows_out[sysflow_count].phase = madEscape::PHASE_REDUCE;
            sysflows_out[sysflow_count].type = TreeSysFlowType::Send;
            sysflow_count++;
        }
        {
            sysflows_out[sysflow_count].comm_size = comm_size;
            sysflows_out[sysflow_count].comm_src = (uint64_t)parent_id;
            sysflows_out[sysflow_count].comm_dst = (uint64_t)self_id;
            sysflows_out[sysflow_count].phase = madEscape::PHASE_BROADCAST;
            sysflows_out[sysflow_count].type = TreeSysFlowType::Receive;
            sysflow_count++;
        }
        
    }

    if (left_child_id != -1) {
        {
            sysflows_out[sysflow_count].comm_size = comm_size;
            sysflows_out[sysflow_count].comm_src = (uint64_t)self_id;
            sysflows_out[sysflow_count].comm_dst = (uint64_t)left_child_id;
            sysflows_out[sysflow_count].phase = madEscape::PHASE_BROADCAST;
            sysflows_out[sysflow_count].type = TreeSysFlowType::Send;
            sysflow_count++;
        }
        {
            sysflows_out[sysflow_count].comm_size = comm_size;
            sysflows_out[sysflow_count].comm_src = (uint64_t)left_child_id;
            sysflows_out[sysflow_count].comm_dst = (uint64_t)self_id;
            sysflows_out[sysflow_count].phase = madEscape::PHASE_REDUCE;
            sysflows_out[sysflow_count].type = TreeSysFlowType::Receive;
            sysflow_count++;
        }
        
    }
    
    if (right_child_id != -1) {
        {
            sysflows_out[sysflow_count].comm_size = comm_size;
            sysflows_out[sysflow_count].comm_src = (uint64_t)self_id;
            sysflows_out[sysflow_count].comm_dst = (uint64_t)right_child_id;
            sysflows_out[sysflow_count].phase = madEscape::PHASE_BROADCAST;
            sysflows_out[sysflow_count].type = TreeSysFlowType::Send;
            sysflow_count++;
        }
        {
            sysflows_out[sysflow_count].comm_size = comm_size;
            sysflows_out[sysflow_count].comm_src = (uint64_t)right_child_id;
            sysflows_out[sysflow_count].comm_dst = (uint64_t)self_id;
            sysflows_out[sysflow_count].phase = madEscape::PHASE_REDUCE;
            sysflows_out[sysflow_count].type = TreeSysFlowType::Receive;
            sysflow_count++;
        }
    }
    return sysflow_count;
}

int TreeSysFlowCalculator::computeSelectedTreeSysFlows(int node_id, uint64_t comm_size, int64_t comm_flow_id, madEscape::TreeSysFlow* sysflows_out) {
    int tree_id = (comm_flow_id % 2 == 0) ? 1 : 0;  // Align with Astra-Sim: even → DBMAX(1), odd → DBMIN(0)
    BinaryTree& selected_tree = topology.getSelectedTree(tree_id);
    return generateSysFlowsForTree(node_id, tree_id, comm_size, sysflows_out);
}

