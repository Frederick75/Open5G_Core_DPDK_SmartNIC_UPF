#pragma once
#include <cstdint>
#include <vector>
#include <string>
#include <optional>
#include <variant>

namespace cg::pfcp {

struct Header {
    uint8_t  version{1};
    bool     s_flag{false};
    bool     mp_flag{false};
    uint8_t  msg_type{0};
    uint16_t msg_len{0};
    uint32_t seid_hi{0};
    uint32_t seid_lo{0};
    uint32_t seq{0};
    uint8_t  priority{0};
};

enum class MsgType : uint8_t { SessionEstReq = 50, SessionEstRsp = 51 };

enum class IEType : uint16_t {
    NodeId = 60,
    Cause  = 19,
    FSeid  = 57,
    CreatePdr = 1,
    CreateFar = 3,
    CreateQer = 7,
    PdrId = 56,
    FarId = 108,
    QerId = 109,
    Precedence = 29,
    Pdi = 2,
    SourceInterface = 20,
    FTeid = 21,
    UeIpAddress = 93,
    OuterHeaderRemoval = 95,
    ForwardingParameters = 4,
    DestinationInterface = 42,
    NetworkInstance = 22,
    ApplyAction = 44,
    Mbr = 26,
};

enum class Cause : uint8_t { RequestAccepted = 1, RequestRejected = 64 };

struct TLV { uint16_t type{0}; std::vector<uint8_t> value; };

struct NodeId { uint32_t ipv4{0}; };
struct FSeid { uint64_t seid{0}; uint32_t ipv4{0}; };

struct PdrId { uint16_t id{0}; };
struct FarId { uint32_t id{0}; };
struct QerId { uint32_t id{0}; };
struct Precedence { uint32_t value{0}; };

struct FTeid { uint32_t teid{0}; uint32_t ipv4{0}; };
struct UeIpAddress { uint32_t ipv4{0}; };

enum class SrcInterface : uint8_t { Access=0, Core=1 };
enum class DstInterface : uint8_t { Access=0, Core=1 };
enum class ApplyAction : uint8_t { Drop=1, Forward=2 };

struct OuterHeaderRemoval { uint8_t desc{0}; };

struct ForwardingParameters {
    DstInterface dst_if{DstInterface::Core};
    std::string  network_instance;
};

struct Pdi {
    SrcInterface src_if{SrcInterface::Access};
    std::optional<FTeid> fteid;
    std::optional<UeIpAddress> ue_ip;
};

struct Far { FarId id; ApplyAction action{ApplyAction::Forward}; std::optional<ForwardingParameters> fwd; };

struct Pdr {
    PdrId id;
    Precedence precedence;
    Pdi pdi;
    FarId far_id;
    std::optional<QerId> qer_id;
    std::optional<OuterHeaderRemoval> ohr;
};

struct Qer { QerId id; uint64_t mbr_ul{0}; uint64_t mbr_dl{0}; };

struct SessionEstablishmentRequest {
    NodeId node_id;
    FSeid  cp_fseid;
    std::vector<Pdr> pdrs;
    std::vector<Far> fars;
    std::vector<Qer> qers;
};

struct SessionEstablishmentResponse { Cause cause{Cause::RequestRejected}; };

struct Message {
    Header hdr;
    std::variant<SessionEstablishmentRequest, SessionEstablishmentResponse, TLV> body;
};

} // namespace cg::pfcp
