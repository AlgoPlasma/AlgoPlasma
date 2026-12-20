// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/curve_view.hpp>
#include "ordered_root_support_detail.hpp"
#include "assembled_geometry_detail.hpp"
#include <limits>
namespace algoplasma::geometry::implicit::detail {
using CurveViewBackend=std::variant<BoundaryCurveRef,PiecewiseFeatureRef,AssembledFeatureSupportRef,OrderedFeatureRef>;
enum class CurveViewChartAddressKind {Existing,ClippedNative,TransverseNative,MotherNative};
struct MotherViewChartAddress {std::size_t span=0,chart=0;};
struct CurveViewChartData {
    CurveViewChartAddressKind address_kind=CurveViewChartAddressKind::Existing;
    std::optional<MotherViewChartAddress> mother_chart;
    int axis=-1,direction=1;
    std::size_t original=0;
    std::array<std::optional<std::string>,2> rational;
    // Ordered: actual common point feature IDs, in ascending parameter order.
    // Segment: actual source/target end numbers in that same order.
    std::array<std::size_t,2> endpoints{};
    std::vector<std::size_t> backing;
    // Segment backings have their real finite physical parameter domains.
    // Slots remain chart-local; the ordinal above belongs to the old owner.
    std::vector<std::array<std::string,2>> backing_domains;
};
struct CurveViewData {
    std::string key;
    std::optional<CurveViewBackend> backend;
    std::optional<Coordinates> coordinates;
    CurveViewCapability capability=CurveViewCapability::Unresolved;
    std::optional<CurveTopology> topology;
    std::vector<CurveViewChartData> charts;
    std::optional<std::array<CurveViewEndOccurrence,2>> ends;
    AnalysisConsumption consumption;
    std::vector<Diagnostic> diagnostics;
};
struct CurveViewAccess {
    static CurveView view(std::shared_ptr<const CurveViewData> p){return CurveView(std::move(p));}
    static CurveChartView chart(std::shared_ptr<const CurveViewData> p,std::size_t i){return CurveChartView(std::move(p),i);}
    static CurveEndpointView endpoint(std::shared_ptr<const CurveViewData> p,std::size_t i,ChartEnd e){return CurveEndpointView(std::move(p),i,e);}
    static const auto& owner(const CurveView& p){return p.owner_;}
    static const auto& owner(const CurveChartView& p){return p.owner_;}
    static const auto& owner(const CurveEndpointView& p){return p.owner_;}
    static std::size_t index(const CurveChartView& p){return p.index_;}
};
namespace curve_view_internal {
using geometry_internal::Work;using geometry_internal::Q;using geometry_internal::P3;
struct Ledger:geometry_internal::Ledger {
    explicit Ledger(AnalysisWork& w):geometry_internal::Ledger(w){
        // This adapter has one authoritative cumulative parent record quota.
        limits.proof_records=std::numeric_limits<std::size_t>::max();
    }
};
[[noreturn]] inline void unresolved(const char* message){fail("CURVE_VIEW_CHAIN_UNRESOLVED",message,"curve view");}
inline void require(bool yes,const char* message){if(!yes)unresolved(message);}
template<class T>T accept(Result<T> r){
    rethrow_numeric_environment_failure(r.diagnostics);
    if(!r){if(r.diagnostics.empty())unresolved("original operation returned no result");const auto& e=r.diagnostics.front();fail(e.code,e.message,e.location);}
    return std::move(*r.value);
}
template<class T>T accept(JointOperation<T> r){
    rethrow_numeric_environment_failure(r.diagnostics);
    if(!r.value){if(r.diagnostics.empty())unresolved("exact joint operation returned no proof");const auto& e=r.diagnostics.front();fail(e.code,e.message,e.location);}
    return std::move(*r.value);
}
Q parameter(const std::string&,Work&);
void positive_width(const std::string&,Work&);
void exact_position(BoundaryPosition&,const std::string&,Work&);
void build_legacy(CurveViewData&,const BoundaryCurveRef&,AnalysisWork&);
void build_segments(CurveViewData&,const PiecewiseFeatureRef&,AnalysisWork&);
void build_segments(CurveViewData&,const AssembledFeatureSupportRef&,AnalysisWork&);
void build_clipped(CurveViewData&,const ClipFeatureAddress&,AnalysisWork&);
void clipped_query(CurveChartLocation&,const CurveViewData&,std::size_t,const std::string*,ChartEnd,const std::string&,AnalysisWork&);
void build_transverse_union(CurveViewData&,const TransverseUnionFeatureAddress&,AnalysisWork&);
void build_transverse(CurveViewData&,const TransverseFeatureAddress&,AnalysisWork&);
void transverse_query(CurveChartLocation&,const CurveViewData&,std::size_t,const std::string*,ChartEnd,const std::string&,AnalysisWork&);
void build_mother(CurveViewData&,const MotherFeatureAddress&,AnalysisWork&);
void mother_query(CurveChartLocation&,const CurveViewData&,std::size_t,const std::string*,ChartEnd,const std::string&,AnalysisWork&);
void build_ordered(CurveViewData&,const OrderedFeatureRef&,AnalysisWork&);
Result<CurveView> make_view_with_work(const std::string&,std::optional<CurveViewBackend>,AnalysisWork&);
Result<CurveView> make_view(const std::string&,std::optional<CurveViewBackend>,const AnalysisBudget&);
void legacy_query(CurveChartLocation&,const CurveViewData&,std::size_t,const std::string*,ChartEnd,const std::string&,AnalysisWork&);
void segment_query(CurveChartLocation&,const CurveViewData&,std::size_t,const std::string*,ChartEnd,const std::string&,AnalysisWork&);
void ordered_query(CurveChartLocation&,const CurveViewData&,std::size_t,const std::string*,ChartEnd,const std::string&,AnalysisWork&);
Result<CurveChartLocation> query(const std::shared_ptr<const CurveViewData>&,std::size_t,
    const std::string*,ChartEnd,const std::string&,AnalysisWork&);
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
