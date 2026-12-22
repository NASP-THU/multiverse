# Unit Tests

Unit tests for the multiverse-dev project, based on the GoogleTest framework.

## Quick Start

```bash
# Run all tests from the project root directory
./run_tests.sh

# Run specific test suites
./run_tests.sh DoubleBinaryTreeTopologyTest         # DBT topology computation layer tests
./run_tests.sh DoubleBinaryTreeFlowGenerationTest   # DBT flow generation layer tests  
./run_tests.sh DoubleBinaryTreeRealtimeTest         # DBT top-level interface tests
./run_tests.sh MatrixTopologyTest                   # Matrix topology tests
./run_tests.sh OddSizeTreeTest                      # Odd-size tree tests

# Run specific tests
./run_tests.sh DoubleBinaryTreeTopologyTest LeafNodeParityDistribution
./run_tests.sh MatrixTopologyTest SquareMatrix_4x4
```

## Test Files

- `dbt_test.cpp` - **Double Binary Tree (DBT) algorithm tests** (multi-layer architecture)
- `CMakeLists.txt` - Test build configuration

## Test Statistics

```bash
[==========] Running 43 tests from 11 test suites.
[  PASSED  ] 43 tests.
[  FAILED  ] 0 tests.
```

## Test Suites Overview

| Test Suite | Tests | Description |
|------------|-------|-------------|
| DoubleBinaryTreeTopologyTest | 9 | DBT topology computation layer |
| DoubleBinaryTreeFlowGenerationTest | 3 | DBT flow generation layer |
| DoubleBinaryTreeRealtimeTest | 2 | DBT top-level interface |
| BasicIDMappingTest | 4 | Basic ID mapping verification |
| RowWiseGroupingTest | 4 | Row-wise grouping tests |
| ColumnWiseGroupingTest | 4 | Column-wise grouping tests |
| MatrixTopologyTest | 5 | Matrix topology tests |
| TopologyGroupingVisualizationTest | 2 | Topology grouping visualization |
| OddSizeTreeTest | 4 | Odd-size tree topology tests |
| WorkloadDimsMismatchTest | 3 | Workload and dims mismatch scenarios |
| RealWorld16GPUTest | 3 | Real-world 16-GPU scenario mapping |

## DBT Algorithm Tests (Three-Layer Architecture)

### Layer 1: Topology Computation Layer Tests
Testing core functions: `get_nccl_level`, `get_nccl_parent`, `get_nccl_children`

```bash
./run_tests.sh DoubleBinaryTreeTopologyTest NCCLTreeRootProperties         # Tree root node verification
./run_tests.sh DoubleBinaryTreeTopologyTest ShiftTransformationCorrectness # Tree1 shift transformation 
./run_tests.sh DoubleBinaryTreeTopologyTest LeafNodeParityDistribution     # NCCL leaf node rules
./run_tests.sh DoubleBinaryTreeTopologyTest ComplementaryNodeRoles         # Node role complementarity
./run_tests.sh DoubleBinaryTreeTopologyTest BasicTreeProperties            # Basic tree properties
./run_tests.sh DoubleBinaryTreeTopologyTest TreeConnectivityIntegrity      # Tree connectivity verification
./run_tests.sh DoubleBinaryTreeTopologyTest ParentChildConsistencyCheck    # Parent-child consistency
./run_tests.sh DoubleBinaryTreeTopologyTest MermaidTreeVisualization       # Mermaid tree diagram
./run_tests.sh DoubleBinaryTreeTopologyTest DebugTreeStructureOutput       # Debug tree structure output
```

### Layer 2: Flow Generation Layer Tests  
Testing: `generate_node_sysflows_direct`

```bash
./run_tests.sh DoubleBinaryTreeFlowGenerationTest ReducePhaseFlowGeneration    # REDUCE phase flows
./run_tests.sh DoubleBinaryTreeFlowGenerationTest BroadcastPhaseFlowGeneration # BROADCAST phase flows
./run_tests.sh DoubleBinaryTreeFlowGenerationTest TreeFlowIDUniqueness         # Flow ID generation
```

### Layer 3: Top-Level Interface Tests
Testing: `compute_node_sysflows_realtime`

