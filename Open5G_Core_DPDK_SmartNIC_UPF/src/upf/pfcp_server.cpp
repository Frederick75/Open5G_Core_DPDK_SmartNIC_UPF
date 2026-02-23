#include "upf/pfcp_server.hpp"
#include "pfcp/pfcp_codec.hpp"
#include "upf/session_table.hpp"
#include "common/net.hpp"
#include "common/log.hpp"
#include <arpa/inet.h>

namespace cg::upf {
PfcpServer::PfcpServer(PfcpConfig cfg): cfg_(std::move(cfg)){
    fd_ = cg::net::udp_bind(cfg_.bind_ip, cfg_.bind_port);
    if (fd_ < 0) cg::log::error("UPF: PFCP bind failed");
    else cg::log::info("UPF: PFCP listening on " + cfg_.bind_ip + ":" + std::to_string(cfg_.bind_port));
}
bool PfcpServer::poll_once(int timeout_ms){
    if (fd_<0) return false;
    std::vector<uint8_t> rx; std::string src; uint16_t sp=0;
    auto n=cg::net::udp_recvfrom(fd_, rx, src, sp, timeout_ms);
    if (n<=0) return false;
    handle(rx, src, sp);
    return true;
}
static cg::upf::Session* normalize(const cg::pfcp::SessionEstablishmentRequest& r){
    auto* s = new cg::upf::Session();
    s->seid = r.cp_fseid.seid;
    for (auto& f : r.fars){
        cg::upf::Far far{}; far.far_id=f.id.id;
        far.action = (f.action==cg::pfcp::ApplyAction::Drop) ? cg::upf::FarAction::Drop : cg::upf::FarAction::Forward;
        if (f.fwd && !f.fwd->network_instance.empty()) far.network_instance=f.fwd->network_instance;
        s->fars.push_back(std::move(far));
    }
    for (auto& q : r.qers){
        cg::upf::Qer qq{}; qq.qer_id=q.id.id; qq.mbr_ul=q.mbr_ul; qq.mbr_dl=q.mbr_dl;
        s->qers.push_back(std::move(qq));
    }
    for (auto& p : r.pdrs){
        cg::upf::Pdr pp{}; pp.pdr_id=p.id.id; pp.precedence=p.precedence.value; pp.far_id=p.far_id.id;
        if (p.qer_id){ pp.has_qer=true; pp.qer_id=p.qer_id->id; }
        if (p.pdi.fteid) pp.teid=p.pdi.fteid->teid;
        s->pdrs.push_back(std::move(pp));
    }
    return s;
}
void PfcpServer::handle(const std::vector<uint8_t>& rx, const std::string& src_ip, uint16_t src_port){
    try {
        auto msg=cg::pfcp::decode(rx.data(), rx.size());
        if (msg.hdr.msg_type != (uint8_t)cg::pfcp::MsgType::SessionEstReq) return;
        auto req = std::get<cg::pfcp::SessionEstablishmentRequest>(msg.body);
        auto* sess = normalize(req);
        session_table_publish(sess);
        cg::pfcp::SessionEstablishmentResponse rsp{}; rsp.cause=cg::pfcp::Cause::RequestAccepted;
        cg::pfcp::Message out{}; out.hdr.msg_type=(uint8_t)cg::pfcp::MsgType::SessionEstRsp; out.hdr.seq=msg.hdr.seq; out.body=rsp;
        auto tx=cg::pfcp::encode(out);
        cg::net::udp_sendto(fd_, src_ip, src_port, tx);
        cg::log::info("UPF: installed PFCP session; published TEID(s).");
    } catch (...) {
        cg::log::warn("UPF: PFCP handle error");
    }
}
} // namespace cg::upf
