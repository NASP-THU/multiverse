#pragma once

#include "../sim.hpp"
#include "../types.hpp"
#include "../collective/topo_logic.hpp"

namespace madEscape::llm_system
{
    // Import madrona types into current namespace
    using madrona::ECSRegistry;

    // Communication flow management functions
    bool setNextExecFlows(Engine &ctx, TaskFlows &taskFlows, NpuID &npu_id);
    void sys_checkFlow(Engine &ctx, NpuID &npu_id, NodeID &node_id, TaskFlows &taskFlows);
    void sys_checkRecvFlow(Engine &ctx, NpuID &npu_id, NodeID &node_id, RecvNodeFlag &recvNodeFlag);

    // Ring communication helper functions
    int get_ring_comm_count_per_phase(CollectiveCommType comm_type,
                                      CommImplementationType comm_implementation_type,
                                      int nodes_in_ring);

    void get_ring_comm_size_per_flow(CollectiveCommType comm_type,
                                     CommImplementationType comm_implementation_type,
                                     uint64_t data_size, int nodes_in_ring,
                                     uint64_t &msg_size, uint64_t &final_data_size);

    Direction get_comm_Ring_Direction();

    // DBT communication helper functions
    enum TreeSysFlowFinishType {
        SendFinish,
        ReceiveFinish
    };
    inline const char* flowFinishTypeToString(TreeSysFlowFinishType type) {
        switch (type) {
            case SendFinish: return "SendFinish";
            case ReceiveFinish: return "ReceiveFinish";
            default: return "Unknown";
        }
    }
    
    Entity createTreeAlgorithmEntity(Engine &ctx, NpuID &npu_id, NodeID &node_id, const TreeSysFlow &flow);
    void sys_checkFlowForTreeChunkEnd(Engine &ctx, NpuID &npu_id, NodeID &node_id, TreeTaskFlows &treeTaskFlows);
    void sys_checkFlowForTreeDriveNode(Engine &ctx, NpuID &npu_id, NodeID &node_id, DoubleBinaryTreeTopology &topology, TreeRefer &treeRefer, DBTTreeNodeState &state, ChunkIndex &chunk_index, DimensionIndex &dimension_index);
    void sys_checkFlowForTreeDecFlow(Engine &ctx, NpuID &npu_id, NodeID &node_id, DoubleBinaryTreeTopology &topology, TreeRefer &treeNodeReference, DBTTreeNodeState &state, ChunkIndex &chunk_index, DimensionIndex &dimension_index);
    void updateDBTStateByFinishedFlows(Engine &ctx, NpuID &npu_id, NodeID &node_id, const SysFlow flows_finish[], uint32_t count, ChunkIndex &chunk_index, DimensionIndex &dimension_index);
    void processFlowFinishEvent(Engine &ctx, NpuID &npu_id, NodeID &node_id, TreeTaskFlows &dbtTaskFlows, const TreeSysFlow &flow);
    void updateNodeStateOnFlowFinish(Engine &ctx, NodeID &node_id, NpuID &npu_id, TreeSysFlowFinishType finish_type, ChunkIndex &chunk_index, DimensionIndex &dimension_index);
    void sendFlowsByPhase(Engine &ctx, NpuID &npu_id, NodeID &node_id, int32_t &dst_npu_id, AllReducePhase phase, ChunkIndex &chunk_index, DimensionIndex &dimension_index);
    bool areTreeSysNodeFinished(Engine &ctx, NpuID &npu_id, NodeID &node_id);
}