# Multiverse: GPU-Accelerated Network Simulation

Multiverse simulates network communication and training workload DAGs. This guide separates **single communication operators** from **training iterations**.

All project paths below are relative to the repository. Run setup commands from the repository root and simulation commands from `scripts/`.

## 1. Requirements and setup

GPU execution requires Linux, an NVIDIA GPU, a compatible NVIDIA driver, CUDA 12.5 or newer, CMake 3.24 or newer, and a Python environment with PyTorch. CUDA 12.6 and CMake 3.27 have been used in the development environment.

```bash
git clone --branch credited_cc https://github.com/ShawnshanksGui/multiverse-dev.git
cd multiverse-dev
git submodule update --init --recursive

python3 -m venv .venv
source .venv/bin/activate
python -m pip install numpy torch

nvcc --version
cmake --version
nvidia-smi
```

Install a PyTorch build appropriate for your CUDA environment. The Madrona submodule uses an SSH URL; configure GitHub SSH access or change that submodule's local URL to HTTPS before initialization.

### Branch configuration

The entrypoint defines one default TP=8 / PP=16 / DP=8 configuration for 1024 ranks. Configure these values for your workload before running. The broader development mirror's runtime fixes are not included in this branch.

Check the entrypoint before building or running:

```bash
python -m py_compile scripts/train_with_topo_fib_transfer.py
```

Configure the following source values for the workload you intend to simulate:

| File | Configuration |
|---|---|
| `src/types/global_types.hpp` | Set `DEV_MODE` to `2` for MIX mode. |
| `src/types/llm_sys_types.hpp` | Set `NPU_NUM` to the number of participating ranks. |
| `scripts/train_with_topo_fib_transfer.py` | Set `ring_dim0`, `ring_dim1`, `ring_dim2`, and `npu_num`. |
| `scripts/train_with_topo_fib_transfer.py` | Set each required collective algorithm variable: `0` selects Ring, `1` selects Tree. |
| `src/types/common_types.hpp` | Check topology capacities, including `MAX_ONE_SW_PORT_NUM`, and link/time-step parameters. |

The parallel layout is TP × PP × DP; its product must equal both `npu_num` and `NPU_NUM`. The public entrypoint currently uses source configuration for these values; it does not expose `--dim0`, `--dim1`, `--dim2`, or `--npu-num`.

### Build

After configuring the source:

```bash
cmake -S . -B build \
    -DCMAKE_BUILD_TYPE=Release \
    -DMADRONA_REQUIRE_CUDA=ON \
    -DPython_EXECUTABLE="$(command -v python)"
cmake --build build --target madrona_escape_room --parallel 8
```

CMake automatically applies `cmake/patch_madrona_nvrtc.cmake` to the pinned Madrona submodule. It replaces `-G` with `-dopt=on` only in the auxiliary PTX pass to avoid CUDA 12.6 debug-IR compilation errors; main-kernel optimization remains unchanged. Reconfiguring is idempotent. This intentionally leaves a local change in the submodule after configuration. Use a fresh JIT cache after rebuilding.

The Python entrypoint loads the extension through `PYTHONPATH` in the commands below. Use the same active Python environment for building and running. Rebuild after changing C++ configuration and use a new JIT cache name after changing simulation sources.

## 2. Choose the workload

| Property | Single communication operator | Training iteration |
|---|---|---|
| Workload | One collective node per rank | A complete DAG per rank |
| Compute nodes | None | Defined by the DAG |
| Pipeline communication | None | Defined by SEND/RECV nodes |
| Example layout | TP=8, PP=4, DP=32: 1024 ranks | TP=8, PP=2, DP=8: 128 ranks |
| Input folder | `scripts/input/operators/<operator>-<bytes>/` | `scripts/input/json/<workload>/` |
| Execution mode | MIX | MIX |

`--num_updates` limits **simulation steps**. It does not set the number of training iterations or the number of collective invocations. Those are determined by the workload DAG.

### Effective message sizes and compute durations

`SYS_LOG_ENABLED_LIMIT_COMM_SIZE_DURATION` in `src/types/global_types.hpp` is enabled by default. With this setting, compute nodes use 3000 ns and SEND/collective nodes use 50000 bytes, overriding input values.

