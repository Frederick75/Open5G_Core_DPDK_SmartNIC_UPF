#include "upf/upf.hpp"
#include "upf/pfcp_server.hpp"
#include "upf/dataplane.hpp"
#include "upf/session_table.hpp"
#include "common/log.hpp"
#include <string>

namespace cg::upf {
static void split_ip_port(const std::string& s, std::string& ip, uint16_t& port){
    auto pos=s.find(':');
    ip = pos==std::string::npos ? s : s.substr(0,pos);
    port = pos==std::string::npos ? 8805 : (uint16_t)std::stoi(s.substr(pos+1));
}
int run(const Config& cfg){
    std::string ip; uint16_t port=8805;
    split_ip_port(cfg.pfcp_bind, ip, port);

    // DPDK session table is initialized inside dpdk_start(). Non-DPDK uses std map.
    DpdkConfig dpcfg{};
    dpcfg.enable_rss = cfg.rss;
    dpcfg.n3_port = cfg.n3_port;
    dpcfg.n6_port = cfg.n6_port;
    dpcfg.n6_dst_mac = cfg.n6_dst_mac;

    if (!dataplane_start(dpcfg)){
        cg::log::error("UPF: dataplane start failed"); return 3;
    }

    PfcpServer pfcp({ip, port});
    while (true) pfcp.poll_once(200);
    return 0;
}
} // namespace cg::upf
