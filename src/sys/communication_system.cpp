#include "communication_system.hpp"
#include "net_sys_interface.hpp"
#include "../types/global_types.hpp"
#include "../sim.hpp"
#include "../collective/tree_sys_flow_calculator.hpp"
using namespace madEscape;
using namespace madrona;
using namespace madrona::math;
using namespace madrona::phys;

using net_sys_interface::checkFlowFinish;
using net_sys_interface::getCurrentTime;
using net_sys_interface::setFlow;

// Log formatting macros
#define LOG_SUBSEPARATOR "-------------------------------------------------------------------------------"

#if SYS_LOG
#define LOG_SYS_HEADER(sys_name, sys_desc) \
    printf("\n[SYS-%s] %s\n%s\n", sys_name, sys_desc, LOG_SUBSEPARATOR);
#define LOG_TASK_START(task_name) \
    printf("  > %s\n", task_name);
#define LOG_TASK_SUCCESS(task_name) \
    printf("  [SUCCESS] %s\n", task_name);
#define LOG_NODE_COMPLETE(node_id) \
    printf("    Node [%d] completed\n", node_id);
#define LOG_INFO(msg, ...) \
    printf("  INFO: " msg "\n", ##__VA_ARGS__);
#else
#define LOG_SYS_HEADER(sys_name, sys_desc) \
    do                                     \
    {                                      \
    } while (0)
#define LOG_TASK_START(task_name) \
    do                            \
    {                             \
    } while (0)
#define LOG_TASK_SUCCESS(task_name) \
    do                              \
    {                               \
    } while (0)
#define LOG_NODE_COMPLETE(node_id) \
    do                             \
    {                              \
    } while (0)
#define LOG_INFO(msg, ...) \
    do                     \
    {                      \
    } while (0)
#endif

namespace madEscape::llm_system
{

    // Get the number of communications (ring) per phase
    int get_ring_comm_count_per_phase(CollectiveCommType comm_type,
                                      CommImplementationType comm_implementation_type, int nodes_in_ring)
    {
        (void)comm_implementation_type;
        int stream_count = 0;
        switch (comm_type)
        {
        case CollectiveCommType::ALL_REDUCE:
            stream_count = 2 * (nodes_in_ring - 1);
            break;
        case CollectiveCommType::ALL_TO_ALL:
            stream_count = ((nodes_in_ring - 1) * nodes_in_ring) / 2;
            break;
        default:
            stream_count = nodes_in_ring - 1;
        }
        return stream_count;
    }

    // Get the flow size per phase and the final data amount per node
    void get_ring_comm_size_per_flow(CollectiveCommType comm_type,
                                     CommImplementationType comm_implementation_type, uint64_t data_size, int nodes_in_ring, uint64_t &msg_size, uint64_t &final_data_size)
    {
        (void)comm_implementation_type;
        msg_size = data_size;
        switch (comm_type)
        {
        case CollectiveCommType::ALL_REDUCE:
            final_data_size = data_size;
            msg_size = data_size / nodes_in_ring;
            break;
        case CollectiveCommType::ALL_GATHER:
            final_data_size = data_size * nodes_in_ring;
            msg_size = data_size;
            break;
        case CollectiveCommType::REDUCE_SCATTER:
            final_data_size = data_size / nodes_in_ring;
            msg_size = data_size / nodes_in_ring;
            break;
        case CollectiveCommType::ALL_TO_ALL:
            final_data_size = data_size;
            msg_size = data_size / nodes_in_ring;
            break;
        default:
            msg_size = data_size;
            break;
        }
    }

    Direction get_comm_Ring_Direction()
    {
        //      if ((backend != AstraNetworkAPI::BackendType::Garnet || level > 0) && queues.size() > 1 &&
        //     allocator >= (queues.size() / 2)) {
        //     dir = RingTopology::Direction::Anticlockwise;
        // } else {
        //     dir = RingTopology::Direction::Clockwise;
        // }
        return Direction::Clockwise;
    }

    bool setNextExecFlows(Engine &ctx, TaskFlows &taskFlows, NpuID &npu_id)
    {
        // SysFlow flows_exec[MAX_FLOW_NUM_PER_COMM_NODE];
        uint32_t flow_exec_count = taskFlows.getNextExecFlows(npu_id.flows_exec);
#if SYS_LOG
        if (SYS_LOG_TARGET_NODE == npu_id.value)
        {
            printf("  INFO: setNextExecFlows: flow_exec_count=%u\n", flow_exec_count);
        }
#endif
        if (flow_exec_count > 0)
        {
            for (size_t i = 0; i < flow_exec_count; i++)
            {
                setFlow(ctx, npu_id.value, npu_id.flows_exec[i].comm_src, npu_id.flows_exec[i].comm_dst, npu_id.flows_exec[i].comm_size, npu_id.flows_exec[i].id);
            }
            npu_id.flows_exec_init();
            return true;
        }
        else
        {
            return false;
        }
    }

    void sys_checkFlow(Engine &ctx, NpuID &npu_id, NodeID &node_id, TaskFlows &taskFlows)
    {
        #if SYS_LOG
        if (SYS_LOG_TARGET_NODE == npu_id.value)
        {
            LOG_SYS_HEADER("2", "Flow Status Check System");
            LOG_TASK_START("Checking network flow completion status");
        }
        #endif

        if (DEV_MODE == 0)
        {
            if (!taskFlows.is_exec)
            {
                taskFlows.is_exec = true;
                // first
                setNextExecFlows(ctx, taskFlows, npu_id);
            }
            else
            {
                taskFlows.setCurrentIndexFlowsFinish();

                // set next group flows
                if (!taskFlows.hasFlowWithCurrentIndex())
                {
                    if (!setNextExecFlows(ctx, taskFlows, npu_id))
                    {
                        if (taskFlows.areAllTasksDone())
                        {
                            #if SYS_LOG
                            if (SYS_LOG_TARGET_NODE == npu_id.value)
                            {
                                LOG_NODE_COMPLETE(node_id.value);
                            }
                            #endif

                            ctx.get<ProcessingCommTasks>(ctx.data().npu_entities[npu_id.value]).setFinish(node_id.value, getCurrentTime(ctx),npu_id.value);

                            ctx.destroyEntity(ctx.data().npus_chakra_exec_entity[npu_id.value][node_id.value]);
                        }
                    }
                }
            }
        }
        else
        {
            if (!taskFlows.is_exec)
            {
                taskFlows.is_exec = true;
                // first
                setNextExecFlows(ctx, taskFlows, npu_id);
            }
            else
            {
                // SysFlow flows_finish[MAX_FLOW_NUM_PER_COMM_NODE];
                uint32_t flow_finish_count = checkFlowFinish(ctx, npu_id.value, npu_id.flows_finish);

                if (flow_finish_count > 0)
                {
                    taskFlows.updateFlows(npu_id.flows_finish, flow_finish_count);

                    // set next group flows
                    if (!taskFlows.hasFlowWithCurrentIndex  ())
                    {
                        if (!setNextExecFlows(ctx, taskFlows, npu_id))
                        {
                            if (taskFlows.areAllTasksDone())
                            {
                                #if SYS_LOG
                                if (SYS_LOG_TARGET_NODE == npu_id.value)
                                {
                                    LOG_NODE_COMPLETE(node_id.value);
                                }
                                #endif

                                ctx.get<ProcessingCommTasks>(ctx.data().npu_entities[npu_id.value]).setFinish(node_id.value, getCurrentTime(ctx),npu_id.value);

                                ctx.destroyEntity(ctx.data().npus_chakra_exec_entity[npu_id.value][node_id.value]);
                            }
                        }
                    }
                    npu_id.flows_finish_init();
                }
            }
        }
    }

    // DBT---------------------------------------------------------------------------
        Entity createTreeAlgorithmEntity(Engine &ctx, NpuID &npu_id, NodeID &node_id, const TreeSysFlow &flow) {
        // Create state machine entity
        Entity treeAlgorithmEntity = ctx.makeEntity<TreeAlgorithm>();
        ctx.get<NpuID>(treeAlgorithmEntity).value = npu_id.value;
        ctx.get<NodeID>(treeAlgorithmEntity).value = node_id.value;
        ctx.get<ChunkIndex>(treeAlgorithmEntity).value = flow.chunk_index;
        ctx.get<DimensionIndex>(treeAlgorithmEntity).value = flow.dimension_index;
        
        // Copy precomputed topology from global storage
        ctx.get<DoubleBinaryTreeTopology>(treeAlgorithmEntity) = ctx.data().dbt_topologies[npu_id.value][flow.dimension_index];
        
        // Copy treeRefer from ProcessComm_E_Tree entity
        Entity process_e = ctx.data().npus_chakra_exec_entity[npu_id.value][node_id.value];
        ctx.get<TreeRefer>(treeAlgorithmEntity) = ctx.get<TreeRefer>(process_e);
        ctx.get<DBTTreeNodeState>(treeAlgorithmEntity) = DBTTreeNodeState::Begin;

        ctx.data().dbt_node_states[npu_id.value][flow.chunk_index][flow.dimension_index] = treeAlgorithmEntity;
        
        // TreeAlgorithm entity created successfully
        
        return treeAlgorithmEntity;
    }
    
    // Tree Chunk-Dimension Flow Control System - End
    void sys_checkFlowForTreeChunkEnd(Engine &ctx, NpuID &npu_id, NodeID &node_id, TreeTaskFlows &treeTaskFlows) {
        // Phase 1: Check if current batch has active flows
        bool has_current = treeTaskFlows.hasFlowWithCurrentIndex();
        if (has_current) {
            return;
        }
        
        // Phase 2: Check if state machine completed, advance to next batch
        int current_chunk_idx = -1;
        int current_dim_idx = -1;
        
        // Find current chunk/dim from flows at current batch
        for (int i = 0; i < MAX_TREE_SYS_FLOWS; ++i) {
            const TreeSysFlow &flow = treeTaskFlows.flows[i];
            if (flow.id != INVALID_FLOW_ID && 
                flow.state != TaskState::FINISH &&
                flow.exec_index == treeTaskFlows.current_batch_index) {
                current_chunk_idx = flow.chunk_index;
                current_dim_idx = flow.dimension_index;
                break;
            }
        }
        
        // Check if state machine exists and is still running
        if (current_chunk_idx >= 0 && current_dim_idx >= 0) {
            Entity &stateEntity = ctx.data().dbt_node_states[npu_id.value][current_chunk_idx][current_dim_idx];
            
            if (stateEntity != Entity::none()) {
                return;
            }

            // State machine entity destroyed -- all flows for this batch
            // should already be marked FINISH during state transitions.
        }
        
        // Try to get next batch
        TreeSysFlow flows_exec[MAX_TREE_SYS_FLOWS];
        uint32_t flow_exec_count = treeTaskFlows.getNextExecFlows(flows_exec);
        
        if (flow_exec_count > 0) {
            // Has next batch, create new state machine
            createTreeAlgorithmEntity(ctx, npu_id, node_id, flows_exec[0]);
            #if TREE_LOG_MODE
            if (SHOULD_LOG_TREE(npu_id.value)) {
                LOG_INFO("[TREE] ChunkEnd: advanced to batch %d", treeTaskFlows.current_batch_index);
            }
            #endif
            return;
        }
        
        // Phase 3: No more batches, final cleanup
        bool all_done = treeTaskFlows.areAllTasksDone();
        
        if (all_done) {
            #if TREE_LOG_MODE
            if (SHOULD_LOG_TREE(npu_id.value)) {
                LOG_INFO("[TREE] ChunkEnd: all tasks done");
            }
            #endif
            // Destroy main entity when all tasks complete
            ctx.get<ProcessingCommTasks>(ctx.data().npu_entities[npu_id.value])
                .setFinish(node_id.value, getCurrentTime(ctx), npu_id.value);            
            ctx.destroyEntity(ctx.data().npus_chakra_exec_entity[npu_id.value][node_id.value]);
            ctx.data().npus_chakra_exec_entity[npu_id.value][node_id.value] = Entity::none();
        }
    }


    void sys_checkRecvFlow(Engine &ctx, NpuID &npu_id, NodeID &node_id, RecvNodeFlag &recvNodeFlag)
    {
        #if SYS_LOG
        if (SYS_LOG_TARGET_NODE == npu_id.value)
        {
            LOG_SYS_HEADER("3", "Flow Status Check recv flow System");
            LOG_TASK_START("Checking network flow completion status");
        }
        #endif

        if (DEV_MODE == 0)
        {
            if(ctx.data().send_recv_map_recvend[recvNodeFlag.comm_src][recvNodeFlag.comm_dst]==2)
            {
                #if SIMPLE_LOG_MODE
                if (SYS_LOG_TARGET_NODE == recvNodeFlag.comm_dst) {
                   
                    printf("npus_chakra_exec_entity not none! npu_id[%d], node_id[%d]\n", npu_id.value, node_id.value);
                    printf("send_recv_map_recvend set 0, src(%lu),dst(%lu)\n", recvNodeFlag.comm_src, recvNodeFlag.comm_dst);
                }
                #endif
                ctx.data().send_recv_map_recvend[recvNodeFlag.comm_src][recvNodeFlag.comm_dst]=0;
                ctx.get<ProcessingCommTasks>(ctx.data().npu_entities[npu_id.value]).setFinish(node_id.value, getCurrentTime(ctx),npu_id.value);
                ctx.destroyEntity(ctx.data().npus_chakra_exec_entity[npu_id.value][node_id.value]);
            }

        }
        else
        {
            // SysFlow flows_finish[MAX_FLOW_NUM_PER_COMM_NODE];
            uint32_t flow_finish_count = checkFlowFinish(ctx, recvNodeFlag.comm_src, npu_id.recv_node_flows_finish);
            if (flow_finish_count > 0)
            {
                for (size_t i = 0; i < flow_finish_count; i++)
                {
                    if(npu_id.recv_node_flows_finish[i].comm_src == recvNodeFlag.comm_src && npu_id.recv_node_flows_finish[i].comm_dst == recvNodeFlag.comm_dst)
                    {
                        #if SIMPLE_LOG_MODE
                        if (SYS_LOG_TARGET_NODE == recvNodeFlag.comm_dst) {
                           
                            printf("npus_chakra_exec_entity not none! npu_id[%d], node_id[%d]\n", npu_id.value, node_id.value);
                            printf("send_recv_map_recvend set 0, src(%lu),dst(%lu)\n", recvNodeFlag.comm_src, recvNodeFlag.comm_dst);
                        }
                        #endif
                        ctx.data().send_recv_map_recvend[recvNodeFlag.comm_src][recvNodeFlag.comm_dst]=0;
                        ctx.get<ProcessingCommTasks>(ctx.data().npu_entities[npu_id.value]).setFinish(node_id.value, getCurrentTime(ctx),npu_id.value);
                        ctx.destroyEntity(ctx.data().npus_chakra_exec_entity[npu_id.value][node_id.value]);
                        break;
                    }
                }
                npu_id.recv_node_flows_finish_init();
            }
        }
    }
    // Tree ---------------------------------------------------------------------------
    void sys_checkFlowForTreeDriveNode(Engine &ctx, NpuID &npu_id, NodeID &node_id, DoubleBinaryTreeTopology &topology, TreeRefer &treeRefer, DBTTreeNodeState &state, ChunkIndex &chunk_index, DimensionIndex &dimension_index) {
        Entity &process_entity = ctx.data().npus_chakra_exec_entity[npu_id.value][node_id.value];
        // Check if process entity has been destroyed
        if (process_entity == Entity::none()) {
            return;
        }
        TreeTaskFlows &taskFlows = ctx.get<TreeTaskFlows>(process_entity);

        // Step1: Collect finished flows (SEND + RECEIVE)
        SysFlow dbt_flows_finish[MAX_TREE_SYS_FLOWS];
        uint32_t dbt_flow_finish_count = 0;

        // Cache for send flows: pre-query once to avoid repeated calls in the loop
        SysFlow send_flows_finish[MAX_FLOW_NUM_PER_COMM_NODE];
        uint32_t send_flow_finish_count = 0;

        if (DEV_MODE != 0) {
            // Pre-query completed flows for this NPU (used by all send flows)
            send_flow_finish_count = checkFlowFinish(ctx, npu_id.value, send_flows_finish);
        }

        for (int j = 0; j < MAX_TREE_SYS_FLOWS; ++j) {
            TreeSysFlow &tree_flow = taskFlows.flows[j];
            if (tree_flow.type == TreeSysFlowType::None) {
                continue;
            }
            // Skip flows whose completion has already been consumed
            if (tree_flow.checked) {
                continue;
            }
            // Determine flow direction and relevant NPU
            bool is_send_flow = (tree_flow.type == TreeSysFlowType::Send);
            // bool is_receive_flow = (tree_flow.type == TreeSysFlowType::Receive);
                        
            bool flow_is_finished = false;
            SysFlow finished_flow;
            
            if (DEV_MODE == 0) {
                // DEV_MODE == 0 (SYS mode): in SYS mode, sendFlowsByPhase directly marks
                // the corresponding TreeSysFlow (both SEND and RECEIVE) as FINISH.
                flow_is_finished = (tree_flow.state == TaskState::FINISH);
                if (flow_is_finished) {
                    finished_flow = tree_flow;
                    tree_flow.checked = true;  // Mark as processed to prevent duplicate detection
                }
            } else {
                // PRODUCTION MODE: Query from network layer
                if (is_send_flow) {
                    // SEND flow: use pre-cached results for npu_id.value
                    for(uint32_t i = 0; i < send_flow_finish_count; i++) {
                        // SEND: match by flow ID
                        if (send_flows_finish[i].id == tree_flow.id) {
                            flow_is_finished = true;
                            finished_flow = send_flows_finish[i];
                            tree_flow.checked = true;
                            break;
                        }
                    }
                } else {
                    // RECEIVE flow: query on-demand for tree_flow.comm_src
                    uint64_t check_npu_id = tree_flow.comm_src;
                    SysFlow flows_finish[MAX_FLOW_NUM_PER_COMM_NODE];
                    uint32_t flow_finish_count = checkFlowFinish(ctx, check_npu_id, flows_finish);

                    // Match finished flows with current tree_flow
                    for(uint32_t i = 0; i < flow_finish_count; i++) {
                        // RECEIVE: match by src, dst, and stored ID
                        if (flows_finish[i].comm_src == tree_flow.comm_src &&
                            flows_finish[i].comm_dst == tree_flow.comm_dst &&
                            flows_finish[i].id == ctx.data().dbt_sysflow_ids
                                [tree_flow.comm_src][tree_flow.comm_dst][chunk_index.value]) {
                            flow_is_finished = true;
                            finished_flow = flows_finish[i];
                            tree_flow.checked = true;
                            break;
                        }
                    }
                }
            }
            
            // Add to result if finished
            if (flow_is_finished) {
                dbt_flows_finish[dbt_flow_finish_count++] = finished_flow;
            }
        }
        // Step2: Update node state by finished flows (COMMON LOGIC for both modes)
        if(dbt_flow_finish_count > 0) {
            updateDBTStateByFinishedFlows(ctx, npu_id, node_id, dbt_flows_finish, dbt_flow_finish_count, chunk_index, dimension_index);
            // Update taskFlows's flows state
            taskFlows.updateFlows(dbt_flows_finish, dbt_flow_finish_count, npu_id.value);
        }
    }

    void updateDBTStateByFinishedFlows(Engine &ctx, NpuID &npu_id, NodeID &node_id,  const SysFlow flows_finish[], uint32_t count, ChunkIndex &chunk_index, DimensionIndex &dimension_index) {       
         for (uint32_t i = 0; i < count; ++i) {
            const SysFlow &flow = flows_finish[i];
            if(flow.comm_src == npu_id.value) {
                updateNodeStateOnFlowFinish(ctx, node_id, npu_id,  TreeSysFlowFinishType::SendFinish, chunk_index, dimension_index);
            } else if (flow.comm_dst == npu_id.value) {
                updateNodeStateOnFlowFinish(ctx, node_id, npu_id, TreeSysFlowFinishType::ReceiveFinish, chunk_index, dimension_index);
            } else {
                printf("  [TREE ERROR] Flow not related: npu=%d, node=%d, src=%lu, dst=%lu\n",
                       npu_id.value, node_id.value, flow.comm_src, flow.comm_dst);
            }
        }
    }


    void updateNodeStateOnFlowFinish(Engine &ctx, NodeID &node_id, NpuID &npu_id, TreeSysFlowFinishType finish_type, ChunkIndex &chunk_index, DimensionIndex &dimension_index) {
        
        Entity treeAlgorithmEntity = ctx.data().dbt_node_states[npu_id.value][chunk_index.value][dimension_index.value];
        
        DoubleBinaryTreeTopology& topology = ctx.get<DoubleBinaryTreeTopology>(treeAlgorithmEntity);
        uint32_t tree_id = ctx.get<TreeRefer>(treeAlgorithmEntity).tree_id;
        DBTTreeNodeState &state = ctx.get<DBTTreeNodeState>(treeAlgorithmEntity);
        BinaryTree::Type node_type = topology.getSelectedTree(tree_id).get_node_type(npu_id.value);

        DBTTreeNodeState old_state = state;
        // State machine transitions organized by node type
        switch (node_type) {
            case BinaryTree::Type::Root: {
                if (state == DBTTreeNodeState::WaitingForOneChildData && 
                    finish_type == TreeSysFlowFinishType::ReceiveFinish) {
                    state = DBTTreeNodeState::SendingDataToOneChild;
                } else if (state == DBTTreeNodeState::SendingDataToOneChild && 
                           finish_type == TreeSysFlowFinishType::SendFinish) {
                    state = DBTTreeNodeState::End;
                } else {
                    printf("  [TREE ERROR] Illegal Root state transition: npu=%d, node=%d, %-24s -> ?, event=%s\n",
                         npu_id.value, node_id.value, dbtStateToString(state), flowFinishTypeToString(finish_type));
                }
                break;
            }
            
            case BinaryTree::Type::Intermediate: {
                // BUG 2 fix: determine actual child count for this Intermediate node
                int left_child = topology.getSelectedTree(tree_id).get_left_child_id(npu_id.value);
                int right_child = topology.getSelectedTree(tree_id).get_right_child_id(npu_id.value);
                int child_count = (left_child != -1 ? 1 : 0) + (right_child != -1 ? 1 : 0);

                if (state == DBTTreeNodeState::WaitingForTwoChildData && 
                    finish_type == TreeSysFlowFinishType::ReceiveFinish) {
                    state = DBTTreeNodeState::WaitingForOneChildData;
                } else if (state == DBTTreeNodeState::WaitingForOneChildData && 
                           finish_type == TreeSysFlowFinishType::ReceiveFinish) {
                    state = DBTTreeNodeState::SendingDataToParent;
                } else if (state == DBTTreeNodeState::SendingDataToParent && 
                           finish_type == TreeSysFlowFinishType::SendFinish) {
                    state = DBTTreeNodeState::WaitingDataFromParent;
                } else if (state == DBTTreeNodeState::WaitingDataFromParent && 
                           finish_type == TreeSysFlowFinishType::ReceiveFinish) {
                    // BUG 2 fix: if only 1 child, skip SendingDataToTwoChilds
                    state = (child_count == 2)
                        ? DBTTreeNodeState::SendingDataToTwoChilds
                        : DBTTreeNodeState::SendingDataToOneChild;
                } else if (state == DBTTreeNodeState::SendingDataToTwoChilds && 
                           finish_type == TreeSysFlowFinishType::SendFinish) {
                    state = DBTTreeNodeState::SendingDataToOneChild;
                } else if (state == DBTTreeNodeState::SendingDataToOneChild && 
                           finish_type == TreeSysFlowFinishType::SendFinish) {
                    state = DBTTreeNodeState::End;
                } else {
                    printf("  [TREE ERROR] Illegal Intermediate state transition: npu=%d, node=%d, %-24s -> ?, event=%s\n",
                         npu_id.value, node_id.value, dbtStateToString(state), flowFinishTypeToString(finish_type));
                }
                break;
            }
            
            case BinaryTree::Type::Leaf: {
                if (state == DBTTreeNodeState::SendingDataToParent && 
                    finish_type == TreeSysFlowFinishType::SendFinish) {
                    state = DBTTreeNodeState::WaitingDataFromParent;
                } else if (state == DBTTreeNodeState::WaitingDataFromParent && 
                           finish_type == TreeSysFlowFinishType::ReceiveFinish) {
                    state = DBTTreeNodeState::End;
                } else {
                    printf("  [TREE ERROR] Illegal Leaf state transition: npu=%d, node=%d, %-24s -> ?, event=%s\n",
                         npu_id.value, node_id.value, dbtStateToString(state), flowFinishTypeToString(finish_type));
                }
                break;
            }
            
            default: {
                printf("  [TREE ERROR] Unknown node type: npu=%d, node=%d, type=%s, state=%s, event=%s\n",
                     npu_id.value, node_id.value, BinaryTree::typeToString(node_type), dbtStateToString(state), flowFinishTypeToString(finish_type));
                break;
            }
        }
        #if TREE_LOG_MODE
        if (SHOULD_LOG_TREE(npu_id.value)) {
            if (state != old_state) {
                LOG_INFO("[TREE] State: %-24s -> %-24s (npu=%-3d, node=%-3d, %s)",
                    dbtStateToString(old_state), dbtStateToString(state),
                    npu_id.value, node_id.value, BinaryTree::typeToString(node_type));
            }
        }
        #endif
    }

    void sys_checkFlowForTreeDecFlow(Engine &ctx, NpuID &npu_id, NodeID &node_id, DoubleBinaryTreeTopology &topology, TreeRefer &treeNodeReference, DBTTreeNodeState &state, ChunkIndex &chunk_index, DimensionIndex &dimension_index) {
        BinaryTree::Type node_type = topology.getSelectedTree(treeNodeReference.tree_id).get_node_type(npu_id.value);
        // In Begin mode, directly enter next phase 
        if (state == DBTTreeNodeState::Begin) {
            if (node_type == BinaryTree::Type::Leaf) {
                state = DBTTreeNodeState::SendingDataToParent;
            } else if (node_type == BinaryTree::Type::Intermediate) {
                // BUG 2 fix: choose initial state based on actual child count
                int left_child = topology.getSelectedTree(treeNodeReference.tree_id).get_left_child_id(npu_id.value);
                int right_child = topology.getSelectedTree(treeNodeReference.tree_id).get_right_child_id(npu_id.value);
                int child_count = (left_child != -1 ? 1 : 0) + (right_child != -1 ? 1 : 0);
                state = (child_count == 2)
                    ? DBTTreeNodeState::WaitingForTwoChildData
                    : DBTTreeNodeState::WaitingForOneChildData;
            } else if (node_type == BinaryTree::Type::Root) {
                state = DBTTreeNodeState::WaitingForOneChildData;
            }
        }
        if (state == DBTTreeNodeState::SendingDataToParent && node_type!=BinaryTree::Type::Root) {
            // Wait for remote side to be ready before sending
            int dst_npu_id = topology.getSelectedTree(treeNodeReference.tree_id).get_parent_id(npu_id.value);
            if(ctx.data().dbt_node_states[dst_npu_id][chunk_index.value][dimension_index.value] != Entity::none()) {
                DBTTreeNodeState dst_node_state = ctx.get<DBTTreeNodeState>(ctx.data().dbt_node_states[dst_npu_id][chunk_index.value][dimension_index.value]);
                // Only send if destination is in a receiving state (not Begin)
                if (dst_node_state == DBTTreeNodeState::WaitingDataFromParent ||
                    dst_node_state == DBTTreeNodeState::WaitingForTwoChildData ||
                    dst_node_state == DBTTreeNodeState::WaitingForOneChildData) {
                    sendFlowsByPhase(ctx, npu_id, node_id, dst_npu_id, AllReducePhase::PHASE_REDUCE, chunk_index, dimension_index);
                }
            }

        } else if (state == DBTTreeNodeState::SendingDataToTwoChilds && node_type!=BinaryTree::Type::Leaf) {
            // Send to both children
            int dst_left_node_id = topology.getSelectedTree(treeNodeReference.tree_id).get_left_child_id(npu_id.value);
            int dst_right_node_id = topology.getSelectedTree(treeNodeReference.tree_id).get_right_child_id(npu_id.value);
            if(dst_left_node_id!=-1 && ctx.data().dbt_node_states[dst_left_node_id][chunk_index.value][dimension_index.value] != Entity::none()) {
                DBTTreeNodeState dst_node_state = ctx.get<DBTTreeNodeState>(ctx.data().dbt_node_states[dst_left_node_id][chunk_index.value][dimension_index.value]);
                if (dst_node_state == DBTTreeNodeState::WaitingDataFromParent ||
                    dst_node_state == DBTTreeNodeState::WaitingForTwoChildData ||
                    dst_node_state == DBTTreeNodeState::WaitingForOneChildData) {
                    sendFlowsByPhase(ctx, npu_id, node_id, dst_left_node_id, AllReducePhase::PHASE_BROADCAST, chunk_index, dimension_index);
                }
            }
            if(dst_right_node_id!=-1 && ctx.data().dbt_node_states[dst_right_node_id][chunk_index.value][dimension_index.value] != Entity::none()) {
                DBTTreeNodeState dst_node_state = ctx.get<DBTTreeNodeState>(ctx.data().dbt_node_states[dst_right_node_id][chunk_index.value][dimension_index.value]);
                if (dst_node_state == DBTTreeNodeState::WaitingDataFromParent ||
                    dst_node_state == DBTTreeNodeState::WaitingForTwoChildData ||
                    dst_node_state == DBTTreeNodeState::WaitingForOneChildData) {
                    sendFlowsByPhase(ctx, npu_id, node_id, dst_right_node_id, AllReducePhase::PHASE_BROADCAST, chunk_index, dimension_index);
                }
            }
        } else if (state == DBTTreeNodeState::SendingDataToOneChild && node_type!=BinaryTree::Type::Leaf) {
            // Send to the remaining child
            int dst_left_node_id = topology.getSelectedTree(treeNodeReference.tree_id).get_left_child_id(npu_id.value);
            int dst_right_node_id = topology.getSelectedTree(treeNodeReference.tree_id).get_right_child_id(npu_id.value);
            if(dst_left_node_id!=-1 && ctx.data().dbt_node_states[dst_left_node_id][chunk_index.value][dimension_index.value] != Entity::none()) {
                DBTTreeNodeState dst_node_state = ctx.get<DBTTreeNodeState>(ctx.data().dbt_node_states[dst_left_node_id][chunk_index.value][dimension_index.value]);
                if (dst_node_state == DBTTreeNodeState::WaitingDataFromParent ||
                    dst_node_state == DBTTreeNodeState::WaitingForTwoChildData ||
                    dst_node_state == DBTTreeNodeState::WaitingForOneChildData) {
                    sendFlowsByPhase(ctx, npu_id, node_id, dst_left_node_id, AllReducePhase::PHASE_BROADCAST, chunk_index, dimension_index);
                }
            }
            if(dst_right_node_id!=-1 && ctx.data().dbt_node_states[dst_right_node_id][chunk_index.value][dimension_index.value] != Entity::none()) {
                DBTTreeNodeState dst_node_state = ctx.get<DBTTreeNodeState>(ctx.data().dbt_node_states[dst_right_node_id][chunk_index.value][dimension_index.value]);
                if (dst_node_state == DBTTreeNodeState::WaitingDataFromParent ||
                    dst_node_state == DBTTreeNodeState::WaitingForTwoChildData ||
                    dst_node_state == DBTTreeNodeState::WaitingForOneChildData) {
                    sendFlowsByPhase(ctx, npu_id, node_id, dst_right_node_id, AllReducePhase::PHASE_BROADCAST, chunk_index, dimension_index);
                }
            }
        } else if (state == DBTTreeNodeState::End) {
            // Only destroy current chunk-dimension's state machine entity
            // Main entity will be destroyed by sys_checkFlowForTreeChunkEnd
            ctx.destroyEntity(ctx.data().dbt_node_states[npu_id.value][chunk_index.value][dimension_index.value]);
            ctx.data().dbt_node_states[npu_id.value][chunk_index.value][dimension_index.value] = Entity::none();
            #if TREE_LOG_MODE
            if (SHOULD_LOG_TREE(npu_id.value)) {
                LOG_INFO("[TREE] DecFlow: chunk=%d dim=%d finished", chunk_index.value, dimension_index.value);
            }
            #endif
        }
    }
 
    // Generic function to send flows by phase for a specific tree
    void sendFlowsByPhase(Engine &ctx, NpuID &npu_id, NodeID &node_id, int32_t &dst_npu_id, AllReducePhase phase, ChunkIndex &chunk_index, DimensionIndex &dimension_index) {
        // DEBUG: Validate array bounds before access
        assert(npu_id.value >= 0 && npu_id.value < NPU_NUM && "npu_id.value OUT OF BOUNDS");
        assert(node_id.value >= 0 && node_id.value < MAX_CHAKRA_NODES_PER_NPU && "node_id.value OUT OF BOUNDS");
        
        Entity node_entity = ctx.data().npus_chakra_exec_entity[npu_id.value][node_id.value];
        
        // Check if node_entity is valid
        if (node_entity == Entity::none()) {
            printf("  [TREE ERROR] sendFlowsByPhase: entity none, npu=%d, node=%d, dst=%d, phase=%d, chunk=%d, dim=%d\n",
                   npu_id.value, node_id.value, dst_npu_id, (int)phase, chunk_index.value, dimension_index.value);
        }
        assert(node_entity != Entity::none() && "node_entity is Entity::none()");
        
        // Access the TreeTaskFlows component using proper ECS access - get reference
        TreeTaskFlows& ecs_task_flows = ctx.get<TreeTaskFlows>(node_entity);

        // Find flows with the specified phase and send them
        for (int i = 0; i < MAX_TREE_SYS_FLOWS; ++i) {
            TreeSysFlow& flow = ecs_task_flows.flows[i];  // Directly reference ECS component
            
            if(flow.id == INVALID_FLOW_ID) continue;
            
            if(flow.type == TreeSysFlowType::Send){
                // Filter by chunk_index and dimension_index
                if(flow.chunk_index != chunk_index.value){
                    continue;
                }
                if(flow.dimension_index != dimension_index.value){
                    continue;
                }
                
                if (flow.phase == phase && flow.state == TaskState::INIT && flow.comm_dst == dst_npu_id) {
                    if (DEV_MODE == 0) {
                        // DEV_MODE == 0 (SYS mode): Simulate network layer
                        // Step 1: Mark flow as START (sending) - directly modify ECS component
                        ecs_task_flows.flows[i].state = TaskState::START;
                        // Step 2: Immediately mark as FINISH (simulate instant completion) - directly modify ECS component
                        ecs_task_flows.flows[i].state = TaskState::FINISH;

                        #if TEST_ALL_TREE_COLLECTIVE_COMM_LOG_FOR_CPU_ONLY
                        printf("[TREE_FLOW_SEND] flow info: NPU[%u],chakraNode[%u], flow_id=%u, comm_src=%lu, comm_dst=%lu, comm_size=%lu, phase=%d\n",
                            npu_id.value, node_id.value, flow.id, flow.comm_src, flow.comm_dst,
                            flow.comm_size, (int)phase);
                        #endif

                        #if TREE_LOG_MODE
                        if (SHOULD_LOG_TREE(npu_id.value)) {
                            LOG_INFO("[TREE] Flow done: SEND id=%u (P%d) %lu->%lu, chunk=%d dim=%d",
                                flow.id, (int)flow.phase, flow.comm_src, flow.comm_dst,
                                chunk_index.value, dimension_index.value);
                        }
                        #endif
                        // Step 2: Mark receiver's corresponding RECEIVE flow as FINISH
                        // NOTE: Receiver's node_id may differ from sender's node_id
                        //       Must iterate through all receiver NPU's nodes to find matching TreeTaskFlows
                        bool found_recv_flow = false;
                        
                        // Validate dst_npu_id bounds
                        assert(dst_npu_id >= 0 && dst_npu_id < NPU_NUM && "dst_npu_id OUT OF BOUNDS");
                        
                        for (int recv_node_idx = 0; recv_node_idx < MAX_CHAKRA_NODES_PER_NPU && !found_recv_flow; ++recv_node_idx) {
                            Entity receiver_entity = ctx.data().npus_chakra_exec_entity[dst_npu_id][recv_node_idx];
                            
                            // Skip invalid entities
                            if (receiver_entity == Entity::none()) continue;
                            
                            // Avoid detecting non-TreeTaskFlows source ends
                            ResultRef<TreeTaskFlows> receiver_taskFlows_ref = ctx.getSafe<TreeTaskFlows>(receiver_entity);
                            if (!receiver_taskFlows_ref.valid()) {
                                continue;
                            }
                            TreeTaskFlows& receiver_task_flows = receiver_taskFlows_ref.value();
                            
                            for (int j = 0; j < MAX_TREE_SYS_FLOWS; ++j) {
                                TreeSysFlow& recv_flow = receiver_task_flows.flows[j];
                                if (recv_flow.type == TreeSysFlowType::Receive &&
                                    recv_flow.comm_src == flow.comm_src &&
                                    recv_flow.comm_dst == flow.comm_dst &&
                                    recv_flow.chunk_index == chunk_index.value &&
                                    recv_flow.dimension_index == dimension_index.value &&
                                    recv_flow.phase == phase &&
                                    recv_flow.exec_index == flow.exec_index) {
                                    
                                    // Directly modify ECS component
                                    receiver_task_flows.flows[j].state = TaskState::START;
                                    receiver_task_flows.flows[j].state = TaskState::FINISH;
                                    
                                    #if TREE_LOG_MODE
                                    if (SHOULD_LOG_TREE(dst_npu_id)) {
                                        LOG_INFO("[TREE] Flow done: RECV id=%u (P%d) %lu->%lu, chunk=%d dim=%d",
                                            recv_flow.id, (int)recv_flow.phase, recv_flow.comm_src, recv_flow.comm_dst,
                                            chunk_index.value, dimension_index.value);
                                    }
                                    #endif

                                    found_recv_flow = true;
                                    break;
                                }
                            }
                        }
                    } else {
                        // Production mode: call setFlow to send this flow
                        #if TREE_LOG_MODE
                        if (SHOULD_LOG_TREE(npu_id.value)) {
                            LOG_INFO("[TREE] Flow send: id=%u (P%d) %lu->%lu, chunk=%d dim=%d",
                                flow.id, (int)phase, flow.comm_src, flow.comm_dst,
                                chunk_index.value, dimension_index.value);
                        }
                        #endif
                        ecs_task_flows.flows[i].state = TaskState::START;
                        setFlow(ctx, npu_id.value, flow.comm_src, flow.comm_dst, flow.comm_size, flow.id);

                        #if TEST_ALL_TREE_COLLECTIVE_COMM_LOG_FOR_CPU_ONLY
                        printf("[TREE_FLOW_SEND] flow info: NPU[%u],chakraNode[%u], flow_id=%u, comm_src=%lu, comm_dst=%lu, comm_size=%lu, phase=%d\n",
                            npu_id.value, node_id.value, flow.id, flow.comm_src, flow.comm_dst,
                            flow.comm_size, (int)phase);
                        #endif
                    }
                }
            }
        }
    }
    // Tree ---------------------------------------------------------------------------
}

