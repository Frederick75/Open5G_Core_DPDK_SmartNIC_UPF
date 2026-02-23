#if defined(CGUPF_ENABLE_DPDK) && CGUPF_ENABLE_DPDK
#include "upf/dataplane.hpp"
#include "upf/dpdk/port.hpp"
#include "upf/dpdk/gtpu_pipeline.hpp"
#include "upf/session_table.hpp"
#include "common/log.hpp"
#include <rte_eal.h>
#include <rte_lcore.h>
#include <rte_ethdev.h>
#include <rte_mbuf.h>
#include <atomic>

namespace cg::upf {
static std::atomic<bool> g_run{false};
static cg::upf::dpdk::PortCtx g_n3{}, g_n6{};
static rte_ether_addr g_n6_dst{};

static bool parse_mac(const std::string& s, rte_ether_addr& mac){
    unsigned int b[6];
    if (sscanf(s.c_str(), "%x:%x:%x:%x:%x:%x", &b[0],&b[1],&b[2],&b[3],&b[4],&b[5]) != 6) return false;
    for (int i=0;i<6;i++) mac.addr_bytes[i]=(uint8_t)b[i];
    return true;
}

static int worker_trampoline(void* arg){
    uint16_t qid=(uint16_t)(uintptr_t)arg;
    unsigned lcore=rte_lcore_id();
    cg::log::info("DPDK: worker lcore=" + std::to_string(lcore) + " qid=" + std::to_string(qid));

    constexpr uint16_t BURST=64;
    rte_mbuf* rx[BURST];
    rte_mbuf* tx[BURST];
    uint16_t tx_n=0;

    while (g_run.load(std::memory_order_relaxed)){
        uint16_t n=rte_eth_rx_burst(g_n3.port_id, qid, rx, BURST);
        if (!n) continue;
        for (uint16_t i=0;i<n;i++){
            auto* out=cg::upf::dpdk::process_n3_packet(rx[i], g_n6.mac, g_n6_dst);
            if (!out) continue;
            tx[tx_n++]=out;
            if (tx_n==BURST){ rte_eth_tx_burst(g_n6.port_id, qid, tx, tx_n); tx_n=0; }
        }
        if (tx_n){ rte_eth_tx_burst(g_n6.port_id, qid, tx, tx_n); tx_n=0; }
    }
    return 0;
}

bool dpdk_start(const DpdkConfig& cfg){
    if (!parse_mac(cfg.n6_dst_mac, g_n6_dst)){ cg::log::error("DPDK: bad n6 dst mac"); return false; }

    unsigned workers=0; RTE_LCORE_FOREACH_WORKER(lc){ (void)lc; workers++; }
    if (workers==0){ cg::log::error("DPDK: no worker lcores; pass -l 1-<N> to EAL"); return false; }
    uint16_t nbq=(uint16_t)workers;

    if (!session_table_init()) return false;
    if (!cg::upf::dpdk::port_init(cfg.n3_port, nbq, nbq, cfg.enable_rss, g_n3)) return false;
    if (!cg::upf::dpdk::port_init(cfg.n6_port, nbq, nbq, cfg.enable_rss, g_n6)) return false;

    g_run.store(true, std::memory_order_release);
    uint16_t qid=0;
    RTE_LCORE_FOREACH_WORKER(lc){
        rte_eal_remote_launch(worker_trampoline, (void*)(uintptr_t)qid, lc);
        qid++;
    }
    cg::log::info("DPDK: dataplane started workers=" + std::to_string(workers));
    return true;
}

void dpdk_stop(){
    g_run.store(false, std::memory_order_release);
    rte_eal_mp_wait_lcore();
    session_table_shutdown();
}
} // namespace cg::upf
#endif
