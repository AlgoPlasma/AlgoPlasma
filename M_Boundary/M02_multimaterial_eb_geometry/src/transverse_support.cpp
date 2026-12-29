// SPDX-License-Identifier: GPL-3.0-only
#include "transverse_geometry.hpp"
namespace algoplasma::geometry::implicit::detail {
namespace {
using geometry_internal::P3;using geometry_internal::Q;using geometry_internal::Work;
bool in_box(const std::array<std::string,3>& lower,const std::array<std::string,3>& upper,const P3& p,Work& w,bool& boundary){
    boundary=false;for(unsigned axis=0;axis<3;++axis){auto lo=geometry_internal::decimal_number(lower[axis],w),hi=geometry_internal::decimal_number(upper[axis],w);w.comparison();if(p[axis]<lo||p[axis]>hi)return false;boundary|=p[axis]==lo||p[axis]==hi;}return true;
}
Sign point_sign(const FiniteSourceQuery& q,Work& w){if(q.domain!=Domain::Valid||!q.exact_value)return Sign::Unresolved;auto value=w.derived(*q.exact_value);return transverse_sign(value<0?-1:value>0?1:0);}
bool on_chart(const TransverseContext& c,std::size_t index,const P3& p,AnalysisWork& work,Work& w){
    const auto& chart=c.charts.at(index);
    if(auto physical=std::get_if<TransversePhysicalEmbedding>(&chart.embedding))return p[physical->chart.normal_axis]==geometry_internal::decimal_number(physical->chart.fixed,w);
    const auto& lift=std::get<TransverseRootEmbedding>(chart.embedding);bool boundary;
    if(!in_box(c.proof->lower,c.proof->upper,p,w,boundary))return false;
    auto q=transverse_accept(finite_internal::original_point_with_work(c.definition,c.proof->sources[lift.source].id,p,work));auto sign=point_sign(q,w);
    support_internal::require(sign!=Sign::Unresolved,"TRANSVERSE_POINT_UNRESOLVED","the original physical root equation must be decided before projection membership");return sign==Sign::Zero;
}
AlgebraicPointSupport rational_point(const std::array<Q,2>& p,Work& w){
    auto x=transverse_rational_root(p[0],w);AlgebraicPolynomial carrier;w.record(8);carrier.terms.push_back({0,1,"1"});if(p[1]!=0)carrier.terms.push_back({0,0,w.text(-p[1])});return {std::move(carrier),std::move(x),0};
}
bool native_point_hit(const TransverseContext& c,const TransverseNativeAddress& origin,const P3& p,AnalysisWork& work,Work& w){
    if(!on_chart(c,origin.chart,p,work,w))return false;
    const auto& chart=c.charts[origin.chart];auto axes=chart.partition.request().axes;
    auto q=algebraic_query(*AlgebraicAccess::owned(chart.partition),{w.text(p[axes[0]]),w.text(p[axes[1]])},work);
    if(q.state==StratifiedPointState::Unresolved){if(!q.diagnostics.empty()){const auto& d=q.diagnostics.front();fail(d.code,d.message,d.location);}fail("TRANSVERSE_POINT_UNRESOLVED","original native point query unresolved","transverse support");}
    return q.stratum&&*q.stratum==origin.stratum;
}
bool arc_hit(const TransverseContext& c,const TransverseArcOrigin& origin,const P3& p,AnalysisWork& work,Work& w){
    if(!on_chart(c,origin.native.chart,p,work,w))return false;
    const auto& chart=c.charts[origin.native.chart];auto axes=chart.partition.request().axes;
    AlgebraicJointWorkspace kernel(work,chart.partition.request());auto native=rational_point({p[axes[0]],p[axes[1]]},w);
    return transverse_accept(kernel.classify_point(origin.trim,native))!=JointContainment::Outside;
}
bool occurrence_hit(const TransverseContext& c,std::size_t oi,const P3& p,AnalysisWork& work,Work& w){
    const auto& support=c.occurrence_supports.at(oi);if(support.point&&native_point_hit(c,*support.point,p,work,w))return true;
    for(const auto& arc:support.arcs){if(arc_hit(c,arc,p,work,w))return true;}
    return false;
}
}
Result<FragmentPointQuery> transverse_volume_query(const TransverseVolumeAddress& ref,const P3& p,AnalysisWork& work){
    const auto before=work.used;if(geometry_internal::stopped(work))return success(finite_internal::stopped<FragmentPointQuery>(work,before));FragmentPointQuery out;
    try{
        AnalysisScope scope(work);geometry_internal::Ledger ledger(work);auto& w=ledger.w;const auto& c=*ref.owner;const auto& component=c.components.at(ref.component);const auto& cell=c.cells[component.cell];bool boundary=false;
        if(!in_box(cell.lower,cell.upper,p,w,boundary))out.state=FragmentPointState::Outside;
        else{
            bool outside=false,unresolved=false;
            for(unsigned s=0;s<2;++s){auto q=transverse_accept(finite_internal::original_point_with_work(c.definition,c.proof->sources[s].id,p,work));auto sign=point_sign(q,w);unresolved|=sign==Sign::Unresolved;outside|=sign!=Sign::Unresolved&&sign!=Sign::Zero&&sign!=c.regions[component.region].signs[s];boundary|=sign==Sign::Zero;}
            if(outside)out.state=FragmentPointState::Outside;else if(unresolved)out.state=FragmentPointState::Unresolved;
            else{auto hit=transverse_accept(finite_internal::area_exact(component.projection.area,{p[c.proof->axes[0]],p[c.proof->axes[1]]},work));if(hit.state==AreaPointState::Unresolved){out.state=FragmentPointState::Unresolved;out.diagnostics=std::move(hit.diagnostics);}else if(hit.state==AreaPointState::Outside)out.state=FragmentPointState::Outside;else out.state=boundary||hit.state==AreaPointState::Boundary?FragmentPointState::Boundary:FragmentPointState::Interior;}
        }
        if(geometry_internal::stopped(work))return success(finite_internal::stopped<FragmentPointQuery>(work,before));
    }catch(const Failure& e){rethrow_numeric_environment_failure({e.diagnostic});if(!work.failure)return failure<FragmentPointQuery>(e);out=finite_internal::stopped<FragmentPointQuery>(work,before);}
    out.consumption=difference(work.used,before);return success(std::move(out));
}
Result<FiniteFaceQuery> transverse_face_query(const FiniteFaceSupportRef& support,const TransverseFaceAddress& ref,const P3& p,AnalysisWork& work){
    const auto before=work.used;if(geometry_internal::stopped(work))return success(finite_internal::stopped<FiniteFaceQuery>(work,before));FiniteFaceQuery out;
    try{
        AnalysisScope scope(work);geometry_internal::Ledger ledger(work);auto& w=ledger.w;const auto& c=*ref.owner;const auto& face=c.faces.at(ref.face);bool boundary=false;
        out.state=GeometryQueryState::Complete;out.boundary_provenance=FiniteCapability::Complete;out.location=FacePointState::Outside;
        if(!in_box(face.finite.lower,face.finite.upper,p,w,boundary)||!on_chart(c,face.chart,p,work,w))out.outside_scope=true;
        else{
            const auto axes=c.charts[face.chart].partition.request().axes;auto hit=transverse_accept(finite_internal::area_exact(*face.finite.area,{p[axes[0]],p[axes[1]]},work));
            if(hit.state==AreaPointState::Unresolved){out.state=GeometryQueryState::Unresolved;out.location.reset();out.diagnostics=std::move(hit.diagnostics);}
            else{out.location=hit.state==AreaPointState::Outside?FacePointState::Outside:hit.state==AreaPointState::Boundary?FacePointState::Boundary:FacePointState::Interior;out.boundary=hit.state==AreaPointState::Boundary;out.lowest_atom_dimension=hit.dimension;}
        }
        if(out.state==GeometryQueryState::Complete&&out.location&&*out.location!=FacePointState::Outside){
            auto piece=support.piece(0);w.record(2+piece.source_count());std::vector<SourceSupportRef> sources;for(std::size_t slot=0;slot<piece.source_count();++slot)sources.push_back(piece.source(slot));out.pieces.push_back({piece,out.boundary?SupportRelation::ClosureOnly:SupportRelation::RelativeDomain,std::move(sources)});
            for(std::size_t cycle=0;cycle<face.finite.cycles.size();++cycle)for(std::size_t use=0;use<face.finite.cycles[cycle].size();++use)if(occurrence_hit(c,face.finite.cycles[cycle][use],p,work,w)){w.record();out.boundary_occurrences.push_back(support.cycle_use(cycle,use));}
            for(std::size_t index=0;index<face.finite.isolated.size();++index)if(occurrence_hit(c,face.finite.isolated[index],p,work,w)){w.record();out.boundary_occurrences.push_back(support.isolated(index));}
            for(auto original:face.finite.original_occurrences)if(occurrence_hit(c,original,p,work,w)){w.record();out.boundary_occurrences.push_back(FiniteAccess::occurrence(support,3,0,original));}
        }
        if(geometry_internal::stopped(work))return success(finite_internal::stopped<FiniteFaceQuery>(work,before));
        w.record();out.owner=support;
    }catch(const Failure& e){rethrow_numeric_environment_failure({e.diagnostic});if(!work.failure)return failure<FiniteFaceQuery>(e);out=finite_internal::stopped<FiniteFaceQuery>(work,before);}
    out.consumption=difference(work.used,before);return success(std::move(out));
}
Result<PiecewiseFeatureQuery> transverse_feature_query(const TransverseFeatureAddress& ref,const P3& p,AnalysisWork& work){
    const auto before=work.used;if(geometry_internal::stopped(work))return success(finite_internal::stopped<PiecewiseFeatureQuery>(work,before));PiecewiseFeatureQuery out;
    try{
        AnalysisScope scope(work);geometry_internal::Ledger ledger(work);auto& w=ledger.w;const auto& c=*ref.owner;const auto& feature=c.features.at(ref.feature);out.state=GeometryQueryState::Complete;
        for(const auto& point:feature.points)if(native_point_hit(c,point,p,work,w)){out.hit=true;break;}
        for(const auto& arc:feature.arcs)if(arc_hit(c,arc,p,work,w)){out.hit=true;break;}
        if(out.hit){
            for(auto endpoint:feature.finite.endpoints){auto q=transverse_accept(transverse_feature_query({ref.owner,endpoint},p,work));if(q.state!=GeometryQueryState::Complete){out.state=q.state;out.diagnostics=std::move(q.diagnostics);}out.boundary|=q.hit;}
            w.record(4);out.position.exact=geometry_internal::point(p,w);out.position.target_reached=true;
        }
        if(geometry_internal::stopped(work))return success(finite_internal::stopped<PiecewiseFeatureQuery>(work,before));
    }catch(const Failure& e){rethrow_numeric_environment_failure({e.diagnostic});if(!work.failure)return failure<PiecewiseFeatureQuery>(e);out=finite_internal::stopped<PiecewiseFeatureQuery>(work,before);}
    out.consumption=difference(work.used,before);return success(std::move(out));
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
