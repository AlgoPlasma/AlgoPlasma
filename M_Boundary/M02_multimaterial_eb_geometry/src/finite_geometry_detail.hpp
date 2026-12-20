// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/finite_geometry.hpp>
#include "piecewise_geometry_detail.hpp"
#include "shared_geometry_detail.hpp"
#include "boundary_preparation_detail.hpp"
namespace algoplasma::geometry::implicit::detail {
struct FiniteAccess {
    static FiniteFeatureRef feature(std::shared_ptr<const OrderedFeatureRef> p){return FiniteFeatureRef(std::move(p));}
    static FiniteFeatureRef feature(std::shared_ptr<const CylindricalFeatureRef> p){return FiniteFeatureRef(std::move(p));}
    static const auto& support(const FiniteFeatureRef& p){return p.support_;}
    static FiniteBoundaryOccurrenceRef occurrence(FiniteFaceSupportRef f,unsigned kind,std::size_t cycle,std::size_t use){return FiniteBoundaryOccurrenceRef(std::move(f),kind,cycle,use);}
    static unsigned kind(const FiniteBoundaryOccurrenceRef& p){return p.kind_;}
    static std::size_t cycle(const FiniteBoundaryOccurrenceRef& p){return p.cycle_;}
    static std::size_t use(const FiniteBoundaryOccurrenceRef& p){return p.use_;}
    static FiniteFeatureRef feature(std::shared_ptr<const FeatureGeometryData> p){return FiniteFeatureRef(std::move(p));}
    static FiniteFeatureRef feature(PiecewiseFeatureRef p){return FiniteFeatureRef(std::move(p));}
    static const GeometricFaceRef& geometry(const FiniteFaceSupportRef& r){return r.geometry_;}
    static const PreparationFaceData& data(const FiniteFaceSupportRef& r){return BoundaryAccess::get(r.geometry_);}
    static FiniteFaceSupportRef face(GeometricFaceRef g){return FiniteFaceSupportRef(std::move(g));}
    static FiniteFacePieceRef piece(FiniteFaceSupportRef f,std::size_t p){return FiniteFacePieceRef(std::move(f),p);}
    static SourceSupportRef source(FiniteFacePieceRef p,std::size_t s){return SourceSupportRef(std::move(p),s);}
};
namespace finite_internal {
using geometry_internal::Work;using geometry_internal::P3;using geometry_internal::Q;
const CheckedDefinition& definition(const GeometricFaceRef&)noexcept;
std::size_t piece_position(const FiniteFaceSupportRef&,std::size_t,Work&);
Result<FiniteFaceQuery> query_with_work(const FiniteFaceSupportRef&,const P3&,AnalysisWork&);
std::optional<Q> original_exact_node_value(const CheckedDefinition&,std::size_t,const P3&,Work&);
Result<FiniteSourceQuery> original_point_with_work(const CheckedDefinition&,const SourceId&,const P3&,AnalysisWork&);
Result<FiniteSourceQuery> source_with_work(const SourceSupportRef&,const P3&,AnalysisWork&);
Result<FiniteOriginalNormalQuery> normals_with_work(const FiniteFaceSupportRef&,const P3&,const NormalQueryRequest&,AnalysisWork&);
std::optional<std::string> exact_decimal(const Q&,Work&);
// Already validated original decimal metadata, metered at the actual parse size.
Q native_decimal(const std::string&,Work&);
Result<AreaPointQuery> area_exact(const PlanarAreaSupport&,const std::array<Q,2>&,AnalysisWork&,const SourceSupportRef* =nullptr,const P3* =nullptr);
FiniteNormalValue interval_normal_with_work(const std::array<Bounds,3>&,const NormalQueryRequest&,Work&);
PiecewiseDifferentiability source_differentiability(Smoothness)noexcept;
FiniteNormalValue normal_value(const CertifiedNormal&,Work&);
template<class Out>Out stopped(AnalysisWork& work,const AnalysisConsumption& before){
    Out out;out.consumption=difference(work.used,before);
    if(work.failure)out.diagnostics.push_back(*work.failure);
    return out;
}
template<class Out,class Function>Result<Out> public_query(const ExactPhysicalPoint& p,const AnalysisBudget& b,Function&& function){
    AnalysisWork work{b,{}};const auto before=work.used;
    try{
        if(geometry_internal::stopped(work))return success(stopped<Out>(work,before));
        AnalysisScope scope(work);geometry_internal::Ledger ledger(work);
        auto point=geometry_internal::parse_point(p,ledger.w);
        auto result=function(point,work);
        if(result)result.value->consumption=difference(work.used,before);
        return result;
    }catch(const support_internal::InputError& e){return {std::nullopt,{e.diagnostic}};}
    catch(const Failure& e){
        if(is_numeric_environment_failure(e.diagnostic)||!work.failure)return failure<Out>(e);
        return success(stopped<Out>(work,before));
    }
}
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 21:27 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 20:35 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-06 16:40 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 13:24 +0800 | Kunpeng Zhong | edit (Codex-assisted)
