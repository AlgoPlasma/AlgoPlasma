// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/shared_geometry.hpp>
#include "material_shared_face_internal.hpp"
#include "backend_failure_detail.hpp"
namespace algoplasma::geometry::implicit::detail {
struct SharedGeometryContext {
    SharedFaceRef support;
    std::array<std::shared_ptr<const PiecewiseGeometryContext>,2> originals;
    std::vector<SharedFaceProofDomain> domains;
    std::vector<std::vector<::algoplasma::geometry::implicit::SharedSourceFact>> facts;
    std::vector<SharedBoundaryOccurrence> occurrences;
    std::map<std::size_t,std::size_t> halfedge_occurrences;
    std::map<std::tuple<std::size_t,std::size_t,std::size_t>,std::size_t> point_occurrences;
    std::vector<std::vector<std::vector<std::size_t>>> piece_cycles;
    std::vector<std::vector<std::size_t>> piece_isolated;
    std::vector<std::string> piece_keys;
    SharedGeometryContext(SharedFaceRef s,std::array<std::shared_ptr<const PiecewiseGeometryContext>,2> o):support(std::move(s)),originals(std::move(o)){}
};
struct SharedPieceData {
    std::shared_ptr<const SharedGeometryContext> owner;std::size_t ordinal=0;
    std::vector<SharedSourceFactRef> facts;
    std::vector<::algoplasma::geometry::implicit::SharedBoundaryCycle> cycles;std::vector<SharedPointOccurrence> isolated;
};
struct SharedSupportData {
    std::shared_ptr<const SharedGeometryContext> owner;std::size_t group=0;std::string key;
    std::vector<SharedFacePieceRef> pieces;
    std::vector<::algoplasma::geometry::implicit::SharedBoundaryCycle> cycles;std::vector<SharedPointOccurrence> isolated;
};
struct SharedGeometryAccess {
    static SharedSourceFactRef fact(std::shared_ptr<const SharedGeometryContext> p,std::size_t c,std::size_t s){return SharedSourceFactRef(std::move(p),c,s);}
    static SharedBoundaryOccurrenceRef occurrence(std::shared_ptr<const SharedGeometryContext> p,std::size_t n){return SharedBoundaryOccurrenceRef(std::move(p),n);}
    static SharedFacePieceRef piece(std::shared_ptr<const SharedPieceData> p){return SharedFacePieceRef(std::move(p));}
    static SharedFaceSupportRef face(std::shared_ptr<const SharedSupportData> p){return SharedFaceSupportRef(std::move(p));}
    static const SharedSupportData& get(const SharedFaceSupportRef& p){return *p.data_;}
    static const SharedPieceData& get(const SharedFacePieceRef& p){return *p.data_;}
    static std::shared_ptr<const SharedGeometryContext> owner(const SharedBoundaryOccurrenceRef& p){return p.owner_;}
};
namespace shared_geometry_internal {
using geometry_internal::Work;using geometry_internal::P3;
using PublicSharedFaceQuery=::algoplasma::geometry::implicit::SharedFaceQuery;
template<class Out,class Point,class Function>Result<Out> public_query(const Point& p,const AnalysisBudget& budget,Function&& f){
    AnalysisWork work{budget,{}};const auto before=work.used;
    try{if(geometry_internal::stopped(work)){Out out;out.diagnostics.push_back(*work.failure);return success(std::move(out));}AnalysisScope scope(work);geometry_internal::Ledger ledger(work);auto point=geometry_internal::parse_point(p,ledger.w);auto out=f(point,work);if(out)out.value->consumption=difference(work.used,before);return out;}
    catch(const support_internal::InputError& e){return {std::nullopt,{e.diagnostic}};}catch(const Failure& e){if(!work.failure)return failure<Out>(e);Out out;out.diagnostics.push_back(*work.failure);out.consumption=difference(work.used,before);return success(std::move(out));}
}
std::shared_ptr<SharedGeometryContext> import_shared_geometry(SharedFaceRef,
    std::array<std::shared_ptr<const PiecewiseGeometryContext>,2>,AnalysisWork&);
SharedFaceSupportRef freeze_shared_group(std::shared_ptr<const SharedGeometryContext>,std::size_t,Work&);
Result<PublicSharedFaceQuery> query_with_work(const SharedFaceSupportRef&,const P3&,AnalysisWork&);
Result<SharedOriginalNormalQuery> normals_with_work(const SharedFaceSupportRef&,const P3&,const NormalQueryRequest&,AnalysisWork&);
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