Set this macro to `0` and rebuild to simulate the actual durations and message sizes stored in your JSON inputs. Record which setting you used. A filename containing a model name or message size does not establish the effective simulated workload.

## 3. Single communication operators

### Generate an AllReduce workload

Configure TP=8, PP=4, DP=32 and 1024 ranks as described above. Select Ring for `ALL_REDUCE` in the Python entrypoint and disable the message-size override.

The following generator creates one AllReduce node per rank. Run it from the repository root:

```bash
python - <<'PY'
import json
from pathlib import Path

operator = "tp"       # "tp" or "dp"
size_bytes = 100_000_000
ranks = 1024

if operator not in ("tp", "dp"):
    raise ValueError("operator must be tp or dp")
group_size = 8 if operator == "tp" else 32
if size_bytes <= 0 or size_bytes % group_size:
    raise ValueError("size must be positive and divisible by the group size")

output = Path("scripts/input/operators") / f"{operator}-{size_bytes}"
output.mkdir(parents=True, exist_ok=False)
for rank in range(ranks):
    node = {
        "id": "0",
        "name": f"{operator}_allreduce",
        "type": "COMM_COLL_NODE",
        "durationMicros": "0",
        "dataDeps": [],
        "attr": [
            {"name": "is_cpu_op", "boolVal": False},
            {"name": "comm_para", "uint32Val": 1},
            {"name": "involved_dim",
             "boolList": {"values": [operator == "tp", False, operator == "dp"]}},
            {"name": "comm_type", "int64Val": "0"},
            {"name": "comm_size", "uint64Val": str(size_bytes)},
        ],
    }
    (output / f"npu.{rank}.json").write_text(json.dumps([node], indent=2) + "\n")
print(output)
PY
```

Each TP or DP group executes the operator once; all 1024 ranks participate. PP is part of the layout but no PP SEND/RECV or compute nodes are generated.

| Setting | TP | DP |
|---|---:|---:|
| Ranks per group | 8 | 32 |
| Groups | 128 | 32 |
| Ring rounds per rank | 14 | 62 |
| Expected flows across all groups | 14336 | 63488 |
| Payload per flow | S / 8 | S / 32 |
| Total payload | 1792 × S | 1984 × S |

Here S is the operator input size **per rank**, in bytes. Examples use decimal units: 100M = 100000000, 1000M = 1000000000, and 10G = 10000000000. These flow/payload values are expected workload counts, not measured results.

### Run the operator

From the repository root, activate the environment and create output directories:

```bash
source .venv/bin/activate
mkdir -p logs build/ckpts build/cache
cd scripts

CUDA_VISIBLE_DEVICES=0 \
PYTHONPATH=../build \
MADRONA_MWGPU_KERNEL_CACHE=../build/cache/operator-tp-100m-v1.bin \
MADRONA_BVH_KERNEL_CACHE=../build/cache/operator-tp-100m-bvh-v1.bin \
python -u train_with_topo_fib_transfer.py \
    --num-worlds 1 \
    --num_updates 10000000 \
    --ckpt-dir ../build/ckpts \
    --gpu_id 0 \
    --fattree_K 16 \
    --cc_method 0 \
    --run_model 2 \
    --gpu-sim \
    --topology-file ./input/network/fattree_16_1024g_8gps_100Gbps_H100_no_scale_up \
    --workload-folder operators/tp-100000000 \
    > ../logs/operator-tp-100m.log 2>&1
```

Change the generator and `--workload-folder` together for DP or a different size. Choose a topology whose rank count and port requirements match your configuration. The example selects a bundled FatTree topology; other bundled topologies are in `scripts/input/network/`, and generators are in `tools/gen_topo/`.

The portable examples use the public entrypoint, not private benchmarking wrappers. Large-message and topology configurations require validation on this branch; the separate development mirror's benchmark results do not certify this published source.

## 4. Training iterations

Training simulation executes a DAG of compute, collective, SEND, and RECV nodes. It models training activity; it does not train a PyTorch model or update model weights.

### Configure the workload

For the bundled example, configure TP=8, PP=2, DP=8 and 128 ranks, rebuild, and select the desired algorithm for each collective used by the DAG. The input folder is:

```text
scripts/input/json/128gpus-tp8-pp2-dp8-vpp2-gbs32-mbs1-hid_size12288-seq_len2048-json-comm_scale100-comp_scale100/
```

