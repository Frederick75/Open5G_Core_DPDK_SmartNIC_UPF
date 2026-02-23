#include "upf/gtpu.hpp"
namespace cg::upf::gtpu {
static uint16_t be16(const uint8_t* p){ return (uint16_t)((p[0]<<8)|p[1]); }
static uint32_t be32(const uint8_t* p){ return ((uint32_t)p[0]<<24)|((uint32_t)p[1]<<16)|((uint32_t)p[2]<<8)|p[3]; }
std::optional<Header> parse(const uint8_t* data, size_t len){
    if (len<8) return std::nullopt;
    Header h{};
    h.flags=data[0]; h.msg_type=data[1]; h.length=be16(data+2); h.teid=be32(data+4);
    bool e=(h.flags&0x04)!=0, s=(h.flags&0x02)!=0, pn=(h.flags&0x01)!=0;
    size_t off=8;
    if (e||s||pn){
        if (len<off+4) return std::nullopt;
        h.seq=be16(data+off); h.npdu=data[off+2]; h.next_ext=data[off+3]; off+=4;
        if (e){
            uint8_t next=h.next_ext;
            while(next!=0){
                if (len<off+2) return std::nullopt;
                uint8_t ext_len=data[off];
                size_t adv=(size_t)ext_len*4; if (adv<4) adv=4;
                if (len<off+adv) return std::nullopt;
                next=data[off+adv-1];
                off+=adv;
            }
        }
    }
    h.header_len=off;
    return h;
}
size_t decap_offset(const Header& h){ return h.header_len; }
} // namespace cg::upf::gtpu
