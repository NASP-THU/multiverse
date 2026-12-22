/*
 * Additional Binary Tree Tests
 * Tests for edge cases and real-world scenarios
 * 
 * Test Coverage:
 * 1. Odd-sized tree topologies (size=3,5,7,9,11)
 * 2. Workload vs Dims mismatch scenarios (>, =, <)
 * 3. Real-world 16-GPU scenario with dims=[4,2,2]
 */
#include <gtest/gtest.h>
#include "../src/collective/binary_tree.hpp"
#include "../src/collective/double_binary_tree_topology.hpp"
#include <vector>
#include <set>
#include <queue>
#include <iostream>
#include <iomanip>

using namespace madEscape;

// =============================================================================
// Helper Functions
// =============================================================================

namespace {

// Check if tree is fully connected from root
bool is_tree_fully_connected(BinaryTree& tree) {
    int total_nodes = tree.get_total_tree_nodes();
    if (total_nodes == 0) return true;
    
    std::set<int> reachable;
    std::queue<int> bfs_queue;
    
    // Find root
    int root_id = -1;
    int start = tree.get_start();
    int stride = tree.get_stride();
    
    for (int i = 0; i < total_nodes; i++) {
        int physical_id = start + i * stride;
        if (tree.get_node_type(physical_id) == BinaryTree::Type::Root) {
            root_id = physical_id;
            break;
        }
    }
    
    if (root_id == -1) return false;
    
    // BFS from root
    bfs_queue.push(root_id);
    reachable.insert(root_id);
    
    while (!bfs_queue.empty()) {
        int current = bfs_queue.front();
        bfs_queue.pop();
        
        int left_child = tree.get_left_child_id(current);
        int right_child = tree.get_right_child_id(current);
        
        if (left_child != -1 && reachable.find(left_child) == reachable.end()) {
            reachable.insert(left_child);
            bfs_queue.push(left_child);
        }
        
        if (right_child != -1 && reachable.find(right_child) == reachable.end()) {
            reachable.insert(right_child);
            bfs_queue.push(right_child);
        }
    }
    
    return reachable.size() == static_cast<size_t>(total_nodes);
}

}  // namespace

// =============================================================================
// Test 1: Odd-Sized Tree Topologies
// =============================================================================

class OddSizeTreeTest : public ::testing::Test {
protected:
    void SetUp() override {
        odd_sizes = {3, 5, 7, 9, 11, 13, 15};
    }
    
    std::vector<int> odd_sizes;
};

TEST_F(OddSizeTreeTest, OddSizeConnectivity) {
    // Test that odd-sized trees are fully connected
    for (int size : odd_sizes) {
        DoubleBinaryTreeTopology topology;
        topology.init(size);
        
        EXPECT_TRUE(is_tree_fully_connected(topology.DBMAX))
            << "DBMAX tree not connected for odd size=" << size;
        EXPECT_TRUE(is_tree_fully_connected(topology.DBMIN))
            << "DBMIN tree not connected for odd size=" << size;
    }
}

TEST_F(OddSizeTreeTest, OddSizeParentChildConsistency) {
    // Test parent-child consistency for odd sizes
    for (int size : odd_sizes) {
        DoubleBinaryTreeTopology topology;
        topology.init(size);
        
        // Test DBMAX
        for (int i = 0; i < size; i++) {
            int parent_id = topology.DBMAX.get_parent_id(i);
            
            if (parent_id != -1) {
                int left_child = topology.DBMAX.get_left_child_id(parent_id);
                int right_child = topology.DBMAX.get_right_child_id(parent_id);
                
                EXPECT_TRUE(left_child == i || right_child == i)
                    << "DBMAX odd size=" << size << " node " << i 
                    << " claims parent=" << parent_id 
                    << " but parent doesn't list it as child";
            }
        }
        
        // Test DBMIN
        for (int i = 0; i < size; i++) {
            int parent_id = topology.DBMIN.get_parent_id(i);
            
            if (parent_id != -1) {
                int left_child = topology.DBMIN.get_left_child_id(parent_id);
                int right_child = topology.DBMIN.get_right_child_id(parent_id);
                
                EXPECT_TRUE(left_child == i || right_child == i)
                    << "DBMIN odd size=" << size << " node " << i 
                    << " claims parent=" << parent_id 
                    << " but parent doesn't list it as child";
            }
        }
    }
}

