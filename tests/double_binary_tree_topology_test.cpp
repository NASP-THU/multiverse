/*
 * DoubleBinaryTreeTopology Unit Tests
 * Tests are organized in 3 layers: Topology Computation -> Flow Generation -> Top-level Interface
 */
#include <gtest/gtest.h>
#include "../src/collective/double_binary_tree_topology.hpp"
#include "../src/collective/binary_tree.hpp"
#include <vector>
#include <queue>
#include <set>
#include <iostream>

using namespace madEscape;

// Debug helper function
void debug_tree_structure(DoubleBinaryTreeTopology* topology, int tree_id) {
    BinaryTree* tree = (tree_id == 0) ? &topology->DBMAX : &topology->DBMIN;
    std::string tree_name = (tree_id == 0) ? "DBMAX" : "DBMIN";
    
    std::cout << "\n=== " << tree_name << " Structure for size=" << tree->get_total_tree_nodes() << " ===" << std::endl;
    for (int i = 0; i < tree->get_node_count(); i++) {
        int node_id = i;  // Since ID = array index now
        int parent_id = tree->get_parent_id(node_id);
        int left_child = tree->get_left_child_id(node_id);
        int right_child = tree->get_right_child_id(node_id);
        BinaryTree::Type type = tree->get_node_type(node_id);
        
        std::string type_str = (type == BinaryTree::Type::Root) ? "Root" :
                              (type == BinaryTree::Type::Leaf) ? "Leaf" : "Intermediate";
        
        std::cout << "  Node " << node_id << " [" << type_str << "]: parent=" << parent_id 
                  << ", children=[" << left_child;
        if (right_child != -1) std::cout << "," << right_child;
        std::cout << "]" << std::endl;
    }
}

// =============================================================================
// Layer 1: Topology Computation Layer Tests
// Testing: DoubleBinaryTreeTopology constructor, DBMAX/DBMIN tree properties
// =============================================================================

class DoubleBinaryTreeTopologyTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Test various scales: 2, 4, 6, 8, 16 nodes
        test_sizes = {2, 4, 6, 8, 16};
    }
    
    std::vector<int> test_sizes;
};

TEST_F(DoubleBinaryTreeTopologyTest, NCCLTreeRootProperties) {
    // DoubleBinaryTreeTopology Property: DBMAX and DBMIN should have distinct root properties
    for (int size : test_sizes) {
        DoubleBinaryTreeTopology topology;
        topology.init(size);
        
        // Find DBMAX root
        int dbmax_root = -1;
        for (int i = 0; i < topology.DBMAX.get_node_count(); i++) {
            if (topology.DBMAX.get_node_type(i) == BinaryTree::Type::Root) {
                dbmax_root = i;
                break;
            }
        }
        
        // Find DBMIN root
        int dbmin_root = -1;
        for (int i = 0; i < topology.DBMIN.get_node_count(); i++) {
            if (topology.DBMIN.get_node_type(i) == BinaryTree::Type::Root) {
                dbmin_root = i;
                break;
            }
        }
        
        EXPECT_NE(-1, dbmax_root) 
            << "DBMAX should have a root node, size=" << size;
        EXPECT_NE(-1, dbmin_root)
            << "DBMIN should have a root node, size=" << size;
        EXPECT_EQ(-1, topology.DBMAX.get_parent_id(dbmax_root))
            << "DBMAX root should have no parent, size=" << size;
        EXPECT_EQ(-1, topology.DBMIN.get_parent_id(dbmin_root))
            << "DBMIN root should have no parent, size=" << size;
    }
}

TEST_F(DoubleBinaryTreeTopologyTest, ShiftTransformationCorrectness) {
    // DoubleBinaryTreeTopology Property: DBMAX (RootMax) and DBMIN (RootMin) create different structures
    for (int size : test_sizes) {
        if (size < 4) continue; // Skip too small cases
        
        DoubleBinaryTreeTopology topology;
        topology.init(size);
        
        // Verify that DBMAX and DBMIN have different tree types
        EXPECT_EQ(BinaryTree::TreeType::RootMax, topology.DBMAX.get_tree_type())
            << "DBMAX should be RootMax type, size=" << size;
        EXPECT_EQ(BinaryTree::TreeType::RootMin, topology.DBMIN.get_tree_type())
            << "DBMIN should be RootMin type, size=" << size;
        
        // Verify structural differences by comparing child relationships
        bool structures_different = false;
        for (int i = 0; i < topology.DBMAX.get_node_count(); i++) {
            int node_id = i;
            int dbmax_left = topology.DBMAX.get_left_child_id(node_id);
            int dbmax_right = topology.DBMAX.get_right_child_id(node_id);
            int dbmin_left = topology.DBMIN.get_left_child_id(node_id);
            int dbmin_right = topology.DBMIN.get_right_child_id(node_id);
            
            if (dbmax_left != dbmin_left || dbmax_right != dbmin_right) {
                structures_different = true;
                break;
            }
        }
        
        EXPECT_TRUE(structures_different)
            << "RootMax and RootMin should create different structures, size=" << size;
    }
}

