// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "area_support_detail.hpp"
#include "root_budget_detail.hpp"
#include <algoplasma/geometry/cartesian_cell.hpp>
namespace algoplasma::geometry::implicit::detail {
class SingleSourceMaterialQuota;
struct RegularCellSection;
struct CellRegionData {Sign sign=Sign::Unresolved;std::optional<PlanarAreaSupport> area;std::optional<std::size_t> component;};
struct CellSurfaceData {PlanarAreaSupport area;std::size_t negative=0,positive=0,component=0;};
struct CellContext {
    CellContext(CheckedDefinition d,CellRequest r):definition(std::move(d)),request(std::move(r)){}
    CheckedDefinition definition;
    CellRequest request;
    std::optional<::algoplasma::geometry::implicit::Prepared> prepared;
    LineCompleteness completeness=LineCompleteness::Partial;
    CellRoute route=CellRoute::Unresolved;
    std::optional<FunctionRange> range;
    std::optional<CellMonotonicity> monotone;
    std::array<int,2> axes{0,1};
    std::vector<int> axis_attempts;
    std::optional<ProductPartition> product;
    std::optional<AffinePartition> affine;
    std::optional<AlgebraicPartition> algebraic;
    std::shared_ptr<const RegularCellSection> ordinary;
    std::array<std::optional<StratifiedSelection>,3> selections;
    std::vector<std::size_t> negative_map,positive_map;
    std::vector<CellRegionData> regions;
    std::vector<CellSurfaceData> surfaces;
    std::vector<CellBackendAttempt> attempts;
    std::vector<Diagnostic> diagnostics;
};
struct CellData {std::shared_ptr<const CellContext> context;std::vector<CellRegion> regions;std::vector<CellRootSurface> surfaces;AnalysisConsumption used;};
struct CellAccess {
    static CellPartition cell(std::shared_ptr<const CellData> p){return CellPartition(std::move(p));}
    static const CellData& get(const CellPartition& p){return *p.data_;}
    static VolumeSupport volume(std::shared_ptr<const CellContext> p,std::size_t id){return VolumeSupport(std::move(p),id);}
    static RootSurfaceSupport surface(std::shared_ptr<const CellContext> p,std::size_t id){return RootSurfaceSupport(std::move(p),id);}
    static std::shared_ptr<const CellContext> owned(const VolumeSupport& p){return p.context_;}
    static std::shared_ptr<const CellContext> owned(const RootSurfaceSupport& p){return p.context_;}
};
FunctionRange cell_range(const ::algoplasma::geometry::implicit::Prepared&,const SourceId&,const std::array<std::string,3>&,const std::array<std::string,3>&);
Sign cell_sign(const CellContext&,const std::array<std::string,3>&,AnalysisWork&);
RootSupport cell_root(const CellContext&,const LineBinding&,Sign physical_lower,Sign physical_upper,AnalysisWork&);
Result<CellPartition> cell_with_work(const CheckedDefinition&,CellRequest,AnalysisWork&,SingleSourceMaterialQuota* =nullptr);
Result<CellPointQuery> cell_query_with_work(const CellContext&,const std::array<std::string,3>&,AnalysisWork&);
Result<CellSupportQuery> volume_query_with_work(const VolumeSupport&,const std::array<std::string,3>&,AnalysisWork&);
Result<CellSupportQuery> surface_query_with_work(const RootSurfaceSupport&,const std::array<std::string,3>&,AnalysisWork&);
Result<CellRootLocation> cell_locate_with_work(const RootSurfaceSupport&,const std::array<std::string,2>&,const std::string&,AnalysisWork&);
Result<CellGradient> cell_gradient_with_work(const RootSurfaceSupport&,const std::array<std::string,3>&,AnalysisWork&);
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
