#!/bin/bash
set -e
# ============================================================
# 配置参数：直接在这里修改参数值
# ============================================================
DIM0=8
DIM1=9
DIM2=2
NPU_NUM=144
DEV_MODE=0 # 0 = SYS, 1 = NET, 2 = MIX

# Collective communication algorithm selection: Ring / Tree
COLL_ALL_REDUCE=Tree
COLL_REDUCE=Ring
COLL_ALL_GATHER=Ring
COLL_GATHER=Ring
COLL_SCATTER=Ring
COLL_BROADCAST=Ring
COLL_ALL_TO_ALL=Ring
COLL_REDUCE_SCATTER=Ring
COLL_REDUCE_SCATTER_BLOCK=Ring
COLL_BARRIER=Ring
DIM1=16
DIM2=8
NPU_NUM=1024
DEV_MODE=1 # 0 = SYS, 1 = NET, 2 = MIX

num_env=1
gpu_id=0
fattree_K=16
cc_method=0 #0 = DCQCN, 1 = DCTCP, 2 = TIMELY, 3 = HPCC(TBD), 4 = CREDIT

#topology_file="./input/network/topo_144_1_200_1000.txt"  # Default topology file
topology_file="./input/network/fattree_16_1024g_8gps_100Gbps_H100_no_scale_up"
#topology_file="./input/network/spectrumx_1024gpu"
# topology_file="./input/network/topo_rail_1024_8_chain.txt"
# topology_file="./input/network/fattree_16_1024g_8gps_100Gbps_H100_with_scale_up"
# topology_file="./input/network/fattree_4_16g_2gps_100Gbps_H100_with_scale_up"
# topology_file="./input/network/fattree_4_16g_2gps_100Gbps_H100_no_scale_up"
# topology_file="./input/network/topo_120_1_100_1000.txt"
# topology_file="./input/network/topo_rail_32_8.txt"
# topo="multiverse_rail_128gpus-net_bw100_with_no_nvs_chain.txt"
# topo="16node_1switch.txt"
# topology_file="./input/network/${topo}"
# workload_path="./json/128gpus-tp4-pp2-dp16-vpp2-gbs64-mbs1-hid_size12288-seq_len2048-json-comm_scale100-comp_scale100"
# workload_path="./json/3456gpus-tp32-pp3-dp36-vpp2-gbs216-mbs1-hidden_size128-seq_length128-json"
workload_path="./sim_workload"
num_updates=99999 # max step number 


# ============================================================
# 参数校验
# ============================================================
SCRIPT_DIR_CHECK="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

# 1) NPU_NUM 必须等于 DIM0 * DIM1 * DIM2
EXPECTED_NPU=$((DIM0 * DIM1 * DIM2))
if [ "$NPU_NUM" -ne "$EXPECTED_NPU" ]; then
    echo "ERROR: NPU_NUM($NPU_NUM) != DIM0($DIM0) * DIM1($DIM1) * DIM2($DIM2) = $EXPECTED_NPU" >&2
    exit 1
fi

# 2) DEV_MODE 必须为 0, 1, 2
case "$DEV_MODE" in
    0|1|2) ;;
    *)
        echo "ERROR: DEV_MODE($DEV_MODE) 无效, 必须为 0(SYS), 1(NET), 2(MIX)" >&2
        exit 1
        ;;
esac

# 3) 检查拓扑文件是否存在 (Python 从 scripts/ 目录运行, topology_file 相对于 scripts/)
RESOLVED_TOPO="$SCRIPT_DIR_CHECK/scripts/$topology_file"
if [ ! -f "$RESOLVED_TOPO" ]; then
    echo "ERROR: 拓扑文件不存在: $RESOLVED_TOPO" >&2
    echo "  (topology_file=$topology_file)" >&2
    exit 1
fi

