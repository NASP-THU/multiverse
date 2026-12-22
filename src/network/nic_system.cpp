#include "nic_system.hpp"
#include "queue_system.hpp"


#include <algorithm>
#include <iostream>

using namespace madrona;
using namespace madrona::math;
using namespace madrona::phys;
using namespace std;

// #define PRINT_PKT_LOG 1
// #define PRINT_SYS_LOG 1
// #define PRINT_PKT_PATH_LOG 1

//#define PRINT_QUEUE_OVERFLOW_LOG 1
#define INF 0x7FFFFFFF

namespace madEscape {

    void nic_forward(Engine &ctx, NIC_ID &_nic_id, NET_NPU_ID &_net_npu_id, NICRate &_nic_rate, SimTime &_sim_time, 
            SimTimePerUpdate &_sim_time_per_update, BidPktBuf &_bid_pkt_buf) {
        (void)_nic_rate;
        (void)_sim_time;
        (void)_sim_time_per_update;
#if PRINT_SYS_LOG
        if (_net_npu_id.net_npu_id == 0) {
            printf("\n*******Enter into nic_forward*********\n");
            printf("start _sim_time.sim_time: %ld, end_time: %ld, net_npu_id: %u, nic_id: %u\n", _sim_time.sim_time, _sim_time.sim_time+_sim_time_per_update.sim_time_per_update, _net_npu_id.net_npu_id, _nic_id.nic_id);
        }
#endif

        uint64_t end_time = _sim_time.sim_time + _sim_time_per_update.sim_time_per_update;

        // firstly, we handle the snd flow in sender side (send data pkt)
        // we should get the packet in the time order 
        int max_flow_cnt = ctx.data().snd_flows[_net_npu_id.net_npu_id].size();

        // int* p_idx = new int[flow_cnt];
        // we use pointer to avoid the direct copy 
        PktBuf** pkt_bufs = new PktBuf* [max_flow_cnt];

        int flow_cnt = 0;

        //snd flow in sender side (send data pkt)
        Map<uint64_t, Entity>& tmp_snd_flow = ctx.data().snd_flows[_net_npu_id.net_npu_id];  // avoid copy
        for (auto it = tmp_snd_flow.begin(); it != tmp_snd_flow.end(); ++it) {
            auto& entry = *it;
            Entity flow_entt = entry.value;
            // if the flow is not for this nic, skip
            // printf("ctx.get<NIC_ID>(flow_entt).nic_id: %u, nic_id: %u\n", ctx.get<NIC_ID>(flow_entt).nic_id, _nic_id.nic_id);
            if (ctx.get<NIC_ID>(flow_entt).nic_id != _nic_id.nic_id) {
                continue;
            }

            pkt_bufs[flow_cnt] = &(ctx.get<PktBuf>(flow_entt));
            flow_cnt++;
        }


        // merge sort
        while(true){
            // if the snd_buf is full, we should exit the while loop
            if(get_queue_len(_bid_pkt_buf.snd_buf) >= PKT_BUF_LEN-1) {
                break;
            }
            // first, we need to find the packet with minimum enqueue time
            // use this index to record the queue index 
            int idx = -1;
            uint32_t min_time = INF;
            Pkt pkt, tmp_pkt;
            // we loop all port, find the packet with minimum enqueue time
            for(int i = 0; i < static_cast<int>(flow_cnt); ++i){
                if(!fetch_elem(*(pkt_bufs[i]), 0, tmp_pkt))
                    continue;
                if(tmp_pkt.enqueue_time < min_time){
                    min_time = tmp_pkt.enqueue_time;
                    idx = i;
                    pkt = tmp_pkt;
                }
            }

            // if there is no packet, we should exit the while loop
            if(min_time == INF){
                break;
            }

            // get the true packet from the queue
            _dequeue(*(pkt_bufs[idx]), pkt);

            uint32_t send_interval = (pkt.ip_pkt_len*8*1.0/_nic_rate.nic_rate)*(1000*1000*1000);
            if(_sim_time.sim_time > pkt.enqueue_time){
                pkt.dequeue_time = _sim_time.sim_time + send_interval;
            }
            else{
                pkt.dequeue_time = pkt.enqueue_time + send_interval;
            }
            _sim_time.sim_time = pkt.dequeue_time;

            _enqueue(_bid_pkt_buf.snd_buf, pkt);
            #if PRINT_PKT_LOG
            PrintPkt(pkt, "nic_forward(data pkt): ");
            #endif

            // after 
            if(_sim_time.sim_time > end_time){
                break;
            }
        }


        // snd flow in receiver side (send ACK/NACK/CNP pkt)
        Map<uint64_t, Entity>& tmp_recv_snd_flow = ctx.data().recv_snd_flows[_net_npu_id.net_npu_id];  // avoid copy
        for (auto it = tmp_recv_snd_flow.begin(); it != tmp_recv_snd_flow.end(); ++it) {
            auto& entry = *it;
            Entity flow_entt = entry.value;

            PktBuf& recv_snd_flow_buf = ctx.get<PktBuf>(flow_entt);  // avoid copy

            uint32_t pkt_num = get_queue_len(recv_snd_flow_buf);
            Pkt pkt;
            for (uint16_t k = 0; k < pkt_num; k++) {
                _dequeue(recv_snd_flow_buf, pkt);

                _enqueue(_bid_pkt_buf.snd_buf, pkt);
#if PRINT_PKT_LOG
                PrintPkt(pkt, "nic_forward(ACK/NACK/CNP): ");
#endif
            }
            clear_queue(ctx.get<PktBuf>(flow_entt));
        }

        // if(_sim_time.sim_time < end_time){
        //     _sim_time.sim_time = end_time;
        // }
        _sim_time.sim_time = end_time;
        // printf("nic_forward: end_time: %ld, final _sim_time.sim_time: %ld\n", end_time, _sim_time.sim_time);
        delete[] pkt_bufs;

    }


