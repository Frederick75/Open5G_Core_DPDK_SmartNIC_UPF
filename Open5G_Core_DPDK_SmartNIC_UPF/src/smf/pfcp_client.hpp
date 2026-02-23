#pragma once
#include "pfcp/pfcp.hpp"
#include <string>
#include <cstdint>
namespace cg::smf {
class PfcpClient {
public:
    PfcpClient(std::string bind_ip, uint16_t bind_port);
    bool send_session_est_req(const std::string& upf_ip, uint16_t upf_port,
                              const cg::pfcp::SessionEstablishmentRequest& req,
                              cg::pfcp::SessionEstablishmentResponse& out_rsp,
                              int timeout_ms=1000);
private:
    int fd_{-1};
    uint32_t seq_{1};
};
} // namespace cg::smf