# 4) 当 DEV_MODE=0(SYS) 或 DEV_MODE=2(MIX) 时, 需要 workload 数据
if [ "$DEV_MODE" -eq 0 ] || [ "$DEV_MODE" -eq 2 ]; then
    # Python 中路径解析: os.path.join(scripts_dir, "input", workload_path)
    RESOLVED_WORKLOAD="$SCRIPT_DIR_CHECK/scripts/input/$workload_path"
    if [ ! -d "$RESOLVED_WORKLOAD" ]; then
        echo "ERROR: workload 目录不存在: $RESOLVED_WORKLOAD" >&2
        echo "  (workload_path=$workload_path)" >&2
        echo "  可用的 workload 目录:" >&2
        ls "$SCRIPT_DIR_CHECK/scripts/input/workload/" 2>/dev/null | head -20 | sed 's/^/    /' >&2
        exit 1
    fi

    # 5) 检查 workload 目录中的 JSON 文件数量是否与 NPU_NUM 匹配
    JSON_COUNT=$(find "$RESOLVED_WORKLOAD" -maxdepth 1 -name '*.json' | wc -l)
    if [ "$JSON_COUNT" -eq 0 ]; then
        echo "ERROR: workload 目录中没有 JSON 文件: $RESOLVED_WORKLOAD" >&2
        exit 1
    fi
    if [ "$JSON_COUNT" -ne "$NPU_NUM" ]; then
        echo "WARNING: workload JSON 文件数量($JSON_COUNT) != NPU_NUM($NPU_NUM)" >&2
        echo "  目录: $RESOLVED_WORKLOAD" >&2
        echo "  (可能导致部分 NPU 无有效数据, 模拟会空转)" >&2
    fi
fi

# 6) 检查关键源文件是否存在
for f in "$SCRIPT_DIR_CHECK/scripts/train_with_topo_fib_transfer.py" \
         "$SCRIPT_DIR_CHECK/src/types/llm_sys_types.hpp" \
         "$SCRIPT_DIR_CHECK/src/types/global_types.hpp"; do
    if [ ! -f "$f" ]; then
        echo "ERROR: 关键文件不存在: $f" >&2
        exit 1
    fi
done

# 7) 检查 build 目录是否存在
if [ ! -d "$SCRIPT_DIR_CHECK/build" ]; then
    echo "ERROR: build 目录不存在: $SCRIPT_DIR_CHECK/build" >&2
    echo "  请先运行 cmake 构建" >&2
    exit 1
fi

echo "✓ 参数校验全部通过"
echo ""

# ============================================================
# Convert collective algorithm name to number (Ring=0, Tree=1)
# ============================================================
coll_to_num() {
    local name="$1"
    local field="$2"
    case "$name" in
        Ring|ring|RING) echo 0 ;;
        Tree|tree|TREE) echo 1 ;;
        *)
            echo "ERROR: Invalid collective algorithm '$name' for $field (must be Ring or Tree)" >&2
            exit 1
            ;;
    esac
}

COLL_ALL_REDUCE_NUM=$(coll_to_num "$COLL_ALL_REDUCE" "COLL_ALL_REDUCE")
COLL_REDUCE_NUM=$(coll_to_num "$COLL_REDUCE" "COLL_REDUCE")
COLL_ALL_GATHER_NUM=$(coll_to_num "$COLL_ALL_GATHER" "COLL_ALL_GATHER")
COLL_GATHER_NUM=$(coll_to_num "$COLL_GATHER" "COLL_GATHER")
COLL_SCATTER_NUM=$(coll_to_num "$COLL_SCATTER" "COLL_SCATTER")
COLL_BROADCAST_NUM=$(coll_to_num "$COLL_BROADCAST" "COLL_BROADCAST")
COLL_ALL_TO_ALL_NUM=$(coll_to_num "$COLL_ALL_TO_ALL" "COLL_ALL_TO_ALL")
COLL_REDUCE_SCATTER_NUM=$(coll_to_num "$COLL_REDUCE_SCATTER" "COLL_REDUCE_SCATTER")
COLL_REDUCE_SCATTER_BLOCK_NUM=$(coll_to_num "$COLL_REDUCE_SCATTER_BLOCK" "COLL_REDUCE_SCATTER_BLOCK")
COLL_BARRIER_NUM=$(coll_to_num "$COLL_BARRIER" "COLL_BARRIER")