TEST_F(OddSizeTreeTest, OddSizeRootUniqueness) {
    // Test that odd-sized trees have exactly one root
    for (int size : odd_sizes) {
        DoubleBinaryTreeTopology topology;
        topology.init(size);
        
        // Count DBMAX roots
        int dbmax_roots = 0;
        for (int i = 0; i < size; i++) {
            if (topology.DBMAX.get_node_type(i) == BinaryTree::Type::Root) {
                dbmax_roots++;
            }
        }
        EXPECT_EQ(1, dbmax_roots) << "DBMAX should have exactly one root for size=" << size;
        
        // Count DBMIN roots
        int dbmin_roots = 0;
        for (int i = 0; i < size; i++) {
            if (topology.DBMIN.get_node_type(i) == BinaryTree::Type::Root) {
                dbmin_roots++;
            }
        }
        EXPECT_EQ(1, dbmin_roots) << "DBMIN should have exactly one root for size=" << size;
    }
}

TEST_F(OddSizeTreeTest, OddSizeVisualization) {
    // Generate visual output for odd-sized trees
    std::cout << "\n=== Odd-Sized Tree Structures ===" << std::endl;
    
    for (int size : {3, 5, 7}) {  // Focus on smaller odd sizes
        DoubleBinaryTreeTopology topology;
        topology.init(size);
        
        std::cout << "\n--- Size=" << size << " ---" << std::endl;
        
        // DBMIN structure
        std::cout << "DBMIN (RootMin): ";
        for (int i = 0; i < size; i++) {
            int parent = topology.DBMIN.get_parent_id(i);
            std::cout << "Node" << i << "(parent=" << parent << ") ";
        }
        std::cout << std::endl;
        
        // DBMAX structure
        std::cout << "DBMAX (RootMax): ";
        for (int i = 0; i < size; i++) {
            int parent = topology.DBMAX.get_parent_id(i);
            std::cout << "Node" << i << "(parent=" << parent << ") ";
        }
        std::cout << std::endl;
    }
    
    EXPECT_TRUE(true);  // Always pass - just for visualization
}

// =============================================================================
// Test 2: Workload vs Dims Mismatch Scenarios
// =============================================================================

class WorkloadDimsMismatchTest : public ::testing::Test {
protected:
    // Simulate dimension calculation
    struct DimConfig {
        int dim0, dim1, dim2;
        int dims_product;
        int workload_nodes;
        
        std::string description() const {
            return "dims=[" + std::to_string(dim0) + "," + std::to_string(dim1) + "," + std::to_string(dim2) + "], " +
                   "product=" + std::to_string(dims_product) + ", " +
                   "workload=" + std::to_string(workload_nodes);
        }
    };
};

TEST_F(WorkloadDimsMismatchTest, WorkloadEqualsProduct) {
    // Scenario 1: workload_nodes == dims_product (normal case)
    DimConfig config = {4, 2, 2, 16, 16};  // dims=[4,2,2], workload=16
    
    std::cout << "\n=== Scenario 1: Workload EQUALS dims product ===" << std::endl;
    std::cout << config.description() << std::endl;
    
    // Test dimension 0 (Local): offset=1, total_nodes=4
    int offset = 1;
    int total_nodes_in_dim = config.dim0;
    
    bool all_valid = true;
    for (int workload_id = 0; workload_id < config.workload_nodes; workload_id++) {
        int logical_index = (workload_id % (offset * total_nodes_in_dim)) / offset;
        int stride = offset;
        int start = workload_id - logical_index * stride;
        
        BinaryTree tree;
        tree.init(BinaryTree::TreeType::RootMin, total_nodes_in_dim, start, stride);
        
        int self_id = tree.get_self_id(workload_id);
        if (self_id == -1) {
            all_valid = false;
            std::cout << "  ERROR: workload_id=" << workload_id 
                      << " not valid in tree (start=" << start 
                      << ", stride=" << stride << ")" << std::endl;
        }
    }
    
    EXPECT_TRUE(all_valid) << "All workload nodes should map to valid tree nodes";
}

