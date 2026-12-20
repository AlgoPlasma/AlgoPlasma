// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "implicit_support_detail.hpp"
#include <algoplasma/geometry/trace_overlay.hpp>
#include <algoplasma/geometry/planar_partition.hpp>
namespace algoplasma::geometry::implicit::detail {
struct TraceOverlayData {
    TraceOverlayRequest request;
    LineCompleteness completeness=LineCompleteness::Partial;
    std::vector<TraceEntry> traces;
    std::vector<LinePartition> analyses;
    std::vector<TraceRootEvent> roots;
    std::vector<TraceInterval> intervals;
    std::vector<TraceEndpointEvent> endpoints;
    std::vector<TraceKey> zero;
    std::vector<TraceUnresolved> unresolved;
    AnalysisConsumption used;
    std::vector<Diagnostic> diagnostics;
};
struct PlanarContext {
    CheckedDefinition definition;
    PlanarRequest request;
    int parameter=0,fiber=1;
    std::optional<MonotoneEvidence> monotone;
    std::optional<TraceOverlay> overlay;
    Sign entire_sign=Sign::Unresolved;
};
struct CurveData { std::shared_ptr<const PlanarContext> context; ProjectionComponent projection; std::size_t id=0; };
struct PlanarData {
    std::shared_ptr<const PlanarContext> context;
    LineCompleteness completeness=LineCompleteness::Partial;
    std::vector<PlanarRegion> regions;
    std::vector<PlanarCurve> curves;
    std::vector<PlanarZeroLayer> zero;
    std::vector<PlanarBoundaryTrace> boundary;
    std::vector<PlanarBoundaryPoint> points;
    std::vector<PlanarUnresolved> unresolved;
    std::vector<Diagnostic> diagnostics;
    AnalysisConsumption used;
};
struct PlanarAccess {
    static TraceOverlay overlay(std::shared_ptr<const TraceOverlayData> p){return TraceOverlay(std::move(p));}
    static const TraceOverlayData& get(const TraceOverlay& o){return *o.data_;}
    static CurveSupport curve(std::shared_ptr<const CurveData> p){return CurveSupport(std::move(p));}
    static const CurveData& get(const CurveSupport& c){return *c.data_;}
    static PlanarPartition planar(std::shared_ptr<const PlanarData> p){return PlanarPartition(std::move(p));}
    static const PlanarData& get(const PlanarPartition& p){return *p.data_;}
    static std::shared_ptr<const PlanarData> owned(const PlanarPartition& p){return p.data_;}
};
Result<TraceOverlay> overlay_with_work(const CheckedDefinition&,TraceOverlayRequest,AnalysisWork&);
Result<PlanarPartition> planar_with_work(const CheckedDefinition&,PlanarRequest,AnalysisWork&);
Result<PlanarPointQuery> planar_query_with_work(const PlanarPartition&,const std::array<std::string,2>&,AnalysisWork&);
Result<CurveQuery> curve_query_with_work(const CurveSupport&,const std::string&,const std::string&,AnalysisWork&);
std::string binding_identity(const CheckedDefinition&,const TraceSpec&);
int compare_parameters(const std::string&,const std::string&);
RootOrder compare_parameter_root(const std::string&,const RootSupport&,const RootLocation* known=nullptr);
bool same_coordinate(const std::string&,const std::string&);
void validate_planar(const CheckedDefinition&,const PlanarRequest&);
FunctionRange planar_range(const CheckedDefinition&,const PlanarRequest&);
TraceSpec boundary_spec(const PlanarRequest&,RectangleEdge);
std::pair<int,bool> edge_coordinate(RectangleEdge);
int parameter_endpoint(const PlanarContext&,const std::string&,EndpointRef);
int projection_membership(const PlanarContext&,const ProjectionComponent&,const std::string&);
Sign planar_point_sign(const PlanarContext&,const std::array<std::string,2>&,AnalysisWork&);
RootSupport fiber_root(const PlanarContext&,const std::string&,AnalysisWork&);
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
