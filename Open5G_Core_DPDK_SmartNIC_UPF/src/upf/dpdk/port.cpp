#if defined(CGUPF_ENABLE_DPDK) && CGUPF_ENABLE_DPDK
#include "upf/dpdk/port.hpp"
#include "common/log.hpp"
#include <rte_ethdev.h>
#include <rte_mempool.h>
#include <rte_mbuf.h>

namespace cg::upf::dpdk {
static constexpr uint16_t RX_DESC = 1024;
static constexpr uint16_t TX_DESC = 1024;

bool port_init(uint16_t port_id, uint16_t nb_rxq, uint16_t nb_txq, bool rss, PortCtx& out){
    if (!rte_eth_dev_is_valid_port(port_id)) return false;

    rte_eth_conf conf{};
    conf.rxmode.mq_mode = rss ? RTE_ETH_MQ_RX_RSS : RTE_ETH_MQ_RX_NONE;
    if (rss) conf.rx_adv_conf.rss_conf.rss_hf = RTE_ETH_RSS_IP | RTE_ETH_RSS_UDP;

    int rc = rte_eth_dev_configure(port_id, nb_rxq, nb_txq, &conf);
    if (rc != 0) { cg::log::error("DPDK: dev_configure failed"); return false; }

    char pool_name[64]; snprintf(pool_name, sizeof(pool_name), "mbuf_pool_%u", port_id);
    auto* mp = rte_pktmbuf_pool_create(pool_name, 262144, 512, 0, RTE_MBUF_DEFAULT_BUF_SIZE, rte_socket_id());
    if (!mp) { cg::log::error("DPDK: mbuf pool create failed"); return false; }

    for (uint16_t q=0;q<nb_rxq;q++){
        rc = rte_eth_rx_queue_setup(port_id, q, RX_DESC, rte_eth_dev_socket_id(port_id), nullptr, mp);
        if (rc != 0) { cg::log::error("DPDK: rx_queue_setup failed"); return false; }
    }
    for (uint16_t q=0;q<nb_txq;q++){
        rc = rte_eth_tx_queue_setup(port_id, q, TX_DESC, rte_eth_dev_socket_id(port_id), nullptr);
        if (rc != 0) { cg::log::error("DPDK: tx_queue_setup failed"); return false; }
    }

    rc = rte_eth_dev_start(port_id);
    if (rc != 0) { cg::log::error("DPDK: dev_start failed"); return false; }
    rte_eth_promiscuous_enable(port_id);
    rte_eth_macaddr_get(port_id, &out.mac);

    out.port_id=port_id; out.nb_rxq=nb_rxq; out.nb_txq=nb_txq;
    cg::log::info("DPDK: port started id=" + std::to_string(port_id));
    return true;
}
} // namespace cg::upf::dpdk
#endif
