// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/trace_overlay.hpp>
namespace algoplasma::geometry::implicit {
struct PlaneTraceSpec { TraceKey key; SourceId source; std::string fixed="0",role; };
/// The selection algorithm consumes only these incidence/sign records.
struct StratifiedCell {
    std::size_t id=0;
    int dimension=0;
    bool request_interior=false;
    std::vector<TraceSign> signs;
    std::vector<std::size_t> boundary,cofaces;
};
enum class StratifiedPointState { InteriorStratum, RequestBoundary, Outside, Unresolved };
struct StratifiedPointQuery {
    StratifiedPointState state=StratifiedPointState::Unresolved;
    std::optional<std::size_t> stratum;
    int dimension=-1;
    std::vector<TraceSign> signs;
    std::vector<TraceKey> zero_layers;
    AnalysisConsumption consumption;
    std::vector<Diagnostic> diagnostics;
};
namespace detail { struct SelectionData; struct SelectionAccess; }
enum class SelectorOp { Atom, And, Or };
struct SelectorNode {
    SelectorOp op=SelectorOp::Atom;
    TraceKey trace;
    Sign sign=Sign::Negative;
    std::size_t a=0,b=0;
};
struct StrictSelector { std::vector<SelectorNode> nodes; std::size_t root=0; };
struct SelectedComponent {
    std::size_t id=0;
    std::vector<std::size_t> strata; ///< All selected dimensions, including auxiliary seams.
};
struct SelectionBoundary {
    std::size_t stratum=0;
    std::vector<std::size_t> components; ///< Closure associations do not connect components.
};
enum class SelectionPointState { Interior, NotSelected, RequestBoundary, Outside, Unresolved };
struct SelectionPointQuery {
    SelectionPointState state=SelectionPointState::Unresolved;
    std::optional<std::size_t> component,stratum;
    /// Interior is 2, including selected auxiliary lines/points. NotSelected and
    /// RequestBoundary use the base stratum dimension. Outside/Unresolved are -1.
    int dimension=-1;
    std::vector<TraceSign> signs;
    std::vector<std::size_t> boundary_components;
    AnalysisConsumption consumption;
    std::vector<Diagnostic> diagnostics;
};
class StratifiedSelection {
public:
    LineCompleteness completeness() const noexcept;
    const StrictSelector& selector() const noexcept;
    const std::vector<SelectedComponent>& components() const noexcept;
    const std::vector<SelectionBoundary>& boundary() const noexcept;
    const AnalysisConsumption& consumption() const noexcept;
    const std::vector<Diagnostic>& diagnostics() const noexcept;
    /// Product coordinates are original decimals. Affine/Algebraic coordinates accept
    /// bounded exact integer/integer values; validation follows the owning backend.
    Result<SelectionPointQuery> query(const std::array<std::string,2>& exact_point,
                                      const AnalysisBudget& = {}) const;
private:
    explicit StratifiedSelection(std::shared_ptr<const detail::SelectionData> p):data_(std::move(p)){}
    std::shared_ptr<const detail::SelectionData> data_;
    friend struct detail::SelectionAccess;
};
} // namespace algoplasma::geometry::implicit

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
