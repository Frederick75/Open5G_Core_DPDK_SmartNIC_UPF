#pragma once
#include <cstdint>
#include <string>
#include <vector>
namespace cg::net {
int udp_bind(const std::string& ip, uint16_t port);
ssize_t udp_sendto(int fd, const std::string& ip, uint16_t port, const std::vector<uint8_t>& data);
ssize_t udp_recvfrom(int fd, std::vector<uint8_t>& out, std::string& src_ip, uint16_t& src_port, int timeout_ms);
} // namespace cg::net