It contains one `npu.<rank>.json` per rank. Preserve compute durations, communication sizes, microbatch structure, and `dataDeps` when exporting your own workload. The number of iterations is encoded in those nodes and dependencies.

### Run a training DAG

Run these commands from the repository root after configuring and building:

```bash
source .venv/bin/activate
mkdir -p logs build/ckpts build/cache
cd scripts

CUDA_VISIBLE_DEVICES=0 \
PYTHONPATH=../build \
MADRONA_MWGPU_KERNEL_CACHE=../build/cache/training-128-v1.bin \
MADRONA_BVH_KERNEL_CACHE=../build/cache/training-128-bvh-v1.bin \
python -u train_with_topo_fib_transfer.py \
    --num-worlds 1 \
    --num_updates 1000000 \
    --ckpt-dir ../build/ckpts \
    --gpu_id 0 \
    --fattree_K 8 \
    --cc_method 0 \
    --run_model 2 \
    --gpu-sim \
    --topology-file ./input/network/fattree_8_128g_4gps_100Gbps_H100_no_scale_up \
    --workload-folder json/128gpus-tp8-pp2-dp8-vpp2-gbs32-mbs1-hid_size12288-seq_len2048-json-comm_scale100-comp_scale100 \
    > ../logs/training-128.log 2>&1
```

For another rank count or parallel layout, update both Python and C++ configuration before rebuilding. The example topology has no scale-up links; select and validate a topology with scale-up links when your experiment requires them.

## 5. Runtime options and completion checks

| Option | Meaning |
|---|---|
| `--gpu-sim` | Execute simulation on a GPU. |
| `--gpu_id` | Logical GPU index after applying `CUDA_VISIBLE_DEVICES`. |
| `--run_model` | `0`: SYS, `1`: NET, `2`: MIX; match the compiled `DEV_MODE`. |
| `--num-worlds` | Number of independent simulation worlds. Examples use one. |
| `--num_updates` | Maximum number of simulation steps. |
| `--topology-file` | Topology path relative to the current working directory. |
| `--workload-folder` | Workload path relative to `scripts/input/`. |
| `--cc_method 0` | DCQCN congestion control selection. |
| `--fattree_K` | Network configuration parameter; does not replace topology validation. |
| `--ckpt-dir` | Directory required by the entrypoint. |

To choose another physical GPU, change `CUDA_VISIBLE_DEVICES` and keep `--gpu_id 0` when exposing a single device. Do not mix results from different source/configuration versions or reuse stale JIT caches.

The public entrypoint reports DAG completion with:

```text
cpu end : all npu tasks are finished, at sim time: ... ns
```

Check that this marker appears and record the actual process exit code. The final `Simulation is completed!` message is also printed when the step limit is reached, so it alone does not prove workload completion. This branch does not currently provide the development mirror's `--require-completion` flag or structured `result.json` wrapper.

For operator runs, also check completed flows and payload against the expected workload. Protocol configuration alone does not establish that ACK, NACK, PFC, or timeout recovery was exercised. Keep full logs and the source, build, input, topology, and GPU configuration with each measurement.

Simulation loop wall-clock time measures how long the simulator runs. Model time in nanoseconds represents the simulated workload's timeline; it is a separate quantity.

## 6. Custom network traffic

### Topology generator attribution

`tools/gen_topo/hpn/gen_hpn.py` is adapted from the SimAI topology template.
See [topology generator references](tools/gen_topo/REFERENCES.md) for the
pinned upstream source, local modifications, and the source subtree's MIT
copyright and license text. SimAI's repository-level Apache-2.0 license is
also preserved there as licensing context.
Release attribution is collected in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
The HPN script embeds the full MIT notice, and the references include SimAI's
official academic citation separately from the software/license notices.

For manual NET-mode traffic, use `comm_set_flow` and `setFlow` in `src/network/flow_system.cpp`, assigning a unique `flow_id` to each flow. This is separate from the DAG-based operator and training workflows above.

`LOOKAHEAD_TIME` in `src/types/common_types.hpp` controls the simulation time window. Check it against link latencies when changing topology parameters.

The legacy `run.sh` and `run_test.sh` scripts contain multiple experiment configurations and source-replacement operations. Review their settings before use; the explicit entrypoint commands above make the selected workload and paths visible.
