set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

add_executable(multiverse_tests
    double_binary_tree_topology_test.cpp
    multi_dim_binary_tree_test.cpp
    additional_tree_tests.cpp
    ../src/collective/double_binary_tree_topology.cpp
    ../src/collective/binary_tree.cpp
)

target_link_libraries(multiverse_tests
    gtest_main
    madrona_common
    madrona_core
)

include(GoogleTest)
gtest_discover_tests(multiverse_tests)
