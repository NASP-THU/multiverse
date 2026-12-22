/*
 * Multi-Dimensional Binary Tree Topology Unit Tests
 * Tests for start/stride parameter support enabling multi-dimensional GPU topologies
 * 
 * Test Organization:
 * - BasicIDMappingTest: Test ID mapping correctness
 * - RowWiseGroupingTest: Test row-based grouping
 * - ColumnWiseGroupingTest: Test column-based grouping
 * - MatrixTopologyTest: Test various matrix dimensions
 * - TopologyGroupingVisualizationTest: Visualize grouping structures
 */
#include <gtest/gtest.h>
#include "../src/collective/binary_tree.hpp"
#include <vector>
#include <set>
#include <queue>
#include <iostream>
#include <tuple>

using namespace madEscape;

// =============================================================================
// Helper Functions
// =============================================================================

// Generate row grouping parameters for a matrix
// Returns: (start, stride, total_nodes)
std::tuple<int, int, int> generate_row_grouping_params(int rows, int cols, int row_idx) {
    (void)rows;  // Parameter kept for API symmetry with generate_col_grouping_params
    int start = row_idx * cols;
    int stride = 1;
    int total_nodes = cols;
    return std::make_tuple(start, stride, total_nodes);
}

// Generate column grouping parameters for a matrix
// Returns: (start, stride, total_nodes)
std::tuple<int, int, int> generate_col_grouping_params(int rows, int cols, int col_idx) {
    int start = col_idx;
    int stride = cols;
    int total_nodes = rows;
    return std::make_tuple(start, stride, total_nodes);
}

// Verify that all groups cover all IDs without overlap
bool verify_id_coverage(const std::vector<std::set<int>>& groups, int total_gpus) {
    std::set<int> all_ids;
    for (const auto& group : groups) {
        for (int id : group) {
            if (all_ids.count(id) > 0) {
                return false; // Overlap detected
            }
            all_ids.insert(id);
        }
    }
    return all_ids.size() == static_cast<size_t>(total_gpus);
}

// Collect all node IDs from a tree
std::set<int> collect_tree_node_ids(BinaryTree& tree) {
    std::set<int> ids;
    int start = tree.get_start();
    int stride = tree.get_stride();
    int total_nodes = tree.get_total_tree_nodes();
    
    for (int i = 0; i < total_nodes; i++) {
        ids.insert(start + i * stride);
    }
    return ids;
}