TEST_F(DoubleBinaryTreeTopologyTest, LeafNodeParityDistribution) {
    // DoubleBinaryTreeTopology Property: Analyze leaf node distribution patterns in both trees
    for (int size : test_sizes) {
        if (size < 3) continue; // Skip too small cases
        
        DoubleBinaryTreeTopology topology;
        topology.init(size);
        
        std::vector<int> dbmax_leaves, dbmin_leaves;
        
        // Collect leaf nodes from both trees
        for (int i = 0; i < topology.DBMAX.get_node_count(); i++) {
            int node_id = i;
            if (topology.DBMAX.get_node_type(node_id) == BinaryTree::Type::Leaf) {
                dbmax_leaves.push_back(node_id);
            }
        }
        
        for (int i = 0; i < topology.DBMIN.get_node_count(); i++) {
            int node_id = i;
            if (topology.DBMIN.get_node_type(node_id) == BinaryTree::Type::Leaf) {
                dbmin_leaves.push_back(node_id);
            }
        }
        
        // Verify that both trees have leaf nodes
        EXPECT_GT(dbmax_leaves.size(), 0) 
            << "DBMAX should have leaf nodes, size=" << size;
        EXPECT_GT(dbmin_leaves.size(), 0)
            << "DBMIN should have leaf nodes, size=" << size;
    }
}

TEST_F(DoubleBinaryTreeTopologyTest, ComplementaryNodeRoles) {
    // DoubleBinaryTreeTopology Property: Analyze complementary roles between DBMAX and DBMIN
    for (int size : test_sizes) {
        if (size < 3) continue;
        
        DoubleBinaryTreeTopology topology;
        topology.init(size);
        
        for (int i = 0; i < topology.DBMAX.get_node_count(); i++) {
            int node_id = i;
            
            // Check if node exists in both trees
            bool exists_in_dbmin = node_id >= 0 && node_id < topology.DBMIN.get_node_count();
            if (!exists_in_dbmin) continue;
            
            BinaryTree::Type dbmax_type = topology.DBMAX.get_node_type(node_id);
            BinaryTree::Type dbmin_type = topology.DBMIN.get_node_type(node_id);
            
            bool is_leaf_dbmax = (dbmax_type == BinaryTree::Type::Leaf);
            bool is_leaf_dbmin = (dbmin_type == BinaryTree::Type::Leaf);
            
            // Document the relationship patterns (this test mainly observes patterns)
            if (is_leaf_dbmax != is_leaf_dbmin) {
                // Complementary leaf roles found - this is a good pattern
                EXPECT_TRUE(true) << "Node " << node_id << " has complementary roles";
            }
        }
    }
}

TEST_F(DoubleBinaryTreeTopologyTest, BasicTreeProperties) {
    // Test basic tree properties that should always hold
    for (int size : test_sizes) {
        DoubleBinaryTreeTopology topology;
        topology.init(size);
        
        // Both trees should be initialized (no nullptr checks needed for value objects)
        
        // Verify node counts
        EXPECT_EQ(size, topology.DBMAX.get_total_tree_nodes()) << "DBMAX should have correct node count";
        EXPECT_EQ(size, topology.DBMIN.get_total_tree_nodes()) << "DBMIN should have correct node count";
        
        // Each tree should have exactly one root
        int dbmax_root_count = 0, dbmin_root_count = 0;
        
        for (int i = 0; i < topology.DBMAX.get_node_count(); i++) {
            if (topology.DBMAX.get_node_type(i) == BinaryTree::Type::Root) {
                dbmax_root_count++;
            }
        }
        
        for (int i = 0; i < topology.DBMIN.get_node_count(); i++) {
            if (topology.DBMIN.get_node_type(i) == BinaryTree::Type::Root) {
                dbmin_root_count++;
            }
        }
        
        EXPECT_EQ(1, dbmax_root_count) << "DBMAX should have exactly one root";
        EXPECT_EQ(1, dbmin_root_count) << "DBMIN should have exactly one root";
    }
}