TEST_F(WorkloadDimsMismatchTest, WorkloadLessThanProduct) {
    // Scenario 2: workload_nodes < dims_product (underutilization)
    DimConfig config = {4, 2, 2, 16, 12};  // dims=[4,2,2], workload=12 < 16
    
    std::cout << "\n=== Scenario 2: Workload LESS THAN dims product ===" << std::endl;
    std::cout << config.description() << std::endl;
    std::cout << "This represents underutilization: not all logical topology slots are used" << std::endl;
    
    // Test dimension 0 (Local): offset=1, total_nodes=4
    int offset = 1;
    int total_nodes_in_dim = config.dim0;
    
    bool all_valid = true;
    for (int workload_id = 0; workload_id < config.workload_nodes; workload_id++) {
        int logical_index = (workload_id % (offset * total_nodes_in_dim)) / offset;
        int stride = offset;
        int start = workload_id - logical_index * stride;
        
        BinaryTree tree;
        tree.init(BinaryTree::TreeType::RootMin, total_nodes_in_dim, start, stride);
        
        int self_id = tree.get_self_id(workload_id);
        if (self_id == -1) {
            all_valid = false;
            std::cout << "  ERROR: workload_id=" << workload_id 
                      << " not valid in tree" << std::endl;
        }
    }
    
    EXPECT_TRUE(all_valid) << "Workload nodes should still map correctly even if < dims product";
    
    std::cout << "  Result: All " << config.workload_nodes << " workload nodes mapped successfully" << std::endl;
    std::cout << "  Note: " << (config.dims_product - config.workload_nodes) 
              << " logical slots are unused" << std::endl;
}

TEST_F(WorkloadDimsMismatchTest, WorkloadGreaterThanProduct) {
    // Scenario 3: workload_nodes > dims_product (overflow)
    DimConfig config = {4, 2, 2, 16, 20};  // dims=[4,2,2], workload=20 > 16
    
    std::cout << "\n=== Scenario 3: Workload GREATER THAN dims product ===" << std::endl;
    std::cout << config.description() << std::endl;
    std::cout << "This represents overflow: more workload nodes than logical topology slots" << std::endl;
    
    // Test dimension 0 (Local): offset=1, total_nodes=4
    int offset = 1;
    int total_nodes_in_dim = config.dim0;
    
    int valid_count = 0;
    int invalid_count = 0;
    
    for (int workload_id = 0; workload_id < config.workload_nodes; workload_id++) {
        int logical_index = (workload_id % (offset * total_nodes_in_dim)) / offset;
        int stride = offset;
        int start = workload_id - logical_index * stride;
        
        BinaryTree tree;
        tree.init(BinaryTree::TreeType::RootMin, total_nodes_in_dim, start, stride);
        
        int self_id = tree.get_self_id(workload_id);
        if (self_id != -1) {
            valid_count++;
        } else {
            invalid_count++;
            std::cout << "  WARNING: workload_id=" << workload_id 
                      << " cannot map to tree (start=" << start 
                      << ", logical_index=" << logical_index 
                      << ", stride=" << stride << ")" << std::endl;
        }
    }
    
    std::cout << "  Result: " << valid_count << " valid, " 
              << invalid_count << " invalid mappings" << std::endl;
    
    // When workload > dims_product, the mapping wraps around (uses modulo)
    // All nodes can still map successfully, but some will share the same tree group
    // This is the current behavior - nodes reuse logical topology slots via modulo
    std::cout << "  Note: When workload > dims product, nodes wrap around and reuse topology slots" << std::endl;
    
    // Verify that all nodes can map (wrapping is allowed)
    EXPECT_EQ(valid_count, config.workload_nodes) 
        << "All workload nodes should map successfully (with wrapping)";
}

// =============================================================================
// Test 3: Real-World 16-GPU Scenario with dims=[4,2,2]
// =============================================================================

class RealWorld16GPUTest : public ::testing::Test {
protected:
    struct NodeMapping {
        int workload_id;
        int dim;
        int logical_index;
        int start;
        int stride;
        int self_physical_id;
        int parent_id;
        int left_child_id;
        int right_child_id;
    };
    