    void nic_transmit(Engine &ctx, NIC_ID &_nic_id, NET_NPU_ID &_net_npu_id,
            NICRate &_nic_rate, HSLinkDelay &_HS_link_delay,
            SimTime &_sim_time, SimTimePerUpdate &_sim_time_per_update, 
            BidPktBuf &_bid_pkt_buf, TXHistory &_tx_history, 
            NextHop &_next_hop, Seed &_seed) {
        (void)_nic_id;
        (void)_tx_history;
        (void)_seed;
        int64_t end_time = _sim_time.sim_time + _sim_time_per_update.sim_time_per_update;


        #if PRINT_SYS_LOG
        if (_net_npu_id.net_npu_id == 0) {
            printf("\n*******Enter into nic_transmit*********\n");
            printf("start _sim_time.sim_time: %ld, end_time: %ld\n", _sim_time.sim_time, end_time);
        }
        #endif

        // ---- NIC -> Switch PFC backpressure ----
        // Mirror of the switch-side logic in transmit_system.cpp:47-64.
        // The downstream switch ingress port (inPorts[next_hop]) is the same
        // PktBuf we enqueue into below. Its pfc_state is maintained by
        // remove_pkts() in forward_system.cpp based on per-VOQ hysteresis.
        // When it goes PAUSE we must stop transmitting, otherwise the ingress
        // queue gets overrun (this was the root cause of the incast assert).
        Entity in_port = ctx.data().inPorts[_next_hop.next_hop];
        PktBuf &downstream_ingress = ctx.get<PktBuf>(in_port);
        PFCState &nic_pfc = _bid_pkt_buf.snd_buf.pfc_state;

        if (downstream_ingress.pfc_state == PFCState::PAUSE &&
            nic_pfc == PFCState::RESUME) {
            nic_pfc = PFCState::PAUSE;
            // While paused the enqueue-side queue length estimate goes stale;
            // reset it so calculate_queue_length_on_enqueue stays correct
            // once we resume (same rationale as transmit_system.cpp:55).
            reset_queue_length_on_enqueue_when_pfc_pause(_bid_pkt_buf.snd_buf);
            printf("NIC(net_npu=%u) PFC PAUSE: downstream ingress port Entity %d is paused in sim time %ld\n",
                   _net_npu_id.net_npu_id, in_port.id, _sim_time.sim_time);
        } else if (downstream_ingress.pfc_state == PFCState::RESUME &&
                   nic_pfc == PFCState::PAUSE) {
            nic_pfc = PFCState::RESUME;
            // Packets that sat in snd_buf during the pause still carry their
            // pre-pause dequeue_time. Re-stamp them starting from the current
            // sim time using the NIC rate, so that once we resume transmitting
            // they are sequenced correctly in the downstream ingress queue.
            // (Equivalent to recalculate_queue_length_on_dequeue_when_pfc_resume
            // in queue_system.hpp, but NIC only has NICRate, not LinkRate.)
            int64_t t = _sim_time.sim_time;
            for (uint32_t i = _bid_pkt_buf.snd_buf.head;
                 i != _bid_pkt_buf.snd_buf.tail;
                 i = (i + 1) % PKT_BUF_LEN) {
                _bid_pkt_buf.snd_buf.pkts[i].dequeue_time = t;
                t += _bid_pkt_buf.snd_buf.pkts[i].ip_pkt_len * 8 * 1.0 /
                     _nic_rate.nic_rate * (1000 * 1000 * 1000);
            }
            printf("NIC(net_npu=%u) PFC RESUME: downstream ingress port Entity %d is resumed in sim time %ld\n",
                   _net_npu_id.net_npu_id, in_port.id, _sim_time.sim_time);
        }

        // While the downstream ingress is paused, hold packets in snd_buf and
        // advance the clock to end_time so this NIC's update slot completes.
        if (nic_pfc == PFCState::PAUSE) {
            _sim_time.sim_time = end_time;
            return;
        }

        Pkt pkt;
        while(true){
            if(!fetch_elem(_bid_pkt_buf.snd_buf, 0, pkt)) break;

            // Re-check downstream capacity before dequeuing: even with PFC,
            // the ingress queue can be momentarily full (e.g. PFC RESUME just
            // took effect but packets haven't drained yet). Holding the packet
            // here instead of dequeuing avoids dropping it under overflow.
            if (downstream_ingress.cur_num >= PKT_BUF_LEN) {
                break;
            }

            _dequeue(_bid_pkt_buf.snd_buf, pkt); 
            if(pkt.dequeue_time < _sim_time.sim_time){
                pkt.dequeue_time = _sim_time.sim_time;
            }
            pkt.enqueue_time = pkt.dequeue_time + _HS_link_delay.HS_link_delay; 

            _enqueue(downstream_ingress, pkt); 
            _sim_time.sim_time += pkt.ip_pkt_len*8*1.0/_nic_rate.nic_rate*(1000*1000*1000);
            if(_sim_time.sim_time >= end_time){
                break;
            }
        }

        // If we exited the loop without filling the update window (snd_buf
        // empty or downstream momentarily full), still advance the clock so
        // the taskgraph slot completes, matching nic_forward's behavior.
        if (_sim_time.sim_time < end_time) {
            _sim_time.sim_time = end_time;
        }
    }