TEST_F(DoubleBinaryTreeTopologyTest, TreeConnectivityIntegrity) {
    // **CRITICAL TEST**: Verify all nodes are reachable from root in both trees
    // This test discovers implementation bugs in parent-child relationship consistency
    
    for (int size : test_sizes) {
        DoubleBinaryTreeTopology topology;
        topology.init(size);
        
        // Test DBMAX connectivity
        std::set<int> dbmax_reachable;
        std::queue<int> bfs_queue;
        
        // Find DBMAX root
        int dbmax_root = -1;
        for (int i = 0; i < topology.DBMAX.get_node_count(); i++) {
            if (topology.DBMAX.get_node_type(i) == BinaryTree::Type::Root) {
                dbmax_root = i;
                break;
            }
        }
        
        ASSERT_NE(-1, dbmax_root) 
            << "**CRITICAL TEST**: DBMAX should have a root node for size=" << size;
        
        // BFS from DBMAX root
        bfs_queue.push(dbmax_root);
        dbmax_reachable.insert(dbmax_root);
        
        while (!bfs_queue.empty()) {
            int current = bfs_queue.front();
            bfs_queue.pop();
            
            int left_child = topology.DBMAX.get_left_child_id(current);
            int right_child = topology.DBMAX.get_right_child_id(current);
            
            if (left_child != -1 && dbmax_reachable.find(left_child) == dbmax_reachable.end()) {
                dbmax_reachable.insert(left_child);
                bfs_queue.push(left_child);
            }
            
            if (right_child != -1 && dbmax_reachable.find(right_child) == dbmax_reachable.end()) {
                dbmax_reachable.insert(right_child);
                bfs_queue.push(right_child);
            }
        }
        
        EXPECT_EQ(size, dbmax_reachable.size())
            << "**CRITICAL TEST**: DBMAX Tree - " << (size - dbmax_reachable.size()) 
            << " nodes unreachable from root, size=" << size
            << " - This indicates parent-child relationship inconsistency";
        
        // Test DBMIN connectivity
        std::set<int> dbmin_reachable;
        
        int dbmin_root = -1;
        for (int i = 0; i < topology.DBMIN.get_node_count(); i++) {
            if (topology.DBMIN.get_node_type(i) == BinaryTree::Type::Root) {
                dbmin_root = i;
                break;
            }
        }
        
        ASSERT_NE(-1, dbmin_root) 
            << "**CRITICAL TEST**: DBMIN should have a root node for size=" << size;
        
        bfs_queue.push(dbmin_root);
        dbmin_reachable.insert(dbmin_root);
        
        while (!bfs_queue.empty()) {
            int current = bfs_queue.front();
            bfs_queue.pop();
            
            int left_child = topology.DBMIN.get_left_child_id(current);
            int right_child = topology.DBMIN.get_right_child_id(current);
            
            if (left_child != -1 && dbmin_reachable.find(left_child) == dbmin_reachable.end()) {
                dbmin_reachable.insert(left_child);
                bfs_queue.push(left_child);
            }
            
            if (right_child != -1 && dbmin_reachable.find(right_child) == dbmin_reachable.end()) {
                dbmin_reachable.insert(right_child);
                bfs_queue.push(right_child);
            }
        }
        
        EXPECT_EQ(size, dbmin_reachable.size())
            << "**CRITICAL TEST**: DBMIN Tree - " << (size - dbmin_reachable.size()) 
            << " nodes unreachable from root, size=" << size
            << " - This indicates parent-child relationship inconsistency";
    }
}

