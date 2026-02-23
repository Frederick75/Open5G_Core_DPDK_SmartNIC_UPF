#pragma once
#include <string>
#include <cstdint>
namespace cg::upf {
struct Config {
    std::string pfcp_bind{"0.0.0.0:8805"};
    bool rss{true};
    uint16_t n3_port{0};
    uint16_t n6_port{1};
    std::string n6_dst_mac{"02:00:00:00:00:02"};
};
int run(const Config& cfg);
} // namespace cg::upf
