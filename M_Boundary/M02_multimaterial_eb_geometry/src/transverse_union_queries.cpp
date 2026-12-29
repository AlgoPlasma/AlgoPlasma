// SPDX-License-Identifier: GPL-3.0-only
#include "transverse_union_detail.hpp"
namespace algoplasma::geometry::implicit::detail {
namespace {
using geometry_internal::P3;using geometry_internal::Work;
FiniteFaceSupportRef original_support(const std::shared_ptr<const TransverseContext>& owner,std::size_t index,Work& w){
    const auto& face=owner->faces[index];std::optional<GridFaceKey> grid;std::optional<CellKey> cell;
    if(face.finite.plane){w.record(1024);grid=std::get<TransversePhysicalEmbedding>(owner->charts[*face.finite.plane].embedding).grid_face;}
    if(face.cell){w.record(1024);cell=owner->cells[*face.cell].key;}
    w.record(w.sum(32,face.finite.key.size()));
    auto geometry=BoundaryAccess::face(std::make_shared<const PreparationFaceData>(PreparationFaceData{nullptr,{index},face.finite.key,OrderedFaceRef(TransverseFaceAddress{owner,index}),std::move(grid),std::move(cell),std::nullopt,owner->definition_identity}));
    return geometry.finite_support();
}
}
Result<PiecewiseFeatureQuery> transverse_union_feature_query(const TransverseUnionFeatureAddress& ref,const P3& p,AnalysisWork& work){
    const auto before=work.used;if(geometry_internal::stopped(work))return success(finite_internal::stopped<PiecewiseFeatureQuery>(work,before));PiecewiseFeatureQuery out;
    try{
        AnalysisScope scope(work);geometry_internal::Ledger ledger(work);auto& w=ledger.w;const auto& feature=ref.owner->features.at(ref.feature);out.state=GeometryQueryState::Complete;
        for(auto member:feature.atomic){auto q=transverse_accept(transverse_feature_query({ref.owner->atomic,member},p,work));if(q.state!=GeometryQueryState::Complete){out.state=q.state;out.diagnostics=std::move(q.diagnostics);}if(q.hit){out.hit=true;break;}}
        if(out.hit){
            for(auto point:feature.geometry.finite.endpoints){auto q=transverse_accept(transverse_union_feature_query({ref.owner,point},p,work));out.boundary|=q.hit;if(q.state!=GeometryQueryState::Complete){out.state=q.state;out.diagnostics=std::move(q.diagnostics);}}
            w.record(4);out.position.exact=geometry_internal::point(p,w);out.position.target_reached=true;
        }
        if(geometry_internal::stopped(work))return success(finite_internal::stopped<PiecewiseFeatureQuery>(work,before));
    }catch(const Failure& e){rethrow_numeric_environment_failure({e.diagnostic});if(!work.failure)return failure<PiecewiseFeatureQuery>(e);out=finite_internal::stopped<PiecewiseFeatureQuery>(work,before);}
    out.consumption=difference(work.used,before);return success(std::move(out));
}
Result<FiniteFaceQuery> transverse_union_face_query(const FiniteFaceSupportRef& support,const TransverseUnionFaceAddress& ref,const P3& p,AnalysisWork& work){
    const auto before=work.used;if(geometry_internal::stopped(work))return success(finite_internal::stopped<FiniteFaceQuery>(work,before));FiniteFaceQuery out;
    try{
        AnalysisScope scope(work);geometry_internal::Ledger ledger(work);auto& w=ledger.w;const auto& c=*ref.owner;const auto& face=c.faces.at(ref.face);
        out.state=GeometryQueryState::Complete;out.location=FacePointState::Outside;out.outside_scope=true;out.boundary_provenance=FiniteCapability::Complete;
        std::set<std::size_t> hits;
        for(std::size_t i=0;i<face.pieces.size();++i){
            auto atomic=face.pieces[i].atomic_face;auto original=original_support(c.atomic,atomic,w);auto q=transverse_accept(transverse_face_query(original,{c.atomic,atomic},p,work));
            if(q.state!=GeometryQueryState::Complete){out.state=q.state;out.outside_scope=false;out.diagnostics=std::move(q.diagnostics);continue;}
            out.outside_scope&=q.outside_scope;
            if(!q.location||*q.location==FacePointState::Outside)continue;
            out.location=FacePointState::Interior;out.artificial_seam|=q.boundary;
            if(out.lowest_atom_dimension<0||q.lowest_atom_dimension<out.lowest_atom_dimension)out.lowest_atom_dimension=q.lowest_atom_dimension;
            auto piece=support.piece(i);w.record(w.sum(2,piece.source_count()));std::vector<SourceSupportRef> sources;
            for(std::size_t slot=0;slot<piece.source_count();++slot)sources.push_back(piece.source(slot));
            out.pieces.push_back({piece,*q.location==FacePointState::Interior?SupportRelation::RelativeDomain:SupportRelation::ClosureOnly,std::move(sources)});
            for(const auto& use:q.boundary_occurrences){w.record();hits.insert(ordered_occurrence_index(use));}
        }
        if(!out.pieces.empty()){
            auto hit=[&](std::size_t oi){for(auto original:c.occurrence_supports[oi].atomic){w.node();if(hits.count(original))return true;}return false;};
            for(std::size_t cy=0;cy<face.finite.cycles.size();++cy)for(std::size_t ui=0;ui<face.finite.cycles[cy].size();++ui)if(hit(face.finite.cycles[cy][ui])){out.boundary=true;w.record();out.boundary_occurrences.push_back(support.cycle_use(cy,ui));}
            if(out.lowest_atom_dimension<0)out.lowest_atom_dimension=out.boundary?1:2;
            if(out.boundary)for(const auto& use:face.finite.point_uses){auto q=transverse_accept(transverse_union_feature_query({ref.owner,c.occurrences[use.occurrence].feature},p,work));if(q.state!=GeometryQueryState::Complete){out.state=q.state;out.diagnostics=std::move(q.diagnostics);}if(q.hit){out.boundary=true;out.lowest_atom_dimension=0;}}
            for(auto feature:face.internal){auto q=transverse_accept(transverse_union_feature_query({ref.owner,feature},p,work));if(q.state!=GeometryQueryState::Complete){out.state=q.state;out.diagnostics=std::move(q.diagnostics);}if(q.hit){w.record();out.internal_features.push_back(FiniteAccess::feature(std::make_shared<const OrderedFeatureRef>(TransverseUnionFeatureAddress{ref.owner,feature})));out.crease|=c.features[feature].geometry.finite.dimension==1;}}
            for(auto oi:face.finite.original_occurrences)if(hit(oi)){w.record();out.boundary_occurrences.push_back(FiniteAccess::occurrence(support,3,0,oi));}
            out.location=out.boundary?FacePointState::Boundary:FacePointState::Interior;
            bool same_carrier=true;
            const auto first=c.atomic->faces[face.pieces[out.pieces.front().piece.index()].atomic_face].finite.source;
            for(const auto& h:out.pieces){w.node();same_carrier&=c.atomic->faces[face.pieces[h.piece.index()].atomic_face].finite.source==first;}
            out.artificial_seam=out.artificial_seam&&out.pieces.size()>1&&same_carrier&&!out.boundary&&!out.crease;
        }
        if(out.state!=GeometryQueryState::Complete&&out.pieces.empty())out.location.reset();
        if(geometry_internal::stopped(work))return success(finite_internal::stopped<FiniteFaceQuery>(work,before));
        w.record();out.owner=support;
    }catch(const Failure& e){rethrow_numeric_environment_failure({e.diagnostic});if(!work.failure)return failure<FiniteFaceQuery>(e);out=finite_internal::stopped<FiniteFaceQuery>(work,before);}
    out.consumption=difference(work.used,before);return success(std::move(out));
}
Result<FragmentPointQuery> transverse_union_volume_query(const TransverseUnionVolumeAddress& ref,const P3& p,AnalysisWork& work){
    const auto before=work.used;if(geometry_internal::stopped(work))return success(finite_internal::stopped<FragmentPointQuery>(work,before));FragmentPointQuery out;
    try{
        AnalysisScope scope(work);geometry_internal::Ledger ledger(work);auto& w=ledger.w;const auto& c=*ref.owner;const auto& component=c.components.at(ref.component);
        out.state=FragmentPointState::Outside;bool hit=false,unresolved=false,direct_interior=false;
        for(auto original:component.atomic){auto q=transverse_accept(transverse_volume_query({c.atomic,original},p,work));hit|=q.state==FragmentPointState::Boundary||q.state==FragmentPointState::Interior;direct_interior|=q.state==FragmentPointState::Interior;unresolved|=q.state==FragmentPointState::Unresolved;}
        if(hit){
            out.state=FragmentPointState::Interior;
            if(!direct_interior)for(auto face:component.faces){
                // This wrapper holds only immutable atomic geometry. It cannot
                // retain this union facade or introduce a backward owner edge.
                const auto& geometry=c.faces[face];w.record(w.sum(32,geometry.finite.key.size()));
                auto actual=BoundaryAccess::face(std::make_shared<const PreparationFaceData>(PreparationFaceData{nullptr,{face},geometry.finite.key,OrderedFaceRef(TransverseUnionFaceAddress{ref.owner,face}),{},{},{},c.atomic->definition_identity}));
                auto q=transverse_accept(transverse_union_face_query(actual.finite_support(),{ref.owner,face},p,work));
                if(q.state!=GeometryQueryState::Complete){unresolved=true;out.diagnostics=std::move(q.diagnostics);}
                else if(q.location&&*q.location!=FacePointState::Outside){out.state=FragmentPointState::Boundary;break;}
            }
        }else if(unresolved)out.state=FragmentPointState::Unresolved;
        if(unresolved&&out.state==FragmentPointState::Interior)out.state=FragmentPointState::Unresolved;
        if(geometry_internal::stopped(work))return success(finite_internal::stopped<FragmentPointQuery>(work,before));
    }catch(const Failure& e){rethrow_numeric_environment_failure({e.diagnostic});if(!work.failure)return failure<FragmentPointQuery>(e);out=finite_internal::stopped<FragmentPointQuery>(work,before);}
    out.consumption=difference(work.used,before);return success(std::move(out));
}
Result<BoundaryPosition> transverse_union_point_position(const TransverseUnionFeatureAddress& ref,const std::string& width,AnalysisWork& work){
    if(geometry_internal::stopped(work)){BoundaryPosition out;if(work.failure)out.diagnostics.push_back(*work.failure);return success(std::move(out));}
    const auto& f=ref.owner->features.at(ref.feature);
    if(f.geometry.finite.dimension!=0||f.atomic.empty())return {std::nullopt,{{"TRANSVERSE_UNION_POINT","an actual zero-dimensional point is required","transverse union"}}};
    return transverse_point_position({ref.owner->atomic,f.atomic.front()},width,work);
}
Result<BoundaryCurveLocation> transverse_union_curve_position(const TransverseUnionFeatureAddress& ref,std::size_t chart,const std::string& parameter,const std::string& width,AnalysisWork& work){
    if(geometry_internal::stopped(work)){BoundaryCurveLocation out;if(work.failure)out.diagnostics.push_back(*work.failure);return success(std::move(out));}
    const auto& feature=ref.owner->features.at(ref.feature);if(feature.geometry.finite.dimension!=1||chart>=feature.chart_origins.size())return {std::nullopt,{{"TRANSVERSE_CURVE_CHART","actual complete union chart index required","transverse union"}}};
    auto origin=feature.chart_origins[chart];auto result=transverse_curve_position({ref.owner->atomic,origin[0]},origin[1],parameter,width,work);if(!result)return result;
    auto& q=*result.value;q.chart=chart;
    if(q.endpoint){
        auto local=feature.chart_parent_directions[chart]>0?*q.endpoint:1-*q.endpoint;std::optional<unsigned> whole;
        if(!feature.geometry.closed&&chart==0&&local==0)whole=0;
        if(!feature.geometry.closed&&chart+1==feature.chart_origins.size()&&local==1)whole=1;
        q.endpoint=whole;q.membership=whole?CurveMembership::Endpoint:CurveMembership::Interior;
        if(q.state!=BoundaryCurveState::Unresolved&&q.state!=BoundaryCurveState::Outside)q.state=whole?BoundaryCurveState::Endpoint:BoundaryCurveState::Interior;
    }
    return result;
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
