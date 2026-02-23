#include "upf/upf.hpp"
#include "common/log.hpp"
#include <string>
#include <iostream>

#if defined(CGUPF_ENABLE_DPDK) && CGUPF_ENABLE_DPDK
namespace cg::upf::dpdk { bool maybe_autoinit(int argc, char** argv); }
#endif

static void usage(){
    std::cout <<
    "upf [--pfcp-bind <ip:port>] [--n3-port N] [--n6-port N] [--n6-dst-mac xx:..] [--rss]\n"
    "    --eal -- <DPDK EAL args>\n";
}

int main(int argc, char** argv){
    cg::upf::Config cfg{};
    for (int i=1;i<argc;i++){
        std::string a=argv[i];
        if (a=="--help"||a=="-h"){ usage(); return 0; }
        if (a=="--pfcp-bind" && i+1<argc) cfg.pfcp_bind = argv[++i];
        else if (a=="--n3-port" && i+1<argc) cfg.n3_port = (uint16_t)std::stoi(argv[++i]);
        else if (a=="--n6-port" && i+1<argc) cfg.n6_port = (uint16_t)std::stoi(argv[++i]);
        else if (a=="--n6-dst-mac" && i+1<argc) cfg.n6_dst_mac = argv[++i];
        else if (a=="--rss") cfg.rss = true;
    }

#if defined(CGUPF_ENABLE_DPDK) && CGUPF_ENABLE_DPDK
    if (!cg::upf::dpdk::maybe_autoinit(argc, argv)){
        cg::log::error("UPF: DPDK EAL init failed. Provide: --eal -- -l <lcores> -n <channels> ...");
        return 2;
    }
#endif
    return cg::upf::run(cfg);
}
