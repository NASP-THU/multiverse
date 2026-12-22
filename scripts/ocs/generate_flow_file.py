with open("ring_all_reduce_flow.txt", 'w') as f:
    flow_num=1024
    f.write(f"{flow_num}\n")
    for i in range(flow_num):
        src = i
        dst = (i+1)%flow_num
        f.write(f"{src} {dst} 3 100 50000 0\n")