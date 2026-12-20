// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "planar_product_detail.hpp"
#include "planar_affine_detail.hpp"
#include "planar_algebraic_detail.hpp"
#include <algoplasma/geometry/planar_area.hpp>
namespace algoplasma::geometry::implicit::detail {
using AreaOwner=std::variant<std::shared_ptr<const PlanarData>,std::shared_ptr<const SelectionData>>;
struct AreaBoundaryData {
    AreaOwner owner;
    AreaBoundaryKind kind=AreaBoundaryKind::Stratum;
    int dimension=0;
    std::size_t entity=0,trace=0;
    std::vector<RectangleEdge> edges;
    std::vector<std::size_t> associated;
    std::optional<PlanarPartition> ordinary;
    std::optional<ProductPartition> product;
    std::optional<AffinePartition> affine;
    std::optional<AlgebraicPartition> algebraic;
};
struct AreaData {
    AreaOwner owner;
    AreaBackend backend=AreaBackend::Ordinary;
    std::array<int,2> axes;
    std::array<std::string,2> lower,upper;
    std::size_t component=0;
    std::vector<PlaneTraceSpec> traces;
    std::optional<AreaEmbedding> embedding;
    std::vector<AreaBoundaryRef> boundary;
    AnalysisConsumption used;
};
struct AreaAccess {
    static PlanarAreaSupport area(std::shared_ptr<const AreaData> p){return PlanarAreaSupport(std::move(p));}
    static std::shared_ptr<const AreaData> owned(const PlanarAreaSupport& p){return p.data_;}
    static AreaBoundaryRef boundary(std::shared_ptr<const AreaBoundaryData> p){return AreaBoundaryRef(std::move(p));}
};
Result<PlanarAreaSupport> area_with_work(const PlanarPartition&,std::size_t,AnalysisWork&);
Result<PlanarAreaSupport> area_with_work(const ProductPartition&,const ProductSelection&,std::size_t,AnalysisWork&);
Result<PlanarAreaSupport> area_with_work(const AffinePartition&,const AffineSelection&,std::size_t,AnalysisWork&);
Result<PlanarAreaSupport> area_with_work(const AlgebraicPartition&,const AlgebraicSelection&,std::size_t,AnalysisWork&);
Result<AreaPointQuery> area_query_with_work(const PlanarAreaSupport&,const std::array<std::string,2>&,AnalysisWork&);
Result<AreaWitness> witness_with_work(const PlanarAreaSupport&,const AreaWitnessBudget&,AnalysisWork&);
struct OpenFence {std::string rational;std::optional<RootSupport> root;std::optional<RootLocation> location;};
std::string open_decimal(OpenFence,OpenFence,const AreaWitnessBudget&,AnalysisWork&);
std::string dyadic_decimal(const Rational&,const AreaWitnessBudget&);
OpenFence overlay_fence(const TraceOverlay&,EndpointRef,const std::string&,const std::string&);
OpenFence line_fence(const LinePartition&,EndpointRef);
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
