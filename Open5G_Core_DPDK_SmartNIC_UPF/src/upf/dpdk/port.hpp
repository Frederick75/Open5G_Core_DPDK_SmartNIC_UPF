#pragma once
#include <cstdint>
#include <rte_ether.h>
namespace cg::upf::dpdk {
struct PortCtx { uint16_t port_id{0}; uint16_t nb_rxq{0}; uint16_t nb_txq{0}; rte_ether_addr mac{}; };
bool port_init(uint16_t port_id, uint16_t nb_rxq, uint16_t nb_txq, bool rss, PortCtx& out);
} // namespace cg::upf::dpdk
