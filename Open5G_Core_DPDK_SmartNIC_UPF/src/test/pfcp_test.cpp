#include "pfcp/pfcp_codec.hpp"
#include "pfcp/pfcp.hpp"
#include "common/log.hpp"
#include <arpa/inet.h>
#include <memory>
#include <iostream>

static uint32_t ip4(const std::string& s){ in_addr a{}; inet_pton(AF_INET, s.c_str(), &a); return (uint32_t)a.s_addr; }

int main(){
    try{
        cg::pfcp::SessionEstablishmentRequest req{};
        req.node_id.ipv4 = ip4("127.0.0.1");
        req.cp_fseid.seid = 0xABCDEF0011223344ULL;
        req.cp_fseid.ipv4 = ip4("127.0.0.1");
        cg::pfcp::Far far{}; far.id = cg::pfcp::FarId{1}; far.action = cg::pfcp::ApplyAction::Forward;
        req.fars.push_back(far);
        cg::pfcp::Pdr pdr{}; pdr.id=cg::pfcp::PdrId{10}; pdr.precedence=cg::pfcp::Precedence{100}; pdr.far_id=far.id;
        cg::pfcp::Pdi pdi{}; pdi.src_if=cg::pfcp::SrcInterface::Access;
        cg::pfcp::FTeid fteid{}; fteid.teid=0x01020304; fteid.ipv4=ip4("10.0.0.1"); pdi.fteid=fteid;
        pdr.pdi=pdi; req.pdrs.push_back(pdr);
        cg::pfcp::Message m{}; m.hdr.msg_type=(uint8_t)cg::pfcp::MsgType::SessionEstReq; m.hdr.seq=7; m.body=req;
        auto enc=cg::pfcp::encode(m);
        auto dec=cg::pfcp::decode(enc.data(), enc.size());
        auto rr=std::get<cg::pfcp::SessionEstablishmentRequest>(dec.body);
        if (rr.cp_fseid.seid != req.cp_fseid.seid || rr.pdrs.size()!=1 || rr.fars.size()!=1) throw std::runtime_error("PFCP roundtrip mismatch");
        cg::log::info("pfcp_test: PASS");
        std::cout << "pfcp_test: PASS\n";
        return 0;
    } catch (const std::exception& e){
        std::cerr << "pfcp_test: FAIL: " << e.what() << "\n";
        return 2;
    }
}
