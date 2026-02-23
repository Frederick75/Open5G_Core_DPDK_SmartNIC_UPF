#if defined(CGUPF_ENABLE_DPDK) && CGUPF_ENABLE_DPDK
#include "upf/dpdk/eal.hpp"
#include "common/log.hpp"
#include <rte_eal.h>
#include <string>

namespace cg::upf::dpdk {
bool init_eal_from_cmdline(int argc, char** argv, int eal_arg_index){
    int start = eal_arg_index;
    while (start < argc && std::string(argv[start]) != "--") start++;
    if (start >= argc) start = eal_arg_index + 1;
    else start++;
    int eal_argc = argc - start;
    if (eal_argc <= 0) { cg::log::error("UPF: missing EAL args after --eal --"); return false; }
    int rc = rte_eal_init(eal_argc, &argv[start]);
    if (rc < 0) { cg::log::error("UPF: rte_eal_init failed"); return false; }
    cg::log::info("UPF: DPDK EAL initialized");
    return true;
}
void shutdown_eal(){ }
} // namespace cg::upf::dpdk
#endif
