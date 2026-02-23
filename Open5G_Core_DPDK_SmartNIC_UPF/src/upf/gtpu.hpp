#pragma once
#include <cstdint>
#include <cstddef>
#include <optional>

namespace cg::upf::gtpu {
struct Header {
    uint8_t flags{0};
    uint8_t msg_type{0xFF};
    uint16_t length{0};
    uint32_t teid{0};
    uint16_t seq{0};
    uint8_t npdu{0};
    uint8_t next_ext{0};
    size_t header_len{0};
};
std::optional<Header> parse(const uint8_t* data, size_t len);
size_t decap_offset(const Header& h);
} // namespace cg::upf::gtpu
