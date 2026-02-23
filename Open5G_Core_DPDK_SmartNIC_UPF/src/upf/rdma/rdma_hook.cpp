#if defined(CGUPF_ENABLE_RDMA) && CGUPF_ENABLE_RDMA
#include "common/log.hpp"
#include <infiniband/verbs.h>
namespace cg::upf::rdma {
void init(){ cg::log::info("RDMA: hook init (integration point)."); }
} // namespace cg::upf::rdma
#endif
