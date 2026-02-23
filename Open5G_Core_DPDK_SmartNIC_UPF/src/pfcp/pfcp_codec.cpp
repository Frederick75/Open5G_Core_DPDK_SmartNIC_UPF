#include "pfcp/pfcp_codec.hpp"
#include "common/bytes.hpp"
#include <stdexcept>

namespace cg::pfcp {
static void enc_header(cg::ByteWriter& w, Header h, uint16_t body_len) {
    uint8_t vsm = 0;
    vsm |= ((h.version & 0x7) << 5);
    if (h.s_flag) vsm |= (1u<<3);
    if (h.mp_flag) vsm |= (1u<<2);
    w.u8(vsm); w.u8(h.msg_type); w.u16(body_len);
    if (h.s_flag) { w.u32(h.seid_hi); w.u32(h.seid_lo); }
    w.u8((h.seq >> 16) & 0xff); w.u8((h.seq >> 8) & 0xff); w.u8(h.seq & 0xff); w.u8(0);
    if (h.mp_flag) w.u8(h.priority);
}
static Header dec_header(cg::ByteReader& r) {
    Header h{};
    uint8_t vsm = r.u8();
    h.version = (vsm >> 5) & 0x7;
    h.s_flag = (vsm >> 3) & 0x1;
    h.mp_flag = (vsm >> 2) & 0x1;
    h.msg_type = r.u8();
    h.msg_len = r.u16();
    if (h.s_flag) { h.seid_hi=r.u32(); h.seid_lo=r.u32(); }
    h.seq = ((uint32_t)r.u8()<<16) | ((uint32_t)r.u8()<<8) | r.u8();
    r.u8();
    if (h.mp_flag) h.priority = r.u8();
    return h;
}
static void enc_tlv(cg::ByteWriter& w, IEType t, const std::vector<uint8_t>& v){
    w.u16((uint16_t)t); w.u16((uint16_t)v.size()); w.bytes(v);
}
static TLV dec_tlv(cg::ByteReader& r){
    TLV t{}; t.type=r.u16(); uint16_t l=r.u16(); t.value=r.take(l); return t;
}

static std::vector<uint8_t> enc_node_id(const NodeId& n){ cg::ByteWriter w; w.u8(0); w.u32(n.ipv4); return w.buf; }
static NodeId dec_node_id(const std::vector<uint8_t>& v){ cg::ByteReader r(v.data(), v.size()); r.u8(); return NodeId{r.u32()}; }
static std::vector<uint8_t> enc_fseid(const FSeid& f){
    cg::ByteWriter w; w.u8(0x3);
    uint64_t seid_be = cg::be64(f.seid);
    w.bytes(&seid_be, sizeof(seid_be));
    w.u32(f.ipv4); return w.buf;
}
static FSeid dec_fseid(const std::vector<uint8_t>& v){
    cg::ByteReader r(v.data(), v.size()); r.u8();
    auto b=r.take(8); uint64_t seid=0; for(int i=0;i<8;i++) seid=(seid<<8)|b[i];
    return FSeid{seid, r.u32()};
}
static std::vector<uint8_t> enc_u16(uint16_t x){ cg::ByteWriter w; w.u16(x); return w.buf; }
static std::vector<uint8_t> enc_u32(uint32_t x){ cg::ByteWriter w; w.u32(x); return w.buf; }
static std::vector<uint8_t> enc_u8(uint8_t x){ cg::ByteWriter w; w.u8(x); return w.buf; }

static std::vector<uint8_t> enc_fteid(const FTeid& f){ cg::ByteWriter w; w.u8(0x3); w.u32(f.teid); w.u32(f.ipv4); return w.buf; }
static FTeid dec_fteid(const std::vector<uint8_t>& v){ cg::ByteReader r(v.data(), v.size()); r.u8(); return FTeid{r.u32(), r.u32()}; }
static std::vector<uint8_t> enc_ueip(const UeIpAddress& u){ cg::ByteWriter w; w.u8(0x2); w.u32(u.ipv4); return w.buf; }
static UeIpAddress dec_ueip(const std::vector<uint8_t>& v){ cg::ByteReader r(v.data(), v.size()); r.u8(); return UeIpAddress{r.u32()}; }

static std::vector<uint8_t> enc_pdi(const Pdi& p){
    cg::ByteWriter w;
    enc_tlv(w, IEType::SourceInterface, enc_u8((uint8_t)p.src_if));
    if (p.fteid) enc_tlv(w, IEType::FTeid, enc_fteid(*p.fteid));
    if (p.ue_ip) enc_tlv(w, IEType::UeIpAddress, enc_ueip(*p.ue_ip));
    return w.buf;
}
static Pdi dec_pdi(const std::vector<uint8_t>& v){
    cg::ByteReader r(v.data(), v.size()); Pdi p{};
    while(!r.eof()){
        auto tlv=dec_tlv(r); auto t=(IEType)tlv.type;
        if (t==IEType::SourceInterface){ cg::ByteReader rr(tlv.value.data(), tlv.value.size()); p.src_if=(SrcInterface)rr.u8(); }
        else if (t==IEType::FTeid) p.fteid = dec_fteid(tlv.value);
        else if (t==IEType::UeIpAddress) p.ue_ip = dec_ueip(tlv.value);
    }
    return p;
}
static std::vector<uint8_t> enc_far(const Far& f){
    cg::ByteWriter w;
    enc_tlv(w, IEType::FarId, enc_u32(f.id.id));
    enc_tlv(w, IEType::ApplyAction, enc_u8((uint8_t)f.action));
    if (f.fwd){
        cg::ByteWriter g;
        enc_tlv(g, IEType::DestinationInterface, enc_u8((uint8_t)f.fwd->dst_if));
        if (!f.fwd->network_instance.empty()){
            std::vector<uint8_t> s(f.fwd->network_instance.begin(), f.fwd->network_instance.end());
            enc_tlv(g, IEType::NetworkInstance, s);
        }
        enc_tlv(w, IEType::ForwardingParameters, g.buf);
    }
    return w.buf;
}
static Far dec_far(const std::vector<uint8_t>& v){
    cg::ByteReader r(v.data(), v.size()); Far f{}; ForwardingParameters fp{}; bool has_fp=false;
    while(!r.eof()){
        auto tlv=dec_tlv(r); auto t=(IEType)tlv.type;
        if (t==IEType::FarId){ cg::ByteReader rr(tlv.value.data(), tlv.value.size()); f.id.id=rr.u32(); }
        else if (t==IEType::ApplyAction){ cg::ByteReader rr(tlv.value.data(), tlv.value.size()); f.action=(ApplyAction)rr.u8(); }
        else if (t==IEType::ForwardingParameters){
            has_fp=true; cg::ByteReader rr(tlv.value.data(), tlv.value.size());
            while(!rr.eof()){
                auto g=dec_tlv(rr); auto gt=(IEType)g.type;
                if (gt==IEType::DestinationInterface){ cg::ByteReader x(g.value.data(), g.value.size()); fp.dst_if=(DstInterface)x.u8(); }
                else if (gt==IEType::NetworkInstance) fp.network_instance=std::string(g.value.begin(), g.value.end());
            }
        }
    }
    if (has_fp) f.fwd=fp;
    return f;
}
static std::vector<uint8_t> enc_pdr(const Pdr& p){
    cg::ByteWriter w;
    enc_tlv(w, IEType::PdrId, enc_u16(p.id.id));
    enc_tlv(w, IEType::Precedence, enc_u32(p.precedence.value));
    enc_tlv(w, IEType::Pdi, enc_pdi(p.pdi));
    enc_tlv(w, IEType::FarId, enc_u32(p.far_id.id));
    if (p.qer_id) enc_tlv(w, IEType::QerId, enc_u32(p.qer_id->id));
    if (p.ohr) enc_tlv(w, IEType::OuterHeaderRemoval, enc_u8(p.ohr->desc));
    return w.buf;
}
static Pdr dec_pdr(const std::vector<uint8_t>& v){
    cg::ByteReader r(v.data(), v.size()); Pdr p{};
    while(!r.eof()){
        auto tlv=dec_tlv(r); auto t=(IEType)tlv.type;
        if (t==IEType::PdrId){ cg::ByteReader rr(tlv.value.data(), tlv.value.size()); p.id.id=rr.u16(); }
        else if (t==IEType::Precedence){ cg::ByteReader rr(tlv.value.data(), tlv.value.size()); p.precedence.value=rr.u32(); }
        else if (t==IEType::Pdi) p.pdi=dec_pdi(tlv.value);
        else if (t==IEType::FarId){ cg::ByteReader rr(tlv.value.data(), tlv.value.size()); p.far_id.id=rr.u32(); }
        else if (t==IEType::QerId){ cg::ByteReader rr(tlv.value.data(), tlv.value.size()); p.qer_id = QerId{rr.u32()}; }
        else if (t==IEType::OuterHeaderRemoval){ cg::ByteReader rr(tlv.value.data(), tlv.value.size()); p.ohr = OuterHeaderRemoval{rr.u8()}; }
    }
    return p;
}
static std::vector<uint8_t> enc_qer(const Qer& q){
    cg::ByteWriter w;
    enc_tlv(w, IEType::QerId, enc_u32(q.id.id));
    if (q.mbr_ul || q.mbr_dl){
        cg::ByteWriter m;
        uint64_t ul = cg::be64(q.mbr_ul), dl=cg::be64(q.mbr_dl);
        m.bytes(&ul, sizeof(ul)); m.bytes(&dl, sizeof(dl));
        enc_tlv(w, IEType::Mbr, m.buf);
    }
    return w.buf;
}
static Qer dec_qer(const std::vector<uint8_t>& v){
    cg::ByteReader r(v.data(), v.size()); Qer q{};
    while(!r.eof()){
        auto tlv=dec_tlv(r); auto t=(IEType)tlv.type;
        if (t==IEType::QerId){ cg::ByteReader rr(tlv.value.data(), tlv.value.size()); q.id.id=rr.u32(); }
        else if (t==IEType::Mbr){
            cg::ByteReader rr(tlv.value.data(), tlv.value.size());
            auto b1=rr.take(8), b2=rr.take(8);
            uint64_t ul=0,dl=0; for(int i=0;i<8;i++) ul=(ul<<8)|b1[i]; for(int i=0;i<8;i++) dl=(dl<<8)|b2[i];
            q.mbr_ul=ul; q.mbr_dl=dl;
        }
    }
    return q;
}
static std::vector<uint8_t> enc_est_req(const SessionEstablishmentRequest& req){
    cg::ByteWriter w;
    enc_tlv(w, IEType::NodeId, enc_node_id(req.node_id));
    enc_tlv(w, IEType::FSeid, enc_fseid(req.cp_fseid));
    for (auto& p : req.pdrs) enc_tlv(w, IEType::CreatePdr, enc_pdr(p));
    for (auto& f : req.fars) enc_tlv(w, IEType::CreateFar, enc_far(f));
    for (auto& q : req.qers) enc_tlv(w, IEType::CreateQer, enc_qer(q));
    return w.buf;
}
static SessionEstablishmentRequest dec_est_req(const std::vector<uint8_t>& body){
    cg::ByteReader r(body.data(), body.size()); SessionEstablishmentRequest req{};
    while(!r.eof()){
        auto tlv=dec_tlv(r); auto t=(IEType)tlv.type;
        if (t==IEType::NodeId) req.node_id=dec_node_id(tlv.value);
        else if (t==IEType::FSeid) req.cp_fseid=dec_fseid(tlv.value);
        else if (t==IEType::CreatePdr) req.pdrs.push_back(dec_pdr(tlv.value));
        else if (t==IEType::CreateFar) req.fars.push_back(dec_far(tlv.value));
        else if (t==IEType::CreateQer) req.qers.push_back(dec_qer(tlv.value));
    }
    return req;
}
static std::vector<uint8_t> enc_est_rsp(const SessionEstablishmentResponse& rsp){
    cg::ByteWriter w; cg::ByteWriter c; c.u8((uint8_t)rsp.cause);
    enc_tlv(w, IEType::Cause, c.buf);
    return w.buf;
}
static SessionEstablishmentResponse dec_est_rsp(const std::vector<uint8_t>& body){
    cg::ByteReader r(body.data(), body.size()); SessionEstablishmentResponse rsp{};
    while(!r.eof()){
        auto tlv=dec_tlv(r);
        if ((IEType)tlv.type==IEType::Cause){ cg::ByteReader rr(tlv.value.data(), tlv.value.size()); rsp.cause=(Cause)rr.u8(); }
    }
    return rsp;
}
std::vector<uint8_t> encode(const Message& m){
    cg::ByteWriter body;
    if (std::holds_alternative<SessionEstablishmentRequest>(m.body)) body.bytes(enc_est_req(std::get<SessionEstablishmentRequest>(m.body)));
    else if (std::holds_alternative<SessionEstablishmentResponse>(m.body)) body.bytes(enc_est_rsp(std::get<SessionEstablishmentResponse>(m.body)));
    else { auto tlv=std::get<TLV>(m.body); cg::ByteWriter w; enc_tlv(w,(IEType)tlv.type,tlv.value); body.bytes(w.buf); }
    cg::ByteWriter out; enc_header(out, m.hdr, (uint16_t)body.buf.size()); out.bytes(body.buf); return out.buf;
}
Message decode(const uint8_t* data, size_t len){
    cg::ByteReader r(data, len); Message m{}; m.hdr=dec_header(r);
    if (r.remaining() < m.hdr.msg_len) throw std::runtime_error("PFCP truncated body");
    auto body=r.take(m.hdr.msg_len);
    auto mt=(MsgType)m.hdr.msg_type;
    if (mt==MsgType::SessionEstReq) m.body=dec_est_req(body);
    else if (mt==MsgType::SessionEstRsp) m.body=dec_est_rsp(body);
    else { cg::ByteReader rr(body.data(), body.size()); m.body=dec_tlv(rr); }
    return m;
}
} // namespace cg::pfcp
