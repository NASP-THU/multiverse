#cmake_minimum_required(VERSION 3.18 FATAL_ERROR)
#cmake_policy(VERSION 3.18)
#include("${CMAKE_CURRENT_SOURCE_DIR}/external/madrona/cmake/madrona_init.cmake")

#project(Madrona3DExample LANGUAGES C CXX)

#include(setup)
#include(dependencies)

#add_subdirectory(external)
#add_subdirectory(src)


cmake_minimum_required(VERSION 3.18 FATAL_ERROR)
cmake_policy(VERSION 3.18)
include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/patch_madrona_nvrtc.cmake")
include("${CMAKE_CURRENT_SOURCE_DIR}/external/madrona/cmake/madrona_init.cmake")

project(Madrona3DExample LANGUAGES C CXX)

include(setup)
include(dependencies)

add_subdirectory(external)
add_subdirectory(src)

# Add tests subdirectory (optional, controlled by BUILD_TESTING)
option(BUILD_TESTING "Build unit tests" OFF)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
