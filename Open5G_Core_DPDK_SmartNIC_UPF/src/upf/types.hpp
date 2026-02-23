#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <atomic>

namespace cg::upf {

enum class FarAction { Drop, Forward };

struct Far { uint32_t far_id{0}; FarAction action{FarAction::Forward}; std::string network_instance{"internet"}; };
struct Qer { uint32_t qer_id{0}; uint64_t mbr_ul{0}; uint64_t mbr_dl{0}; };
struct Pdr { uint16_t pdr_id{0}; uint32_t precedence{0}; uint32_t teid{0}; uint32_t far_id{0}; uint32_t qer_id{0}; bool has_qer{false}; };

struct Session {
    uint64_t seid{0};
    std::vector<Pdr> pdrs;
    std::vector<Far> fars;
    std::vector<Qer> qers;
    std::atomic<uint32_t> refcnt{0};
    std::atomic<bool> dying{false};
};
} // namespace cg::upf
