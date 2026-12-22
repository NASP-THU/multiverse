#!/bin/bash

# Tree Collective Communication Analyzer Script
# Extract Tree collective communication information from log file and generate CSV

BASE_DIR=$(cd $(dirname $0); pwd)
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"

# Default values
LOG_FILE=""
OUTPUT_CSV=""
TARGET_NPU="all"  # Changed default to "all"
DEFAULT_INVOLVED_DIMS="0_1_0"  # Default dimension configuration

# Function to print usage
usage() {
    echo "Usage: $0 -l <log_file> -o <output_csv> [-n <npu_id>] [-d <involved_dims>]"
    echo "  -l <log_file>        Input log file path"
    echo "  -o <output_csv>      Output CSV file path"
    echo "  -n <npu_id>          Target NPU ID (default: all, use 'all' for all NPUs or specific ID like '0')"
    echo "  -d <involved_dims>   Involved dimensions format (default: 0_1_0)"
    echo ""
    echo "Example:"
    echo "  $0 -l run.log -o tree_collective_all.csv          # Extract all NPUs"
    echo "  $0 -l run.log -o tree_collective_npu0.csv -n 0    # Extract only NPU 0"
    exit 1
}

# Parse command line arguments
while getopts "l:o:n:d:h" opt; do
    case $opt in
        l) LOG_FILE="$OPTARG" ;;
        o) OUTPUT_CSV="$OPTARG" ;;
        n) TARGET_NPU="$OPTARG" ;;
        d) DEFAULT_INVOLVED_DIMS="$OPTARG" ;;
        h) usage ;;
        *) usage ;;
    esac
done

# Check if required arguments are provided
if [ -z "$LOG_FILE" ] || [ -z "$OUTPUT_CSV" ]; then
    echo "Error: Log file and output CSV path are required"
    usage
fi

# Check if log file exists
if [ ! -f "$LOG_FILE" ]; then
    echo "Error: Log file not found: $LOG_FILE"
    exit 1
fi

# Convert comm_type number to enum name
get_comm_type_name() {
    local type_num=$1
    case $type_num in
        0) echo "ALL_REDUCE" ;;
        1) echo "REDUCE" ;;
        2) echo "ALL_GATHER" ;;
        3) echo "GATHER" ;;
        4) echo "SCATTER" ;;
        5) echo "BROADCAST" ;;
        6) echo "ALL_TO_ALL" ;;
        7) echo "REDUCE_SCATTER" ;;
        8) echo "REDUCE_SCATTER_BLOCK" ;;
        9) echo "BARRIER" ;;
        *) echo "UNKNOWN_$type_num" ;;
    esac
}