// Check if tree is fully connected from root
bool is_tree_connected(BinaryTree& tree) {
    int total_nodes = tree.get_total_tree_nodes();
    if (total_nodes == 0) return true;
    
    std::set<int> ids = collect_tree_node_ids(tree);
    std::set<int> reachable;
    std::queue<int> bfs_queue;
    
    // Find root
    int root_id = -1;
    for (int id : ids) {
        if (tree.get_node_type(id) == BinaryTree::Type::Root) {
            root_id = id;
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
    
    return reachable.size() == ids.size();
}

// =============================================================================
// Test Class 1: BasicIDMappingTest
// =============================================================================

class BasicIDMappingTest : public ::testing::Test {
protected:
    void SetUp() override {}
};

TEST_F(BasicIDMappingTest, ConsecutiveIDMapping) {
    // Test basic case: start=0, stride=1, nodes=8
    // Physical IDs: 0,1,2,3,4,5,6,7
    BinaryTree tree;
    tree.init(BinaryTree::TreeType::RootMin, 8, 0, 1);
    
    EXPECT_EQ(0, tree.get_start());
    EXPECT_EQ(1, tree.get_stride());
    EXPECT_EQ(8, tree.get_total_tree_nodes());
    
    // Verify tree structure is valid
    EXPECT_TRUE(is_tree_connected(tree));
}

TEST_F(BasicIDMappingTest, StrideIDMapping) {
    // Test stride case: start=0, stride=2, nodes=8
    // Physical IDs: 0,2,4,6,8,10,12,14
    BinaryTree tree;
    tree.init(BinaryTree::TreeType::RootMin, 8, 0, 2);
    
    EXPECT_EQ(0, tree.get_start());
    EXPECT_EQ(2, tree.get_stride());
    
    // Verify physical IDs are correct
    std::set<int> expected_ids = {0, 2, 4, 6, 8, 10, 12, 14};
    std::set<int> actual_ids = collect_tree_node_ids(tree);
    EXPECT_EQ(expected_ids, actual_ids);
    
    // Verify tree connectivity
    EXPECT_TRUE(is_tree_connected(tree));
}

TEST_F(BasicIDMappingTest, OffsetIDMapping) {
    // Test offset case: start=100, stride=1, nodes=8
    // Physical IDs: 100,101,102,103,104,105,106,107
    BinaryTree tree;
    tree.init(BinaryTree::TreeType::RootMin, 8, 100, 1);
    
    EXPECT_EQ(100, tree.get_start());
    EXPECT_EQ(1, tree.get_stride());
    
    // Verify physical IDs
    std::set<int> expected_ids = {100, 101, 102, 103, 104, 105, 106, 107};
    std::set<int> actual_ids = collect_tree_node_ids(tree);
    EXPECT_EQ(expected_ids, actual_ids);
    
    EXPECT_TRUE(is_tree_connected(tree));
}

TEST_F(BasicIDMappingTest, OffsetStrideIDMapping) {
    // Test combined case: start=10, stride=3, nodes=4
    // Physical IDs: 10,13,16,19
    BinaryTree tree;
    tree.init(BinaryTree::TreeType::RootMin, 4, 10, 3);
    
    EXPECT_EQ(10, tree.get_start());
    EXPECT_EQ(3, tree.get_stride());
    
    std::set<int> expected_ids = {10, 13, 16, 19};
    std::set<int> actual_ids = collect_tree_node_ids(tree);
    EXPECT_EQ(expected_ids, actual_ids);
    
    EXPECT_TRUE(is_tree_connected(tree));
}

// =============================================================================
// Test Class 2: RowWiseGroupingTest
// =============================================================================

class RowWiseGroupingTest : public ::testing::Test {
protected:
    void SetUp() override {}
};

TEST_F(RowWiseGroupingTest, RowGroupingFormula) {
    // Test 4x4 matrix row grouping formula
    int rows = 4, cols = 4;
    
    for (int row_idx = 0; row_idx < rows; row_idx++) {
        auto params = generate_row_grouping_params(rows, cols, row_idx);
        int start = std::get<0>(params);
        int stride = std::get<1>(params);
        int total_nodes = std::get<2>(params);
        
        // Verify formula correctness
        EXPECT_EQ(row_idx * cols, start) << "Row " << row_idx << " start calculation incorrect";
        EXPECT_EQ(1, stride) << "Row stride should be 1";
        EXPECT_EQ(cols, total_nodes) << "Row should have cols nodes";
    }
}

TEST_F(RowWiseGroupingTest, RowTreeIndependence) {
    // Verify different row trees have no overlapping IDs
    int rows = 4, cols = 4;
    std::vector<std::set<int>> row_groups;
    
    for (int row_idx = 0; row_idx < rows; row_idx++) {
        auto params = generate_row_grouping_params(rows, cols, row_idx);
        BinaryTree tree;
        tree.init(BinaryTree::TreeType::RootMin, std::get<2>(params), std::get<0>(params), std::get<1>(params));
        
        std::set<int> ids = collect_tree_node_ids(tree);
        row_groups.push_back(ids);
    }
    
    // Check no overlap between rows
    for (size_t i = 0; i < row_groups.size(); i++) {
        for (size_t j = i + 1; j < row_groups.size(); j++) {
            std::set<int> intersection;
            std::set_intersection(
                row_groups[i].begin(), row_groups[i].end(),
                row_groups[j].begin(), row_groups[j].end(),
                std::inserter(intersection, intersection.begin())
            );
            EXPECT_TRUE(intersection.empty()) << "Rows " << i << " and " << j << " have overlapping IDs";
        }
    }
}

TEST_F(RowWiseGroupingTest, RowTreeCoverage) {
    // Verify all row trees together cover all GPUs
    int rows = 4, cols = 4;
    int total_gpus = rows * cols;
    std::vector<std::set<int>> row_groups;
    
    for (int row_idx = 0; row_idx < rows; row_idx++) {
        auto params = generate_row_grouping_params(rows, cols, row_idx);
        BinaryTree tree;
        tree.init(BinaryTree::TreeType::RootMin, std::get<2>(params), std::get<0>(params), std::get<1>(params));
        
        row_groups.push_back(collect_tree_node_ids(tree));
    }
    
    EXPECT_TRUE(verify_id_coverage(row_groups, total_gpus)) << "Row trees don't cover all GPUs";
}

TEST_F(RowWiseGroupingTest, RowTreeConnectivity) {
    // Verify each row tree is fully connected
    int rows = 4, cols = 4;
    
    for (int row_idx = 0; row_idx < rows; row_idx++) {
        auto params = generate_row_grouping_params(rows, cols, row_idx);
        BinaryTree tree;
        tree.init(BinaryTree::TreeType::RootMin, std::get<2>(params), std::get<0>(params), std::get<1>(params));
        
        EXPECT_TRUE(is_tree_connected(tree)) << "Row " << row_idx << " tree is not connected";
    }
}

// =============================================================================
// Test Class 3: ColumnWiseGroupingTest
// =============================================================================

class ColumnWiseGroupingTest : public ::testing::Test {
protected:
    void SetUp() override {}
};

TEST_F(ColumnWiseGroupingTest, ColGroupingFormula) {
    // Test 4x4 matrix column grouping formula
    int rows = 4, cols = 4;
    
    for (int col_idx = 0; col_idx < cols; col_idx++) {
        auto params = generate_col_grouping_params(rows, cols, col_idx);
        int start = std::get<0>(params);
        int stride = std::get<1>(params);
        int total_nodes = std::get<2>(params);
        
        // Verify formula correctness
        EXPECT_EQ(col_idx, start) << "Column " << col_idx << " start calculation incorrect";
        EXPECT_EQ(cols, stride) << "Column stride should be cols";
        EXPECT_EQ(rows, total_nodes) << "Column should have rows nodes";
    }
}

TEST_F(ColumnWiseGroupingTest, ColTreeIndependence) {
    // Verify different column trees have no overlapping IDs
    int rows = 4, cols = 4;
    std::vector<std::set<int>> col_groups;
    
    for (int col_idx = 0; col_idx < cols; col_idx++) {
        auto params = generate_col_grouping_params(rows, cols, col_idx);
        BinaryTree tree;
        tree.init(BinaryTree::TreeType::RootMin, std::get<2>(params), std::get<0>(params), std::get<1>(params));
        
        std::set<int> ids = collect_tree_node_ids(tree);
        col_groups.push_back(ids);
    }
    
    // Check no overlap between columns
    for (size_t i = 0; i < col_groups.size(); i++) {
        for (size_t j = i + 1; j < col_groups.size(); j++) {
            std::set<int> intersection;
            std::set_intersection(
                col_groups[i].begin(), col_groups[i].end(),
                col_groups[j].begin(), col_groups[j].end(),
                std::inserter(intersection, intersection.begin())
            );
            EXPECT_TRUE(intersection.empty()) << "Columns " << i << " and " << j << " have overlapping IDs";
        }
    }
}

TEST_F(ColumnWiseGroupingTest, ColTreeCoverage) {
    // Verify all column trees together cover all GPUs
    int rows = 4, cols = 4;
    int total_gpus = rows * cols;
    std::vector<std::set<int>> col_groups;
    
    for (int col_idx = 0; col_idx < cols; col_idx++) {
        auto params = generate_col_grouping_params(rows, cols, col_idx);
        BinaryTree tree;
        tree.init(BinaryTree::TreeType::RootMin, std::get<2>(params), std::get<0>(params), std::get<1>(params));
        
        col_groups.push_back(collect_tree_node_ids(tree));
    }
    
    EXPECT_TRUE(verify_id_coverage(col_groups, total_gpus)) << "Column trees don't cover all GPUs";
}

TEST_F(ColumnWiseGroupingTest, ColTreeConnectivity) {
    // Verify each column tree is fully connected
    int rows = 4, cols = 4;
    
    for (int col_idx = 0; col_idx < cols; col_idx++) {
        auto params = generate_col_grouping_params(rows, cols, col_idx);
        BinaryTree tree;
        tree.init(BinaryTree::TreeType::RootMin, std::get<2>(params), std::get<0>(params), std::get<1>(params));
        
        EXPECT_TRUE(is_tree_connected(tree)) << "Column " << col_idx << " tree is not connected";
    }
}

// =============================================================================
// Test Class 4: MatrixTopologyTest
// =============================================================================

class MatrixTopologyTest : public ::testing::Test {
protected:
    void test_matrix_topology(int rows, int cols) {
        int total_gpus = rows * cols;
        
        // Test row-wise grouping
        std::vector<std::set<int>> row_groups;
        for (int row_idx = 0; row_idx < rows; row_idx++) {
            auto params = generate_row_grouping_params(rows, cols, row_idx);
            BinaryTree tree;
            tree.init(BinaryTree::TreeType::RootMin, std::get<2>(params), std::get<0>(params), std::get<1>(params));
            row_groups.push_back(collect_tree_node_ids(tree));
            EXPECT_TRUE(is_tree_connected(tree)) << rows << "x" << cols << " Row " << row_idx << " not connected";
        }
        EXPECT_TRUE(verify_id_coverage(row_groups, total_gpus)) 
            << rows << "x" << cols << " row groups don't cover all GPUs";
        
        // Test column-wise grouping
        std::vector<std::set<int>> col_groups;
        for (int col_idx = 0; col_idx < cols; col_idx++) {
            auto params = generate_col_grouping_params(rows, cols, col_idx);
            BinaryTree tree;
            tree.init(BinaryTree::TreeType::RootMin, std::get<2>(params), std::get<0>(params), std::get<1>(params));
            col_groups.push_back(collect_tree_node_ids(tree));
            EXPECT_TRUE(is_tree_connected(tree)) << rows << "x" << cols << " Col " << col_idx << " not connected";
        }
        EXPECT_TRUE(verify_id_coverage(col_groups, total_gpus)) 
            << rows << "x" << cols << " column groups don't cover all GPUs";
    }
};

TEST_F(MatrixTopologyTest, SquareMatrix_2x2) {
    test_matrix_topology(2, 2);
}

TEST_F(MatrixTopologyTest, SquareMatrix_4x4) {
    test_matrix_topology(4, 4);
}

TEST_F(MatrixTopologyTest, SquareMatrix_8x8) {
    test_matrix_topology(8, 8);
}

TEST_F(MatrixTopologyTest, RectMatrix_4x8) {
    test_matrix_topology(4, 8);
}

TEST_F(MatrixTopologyTest, RectMatrix_8x4) {
    test_matrix_topology(8, 4);
}

// =============================================================================
// Test Class 5: TopologyGroupingVisualizationTest
// =============================================================================

class TopologyGroupingVisualizationTest : public ::testing::Test {
protected:
    void visualize_row_grouping(int rows, int cols) {
        std::cout << "\n=== Row-wise Grouping: " << rows << "x" << cols << " Matrix ===" << std::endl;
        std::cout << "Number of groups: " << rows << std::endl;
        std::cout << "Nodes per group: " << cols << std::endl << std::endl;
        
        for (int row_idx = 0; row_idx < rows; row_idx++) {
            auto params = generate_row_grouping_params(rows, cols, row_idx);
            int start = std::get<0>(params);
            int stride = std::get<1>(params);
            int total_nodes = std::get<2>(params);
            
            BinaryTree tree;
            tree.init(BinaryTree::TreeType::RootMin, total_nodes, start, stride);
            
            std::cout << "  Row " << row_idx << ": start=" << start << ", stride=" << stride 
                      << ", nodes=" << total_nodes << std::endl;
            std::cout << "    Physical IDs: [";
            
            std::set<int> ids = collect_tree_node_ids(tree);
            bool first = true;
            for (int id : ids) {
                if (!first) std::cout << ", ";
                std::cout << id;
                first = false;
            }
            std::cout << "]" << std::endl;
            
            // Find root
            int root_id = -1;
            for (int id : ids) {
                if (tree.get_node_type(id) == BinaryTree::Type::Root) {
                    root_id = id;
                    break;
                }
            }
            std::cout << "    Root: " << root_id << std::endl;
        }
        
        std::cout << std::endl;
    }
    
    void visualize_col_grouping(int rows, int cols) {
        std::cout << "\n=== Column-wise Grouping: " << rows << "x" << cols << " Matrix ===" << std::endl;
        std::cout << "Number of groups: " << cols << std::endl;
        std::cout << "Nodes per group: " << rows << std::endl << std::endl;
        
        for (int col_idx = 0; col_idx < cols; col_idx++) {
            auto params = generate_col_grouping_params(rows, cols, col_idx);
            int start = std::get<0>(params);
            int stride = std::get<1>(params);
            int total_nodes = std::get<2>(params);
            
            BinaryTree tree;
            tree.init(BinaryTree::TreeType::RootMin, total_nodes, start, stride);
            
            std::cout << "  Col " << col_idx << ": start=" << start << ", stride=" << stride 
                      << ", nodes=" << total_nodes << std::endl;
            std::cout << "    Physical IDs: [";
            
            std::set<int> ids = collect_tree_node_ids(tree);
            bool first = true;
            for (int id : ids) {
                if (!first) std::cout << ", ";
                std::cout << id;
                first = false;
            }
            std::cout << "]" << std::endl;
            
            // Find root
            int root_id = -1;
            for (int id : ids) {
                if (tree.get_node_type(id) == BinaryTree::Type::Root) {
                    root_id = id;
                    break;
                }
            }
            std::cout << "    Root: " << root_id << std::endl;
        }
        
        std::cout << std::endl;
    }
};

TEST_F(TopologyGroupingVisualizationTest, VisualizeRowGrouping) {
    visualize_row_grouping(4, 4);
    visualize_row_grouping(4, 8);
    EXPECT_TRUE(true); // Always pass - just for visualization
}

TEST_F(TopologyGroupingVisualizationTest, VisualizeColGrouping) {
    visualize_col_grouping(4, 4);
    visualize_col_grouping(8, 4);
    EXPECT_TRUE(true); // Always pass - just for visualization
}

