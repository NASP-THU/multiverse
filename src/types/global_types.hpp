#pragma once

#include <madrona/components.hpp>
#include <madrona/math.hpp>
#include <madrona/physics.hpp>
#include <madrona/rand.hpp>
#include <madrona/render/ecs.hpp>

//-----------------FOR All SYSTEM------------------------------
// 0 SYS 1 NET 2 MIX
#define DEV_MODE 1

// simple-log-mode，should set SYS_LOG 0
#define SIMPLE_LOG_MODE 1
// SYS LOG，should set SIMPLE_LOG_MODE 0
#define SYS_LOG 1


// detail log
// // simple-log-mode，should set SYS_LOG 0
// #define SIMPLE_LOG_MODE 0
// // SYS LOG，should set SIMPLE_LOG_MODE 0
// #define SYS_LOG 1

#define SYS_LOG_SPECIAL 0

// TREE_LOG_MODE: Controls Tree collective communication logging
//   0 = Silent (no tree logs)
//   1 = Target NPU only (controlled by SYS_LOG_TARGET_NODE)
//   2 = All NPUs (no restriction)
#define TREE_LOG_MODE 2

// Helper macro: evaluates to true when Tree log should be printed for given npu_id
#define SHOULD_LOG_TREE(npu_id) \
    (TREE_LOG_MODE == 2 || (TREE_LOG_MODE == 1 && SYS_LOG_TARGET_NODE == (npu_id)))

#define SYS_LOG_TARGET_NODE 0
#define SYS_LOG_ENABLED_LIMIT_COMM_SIZE_DURATION 1
// 3M/3K
#define SYS_LOG_LIMIT_COMM_SIZE 50000//3000000

#define SCALE_RATIO 1//3000000

#define MAX_SKIP_NODE_ID 1

// v1 has bugs. src or recv is not correct.
#define CHAKARA_VERSION 1

// NET LOG
// #define PRINT_PKT_LOG 1
// #define PRINT_SYS_LOG 1
// #define PRINT_CC_LOG 1
// #define PRINT_SEND_RECV_PKT_LOG 1
// #define PRINT_PKT_PATH_LOG 1
// #define ENABLE_PKT_PATH_RECORD 1
// #define PRINT_SWITCH_DELAY_LOG 1
// #define PRINT_QUEUE_LENGTH_LOG 1
// #define ENABLE_RANDOM_DROP 1



//TEST
#define TEST_RING_TOPO_LOG_FOR_CPU_ONLY 0
// WORK WITH SYS_LOG_TARGET_NODE 
#define TEST_RING_COLLECTIVE_COMM_LOG_FOR_CPU_ONLY 0

#define TEST_CHAKRA_NODE_LOG_FOR_CPU_ONLY 1

#define TEST_ALL_RING_COLLECTIVE_COMM_LOG_FOR_CPU_ONLY 1
#define TEST_ALL_TREE_COLLECTIVE_COMM_LOG_FOR_CPU_ONLY 1
