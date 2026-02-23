#include "smf/pfcp_client.hpp"
#include "pfcp/pfcp_codec.hpp"
#include "common/net.hpp"
#include "common/log.hpp"

namespace cg::smf {
PfcpClient::PfcpClient(std::string bind_ip, uint16_t bind_port){
    fd_=cg::net::udp_bind(bind_ip, bind_port);
    if (fd_<0) cg::log::error("SMF: PFCP bind failed");
}
bool PfcpClient::send_session_est_req(const std::string& upf_ip, uint16_t upf_port,
                                      const cg::pfcp::SessionEstablishmentRequest& req,
                                      cg::pfcp::SessionEstablishmentResponse& out_rsp,
                                      int timeout_ms){
    if (fd_<0) return false;
    cg::pfcp::Message m{}; m.hdr.msg_type=(uint8_t)cg::pfcp::MsgType::SessionEstReq; m.hdr.seq=seq_++; m.body=req;
    auto tx=cg::pfcp::encode(m);
    cg::net::udp_sendto(fd_, upf_ip, upf_port, tx);
    std::vector<uint8_t> rx; std::string src; uint16_t sp=0;
    auto n=cg::net::udp_recvfrom(fd_, rx, src, sp, timeout_ms);
    if (n<=0) return false;
    auto resp=cg::pfcp::decode(rx.data(), rx.size());
    if (resp.hdr.msg_type!=(uint8_t)cg::pfcp::MsgType::SessionEstRsp) return false;
    out_rsp=std::get<cg::pfcp::SessionEstablishmentResponse>(resp.body);
    return true;
}
} // namespace cg::smf
