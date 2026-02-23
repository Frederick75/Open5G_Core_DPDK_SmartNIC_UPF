#if defined(CGUPF_ENABLE_DPDK) && CGUPF_ENABLE_DPDK
#include "upf/dpdk/eal.hpp"
#include "common/log.hpp"
#include <rte_eal.h>
#include <string>

namespace cg::upf::dpdk {
bool maybe_autoinit(int argc, char** argv){
    int idx=-1;
    for (int i=1;i<argc;i++) if (std::string(argv[i])=="--eal") { idx=i; break; }
    if (idx<0) { cg::log::warn("UPF: DPDK enabled but --eal not provided"); return false; }
    return init_eal_from_cmdline(argc, argv, idx);
}
} // namespace cg::upf::dpdk
#endif
