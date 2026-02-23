#include "smf/smf.hpp"
#include "smf/pfcp_client.hpp"
#include "common/log.hpp"
#include <arpa/inet.h>

namespace cg::smf {
static uint32_t ip4(const std::string& s){ in_addr a{}; inet_pton(AF_INET, s.c_str(), &a); return (uint32_t)a.s_addr; }

int run(const Config& cfg){
    cg::log::info("SMF: starting demo session programming...");
    PfcpClient c(cfg.bind_ip, cfg.bind_port);

    cg::pfcp::SessionEstablishmentRequest req{};
    req.node_id.ipv4 = ip4(cfg.bind_ip);
    req.cp_fseid.seid = 0x1111222233334444ULL;
    req.cp_fseid.ipv4 = ip4(cfg.bind_ip);

    cg::pfcp::Far far{}; far.id = cg::pfcp::FarId{1}; far.action = cg::pfcp::ApplyAction::Forward;
    cg::pfcp::ForwardingParameters fp{}; fp.dst_if = cg::pfcp::DstInterface::Core; fp.network_instance="internet";
    far.fwd = fp;
    req.fars.push_back(far);

    cg::pfcp::Qer q{}; q.id=cg::pfcp::QerId{1}; q.mbr_ul=100'000'000; q.mbr_dl=100'000'000;
    req.qers.push_back(q);

    cg::pfcp::Pdr p{}; p.id=cg::pfcp::PdrId{1}; p.precedence=cg::pfcp::Precedence{200}; p.far_id=far.id;
    p.qer_id = q.id;
    p.ohr = cg::pfcp::OuterHeaderRemoval{0};
    cg::pfcp::Pdi pdi{}; pdi.src_if=cg::pfcp::SrcInterface::Access;
    cg::pfcp::FTeid fteid{}; fteid.teid=0xABCDEFFF; fteid.ipv4 = ip4("10.0.0.1");
    pdi.fteid=fteid; p.pdi=pdi;
    req.pdrs.push_back(p);

    cg::pfcp::SessionEstablishmentResponse rsp{};
    if (!c.send_session_est_req(cfg.upf_ip, cfg.upf_pfcp_port, req, rsp)){
        cg::log::error("SMF: no PFCP response"); return 2;
    }
    if (rsp.cause != cg::pfcp::Cause::RequestAccepted){
        cg::log::error("SMF: PFCP rejected"); return 3;
    }
    cg::log::info("SMF: PFCP accepted; TEID=0xABCDEFFF installed.");
    return 0;
}
} // namespace cg::smf
