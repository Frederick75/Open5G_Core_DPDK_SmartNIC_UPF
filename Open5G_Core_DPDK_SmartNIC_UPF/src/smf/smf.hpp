#pragma once
#include <string>
#include <cstdint>
namespace cg::smf {
struct Config { std::string upf_ip{"127.0.0.1"}; uint16_t upf_pfcp_port{8805}; std::string bind_ip{"127.0.0.1"}; uint16_t bind_port{0}; };
int run(const Config& cfg);
} // namespace cg::smf