echo "========== 配置参数 =========="
echo "dim0: $DIM0"
echo "dim1: $DIM1"
echo "dim2: $DIM2"
echo "npu_num: $NPU_NUM"
echo "ALL_REDUCE:           $COLL_ALL_REDUCE ($COLL_ALL_REDUCE_NUM)"
echo "REDUCE:               $COLL_REDUCE ($COLL_REDUCE_NUM)"
echo "ALL_GATHER:           $COLL_ALL_GATHER ($COLL_ALL_GATHER_NUM)"
echo "GATHER:               $COLL_GATHER ($COLL_GATHER_NUM)"
echo "SCATTER:              $COLL_SCATTER ($COLL_SCATTER_NUM)"
echo "BROADCAST:            $COLL_BROADCAST ($COLL_BROADCAST_NUM)"
echo "ALL_TO_ALL:           $COLL_ALL_TO_ALL ($COLL_ALL_TO_ALL_NUM)"
echo "REDUCE_SCATTER:       $COLL_REDUCE_SCATTER ($COLL_REDUCE_SCATTER_NUM)"
echo "REDUCE_SCATTER_BLOCK: $COLL_REDUCE_SCATTER_BLOCK ($COLL_REDUCE_SCATTER_BLOCK_NUM)"
echo "BARRIER:              $COLL_BARRIER ($COLL_BARRIER_NUM)"
echo "============================="

# ============================================================
# 替换文件中的值
# ============================================================
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PYTHON_SCRIPT="$SCRIPT_DIR/scripts/train_with_topo_fib_transfer.py"
CPP_MGR="$SCRIPT_DIR/src/mgr.cpp"
HPP_TYPES="$SCRIPT_DIR/src/types/llm_sys_types.hpp"
GLOBAL_TYPES="$SCRIPT_DIR/src/types/global_types.hpp"

# 备份原始文件（可选，如果需要恢复）
# cp "$PYTHON_SCRIPT" "${PYTHON_SCRIPT}.bak"
# cp "$CPP_MGR" "${CPP_MGR}.bak"
# cp "$HPP_TYPES" "${HPP_TYPES}.bak"

# 替换 scripts/train_with_topo_fib_transfer.py 中的 ring_dim0, ring_dim1, ring_dim2
if [ -f "$PYTHON_SCRIPT" ]; then
    # 替换 ring_dim0（匹配 "    ring_dim0 = 数字" 格式）
    sed -i "s/^\([[:space:]]*ring_dim0[[:space:]]*=[[:space:]]*\)[0-9]*/\1$DIM0/" "$PYTHON_SCRIPT"
    # 替换 ring_dim1
    sed -i "s/^\([[:space:]]*ring_dim1[[:space:]]*=[[:space:]]*\)[0-9]*/\1$DIM1/" "$PYTHON_SCRIPT"
    # 替换 ring_dim2
    sed -i "s/^\([[:space:]]*ring_dim2[[:space:]]*=[[:space:]]*\)[0-9]*/\1$DIM2/" "$PYTHON_SCRIPT"
    # 替换 npu_num（匹配 "    npu_num=数字" 格式，保留后面的注释）
    sed -i "s/^\([[:space:]]*npu_num[[:space:]]*=[[:space:]]*\)[0-9]*/\1$NPU_NUM/" "$PYTHON_SCRIPT"
    # sed -i "s/^\([[:space:]]*npu_num=\)[0-9]*\(.*\)/\1$NPU_NUM\2/" "$PYTHON_SCRIPT"
    # Replace collective communication algorithm values (longer names first to avoid partial match)
    sed -i "s/^\([[:space:]]*REDUCE_SCATTER_BLOCK[[:space:]]*=[[:space:]]*\)[0-9]*/\1$COLL_REDUCE_SCATTER_BLOCK_NUM/" "$PYTHON_SCRIPT"
    sed -i "s/^\([[:space:]]*REDUCE_SCATTER[[:space:]]*=[[:space:]]*\)[0-9]*/\1$COLL_REDUCE_SCATTER_NUM/" "$PYTHON_SCRIPT"
    sed -i "s/^\([[:space:]]*ALL_REDUCE[[:space:]]*=[[:space:]]*\)[0-9]*/\1$COLL_ALL_REDUCE_NUM/" "$PYTHON_SCRIPT"
    sed -i "s/^\([[:space:]]*ALL_GATHER[[:space:]]*=[[:space:]]*\)[0-9]*/\1$COLL_ALL_GATHER_NUM/" "$PYTHON_SCRIPT"
    sed -i "s/^\([[:space:]]*ALL_TO_ALL[[:space:]]*=[[:space:]]*\)[0-9]*/\1$COLL_ALL_TO_ALL_NUM/" "$PYTHON_SCRIPT"
    sed -i "s/^\([[:space:]]*REDUCE[[:space:]]*=[[:space:]]*\)[0-9]*/\1$COLL_REDUCE_NUM/" "$PYTHON_SCRIPT"
    sed -i "s/^\([[:space:]]*GATHER[[:space:]]*=[[:space:]]*\)[0-9]*/\1$COLL_GATHER_NUM/" "$PYTHON_SCRIPT"
    sed -i "s/^\([[:space:]]*SCATTER[[:space:]]*=[[:space:]]*\)[0-9]*/\1$COLL_SCATTER_NUM/" "$PYTHON_SCRIPT"
    sed -i "s/^\([[:space:]]*BROADCAST[[:space:]]*=[[:space:]]*\)[0-9]*/\1$COLL_BROADCAST_NUM/" "$PYTHON_SCRIPT"
    sed -i "s/^\([[:space:]]*BARRIER[[:space:]]*=[[:space:]]*\)[0-9]*/\1$COLL_BARRIER_NUM/" "$PYTHON_SCRIPT"
    echo "✓ 已更新 $PYTHON_SCRIPT"
