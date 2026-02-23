#include "upf/session_table.hpp"
#include <unordered_map>
#include <shared_mutex>
#include <mutex>
namespace cg::upf {
static std::unordered_map<uint32_t, Session*> g_map;
static std::shared_mutex g_mu;
bool session_table_init(){ return true; }
void session_table_shutdown(){
    std::unique_lock lk(g_mu);
    for (auto& kv : g_map) delete kv.second;
    g_map.clear();
}
bool session_table_publish(Session* sess){
    std::unique_lock lk(g_mu);
    for (auto& p : sess->pdrs) g_map[p.teid]=sess;
    return true;
}
LookupResult session_table_lookup(uint32_t teid){
    std::shared_lock lk(g_mu);
    auto it=g_map.find(teid);
    if (it==g_map.end()) return {};
    return {it->second};
}
} // namespace cg::upf
