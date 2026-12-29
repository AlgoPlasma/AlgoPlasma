// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/implicit_support.hpp>

namespace algoplasma::geometry::implicit {
struct LineRequest { std::vector<SourceId> sources; LineBinding binding; LineBudget budget; };
enum class LineCompleteness { Complete, Partial };
enum class EndpointKind { RequestLower, Root, RequestUpper };
struct EndpointRef { EndpointKind kind=EndpointKind::RequestLower; std::size_t root=0; };
struct SourceSign { SourceId source; Sign sign=Sign::Unresolved; std::string basis; };
struct RootContribution { SourceId source; std::optional<unsigned> multiplicity; };
struct RootRecord {
    std::size_t id;
    std::vector<RootContribution> sources;
    RootSupport support;
    RootLocation location;
    bool request_lower=false,request_upper=false;
};
struct OpenInterval { EndpointRef lower,upper; std::vector<SourceSign> signs; };
struct ZeroSpan { SourceId source; Bounds extent; std::string basis; };
struct UnresolvedSpan {
    SourceId source; Bounds extent; std::string reason;
    LineConsumption consumed;
};
struct EndpointEvent { EndpointRef endpoint; std::vector<SourceSign> signs; };
namespace detail { struct LineData; }
/// Complete means only the requested one-dimensional source interval is accounted for.
class LinePartition {
public:
    LineCompleteness completeness() const noexcept;
    const LineRequest& request() const noexcept;
    const std::vector<RootRecord>& roots() const noexcept;
    const std::vector<OpenInterval>& open_intervals() const noexcept;
    const std::vector<ZeroSpan>& zero_spans() const noexcept;
    const std::vector<UnresolvedSpan>& unresolved_spans() const noexcept;
    const std::vector<EndpointEvent>& endpoint_events() const noexcept;
    const LineConsumption& consumption() const noexcept;
    const std::vector<Diagnostic>& diagnostics() const noexcept;
private:
    explicit LinePartition(std::shared_ptr<const detail::LineData> p):data_(std::move(p)){}
    std::shared_ptr<const detail::LineData> data_;
    friend Result<LinePartition> partition_line(const CheckedDefinition&,LineRequest);
};
Result<LinePartition> partition_line(const CheckedDefinition&,LineRequest);
} // namespace algoplasma::geometry::implicit

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
