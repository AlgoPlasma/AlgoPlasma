// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/stratified_partition.hpp>
namespace algoplasma::geometry::implicit {
struct ProductRequest {
    std::array<int,2> axes{0,1};
    std::array<std::string,2> lower,upper;
    std::vector<PlaneTraceSpec> planes;
    AnalysisBudget budget;
    std::size_t maximum_planes=8,maximum_witness_candidates=64;
};
enum class ProductRoute { StrictSign, WholeZero, SingleAxis, Separated };
struct ProductWitness { std::array<std::string,2> point; Sign sign=Sign::Unresolved; };
struct PlaneAnalysis {
    SourceId source;
    std::string fixed;
    ProductRoute route=ProductRoute::Separated;
    Sign entire_sign=Sign::Unresolved;
    std::optional<ProductWitness> witness;
    std::array<std::optional<LineBinding>,2> fibers;
    std::string evidence;
    std::size_t witness_candidates=0;
};
struct PlaneEntry {
    PlaneTraceSpec spec;
    std::size_t analysis=0;
    std::array<std::optional<TraceKey>,2> fibers;
};
/// A point or an open interval, with exact endpoint references into overlay.
struct ProductAxisPart {
    std::size_t id=0;
    int dimension=0;
    bool request_boundary=false;
    EndpointRef lower,upper;
    std::vector<TraceSign> signs;
};
struct ProductAxis {
    std::optional<TraceOverlay> overlay;
    std::vector<ProductAxisPart> parts;
};
/// Index record: consume together with its owning ProductPartition. Exact bounds
/// are axis-part EndpointRefs and the corresponding overlay's RootSupports.
struct ProductCellSupport { std::size_t stratum=0; std::array<std::size_t,2> axis_parts{}; };
struct ProductZeroLayer { TraceKey trace; int dimension=2; };
struct ProductConsumption {
    AnalysisConsumption work;
    std::size_t plane_analyses=0,plane_cache_hits=0,witness_candidates=0,derived_roles=0;
};
using ProductPointState=StratifiedPointState;
using ProductPointQuery=StratifiedPointQuery;
using ProductSelection=StratifiedSelection;
namespace detail { struct ProductData; struct ProductAccess; struct SelectionData; }
class ProductPartition {
public:
    LineCompleteness completeness() const noexcept;
    const ProductRequest& request() const noexcept;
    const std::vector<PlaneEntry>& planes() const noexcept;
    const std::vector<PlaneAnalysis>& analyses() const noexcept;
    const std::array<ProductAxis,2>& axes() const noexcept;
    const std::vector<StratifiedCell>& strata() const noexcept;
    const std::vector<ProductCellSupport>& supports() const noexcept;
    const std::vector<ProductZeroLayer>& zero_layers() const noexcept;
    const ProductConsumption& consumption() const noexcept;
    const std::vector<Diagnostic>& diagnostics() const noexcept;
    Result<ProductPointQuery> query(const std::array<std::string,2>& original_decimal_point,
                                    const AnalysisBudget& = {}) const;
private:
    explicit ProductPartition(std::shared_ptr<const detail::ProductData> p):data_(std::move(p)){}
    std::shared_ptr<const detail::ProductData> data_;
    friend struct detail::ProductAccess;
};
Result<ProductPartition> partition_product(const CheckedDefinition&,ProductRequest);
Result<ProductSelection> select_product(const ProductPartition&,StrictSelector,const AnalysisBudget& = {});
} // namespace algoplasma::geometry::implicit

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