    void generate_mapping_table(int workload_nodes, int dim0, int dim1, int dim2, 
                                BinaryTree::TreeType tree_type, const std::string& tree_name) {
        std::vector<NodeMapping> mappings;
        int dims[3] = {dim0, dim1, dim2};
        
        // For each workload node, calculate its mapping in each dimension
        for (int workload_id = 0; workload_id < workload_nodes; workload_id++) {
            int offset = 1;
            
            for (int dim = 0; dim < 3; dim++) {
                int total_nodes_in_dim = dims[dim];
                int logical_index = (workload_id % (offset * total_nodes_in_dim)) / offset;
                int stride = offset;
                int start = workload_id - logical_index * stride;
                
                BinaryTree tree;
                tree.init(tree_type, total_nodes_in_dim, start, stride);
                
                int self_physical = tree.get_self_id(workload_id);
                int parent = tree.get_parent_id(self_physical);
                int left_child = tree.get_left_child_id(self_physical);
                int right_child = tree.get_right_child_id(self_physical);
                
                NodeMapping mapping;
                mapping.workload_id = workload_id;
                mapping.dim = dim;
                mapping.logical_index = logical_index;
                mapping.start = start;
                mapping.stride = stride;
                mapping.self_physical_id = self_physical;
                mapping.parent_id = parent;
                mapping.left_child_id = left_child;
                mapping.right_child_id = right_child;
                
                mappings.push_back(mapping);
                
                offset *= dims[dim];
            }
        }
        
        // Print table
        std::cout << "\n========================================" << std::endl;
        std::cout << "16-GPU Real-World Scenario: dims=[" << dim0 << "," << dim1 << "," << dim2 << "]" << std::endl;
        std::cout << "Tree Type: " << tree_name << std::endl;
        std::cout << "========================================" << std::endl;
        
        const char* dim_names[] = {"Local (dim0)", "Horizontal (dim1)", "Vertical (dim2)"};
        
        for (int dim = 0; dim < 3; dim++) {
            std::cout << "\n--- " << dim_names[dim] << " ---" << std::endl;
            std::cout << std::setw(10) << "WorkloadID" 
                      << std::setw(12) << "LogicalIdx"
                      << std::setw(8) << "Start"
                      << std::setw(8) << "Stride"
                      << std::setw(12) << "SelfPhysID"
                      << std::setw(10) << "Parent"
                      << std::setw(12) << "LeftChild"
                      << std::setw(12) << "RightChild"
                      << std::endl;
            std::cout << std::string(94, '-') << std::endl;
            
            for (const auto& m : mappings) {
                if (m.dim == dim) {
                    std::cout << std::setw(10) << m.workload_id
                              << std::setw(12) << m.logical_index
                              << std::setw(8) << m.start
                              << std::setw(8) << m.stride
                              << std::setw(12) << m.self_physical_id
                              << std::setw(10) << m.parent_id
                              << std::setw(12) << m.left_child_id
                              << std::setw(12) << m.right_child_id
                              << std::endl;
                }
            }
        }
        
        std::cout << std::endl;
    }
};

TEST_F(RealWorld16GPUTest, Generate16GPUMappingTableRootMin) {
    // Generate mapping table for RootMin tree type
    generate_mapping_table(16, 4, 2, 2, BinaryTree::TreeType::RootMin, "RootMin");
    EXPECT_TRUE(true);  // Always pass - just for table generation
}

TEST_F(RealWorld16GPUTest, Generate16GPUMappingTableRootMax) {
    // Generate mapping table for RootMax tree type
    generate_mapping_table(16, 4, 2, 2, BinaryTree::TreeType::RootMax, "RootMax");
    EXPECT_TRUE(true);  // Always pass - just for table generation
}

TEST_F(RealWorld16GPUTest, Verify16GPUTreeConnectivity) {
    // Verify that all 16 GPUs form connected trees in each dimension
    int dims[3] = {4, 2, 2};
    int workload_nodes = 16;
    
    for (int dim = 0; dim < 3; dim++) {
        std::set<int> all_tree_groups;
        int offset = 1;
        
        for (int d = 0; d < dim; d++) {
            offset *= dims[d];
        }
        
        // For this dimension, collect all tree groups
        for (int workload_id = 0; workload_id < workload_nodes; workload_id++) {
            int total_nodes_in_dim = dims[dim];
            int logical_index = (workload_id % (offset * total_nodes_in_dim)) / offset;
            int stride = offset;
            int start = workload_id - logical_index * stride;
            
            all_tree_groups.insert(start);
        }
        
        // Each tree group should be fully connected
        for (int start : all_tree_groups) {
            BinaryTree tree;
            tree.init(BinaryTree::TreeType::RootMin, dims[dim], start, offset);
            
            EXPECT_TRUE(is_tree_fully_connected(tree))
                << "Dim" << dim << " tree group starting at " << start << " is not connected";
        }
    }
}