# Process log file to extract Tree collective communication data
process_tree_log() {
    local LOG_FILE=$1
    local OUTPUT_CSV=$2
    local TARGET_NPU=$3
    local DEFAULT_INVOLVED_DIMS=$4
    
    echo "=============================================="
    echo "Tree Collective Communication Analyzer"
    echo "=============================================="
    echo "Input log:  $LOG_FILE"
    echo "Output CSV: $OUTPUT_CSV"
    echo "Target NPU: $TARGET_NPU"
    echo "Default involved_dims: $DEFAULT_INVOLVED_DIMS"
    echo "=============================================="
    echo ""
    
    # Filter lines containing TEST_ALL_COLLECTIVE, Tree: dim_current, or TREE_FLOW for target NPU
    local FILTERED_LINES
    if [ "$TARGET_NPU" == "all" ]; then
        FILTERED_LINES=$(grep -E "\[TEST_ALL_COLLECTIVE\]|\[TREE_FLOW\]|Tree: dim_current=" "$LOG_FILE")
    else
        FILTERED_LINES=$(grep -E "\[TEST_ALL_COLLECTIVE\].*NPU\[${TARGET_NPU}\]|\[TREE_FLOW\].*NPU\[${TARGET_NPU}\]|Tree: dim_current=" "$LOG_FILE")
    fi
    
    # Write CSV header
    echo "npu_id,node_id,comm_type,comm_size,involved_dims,flow.src,flow.dst,flow.msg_size" > "$OUTPUT_CSV"
    
    local npu_id=""
    local node_id=""
    local comm_type=""
    local comm_size=""
    local involved_dims=""
    local in_record=0
    
    while IFS= read -r line; do
        # Check for TEST_ALL_COLLECTIVE line (record start)
        if echo "$line" | grep -q '\[TEST_ALL_COLLECTIVE\]'; then
            # Extract fields
            # Format: [TEST_ALL_COLLECTIVE]: NPU[0],chakraNode[0],comm_size: 11520540672, comm_type: 2
            npu_id=$(echo "$line" | grep -oP 'NPU\[\K\d+')
            node_id=$(echo "$line" | grep -oP 'chakraNode\[\K\d+')
            comm_size=$(echo "$line" | grep -oP 'comm_size: \K\d+')
            local comm_type_num=$(echo "$line" | grep -oP 'comm_type: \K\d+')
            comm_type=$(get_comm_type_name "$comm_type_num")
            
            # Use default involved_dims (will be overridden by dim_current if found)
            involved_dims="$DEFAULT_INVOLVED_DIMS"
            
            # Check if this is a Tree collective (ALL_GATHER or ALL_REDUCE with Tree)
            if [ "$comm_type" == "ALL_GATHER" ] || [ "$comm_type" == "ALL_REDUCE" ]; then
                in_record=1
            else
                in_record=0
            fi
            
        # Check for "Tree: dim_current=" line to extract actual execution dimension
        elif echo "$line" | grep -q 'Tree: dim_current=' && [[ $in_record -eq 1 ]]; then
            local dim_current=$(echo "$line" | grep -oP 'dim_current=\K\d+')
            # Convert dim_current to involved_dims format (e.g., dim_current=2 -> 0_0_1)
            if [ -n "$dim_current" ]; then
                local dims=()
                for i in 0 1 2; do
                    if [ "$i" -eq "$dim_current" ]; then
                        dims+=("1")
                    else
                        dims+=("0")
                    fi
                done
                involved_dims="${dims[0]}_${dims[1]}_${dims[2]}"
            fi

        # Check for TREE_FLOW line (flow information)
        elif echo "$line" | grep -q '\[TREE_FLOW\]' && [[ $in_record -eq 1 ]]; then
            # Extract flow info
            # Format: [TREE_FLOW] flow info: NPU[0],chakraNode[0], flow_id=1, comm_src=0, comm_dst=4, comm_size=11520540672, exec_index=0
            local flow_npu=$(echo "$line" | grep -oP 'NPU\[\K\d+')
            local flow_node=$(echo "$line" | grep -oP 'chakraNode\[\K\d+')
            local flow_id=$(echo "$line" | grep -oP 'flow_id=\K\d+')
            local comm_src=$(echo "$line" | grep -oP 'comm_src=\K\d+')
            local comm_dst=$(echo "$line" | grep -oP 'comm_dst=\K\d+')
            local msg_size=$(echo "$line" | grep -oP 'comm_size=\K\d+')
            local exec_index=$(echo "$line" | grep -oP 'exec_index=\K\d+')
            
            # Verify that flow matches current record
            if [ "$flow_npu" == "$npu_id" ] && [ "$flow_node" == "$node_id" ]; then
                # Write CSV line
                echo "${npu_id},${node_id},${comm_type},${comm_size},${involved_dims},${comm_src},${comm_dst},${msg_size}" >> "$OUTPUT_CSV"
            fi
        fi
    done <<< "$FILTERED_LINES"
    
    # Count generated records
    local RECORD_COUNT=$(($(wc -l < "$OUTPUT_CSV") - 1))
    
    echo ""
    echo "=============================================="
    echo "CSV file generated: $OUTPUT_CSV"
    echo "Total records: $RECORD_COUNT"
    echo "=============================================="
}

# Main execution
process_tree_log "$LOG_FILE" "$OUTPUT_CSV" "$TARGET_NPU" "$DEFAULT_INVOLVED_DIMS"