```bash
./run_tests.sh DoubleBinaryTreeRealtimeTest CompleteAllReduceWorkflow   # End-to-end workflow
./run_tests.sh DoubleBinaryTreeRealtimeTest ScalabilityAndErrorHandling # Multi-scale validation
```

## Matrix Topology Tests

### Basic ID Mapping Tests
```bash
./run_tests.sh BasicIDMappingTest ConsecutiveIDMapping    # Consecutive ID mapping
./run_tests.sh BasicIDMappingTest StrideIDMapping         # Stride-based ID mapping
./run_tests.sh BasicIDMappingTest OffsetIDMapping         # Offset ID mapping
./run_tests.sh BasicIDMappingTest OffsetStrideIDMapping   # Combined offset and stride mapping
```

### Grouping Tests
```bash
./run_tests.sh RowWiseGroupingTest      # Row-wise grouping (4 tests)
./run_tests.sh ColumnWiseGroupingTest   # Column-wise grouping (4 tests)
```

### Matrix Topology Tests
```bash
./run_tests.sh MatrixTopologyTest SquareMatrix_2x2   # 2x2 square matrix
./run_tests.sh MatrixTopologyTest SquareMatrix_4x4   # 4x4 square matrix
./run_tests.sh MatrixTopologyTest SquareMatrix_8x8   # 8x8 square matrix
./run_tests.sh MatrixTopologyTest RectMatrix_4x8     # 4x8 rectangular matrix
./run_tests.sh MatrixTopologyTest RectMatrix_8x4     # 8x4 rectangular matrix
```

## Special Scenario Tests

### Odd-Size Tree Tests
```bash
./run_tests.sh OddSizeTreeTest OddSizeConnectivity          # Odd-size connectivity
./run_tests.sh OddSizeTreeTest OddSizeParentChildConsistency # Parent-child consistency
./run_tests.sh OddSizeTreeTest OddSizeRootUniqueness         # Root uniqueness
./run_tests.sh OddSizeTreeTest OddSizeVisualization          # Odd-size visualization
```

### Workload/Dims Mismatch Tests
```bash
./run_tests.sh WorkloadDimsMismatchTest WorkloadEqualsProduct      # Workload equals dims product
./run_tests.sh WorkloadDimsMismatchTest WorkloadLessThanProduct    # Workload less than product
./run_tests.sh WorkloadDimsMismatchTest WorkloadGreaterThanProduct # Workload greater than product
```

### Real-World 16-GPU Tests
```bash
./run_tests.sh RealWorld16GPUTest Generate16GPUMappingTableRootMin  # RootMin mapping table
./run_tests.sh RealWorld16GPUTest Generate16GPUMappingTableRootMax  # RootMax mapping table
./run_tests.sh RealWorld16GPUTest Verify16GPUTreeConnectivity       # 16-GPU tree connectivity
```

## Issues Discovered and Fixed by Tests

**Previously Found Bugs (All Fixed):**
- **Tree Connectivity Bug**: At size=6, some nodes were unreachable from the root node -> **FIXED**
- **Parent-Child Relationship Inconsistency**: `get_parent_id()` and `get_child_id()` returned inconsistent relationships -> **FIXED**
- **ID Space Inconsistency**: `comm_src` used unmapped IDs while `comm_dst` used mapped IDs -> **FIXED**

**Fix Solutions:**
1. Improved ID conversion logic in `compute_node_relations()`
2. Optimized NCCL space transformation (RootMax mirror/shift) implementation
3. Added `get_self_id()` method to ensure ID space consistency

**Visual Debugging**: Run `./run_tests.sh DoubleBinaryTreeTopologyTest MermaidTreeVisualization` to generate Mermaid-format tree structure diagrams.

## Manual Execution

If the script doesn't work, you can run manually:

```bash
cd build
cmake -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON -DMADRONA_ENABLE_TESTS=ON ..
make multiverse_tests
./tests/multiverse_tests
```

## Value of Unit Tests

This test system successfully:
- **Discovered specific algorithm implementation bugs**  
- **Located the root cause of problems** (inconsistent parent-child relationships)  
- **Provided clear error reports** and debugging information  
- **Offered verification tools for subsequent fixes**  

This is exactly the value of excellent unit tests!