else
    echo "警告: 未找到 $PYTHON_SCRIPT"
fi

# 替换 src/mgr.cpp 中的第二个参数 128
# if [ -f "$CPP_MGR" ]; then
#     # 匹配 {impl_->cfg.numWorlds, 128, 400000} 中的 128（保留前面的空格和格式）
#     sed -i "s/\(impl_->cfg\.numWorlds,[[:space:]]*\)[0-9]*\(,[[:space:]]*40000\)/\1$NPU_NUM\2/" "$CPP_MGR"
#     echo "✓ 已更新 $CPP_MGR"
# else
#     echo "警告: 未找到 $CPP_MGR"
# fi

# 替换 src/types/llm_sys_types.hpp 中的 NPU_NUM
if [ -f "$HPP_TYPES" ]; then
    sed -i "s/^#define[[:space:]]*NPU_NUM[[:space:]]*[0-9]*/#define NPU_NUM $NPU_NUM/" "$HPP_TYPES"
    echo "✓ 已更新 $HPP_TYPES"
else
    echo "警告: 未找到 $HPP_TYPES"
fi

# 替换 src/types/global_types.hpp 中的 DEV_MODE
if [ -f "$GLOBAL_TYPES" ]; then
    sed -i "s/^#define[[:space:]]*DEV_MODE[[:space:]]*[0-9]*/#define DEV_MODE $DEV_MODE/" "$GLOBAL_TYPES"
    echo "✓ 已更新 $GLOBAL_TYPES"
else
    echo "警告: 未找到 $GLOBAL_TYPES"
fi

echo ""

# GPU Memory and Debug Environment Variables
# export MADRONA_MWGPU_DEVICE_HEAP_SIZE=17179869184  # 16GB GPU heap
export MADRONA_MWGPU_FORCE_DEBUG=1                 # Disable debug mode for better performance  
# export CUDA_VISIBLE_DEVICES=0                      # Use only GPU 0

# Debug options (uncomment if needed)
export MADRONA_MWGPU_VERBOSE_COMPILE=1
# export CUDA_LAUNCH_BLOCKING=1

# export MADRONA_MWGPU_DEVICE_HEAP_SIZE=4679869184

# echo "=== GPU Memory Settings ==="
# echo "MADRONA_MWGPU_DEVICE_HEAP_SIZE: $MADRONA_MWGPU_DEVICE_HEAP_SIZE bytes"
# echo "CUDA_VISIBLE_DEVICES: $CUDA_VISIBLE_DEVICES"
# echo "=========================="

# Cache file paths (recommended to keep stable)
# export MADRONA_MWGPU_KERNEL_CACHE="$(pwd)/build/mw_megakernel_cache.bin"
# export MADRONA_BVH_KERNEL_CACHE="$(pwd)/build/mw_bvh_cache.bin"