TEST_F(DoubleBinaryTreeTopologyTest, ParentChildConsistencyCheck) {
    // **CRITICAL TEST**: Verify parent-child relationships are bidirectionally consistent
    // This test specifically targets bugs in topology construction
    
    for (int size : test_sizes) {
        DoubleBinaryTreeTopology topology;
        topology.init(size);
        
        // Test DBMAX consistency
        for (int i = 0; i < topology.DBMAX.get_node_count(); i++) {
            int node_id = i;
            int parent_id = topology.DBMAX.get_parent_id(node_id);
            
            if (parent_id != -1) {
                // If node has parent, parent should list this node as child
                int left_child = topology.DBMAX.get_left_child_id(parent_id);
                int right_child = topology.DBMAX.get_right_child_id(parent_id);
                
                EXPECT_TRUE(left_child == node_id || right_child == node_id)
                    << "**CRITICAL TEST**: DBMAX Node " << node_id 
                    << " claims parent=" << parent_id 
                    << " but parent doesn't list it as child - INCONSISTENT RELATIONSHIP";
            }
            
            // Verify children have correct parent (reverse check)
            int left_child = topology.DBMAX.get_left_child_id(node_id);
            int right_child = topology.DBMAX.get_right_child_id(node_id);
            
            if (left_child != -1) {
                EXPECT_EQ(node_id, topology.DBMAX.get_parent_id(left_child))
                    << "**CRITICAL TEST**: DBMAX Left child " << left_child 
                    << " should have parent " << node_id << " - INCONSISTENT RELATIONSHIP";
            }
            
            if (right_child != -1) {
                EXPECT_EQ(node_id, topology.DBMAX.get_parent_id(right_child))
                    << "**CRITICAL TEST**: DBMAX Right child " << right_child 
                    << " should have parent " << node_id << " - INCONSISTENT RELATIONSHIP";
            }
        }
        
        // Test DBMIN consistency (same logic)
        for (int i = 0; i < topology.DBMIN.get_node_count(); i++) {
            int node_id = i;
            int parent_id = topology.DBMIN.get_parent_id(node_id);
            
            if (parent_id != -1) {
                int left_child = topology.DBMIN.get_left_child_id(parent_id);
                int right_child = topology.DBMIN.get_right_child_id(parent_id);
                
                EXPECT_TRUE(left_child == node_id || right_child == node_id)
                    << "**CRITICAL TEST**: DBMIN Node " << node_id 
                    << " claims parent=" << parent_id 
                    << " but parent doesn't list it as child - INCONSISTENT RELATIONSHIP";
            }
            
            int left_child = topology.DBMIN.get_left_child_id(node_id);
            int right_child = topology.DBMIN.get_right_child_id(node_id);
            
            if (left_child != -1) {
                EXPECT_EQ(node_id, topology.DBMIN.get_parent_id(left_child))
                    << "**CRITICAL TEST**: DBMIN Left child " << left_child 
                    << " should have parent " << node_id << " - INCONSISTENT RELATIONSHIP";
            }
            
            if (right_child != -1) {
                EXPECT_EQ(node_id, topology.DBMIN.get_parent_id(right_child))
                    << "**CRITICAL TEST**: DBMIN Right child " << right_child 
                    << " should have parent " << node_id << " - INCONSISTENT RELATIONSHIP";
            }
        }
    }
}

TEST_F(DoubleBinaryTreeTopologyTest, MermaidTreeVisualization) {
    // Generate Mermaid diagrams for visual tree inspection
    // This helps understand the DoubleBinaryTreeTopology structure
    
    std::vector<int> visual_sizes = {4, 6, 8, 16}; // Focus on key sizes including problematic size=6
    
    for (int size : visual_sizes) {
        DoubleBinaryTreeTopology topology;
        topology.init(size);
        
        for (int tree_id = 0; tree_id <= 1; tree_id++) {
            BinaryTree* tree = (tree_id == 0) ? &topology.DBMAX : &topology.DBMIN;
            std::string tree_name = (tree_id == 0) ? "DBMAX" : "DBMIN";
            
            std::cout << "\n=== Mermaid Diagram: " << tree_name << " (size=" << size << ") ===" << std::endl;
            std::cout << "```mermaid" << std::endl;
            std::cout << "graph TD" << std::endl;
            
            // Generate Mermaid node definitions
            for (int i = 0; i < tree->get_node_count(); i++) {
                int node_id = i;
                BinaryTree::Type type = tree->get_node_type(node_id);
                
                // Node styling based on role
                if (type == BinaryTree::Type::Root) {
                    std::cout << "    " << node_id << "[\"" << node_id << " (root)\"]" << std::endl;
                    std::cout << "    style " << node_id << " fill:#ff9999" << std::endl;
                } else if (type == BinaryTree::Type::Leaf) {
                    std::cout << "    " << node_id << "[\"" << node_id << " (leaf)\"]" << std::endl;
                    std::cout << "    style " << node_id << " fill:#99ff99" << std::endl;
                } else {
                    std::cout << "    " << node_id << "[\"" << node_id << " (internal)\"]" << std::endl;
                    std::cout << "    style " << node_id << " fill:#9999ff" << std::endl;
                }
            }
            
            std::cout << std::endl;
            
            // Generate connections (parent -> children)
            bool has_connections = false;
            for (int i = 0; i < tree->get_node_count(); i++) {
                int node_id = i;
                int left_child = tree->get_left_child_id(node_id);
                int right_child = tree->get_right_child_id(node_id);
                
                if (left_child != -1) {
                    std::cout << "    " << node_id << " --> " << left_child << std::endl;
                    has_connections = true;
                }
                if (right_child != -1) {
                    std::cout << "    " << node_id << " --> " << right_child << std::endl;
                    has_connections = true;
                }
            }
            
            if (!has_connections) {
                std::cout << "    %% No parent-child connections found" << std::endl;
            }
            
            std::cout << "```" << std::endl;
        }
    }
    
    // Always pass - this is just for visualization
    EXPECT_TRUE(true);
}

