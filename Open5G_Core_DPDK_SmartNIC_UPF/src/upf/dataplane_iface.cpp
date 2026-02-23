#include "upf/dataplane.hpp"
#include "common/log.hpp"
namespace cg::upf {
bool dataplane_start(const DpdkConfig& cfg){
#if defined(CGUPF_ENABLE_DPDK) && CGUPF_ENABLE_DPDK
    extern bool dpdk_start(const DpdkConfig& cfg);
    return dpdk_start(cfg);
#else
    cg::log::warn("UPF: built without DPDK; dataplane disabled (PFCP still works).");
    (void)cfg;
    return true;
#endif
}
void dataplane_stop(){
#if defined(CGUPF_ENABLE_DPDK) && CGUPF_ENABLE_DPDK
    extern void dpdk_stop();
    dpdk_stop();
#endif
}
} // namespace cg::upf