# export MADRONA_MWGPU_KERNEL_CACHE="$(pwd)/.cache/mw_megakernel_cache.bin"
# export MADRONA_BVH_KERNEL_CACHE="$(pwd)/.cache/mw_bvh_cache.bin"

# optional: debug compile output
export MADRONA_MWGPU_VERBOSE_COMPILE=1

# optional: fast compile during development (sacrifice runtime performance)
export MADRONA_MWGPU_FORCE_DEBUG=1

# avoid redundant compilation
unset MADRONA_MWGPU_ENABLE_PGO


## synchronous mode, runtime
# export CUDA_LAUNCH_BLOCKING=1

export MADRONA_MWGPU_VERBOSE_HOSTALLOC=1

## runtime
# export MADRONA_MWGPU_INIT_THREADS=32



# # show link log
# export MADRONA_MWGPU_LINK_VERBOSE=1
# # detailed compile output
# export MADRONA_MWGPU_VERBOSE_COMPILE=1

cd ./build
#cmake ..
#cmake ..
# add debug flag
cmake -DCMAKE_BUILD_TYPE=Debug \
       -DCUDA_VERBOSE=ON \
       -DMADRONA_ENABLE_TRACING=ON \
       ..
cmake -DCMAKE_BUILD_TYPE=Debug \
       -DCUDA_VERBOSE=ON \
       -DMADRONA_ENABLE_TRACING=ON \
       ..

make -j 60
cd ../

pip install -e .

cd ./scripts/


###########################################################
# debug with gdb/cuda-gdb

# gpu
# cuda-gdb --args python train_with_topo_fib_transfer.py --num-worlds $num_env --num_updates $num_updates --ckpt-dir ../build/ckpts --gpu_id $gpu_id --fattree_K $fattree_K --cc_method $cc_method --topology-file $topology_file --workload-folder $workload_path --run_model 2 --gpu-sim 

# cpu
# gdb --args python3 train_with_topo_fib_transfer.py --num-worlds $num_env --num_updates $num_updates --ckpt-dir ../build/ckpts --gpu_id $gpu_id --fattree_K $fattree_K --cc_method $cc_method --topology-file $topology_file --workload-folder $workload_path --run_model 2 

# ============================================================
# CPU调试选项（取消注释其中一个）
# ============================================================

# 方法1: 使用gdb调试CPU版本（需要安装python-dbg或python3-dbg）
# gdb --args python3 train_with_topo_fib_transfer.py --num-worlds $num_env --num_updates $num_updates --ckpt-dir ../build/ckpts --gpu_id $gpu_id --fattree_K $fattree_K --cc_method $cc_method --topology-file $topology_file --workload-folder $workload_path --run_model 2

# 方法2: 使用Python内置调试器pdb（在代码中设置断点：import pdb; pdb.set_trace()）
# python3 -m pdb train_with_topo_fib_transfer.py --num-worlds $num_env --num_updates $num_updates --ckpt-dir ../build/ckpts --gpu_id $gpu_id --fattree_K $fattree_K --cc_method $cc_method --topology-file $topology_file --workload-folder $workload_path --run_model 2

# 方法3: 使用ipdb（更友好的交互式调试器，需要安装：pip install ipdb）
# python3 -m ipdb train_with_topo_fib_transfer.py --num-worlds $num_env --num_updates $num_updates --ckpt-dir ../build/ckpts --gpu_id $gpu_id --fattree_K $fattree_K --cc_method $cc_method --topology-file $topology_file --workload-folder $workload_path --run_model 2

# 方法4: 普通运行（无调试）
# python train_with_topo_fib_transfer.py --num-worlds $num_env --num_updates $num_updates --ckpt-dir ../build/ckpts --gpu_id $gpu_id --fattree_K $fattree_K --cc_method $cc_method --topology-file $topology_file
# cuda-gdb --args 
python3 train_with_topo_fib_transfer.py --num-worlds $num_env --num_updates $num_updates --ckpt-dir ../build/ckpts --gpu_id $gpu_id --fattree_K $fattree_K --cc_method $cc_method --topology-file $topology_file --workload-folder $workload_path --run_model $DEV_MODE > ep_all_to_all_log.log