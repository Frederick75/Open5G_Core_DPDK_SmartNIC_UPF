#include "common/net.hpp"
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <unistd.h>

namespace cg::net {
int udp_bind(const std::string& ip, uint16_t port) {
    int fd = ::socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0) return -1;
    sockaddr_in addr{}; addr.sin_family = AF_INET; addr.sin_port = htons(port);
    inet_pton(AF_INET, ip.c_str(), &addr.sin_addr);
    int yes=1; setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));
    if (::bind(fd, (sockaddr*)&addr, sizeof(addr)) < 0) { ::close(fd); return -1; }
    return fd;
}
ssize_t udp_sendto(int fd, const std::string& ip, uint16_t port, const std::vector<uint8_t>& data) {
    sockaddr_in dst{}; dst.sin_family = AF_INET; dst.sin_port = htons(port);
    inet_pton(AF_INET, ip.c_str(), &dst.sin_addr);
    return ::sendto(fd, data.data(), data.size(), 0, (sockaddr*)&dst, sizeof(dst));
}
ssize_t udp_recvfrom(int fd, std::vector<uint8_t>& out, std::string& src_ip, uint16_t& src_port, int timeout_ms) {
    out.resize(4096);
    fd_set rfds; FD_ZERO(&rfds); FD_SET(fd, &rfds);
    timeval tv{}; tv.tv_sec = timeout_ms/1000; tv.tv_usec=(timeout_ms%1000)*1000;
    int rc = ::select(fd+1, &rfds, nullptr, nullptr, timeout_ms>=0 ? &tv : nullptr);
    if (rc <= 0) return rc;
    sockaddr_in src{}; socklen_t slen=sizeof(src);
    ssize_t n = ::recvfrom(fd, out.data(), out.size(), 0, (sockaddr*)&src, &slen);
    if (n < 0) return -1;
    out.resize((size_t)n);
    char ipbuf[INET_ADDRSTRLEN]; inet_ntop(AF_INET, &src.sin_addr, ipbuf, sizeof(ipbuf));
    src_ip = ipbuf; src_port = ntohs(src.sin_port);
    return n;
}
} // namespace cg::net
