#pragma once
#include "upf/types.hpp"
#include <cstdint>
namespace cg::upf {
struct LookupResult { Session* sess{nullptr}; };
bool session_table_publish(Session* sess);
LookupResult session_table_lookup(uint32_t teid);
bool session_table_init();
void session_table_shutdown();
} // namespace cg::upf
