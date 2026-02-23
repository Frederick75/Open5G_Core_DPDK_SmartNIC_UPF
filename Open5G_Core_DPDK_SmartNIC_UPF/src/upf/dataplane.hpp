#pragma once
#include <cstdint>
#include <string>

namespace cg::upf {
struct DpdkConfig {
    bool enable_rss{true};
    uint16_t n3_port{0};
    uint16_t n6_port{1};
    std::string n6_dst_mac{"02:00:00:00:00:02"};
    std::string lcores{"1-4"};
};
bool dataplane_start(const DpdkConfig& cfg);
void dataplane_stop();
} // namespace cg::upf