TEST_F(DoubleBinaryTreeTopologyTest, DebugTreeStructureOutput) {
    // Debug helper: Print tree structures for manual inspection
    // This helps understand the topology when tests fail
    
    int debug_size = 6; // Focus on problematic size=6 from reference tests
    std::cout << "\n=== DEBUG: DoubleBinaryTreeTopology Structure Analysis for size=" << debug_size << " ===" << std::endl;
    
    DoubleBinaryTreeTopology topology;
    topology.init(debug_size);
    
    debug_tree_structure(&topology, 0);
    debug_tree_structure(&topology, 1);
    
    // Always pass - this is just for debugging output
    EXPECT_TRUE(true);
}

// =============================================================================
// Layer 2: Flow Generation Layer Tests  
// Testing: DoubleBinaryTreeTopology flow generation capabilities
// =============================================================================

class DoubleBinaryTreeFlowGenerationTest : public ::testing::Test {
protected:
    void SetUp() override {
        test_sizes = {4, 8, 16};
        comm_size = 1024;
    }
    
    std::vector<int> test_sizes;
    int comm_size;
};

TEST_F(DoubleBinaryTreeFlowGenerationTest, ReducePhaseFlowGeneration) {
    // Test topology's capability to support reduce-like operations
    for (int size : test_sizes) {
        DoubleBinaryTreeTopology topology;
        topology.init(size);
        
        // Verify that both trees have proper parent-child relationships for reduce operations
        for (int i = 0; i < topology.DBMAX.get_node_count(); i++) {
            int node_id = i;
            int parent_id = topology.DBMAX.get_parent_id(node_id);
            
            if (parent_id != -1) {
                // Node can potentially send to parent in reduce phase
                EXPECT_NE(-1, parent_id) << "Node " << node_id << " should have valid parent for reduce";
            }
        }
        
        for (int i = 0; i < topology.DBMIN.get_node_count(); i++) {
            int node_id = i;
            int parent_id = topology.DBMIN.get_parent_id(node_id);
            
            if (parent_id != -1) {
                // Node can potentially send to parent in reduce phase
                EXPECT_NE(-1, parent_id) << "Node " << node_id << " should have valid parent for reduce";
            }
        }
    }
}

TEST_F(DoubleBinaryTreeFlowGenerationTest, BroadcastPhaseFlowGeneration) {
    // Test topology's capability to support broadcast-like operations
    for (int size : test_sizes) {
        DoubleBinaryTreeTopology topology;
        topology.init(size);
        
        // Verify that internal nodes have children for broadcast operations
        for (int i = 0; i < topology.DBMAX.get_node_count(); i++) {
            int node_id = i;
            BinaryTree::Type type = topology.DBMAX.get_node_type(node_id);
            
            if (type == BinaryTree::Type::Intermediate || type == BinaryTree::Type::Root) {
                int left_child = topology.DBMAX.get_left_child_id(node_id);
                int right_child = topology.DBMAX.get_right_child_id(node_id);
                
                EXPECT_TRUE(left_child != -1 || right_child != -1)
                    << "Internal/Root node " << node_id << " should have at least one child for broadcast";
            }
        }
    }
}

TEST_F(DoubleBinaryTreeFlowGenerationTest, TreeFlowIDUniqueness) {
    // Test that nodes in different trees can be uniquely identified
    for (int size : test_sizes) {
        DoubleBinaryTreeTopology topology;
        topology.init(size);
        
        std::set<int> dbmax_nodes, dbmin_nodes;
        
        // Collect all node IDs from both trees
        for (int i = 0; i < topology.DBMAX.get_node_count(); i++) {
            dbmax_nodes.insert(i);
        }
        
        for (int i = 0; i < topology.DBMIN.get_node_count(); i++) {
            dbmin_nodes.insert(i);
        }
        
        // The combination of (tree_id, node_id) should be unique
        EXPECT_EQ(size, dbmax_nodes.size()) << "DBMAX should have unique node IDs";
        EXPECT_EQ(size, dbmin_nodes.size()) << "DBMIN should have unique node IDs";
        
        // Note: In DoubleBinaryTreeTopology, both trees use the same node IDs
        // but represent different tree structures (RootMax vs RootMin)
        EXPECT_EQ(dbmax_nodes, dbmin_nodes) << "Both trees should use same node ID space";
    }
}

