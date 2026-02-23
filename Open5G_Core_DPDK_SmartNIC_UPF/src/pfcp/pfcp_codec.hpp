#pragma once
#include "pfcp/pfcp.hpp"
#include <vector>
namespace cg::pfcp {
std::vector<uint8_t> encode(const Message& m);
Message decode(const uint8_t* data, size_t len);
} // namespace cg::pfcp
