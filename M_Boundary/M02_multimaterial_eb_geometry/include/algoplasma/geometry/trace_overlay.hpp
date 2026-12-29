// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/analysis_budget.hpp>
#include <algoplasma/geometry/line_partition.hpp>
namespace algoplasma::geometry::implicit {
struct TraceKeyTag;
using TraceKey=Id<TraceKeyTag>;
struct TraceSpec { TraceKey key; SourceId source; LineBinding binding; std::string role; };
struct TraceOverlayRequest { std::vector<TraceSpec> traces; AnalysisBudget budget; };
struct TraceEntry { TraceSpec spec; std::size_t analysis=0; };
struct TraceSign { TraceKey trace; Sign sign=Sign::Unresolved; };
struct TraceRootRef { TraceKey trace; RootRecord root; }; ///< Owns the original binding's scalar support.
struct TraceRootEvent {
    std::size_t id=0;
    std::vector<TraceRootRef> roots;
    std::vector<TraceSign> signs;
    bool request_lower=false,request_upper=false;
};
struct TraceInterval { EndpointRef lower,upper; std::vector<TraceSign> signs; };
struct TraceEndpointEvent { EndpointRef endpoint; std::vector<TraceSign> signs; };
struct TraceUnresolved { std::optional<TraceKey> trace; Bounds extent; std::string reason; };
namespace detail { struct TraceOverlayData; struct PlanarAccess; }
class TraceOverlay {
public:
    LineCompleteness completeness() const noexcept;
    const TraceOverlayRequest& request() const noexcept;
    const std::vector<TraceEntry>& traces() const noexcept;
    const std::vector<LinePartition>& analyses() const noexcept;
    const std::vector<TraceRootEvent>& roots() const noexcept;
    const std::vector<TraceInterval>& open_intervals() const noexcept;
    const std::vector<TraceEndpointEvent>& endpoint_events() const noexcept;
    const std::vector<TraceKey>& zero_traces() const noexcept;
    const std::vector<TraceUnresolved>& unresolved_spans() const noexcept;
    const AnalysisConsumption& consumption() const noexcept;
    const std::vector<Diagnostic>& diagnostics() const noexcept;
private:
    explicit TraceOverlay(std::shared_ptr<const detail::TraceOverlayData> p):data_(std::move(p)){}
    std::shared_ptr<const detail::TraceOverlayData> data_;
    friend struct detail::PlanarAccess;
};
Result<TraceOverlay> overlay_traces(const CheckedDefinition&,TraceOverlayRequest);
} // namespace algoplasma::geometry::implicit

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
