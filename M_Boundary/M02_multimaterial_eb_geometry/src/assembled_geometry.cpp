// SPDX-License-Identifier: GPL-3.0-only
#include "assembled_geometry_detail.hpp"
#include "backend_failure_detail.hpp"

namespace algoplasma::geometry::implicit {
AssembledFeatureSupportRef::AssembledFeatureSupportRef(std::shared_ptr<const detail::AssemblyContext> p,std::size_t n):owner_(std::move(p)),ordinal_(n){}
const AssembledFeatureRecord& AssembledFeatureSupportRef::record()const noexcept{return owner_->features[ordinal_];}const std::string& AssembledFeatureSupportRef::key()const noexcept{return record().key;}int AssembledFeatureSupportRef::dimension()const noexcept{return record().dimension;}
std::weak_ptr<const void> AssembledFeatureSupportRef::lifetime()const noexcept{return owner_;}bool AssembledFeatureSupportRef::same_owner(const AssembledFeatureSupportRef& r)const noexcept{return owner_==r.owner_;}
AssembledOccurrenceRef::AssembledOccurrenceRef(std::shared_ptr<const detail::AssemblyContext> p,std::size_t n):owner_(std::move(p)),ordinal_(n){}
const AssembledOccurrence& AssembledOccurrenceRef::record()const noexcept{return owner_->occurrences[ordinal_];}
AssembledFeatureSupportRef AssembledOccurrenceRef::feature()const{return detail::AssembledGeometryAccess::feature(owner_,record().feature);}
std::optional<std::array<AssembledOccurrenceRef,2>> AssembledOccurrenceRef::endpoints()const{if(record().dimension!=1)return {};return std::array<AssembledOccurrenceRef,2>{detail::AssembledGeometryAccess::occurrence(owner_,record().endpoint_occurrences[0]),detail::AssembledGeometryAccess::occurrence(owner_,record().endpoint_occurrences[1])};}
std::size_t AssembledOccurrenceRef::atomic_occurrence_count()const noexcept{return record().atomic_occurrences.empty()?1:record().atomic_occurrences.size();}
AssembledOccurrenceRef AssembledOccurrenceRef::atomic_occurrence(std::size_t i)const{if(record().atomic_occurrences.empty()){if(i)throw std::out_of_range("atomic assembled occurrence");return *this;}return detail::AssembledGeometryAccess::occurrence(owner_,record().atomic_occurrences.at(i));}
std::size_t AssembledOccurrenceRef::incident_occurrence_count()const noexcept{return record().incident_occurrences.size();}
AssembledOccurrenceRef AssembledOccurrenceRef::incident_occurrence(std::size_t i)const{return detail::AssembledGeometryAccess::occurrence(owner_,record().incident_occurrences.at(i));}
std::weak_ptr<const void> AssembledOccurrenceRef::lifetime()const noexcept{return owner_;}bool AssembledOccurrenceRef::same_owner(const AssembledOccurrenceRef& r)const noexcept{return owner_==r.owner_;}
} // namespace algoplasma::geometry::implicit

namespace algoplasma::geometry::implicit::detail::assembled_geometry_internal {
Result<PiecewiseFeatureQuery> query_with_work(const AssembledFeatureSupportRef& ref,const geometry_internal::P3& p,AnalysisWork& work){
    const auto before=work.used;PiecewiseFeatureQuery out;if(geometry_internal::stopped(work)){out.diagnostics.push_back(*work.failure);return success(std::move(out));}
    try{AnalysisScope scope(work);geometry_internal::Ledger ledger(work);auto& w=ledger.w;const auto& r=ref.record();
        for(std::size_t i=0;i<r.segments.size();++i){w.node();bool end=false;const auto& s=r.segments[i];if(geometry_internal::on_segment(p,geometry_internal::derived_point(s.source,w),geometry_internal::derived_point(s.target,w),w,&end)){w.record();out.assembled_segments.push_back(i);out.hit=true;}}
        for(std::size_t i=0;i<r.points.size();++i){w.node();if(p==geometry_internal::derived_point(r.points[i],w)){w.record();out.assembled_points.push_back(i);out.hit=true;out.boundary|=r.dimension==1&&!r.closed;}}
        if(out.hit){out.position.exact=geometry_internal::point(p,w);out.position.target_reached=true;}w.record();out.assembled_owner=std::make_shared<const AssembledFeatureSupportRef>(ref);out.state=GeometryQueryState::Complete;
    }catch(const Failure& e){rethrow_numeric_environment_failure({e.diagnostic});support_internal::latch(work,e.diagnostic);out=PiecewiseFeatureQuery{};out.diagnostics.push_back(*work.failure);}out.consumption=difference(work.used,before);return success(std::move(out));
}
} // namespace algoplasma::geometry::implicit::detail::assembled_geometry_internal
namespace algoplasma::geometry::implicit {
Result<PiecewiseFeatureQuery> AssembledFeatureSupportRef::query(const PhysicalPoint& p,const AnalysisBudget& b)const{return detail::shared_geometry_internal::public_query<PiecewiseFeatureQuery>(p,b,[&](const auto& q,auto& w){return detail::assembled_geometry_internal::query_with_work(*this,q,w);});}
Result<PiecewiseFeatureQuery> AssembledFeatureSupportRef::query(const ExactPhysicalPoint& p,const AnalysisBudget& b)const{return detail::shared_geometry_internal::public_query<PiecewiseFeatureQuery>(p,b,[&](const auto& q,auto& w){return detail::assembled_geometry_internal::query_with_work(*this,q,w);});}
Result<GeometryPosition> AssembledFeatureSupportRef::position(std::size_t segment,const std::string& parameter,const AnalysisBudget& b)const{
    detail::AnalysisWork work{b,{}};try{if(detail::geometry_internal::stopped(work))return {std::nullopt,{*work.failure}};detail::AnalysisScope scope(work);detail::geometry_internal::Ledger ledger(work);auto& w=ledger.w;const auto& r=record();if(segment>=r.segments.size())detail::support_internal::reject("ASSEMBLED_SEGMENT_RANGE","actual finite assembled segment required");auto t=w.parse(parameter);if(t<0||t>1)detail::support_internal::reject("ASSEMBLED_PARAMETER_RANGE","parameter must be in[0,1]");auto a=detail::geometry_internal::derived_point(r.segments[segment].source,w),z=detail::geometry_internal::derived_point(r.segments[segment].target,w);detail::geometry_internal::P3 p;for(unsigned k=0;k<3;++k)p[k]=w.add(a[k],w.mul(t,w.add(z[k],-a[k])));GeometryPosition out;out.exact=detail::geometry_internal::point(p,w);out.target_reached=true;return detail::success(std::move(out));}catch(const detail::support_internal::InputError& e){return {std::nullopt,{e.diagnostic}};}catch(const detail::Failure& e){return detail::failure<GeometryPosition>(e);}
}
} // namespace algoplasma::geometry::implicit

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-17 11:00 +0800 | Kunpeng Zhong | edit (Codex-assisted)