    void nic_receive(Engine &ctx, NIC_ID &_nic_id, NET_NPU_ID &_net_npu_id,
            BidPktBuf &_bid_pkt_buf, NICRate &_nic_rate,
            SimTime &_sim_time, SimTimePerUpdate &_sim_time_per_update) {
        (void)_nic_id;
        (void)_nic_rate;

        int64_t end_time = _sim_time.sim_time + _sim_time_per_update.sim_time_per_update;

#if PRINT_SYS_LOG
        if (_net_npu_id.net_npu_id == 0) {
            printf("\n*******Enter into nic_receive*********\n");
            printf("start _sim_time.sim_time: %ld, end_time: %ld\n", _sim_time.sim_time, end_time);
        }
#endif
      

        Pkt pkt;
        while (_sim_time.sim_time < end_time) {
            if(!fetch_elem(_bid_pkt_buf.recv_buf, 0, pkt)) break;
            if(pkt.enqueue_time >= end_time) break;
            _dequeue(_bid_pkt_buf.recv_buf, pkt);
            // recv flow entity
            Entity recv_flow = Entity::none();
            // DATA and CREDIT_REQUEST both travel in the forward direction
            // (sender -> receiver), so pkt.dst is the receiver NPU and the
            // target entity lives in recv_flows[pkt.dst].
            if (pkt.pkt_type == PktType::DATA || pkt.pkt_type == PktType::CREDIT_REQUEST) {
#if PRINT_PKT_LOG
                PrintPkt(pkt, "nic_receive(data/credit_request): ");
#endif

                auto *entry = ctx.data().recv_flows[pkt.dst].find(pkt.flow_id); 
                if (entry) {
                    recv_flow = entry->value;
                } // else recv_flow = Entity::none()
            }
            else { //ACK/NACK/CNP/SACK/PFC travel back to the original sender,
                   //so pkt.dst is the sender NPU and the target entity lives
                   //in snd_recv_flows[pkt.dst].
#if PRINT_PKT_LOG
                PrintPkt(pkt, "nic_receive(//ACK/NACK/CNP): ");
#endif

                auto *entry = ctx.data().snd_recv_flows[pkt.dst].find(pkt.flow_id); 
                if (entry) {
                    recv_flow = entry->value;
                }
            }

            if (recv_flow == Entity::none()) {
#if PRINT_REDUNDANT_PKT_LOG
                printf("Error: no flow entity exist for the pkt(maybe flow already finished, but extral pkts are injected into network)(src: %u, dst: %u, flow_id: %u\n", pkt.src, pkt.dst, (uint32_t)pkt.flow_id);
#endif
                continue;
                // return;
            }

            #if ENABLE_PKT_PATH_RECORD
            // path tracer
            pkt.path[pkt.path_len] = _net_npu_id.net_npu_id;
            pkt.path[pkt.path_len+1] = _nic_id.nic_id;
            pkt.path_len += 2;
            assert(pkt.path_len <= MAX_PATH_LEN);
            #endif

            _enqueue(ctx.get<PktBuf>(recv_flow), pkt);

#if PRINT_PKT_PATH_LOG
            PrintPath(pkt.path, pkt.path_len);  
#endif
        }
    }

} // namespace madEscape 
