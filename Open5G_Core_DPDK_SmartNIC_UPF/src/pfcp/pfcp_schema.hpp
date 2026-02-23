#pragma once
#include "pfcp/pfcp.hpp"
#include <tuple>
namespace cg::pfcp::schema {
enum class Card { One, ZeroOrOne, Many };
template<cg::pfcp::IEType T, Card C, typename FieldT>
struct Field { static constexpr cg::pfcp::IEType type=T; static constexpr Card card=C; using value_type=FieldT; };

struct PdiSchema {
    using fields = std::tuple<
        Field<cg::pfcp::IEType::SourceInterface, Card::One, cg::pfcp::SrcInterface>,
        Field<cg::pfcp::IEType::FTeid, Card::ZeroOrOne, cg::pfcp::FTeid>,
        Field<cg::pfcp::IEType::UeIpAddress, Card::ZeroOrOne, cg::pfcp::UeIpAddress>
    >;
};
struct PdrSchema {
    using fields = std::tuple<
        Field<cg::pfcp::IEType::PdrId, Card::One, cg::pfcp::PdrId>,
        Field<cg::pfcp::IEType::Precedence, Card::One, cg::pfcp::Precedence>,
        Field<cg::pfcp::IEType::Pdi, Card::One, cg::pfcp::Pdi>,
        Field<cg::pfcp::IEType::FarId, Card::One, cg::pfcp::FarId>,
        Field<cg::pfcp::IEType::QerId, Card::ZeroOrOne, cg::pfcp::QerId>,
        Field<cg::pfcp::IEType::OuterHeaderRemoval, Card::ZeroOrOne, cg::pfcp::OuterHeaderRemoval>
    >;
};
struct FarSchema {
    using fields = std::tuple<
        Field<cg::pfcp::IEType::FarId, Card::One, cg::pfcp::FarId>,
        Field<cg::pfcp::IEType::ApplyAction, Card::One, cg::pfcp::ApplyAction>,
        Field<cg::pfcp::IEType::ForwardingParameters, Card::ZeroOrOne, cg::pfcp::ForwardingParameters>
    >;
};
} // namespace cg::pfcp::schema
