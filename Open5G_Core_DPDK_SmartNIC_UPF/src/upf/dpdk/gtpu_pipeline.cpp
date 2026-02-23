#if defined(CGUPF_ENABLE_DPDK) && CGUPF_ENABLE_DPDK
#include "upf/dpdk/gtpu_pipeline.hpp"
#include "upf/gtpu.hpp"
#include "upf/session_table.hpp"
#include <rte_ip.h>
#include <rte_udp.h>
#include <rte_byteorder.h>

namespace cg::upf::dpdk {
static inline bool parse_eth_ipv4_udp(rte_mbuf* m, rte_ether_hdr** eth, rte_ipv4_hdr** ip, rte_udp_hdr** udp){
    *eth = rte_pktmbuf_mtod(m, rte_ether_hdr*);
    if (rte_be_to_cpu_16((*eth)->ether_type) != RTE_ETHER_TYPE_IPV4) return false;
    *ip = (rte_ipv4_hdr*)((uint8_t*)(*eth) + sizeof(rte_ether_hdr));
    if ((*ip)->next_proto_id != IPPROTO_UDP) return false;
    uint16_t ihl = (uint16_t)((*ip)->ihl * 4);
    *udp = (rte_udp_hdr*)((uint8_t*)(*ip) + ihl);
    return true;
}
static inline void sess_put(cg::upf::Session* s){
    if (!s) return;
    s->refcnt.fetch_sub(1, std::memory_order_acq_rel);
}
rte_mbuf* process_n3_packet(rte_mbuf* m, const rte_ether_addr& n6_src_mac, const rte_ether_addr& n6_dst_mac){
    rte_ether_hdr* eth=nullptr; rte_ipv4_hdr* ip=nullptr; rte_udp_hdr* udp=nullptr;
    if (!parse_eth_ipv4_udp(m, &eth, &ip, &udp)) { rte_pktmbuf_free(m); return nullptr; }
    if (rte_be_to_cpu_16(udp->dst_port) != 2152) { rte_pktmbuf_free(m); return nullptr; }

    uint16_t ihl = (uint16_t)(ip->ihl * 4);
    uint8_t* gtpu_p = (uint8_t*)udp + sizeof(rte_udp_hdr);
    uint16_t udp_len = rte_be_to_cpu_16(udp->dgram_len);
    if (udp_len < sizeof(rte_udp_hdr) + 8) { rte_pktmbuf_free(m); return nullptr; }
    size_t gtpu_len = udp_len - sizeof(rte_udp_hdr);

    auto gh = cg::upf::gtpu::parse(gtpu_p, gtpu_len);
    if (!gh || gh->msg_type != 0xFF) { rte_pktmbuf_free(m); return nullptr; }
    uint32_t teid = gh->teid;

    struct CacheEnt { uint32_t teid; cg::upf::Session* sess; };
    static thread_local CacheEnt cache[1024];
    CacheEnt& ce = cache[teid & 1023u];
    cg::upf::Session* sess=nullptr;

    if (ce.sess && ce.teid==teid && !ce.sess->dying.load(std::memory_order_acquire)){
        sess = ce.sess;
        sess->refcnt.fetch_add(1, std::memory_order_acq_rel);
    } else {
        auto lr = cg::upf::session_table_lookup(teid);
        sess = lr.sess;
        if (!sess) { rte_pktmbuf_free(m); return nullptr; }
        ce.teid=teid; ce.sess=sess;
    }

    const cg::upf::Pdr* pdr=nullptr;
    for (auto& p : sess->pdrs){ if (p.teid==teid){ pdr=&p; break; } }
    if (!pdr){ sess_put(sess); rte_pktmbuf_free(m); return nullptr; }

    const cg::upf::Far* far=nullptr;
    for (auto& f : sess->fars){ if (f.far_id==pdr->far_id){ far=&f; break; } }
    if (!far || far->action==cg::upf::FarAction::Drop){ sess_put(sess); rte_pktmbuf_free(m); return nullptr; }

    size_t outer = sizeof(rte_ether_hdr) + ihl + sizeof(rte_udp_hdr) + cg::upf::gtpu::decap_offset(*gh);
    if (rte_pktmbuf_pkt_len(m) < outer){ sess_put(sess); rte_pktmbuf_free(m); return nullptr; }

    rte_pktmbuf_adj(m, (uint16_t)outer);
    auto* new_eth = (rte_ether_hdr*)rte_pktmbuf_prepend(m, sizeof(rte_ether_hdr));
    if (!new_eth){ sess_put(sess); rte_pktmbuf_free(m); return nullptr; }
    new_eth->src_addr = n6_src_mac;
    new_eth->dst_addr = n6_dst_mac;
    new_eth->ether_type = rte_cpu_to_be_16(RTE_ETHER_TYPE_IPV4);

    sess_put(sess);
    return m;
}
} // namespace cg::upf::dpdk
#endif
