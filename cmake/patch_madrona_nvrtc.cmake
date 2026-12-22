# Keep the pinned Madrona dependency compatible with CUDA 12.6.
# Only the auxiliary PTX pass changes; main-kernel optimization is unchanged.
set(_mv_cuda_exec "${CMAKE_CURRENT_LIST_DIR}/../external/madrona/src/mw/cuda_exec.cpp")
if(NOT EXISTS "${_mv_cuda_exec}")
    message(FATAL_ERROR "Initialize the Madrona submodule before configuring Multiverse.")
endif()
file(READ "${_mv_cuda_exec}" _mv_cuda_source)
set(_mv_old [=[    // No way to disable optimizations in nvrtc besides enabling debug mode
    fast_compile_flags.push_back("-G");]=])
set(_mv_new [=[    // Auxiliary PTX is used only to discover kernel symbols.
    // CUDA 12.6 rejects debug IR generated with -G for CUDA atomics.
    // Keep this pass optimized independently of the main kernel's opt mode.
    fast_compile_flags.push_back("-dopt=on");]=])
string(FIND "${_mv_cuda_source}" "${_mv_old}" _mv_old_index)
string(FIND "${_mv_cuda_source}" "${_mv_new}" _mv_new_index)
if(NOT _mv_old_index EQUAL -1)
    string(REPLACE "${_mv_old}" "${_mv_new}" _mv_cuda_source "${_mv_cuda_source}")
    file(WRITE "${_mv_cuda_exec}" "${_mv_cuda_source}")
    message(STATUS "Applied Madrona auxiliary PTX compatibility fix")
elseif(_mv_new_index EQUAL -1)
    message(FATAL_ERROR "Madrona auxiliary PTX source differs from the supported version; review the compatibility patch.")
endif()
unset(_mv_cuda_exec)
unset(_mv_cuda_source)
unset(_mv_old)
unset(_mv_new)
unset(_mv_old_index)
unset(_mv_new_index)
