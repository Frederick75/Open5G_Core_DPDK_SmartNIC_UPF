#pragma once
#include <rte_mbuf.h>
#include <rte_ether.h>
namespace cg::upf::dpdk {
rte_mbuf* process_n3_packet(rte_mbuf* m, const rte_ether_addr& n6_src_mac, const rte_ether_addr& n6_dst_mac);
} // namespace cg::upf::dpdk
