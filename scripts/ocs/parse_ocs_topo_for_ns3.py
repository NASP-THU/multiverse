import heapq
from collections import defaultdict, deque
import copy
import multiprocessing as mp
from functools import partial
import time

def parse_topology_with_ocs(file_path):
    with open(file_path, 'r') as f:
        lines = f.readlines()
    
    ocs_idx = 0
    while True:
        if "OCS" in lines[ocs_idx]:
            break
        ocs_idx += 1
    ocs_start_pos = ocs_idx

    ocs_idx += 1
    ocs_num, ocs_link_num = map(int, lines[ocs_idx].strip().split())

    # we first parse the ocs node and port mapping
    # node_id port_num port_mapping_list
    # for example: 37 4 2 1 4 3    
    # note: the ocs id should bigger than the electrical switch id
    ocs_node_port_mapping = {}
    ocs_node_port_link = {}

    for i in range(ocs_num):
        ocs_idx += 1
        int_list = list(map(int, lines[ocs_idx].strip().split()))
        ocs_id = int_list[0]
        ocs_port_num = int_list[1]
        ocs_port_mapping_list = int_list[2:]
        ocs_node_port_mapping[ocs_id] = ocs_port_mapping_list
        ocs_node_port_link[ocs_id] = {}



    # next we parse the ocs link information and build the ocs_node_port_link dictionary
    # node_id port_id node_id port id bandwidth latency packet_loss_rate 
    # using port_id is -1 to indicate the electrical switch
    # for example: 32 -1 36 1 400Gbps 500ns 0.000000
    ocs_link_start_pos = ocs_idx
    for i in range(ocs_link_num):
        ocs_idx += 1
        str_list = lines[ocs_idx].strip().split()
        src_node_id = int(str_list[0])
        src_port_id = int(str_list[1])
        dst_node_id = int(str_list[2])
        dst_port_id = int(str_list[3])
        bandwidth = int(str_list[4].replace("Gbps", ""))
        latency = int(str_list[5].replace("ns", ""))
        packet_loss_rate = float(str_list[6])
        if src_port_id != -1:
            ocs_node_port_link[src_node_id][src_port_id] = (dst_node_id, dst_port_id, bandwidth, latency, packet_loss_rate)
        if dst_port_id != -1:
            ocs_node_port_link[dst_node_id][dst_port_id] = (src_node_id, src_port_id, bandwidth, latency, packet_loss_rate) 

    # next, we change the ocs link into normal electrical switch link
    ocs_idx = ocs_link_start_pos
    new_link_list = []
    unique_link_set = set()
    for i in range(ocs_link_num):
        ocs_idx += 1
        str_list = lines[ocs_idx].strip().split()
        src_node_id = int(str_list[0])
        src_port_id = int(str_list[1])
        dst_node_id = int(str_list[2])
        dst_port_id = int(str_list[3])
        bandwidth = int(str_list[4].replace("Gbps", ""))
        latency = int(str_list[5].replace("ns", ""))
        packet_loss_rate = float(str_list[6])

        if src_port_id == -1 or dst_port_id == -1:
            # we traverse the ocs link 
            while src_port_id != -1:
                mapping_port = ocs_node_port_mapping[src_node_id][src_port_id]
                new_end = ocs_node_port_link[src_node_id][mapping_port]
                src_node_id = new_end[0]
                src_port_id = new_end[1]
                bandwidth = min(bandwidth, new_end[2])
                latency += new_end[3]
                packet_loss_rate = max(packet_loss_rate, new_end[4])
            while dst_port_id != -1:
                mapping_port = ocs_node_port_mapping[dst_node_id][dst_port_id]
                new_end = ocs_node_port_link[dst_node_id][mapping_port]
                dst_node_id = new_end[0]
                dst_port_id = new_end[1]
                bandwidth = min(bandwidth, new_end[2])
                latency += new_end[3]
                packet_loss_rate = max(packet_loss_rate, new_end[4])
            src_node_id, dst_node_id = min(src_node_id, dst_node_id), max(src_node_id, dst_node_id)
            if (src_node_id, dst_node_id) not in unique_link_set:
                new_link_list.append([src_node_id, dst_node_id, bandwidth, latency, packet_loss_rate])
                unique_link_set.add((src_node_id, dst_node_id))
                print(f"add link: {src_node_id} {dst_node_id} {bandwidth} {latency} {packet_loss_rate}")
        
        
    # we add the new links to the topology file
    parts = lines[0].strip().split()
    num_links = int(parts[4]) + len(new_link_list)
    parts[4] = str(num_links)
    lines[0] = ' '.join([parts[0],parts[3],parts[4]])+'\n'
    with open("jupiter_large_without_ocs_for_ns3.txt", 'w') as f:
        f.writelines(lines[0:2])
        for line in lines[2:ocs_start_pos]:
            parts = line.strip().split()
            f.write(' '.join(parts[0:5])+'\n')
        for link in new_link_list:
            f.write(f"{link[0]} {link[1]} {100}Gbps {link[3]}ns {link[4]}\n")


if __name__ == "__main__":
    file_path = "jupiter_large_topo.txt"
    parse_topology_with_ocs(file_path)


