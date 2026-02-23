#if defined(CGUPF_ENABLE_DPDK) && CGUPF_ENABLE_DPDK
#include "upf/session_table.hpp"
#include "common/log.hpp"
#include <rte_hash.h>
#include <rte_jhash.h>
#include <rte_malloc.h>

namespace cg::upf {
static rte_hash* g_teid_hash=nullptr;

static Session* sess_clone_to_dpdk_heap(Session* s){
    auto* ns = (Session*)rte_malloc(nullptr, sizeof(Session), RTE_CACHE_LINE_SIZE);
    if (!ns) return nullptr;
    new (ns) Session();
    ns->seid=s->seid; ns->pdrs=s->pdrs; ns->fars=s->fars; ns->qers=s->qers;
    ns->refcnt.store(0, std::memory_order_relaxed);
    ns->dying.store(false, std::memory_order_relaxed);
    return ns;
}

bool session_table_init(){
    rte_hash_parameters p{};
    p.name="cgupf_teid_table";
    p.entries=1<<20;
    p.key_len=sizeof(uint32_t);
    p.hash_func=rte_jhash;
    p.hash_func_init_val=0;
    p.socket_id=rte_socket_id();
    p.extra_flag=RTE_HASH_EXTRA_FLAGS_RW_CONCURRENCY_LF;

    g_teid_hash=rte_hash_create(&p);
    if (!g_teid_hash){ cg::log::error("DPDK: rte_hash_create failed"); return false; }
    cg::log::info("DPDK: rte_hash TEID table created");
    return true;
}

void session_table_shutdown(){
    if (g_teid_hash){ rte_hash_free(g_teid_hash); g_teid_hash=nullptr; }
}

static void retire_session(Session* old){
    if (!old) return;
    old->dying.store(true, std::memory_order_release);
    while (old->refcnt.load(std::memory_order_acquire)!=0) { }
    old->~Session();
    rte_free(old);
}

bool session_table_publish(Session* sess){
    if (!g_teid_hash) return false;

    Session* pub=sess_clone_to_dpdk_heap(sess);
    delete sess;
    if (!pub) return false;

    for (auto& p : pub->pdrs){
        uint32_t teid=p.teid;
        void* old=nullptr;
        int rc0=rte_hash_lookup_data(g_teid_hash, &teid, &old);
        int rc=rte_hash_add_key_data(g_teid_hash, &teid, pub);
        if (rc<0) { cg::log::error("DPDK: rte_hash_add_key_data failed"); return false; }
        if (rc0>=0 && old) retire_session((Session*)old);
    }
    return true;
}

LookupResult session_table_lookup(uint32_t teid){
    if (!g_teid_hash) return {};
    void* data=nullptr;
    int rc=rte_hash_lookup_data(g_teid_hash, &teid, &data);
    if (rc<0 || !data) return {};
    auto* s=(Session*)data;
    if (s->dying.load(std::memory_order_acquire)) return {};
    s->refcnt.fetch_add(1, std::memory_order_acq_rel);
    return {s};
}
} // namespace cg::upf
#endif