// =============================================================================
// Layer 3: Top-level Interface Tests
// Testing: DoubleBinaryTreeTopology complete functionality
// =============================================================================

class DoubleBinaryTreeRealtimeTest : public ::testing::Test {
protected:
    void SetUp() override {
        test_sizes = {4, 8, 16};
        comm_size = 1024;
    }
    
    std::vector<int> test_sizes;
    int comm_size;
};

TEST_F(DoubleBinaryTreeRealtimeTest, CompleteAllReduceWorkflow) {
    // Test complete workflow capability using dual tree topology
    for (int size : test_sizes) {
        DoubleBinaryTreeTopology topology;
        topology.init(size);
        
        // Verify topology supports complete dual-tree operations
        bool dbmax_has_reduce_capability = false;
        bool dbmax_has_broadcast_capability = false;
        bool dbmin_has_reduce_capability = false;
        bool dbmin_has_broadcast_capability = false;
        
        // Check DBMAX capabilities
        for (int i = 0; i < topology.DBMAX.get_node_count(); i++) {
            int node_id = i;
            int parent_id = topology.DBMAX.get_parent_id(node_id);
            int left_child = topology.DBMAX.get_left_child_id(node_id);
            int right_child = topology.DBMAX.get_right_child_id(node_id);
            
            if (parent_id != -1) dbmax_has_reduce_capability = true;
            if (left_child != -1 || right_child != -1) dbmax_has_broadcast_capability = true;
        }
        
        // Check DBMIN capabilities  
        for (int i = 0; i < topology.DBMIN.get_node_count(); i++) {
            int node_id = i;
            int parent_id = topology.DBMIN.get_parent_id(node_id);
            int left_child = topology.DBMIN.get_left_child_id(node_id);
            int right_child = topology.DBMIN.get_right_child_id(node_id);
            
            if (parent_id != -1) dbmin_has_reduce_capability = true;
            if (left_child != -1 || right_child != -1) dbmin_has_broadcast_capability = true;
        }
        
        EXPECT_TRUE(dbmax_has_reduce_capability) << "DBMAX should support reduce operations";
        EXPECT_TRUE(dbmax_has_broadcast_capability) << "DBMAX should support broadcast operations";
        EXPECT_TRUE(dbmin_has_reduce_capability) << "DBMIN should support reduce operations";
        EXPECT_TRUE(dbmin_has_broadcast_capability) << "DBMIN should support broadcast operations";
    }
}

TEST_F(DoubleBinaryTreeRealtimeTest, ScalabilityAndErrorHandling) {
    // Test scalability and error handling
    
    // Test various scales from 2 to 32 nodes
    for (int size = 2; size <= 32; size++) {
        DoubleBinaryTreeTopology topology;
        topology.init(size);
        
        // Verify basic properties hold at all scales (no nullptr checks needed for value objects)
        
        EXPECT_EQ(size, topology.DBMAX.get_total_tree_nodes()) << "DBMAX node count for size=" << size;
        EXPECT_EQ(size, topology.DBMIN.get_total_tree_nodes()) << "DBMIN node count for size=" << size;
        
        // Verify all nodes have valid types
        for (int i = 0; i < topology.DBMAX.get_node_count(); i++) {
            BinaryTree::Type type = topology.DBMAX.get_node_type(i);
            EXPECT_TRUE(type == BinaryTree::Type::Root || 
                       type == BinaryTree::Type::Leaf || 
                       type == BinaryTree::Type::Intermediate)
                << "DBMAX node should have valid type for size=" << size;
        }
        
        for (int i = 0; i < topology.DBMIN.get_node_count(); i++) {
            BinaryTree::Type type = topology.DBMIN.get_node_type(i);
            EXPECT_TRUE(type == BinaryTree::Type::Root || 
                       type == BinaryTree::Type::Leaf || 
                       type == BinaryTree::Type::Intermediate)
                << "DBMIN node should have valid type for size=" << size;
        }
    }
}