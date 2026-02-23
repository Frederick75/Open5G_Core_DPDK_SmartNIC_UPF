#pragma once
#include <string>
#include <cstdint>
#include <vector>
namespace cg::upf {
struct PfcpConfig { std::string bind_ip{"0.0.0.0"}; uint16_t bind_port{8805}; };
class PfcpServer {
public:
    PfcpServer(PfcpConfig cfg);
    bool poll_once(int timeout_ms=100);
private:
    PfcpConfig cfg_;
    int fd_{-1};
    void handle(const std::vector<uint8_t>& rx, const std::string& src_ip, uint16_t src_port);
};
} // namespace cg::upf
