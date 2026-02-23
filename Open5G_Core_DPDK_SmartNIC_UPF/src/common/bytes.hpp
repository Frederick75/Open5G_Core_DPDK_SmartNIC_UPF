#pragma once
#include <cstdint>
#include <vector>
#include <string>
#include <stdexcept>

namespace cg {
inline uint16_t be16(uint16_t v) { return (uint16_t)((v>>8) | (v<<8)); }
inline uint32_t be32(uint32_t v) { return ((v>>24)&0xff) | ((v>>8)&0xff00) | ((v<<8)&0xff0000) | ((v<<24)&0xff000000); }
inline uint64_t be64(uint64_t v) {
    return ((uint64_t)be32((uint32_t)(v>>32))      ) |
           ((uint64_t)be32((uint32_t)(v & 0xffffffff)) << 32);
}

struct ByteWriter {
    std::vector<uint8_t> buf;
    void u8(uint8_t v) { buf.push_back(v); }
    void u16(uint16_t v) { buf.push_back((v>>8)&0xff); buf.push_back(v&0xff); }
    void u32(uint32_t v) { for(int i=3;i>=0;--i) buf.push_back((v>>(i*8))&0xff); }
    void bytes(const void* p, size_t n) {
        auto* b = reinterpret_cast<const uint8_t*>(p);
        buf.insert(buf.end(), b, b+n);
    }
    void bytes(const std::vector<uint8_t>& v) { bytes(v.data(), v.size()); }
};

struct ByteReader {
    const uint8_t* p{nullptr};
    size_t n{0};
    size_t off{0};
    ByteReader(const uint8_t* data, size_t len): p(data), n(len) {}
    bool eof() const { return off>=n; }
    size_t remaining() const { return n-off; }
    uint8_t  u8(){ if(remaining()<1) throw std::runtime_error("u8 underflow"); return p[off++]; }
    uint16_t u16(){ if(remaining()<2) throw std::runtime_error("u16 underflow"); uint16_t v=(p[off]<<8)|p[off+1]; off+=2; return v; }
    uint32_t u32(){ if(remaining()<4) throw std::runtime_error("u32 underflow"); uint32_t v=((uint32_t)p[off]<<24)|((uint32_t)p[off+1]<<16)|((uint32_t)p[off+2]<<8)|p[off+3]; off+=4; return v; }
    std::vector<uint8_t> take(size_t k){
        if (remaining()<k) throw std::runtime_error("take underflow");
        std::vector<uint8_t> v(p+off, p+off+k); off+=k; return v;
    }
};
} // namespace cg
