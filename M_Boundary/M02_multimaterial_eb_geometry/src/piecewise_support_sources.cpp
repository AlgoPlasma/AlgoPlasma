// SPDX-License-Identifier: GPL-3.0-only
#include "piecewise_support_internal.hpp"

namespace algoplasma::geometry::implicit::detail::support_internal {
namespace {
[[noreturn]] void incomplete(const std::vector<Diagnostic>& ds){require(!ds.empty(),"SUPPORT_DEPENDENCY","incomplete original proof lacks diagnostic");const auto& d=ds.front();fail(d.code,d.message,d.location);}
A3 coefficients(const Affine3Coefficients& a,Work& w){A3 out;for(unsigned k=0;k<4;++k)out[k]=w.parse(a[k]);return out;}
int sign(const Q& q){return q<0?-1:q>0?1:0;}
bool satisfies(const Q& q,PiecewiseRelation r){return r==PiecewiseRelation::LessEqualZero?q<=0:q>=0;}
std::size_t break_index(const PiecewiseSupportData& data,std::size_t source,std::size_t candidate,std::optional<std::size_t> guard,Work& w){
    for(std::size_t i=0;i<data.breaks.size();++i){w.comparison();const auto& b=data.breaks[i];if(b.c1_source_index==source&&b.candidate==candidate&&b.guard==guard)return i;}
    fail("SUPPORT_OCCURRENCE","original root/guard occurrence missing","piecewise support");
}
std::vector<std::size_t> boundary_vertices(const Geometry& g,const SurfaceCellRecord& cell,Work& w){
    const auto& chart=g.charts[cell.face.chart];const auto& face=chart.faces[cell.face.ordinal];std::set<std::size_t> ids;
    auto append=[&](std::size_t vi){w.comparison();if(ids.find(vi)!=ids.end())return;w.record();w.comparison();ids.insert(vi);};
    for(const auto* cycles:{&face.outer_cycles,&face.inner_cycles})for(auto ci:*cycles)for(auto hi:chart.cycles[ci].halfedges){w.node();append(chart.halfedges[hi].source);}
    for(auto vi:face.isolated_vertices){w.node();append(vi);}
    w.record(ids.size());return {ids.begin(),ids.end()};
}
AffineRestrictionProof restriction(const PiecewiseSupportData& data,std::size_t cell_index,std::size_t origin,
    const std::vector<std::size_t>& vertices,Work& w){
    const auto& cell=data.cells[cell_index];const auto& chart=data.geometry.charts[cell.face.chart];const auto& f=data.geometry.planes[chart.plane];const auto& a=data.breaks[origin].original_coefficients;
    AffineRestrictionProof out;out.surface_cell=cell_index;out.root_guard_occurrence=origin;
    for(unsigned j=0;j<2;++j)out.coefficients[j]=w.add(a[f.kept_axes[j]],-w.div(w.mul(a[f.drop_axis],f.canonical[f.kept_axes[j]]),f.canonical[f.drop_axis]));
    out.coefficients[2]=w.add(a[3],-w.div(w.mul(a[f.drop_axis],f.canonical[3]),f.canonical[f.drop_axis]));
    out.seed_value=equation(a,cell.seed,w);const auto s=sign(out.seed_value);
    if(out.coefficients[0]==0&&out.coefficients[1]==0){out.constant_value=out.coefficients[2];out.kind=out.coefficients[2]==0?RestrictionKind::WholeZero:RestrictionKind::ConstantNonzero;}
    else{require(s!=0,"SUPPORT_UNSPLIT_FACE","nonconstant restriction vanishes inside an open 2D cell");require(data.breaks[origin].plane.has_value(),"SUPPORT_MISSING_BREAK","nonconstant root/guard plane absent");out.kind=s<0?RestrictionKind::StrictNegative:RestrictionKind::StrictPositive;}
    w.record(vertices.size());out.boundary_vertex_values.reserve(vertices.size());bool strict=false;
    for(auto vi:vertices){
        w.node();auto value=equation(a,chart.vertices[vi].point3,w);
        require((s<0&&value<=0)||(s>0&&value>=0)||(s==0&&value==0),"SUPPORT_UNSPLIT_FACE","full closure crosses an omitted affine zero plane");
        strict|=s!=0&&sign(value)==s;out.boundary_vertex_values.push_back({vi,std::move(value)});
    }
    require(out.kind==RestrictionKind::WholeZero||strict,"SUPPORT_FACE_DIMENSION","nonzero restriction lacks a strict closure vertex");return out;
}
PiecewiseMaterialPointOutcome sample(const PiecewiseMaterialRef& owner,const P3& point,Work& w){
    auto coordinates=w.codec(point);w.location();auto q=piecewise_material_query_with_work(owner,coordinates,w.work,&owner.definition());
    if(q.state==PiecewiseMaterialPointState::Unresolved)incomplete(q.diagnostics);
    require(!q.outside_box&&q.original_interpretation.has_value(),"SUPPORT_SOURCE_QUERY","in-scope sample lacks original C1 interpretation");return q;
}
const PiecewiseMaterialSourceValue& source_value(const PiecewiseMaterialPointOutcome& q,const SourceId& id,Work& w){
    const PiecewiseMaterialSourceValue* result=nullptr;
    for(const auto& value:q.sources){w.comparison();if(value.source==id){require(!result,"SUPPORT_SOURCE_QUERY","duplicate actual source sample");result=&value;}}
    require(result!=nullptr,"SUPPORT_SOURCE_QUERY","missing original source sample");return *result;
}
template<class T>void append_unique(std::vector<T>& out,const T& value,Work& w){
    for(const auto& old:out){w.comparison();if(old==value)return;}w.record();out.push_back(value);
}
bool same_query(const MaterialQuery& a,const MaterialQuery& b,Work& w){
    w.comparison();if(a.state!=b.state||a.material!=b.material||a.confirmed_regions!=b.confirmed_regions||a.zero_sources!=b.zero_sources||a.unresolved_sources!=b.unresolved_sources||a.diagnostics.size()!=b.diagnostics.size())return false;
    for(std::size_t i=0;i<a.diagnostics.size();++i){w.comparison();if(a.diagnostics[i].code!=b.diagnostics[i].code||a.diagnostics[i].message!=b.diagnostics[i].message||a.diagnostics[i].location!=b.diagnostics[i].location)return false;}return true;
}
SourceFaceEvidence source_fact(PiecewiseSupportData& data,std::size_t cell_index,std::size_t si,
    const SupportSourceSamples& samples,const std::vector<std::size_t>& restriction_ids,Work& w){
    const auto& cell=data.cells[cell_index];const auto& source=data.material.sources()[si];const auto& candidates=source.proof.candidates();
    const auto& frame=data.geometry.planes[data.geometry.charts[cell.face.chart].plane];
    SourceFaceEvidence out;out.surface_cell=cell_index;out.c1_source_index=si;
    for(unsigned k=0;k<3;++k)if(samples.contexts[k])out.actual_signs[k]=source_value(*samples.contexts[k],source.source,w).sign;
    const bool complete=samples.contexts[1].has_value()&&samples.contexts[2].has_value();
    std::optional<SupportAffine2> face_value;std::array<std::optional<A3>,2> body_roots;
    std::array<std::vector<std::size_t>,3> active;std::vector<P3> gradients;
    bool whole_zero=true,body_nonzero_plane=false;
    w.record(candidates.size());out.branches.reserve(candidates.size());
    for(std::size_t ci=0;ci<candidates.size();++ci){
        w.node();const auto& candidate=candidates[ci];BranchFaceFact fact;fact.candidate=ci;
        fact.minus_observed=samples.contexts[1].has_value();fact.plus_observed=samples.contexts[2].has_value();
        auto root_id=break_index(data,si,ci,{},w);const auto& root=data.breaks[root_id].original_coefficients;
        bool fa=true,ma=fact.minus_observed,pa=fact.plus_observed;w.record(1+candidate.constraints.size());fact.restrictions.push_back(restriction_ids[root_id]);
        for(std::size_t gi=0;gi<candidate.constraints.size();++gi){
            w.node();auto id=break_index(data,si,ci,gi,w);const auto& origin=data.breaks[id];const auto& restricted=data.restrictions[restriction_ids[id]];
            fa&=satisfies(restricted.seed_value,*origin.original_relation);
            if(fact.minus_observed)ma&=satisfies(equation(origin.original_coefficients,cell.two_sided->sides[0].germ,w),*origin.original_relation);
            if(fact.plus_observed)pa&=satisfies(equation(origin.original_coefficients,cell.two_sided->sides[1].germ,w),*origin.original_relation);
            fact.restrictions.push_back(restriction_ids[id]);
        }
        require((!ma&&!pa)||fa,"SUPPORT_EXPOSURE","body-active weak guard has no limiting whole-face activation");
        fact.face_active=fa;fact.minus_active=ma;fact.plus_active=pa;
        if(fa){
            w.record();active[0].push_back(ci);const auto& restriction=data.restrictions[restriction_ids[root_id]];
            if(face_value)require(*face_value==restriction.coefficients,"SUPPORT_FACE_VALUE","whole-face active complete roots disagree");
            face_value=restriction.coefficients;
            whole_zero&=restriction.kind==RestrictionKind::WholeZero;
        }
        for(unsigned side=0;side<2;++side){
            w.node();bool enabled=side==0?ma:pa;if(!enabled)continue;
            if(body_roots[side])require(*body_roots[side]==root,"SUPPORT_BODY_VALUE","complete roots disagree in the same 3D chamber");
            body_roots[side]=root;
            w.record();active[side+1].push_back(ci);
        }
        fact.exposure=!complete?Exposure::NotProven:!fa&&!ma&&!pa?Exposure::Inactive:fa&&!ma&&!pa?Exposure::FaceOnlyTie:ma&&pa?Exposure::ExposedBoth:ma?Exposure::ExposedMinus:Exposure::ExposedPlus;
        fact.original_gradient={root[0],root[1],root[2]};const bool zero=fact.original_gradient==P3{0,0,0};
        fact.direction_state=zero?DirectionState::Undefined:ma||pa?DirectionState::Nonzero:DirectionState::NotApplicable;
        if(root[frame.drop_axis]!=0){
            auto ratio=w.div(root[frame.drop_axis],frame.canonical[frame.drop_axis]);bool equal=true;
            for(unsigned k=0;k<4;++k){w.node();equal&=root[k]==w.mul(ratio,frame.canonical[k]);}
            if(equal&&ratio!=0)fact.root_to_chart_plane=ratio;
        }
        if(ma||pa){w.record();gradients.push_back(fact.original_gradient);body_nonzero_plane|=fact.root_to_chart_plane.has_value();}
        out.branches.push_back(std::move(fact));
    }
    require(face_value.has_value(),"SUPPORT_SOURCE_COVERAGE","whole-face active candidate coverage missing");out.whole_face_value=*face_value;
    for(unsigned k=0;k<3;++k)if(samples.contexts[k]){
        const auto& actual=source_value(*samples.contexts[k],source.source,w);
        require(active[k]==actual.active_candidates,"SUPPORT_SOURCE_COVERAGE","whole-face/chamber activation differs from actual C0/C1 inventory");
    }
    require(whole_zero==(out.actual_signs[0]==Sign::Zero),"SUPPORT_FACE_VALUE","original function observation differs from its whole-face proof");
    bool zero_body=false;
    for(const auto& gradient:gradients){
        w.node();append_unique(out.distinct_body_gradients,gradient,w);unsigned axis=0;while(axis<3&&gradient[axis]==0){w.node();++axis;}
        if(axis==3){zero_body=true;continue;}P3 ray;auto divisor=gradient[axis]<0?-gradient[axis]:gradient[axis];
        for(unsigned k=0;k<3;++k)ray[k]=w.div(gradient[k],divisor);
        append_unique(out.positive_ray_keys,ray,w);
    }
    out.differentiability=!complete?SourceDifferentiability::NotProven:out.distinct_body_gradients.size()==1?SourceDifferentiability::Differentiable:SourceDifferentiability::NotDifferentiable;
    auto exclude=[&](SourceExclusion reason){w.record();out.exclusions.push_back(reason);};
    if(!complete)exclude(SourceExclusion::MissingBoxSide);
    if(!whole_zero){out.geometry=SourceGeometryClass::NonzeroOnFace;exclude(SourceExclusion::NonzeroFace);}
    else if(!complete)out.geometry=SourceGeometryClass::MissingBoxSide;
    else if(out.actual_signs[1]==Sign::Zero&&out.actual_signs[2]==Sign::Zero){out.geometry=SourceGeometryClass::BothSidesZeroPlatform;exclude(SourceExclusion::ZeroPlatform);}
    else if(out.actual_signs[1]==Sign::Zero||out.actual_signs[2]==Sign::Zero){out.geometry=SourceGeometryClass::OneSidedZeroPlatform;exclude(SourceExclusion::ZeroPlatform);}
    else if(out.actual_signs[1]==out.actual_signs[2]){out.geometry=SourceGeometryClass::SameSignTouch;exclude(SourceExclusion::SameSignTouch);}
    else if(!body_nonzero_plane){out.geometry=SourceGeometryClass::NoExposedNonzeroPlaneRoot;exclude(SourceExclusion::NoBodyPlaneRoot);}
    else{
        require(!zero_body&&out.positive_ray_keys.size()==1,"SUPPORT_DIRECTION","strictly crossing source has no consistent nonzero body direction");
        out.geometry=SourceGeometryClass::RegularGeometryCandidate;
        out.original_sides=out.actual_signs[1]==Sign::Negative?SourceSideMap{LocalChartSide::Minus,LocalChartSide::Plus}:SourceSideMap{LocalChartSide::Plus,LocalChartSide::Minus};
    }
    return out;
}
} // namespace
void collect_sources(PiecewiseSupportData& data,Work& w){
    auto actual=rule_sources_with_work(data.material.definition(),w.work);if(!actual)incomplete(actual.diagnostics);if(!actual.value->complete)incomplete(actual.value->diagnostics);
    require(actual.value->sources.size()==data.material.sources().size(),"SUPPORT_SOURCE_OWNER","C1 source inventory differs from complete original syntax");
    const auto& definition=SupportAccess::definition(data.material.definition());w.record(data.material.sources().size());
    for(std::size_t si=0;si<data.material.sources().size();++si){
        w.node();const auto& source=data.material.sources()[si];w.comparison();
        require(source.source==actual.value->sources[si]&&source.source==source.proof.source()&&&SupportAccess::definition(source.proof.definition())==&definition,"SUPPORT_SOURCE_OWNER","foreign original C0/source owner or syntax ordinal");
        auto declaration=definition.functions.find(source.source.value);require(declaration!=definition.functions.end(),"SUPPORT_SOURCE_OWNER","source missing original declaration");
        data.sources.push_back({si,declaration->second,source.source});
        for(std::size_t ci=0;ci<source.proof.candidates().size();++ci){
            w.node();const auto& candidate=source.proof.candidates()[ci];
            for(std::size_t gi=0;gi<=candidate.constraints.size();++gi){
                w.node();RootGuardOccurrence b;b.c1_source_index=si;b.candidate=ci;
                if(gi){b.guard=gi-1;b.original_relation=candidate.constraints[gi-1].relation;}
                b.original_coefficients=coefficients(gi?candidate.constraints[gi-1].coefficients:candidate.coefficients,w);
                unsigned axis=0;while(axis<3&&b.original_coefficients[axis]==0){w.node();++axis;}
                if(axis<3){b.plane=add_plane(data.geometry,b.original_coefficients,w);b.canonical_multiplier=b.original_coefficients[axis];w.record();data.geometry.planes[*b.plane].root_guard_occurrences.push_back(data.breaks.size());}
                w.record();data.breaks.push_back(std::move(b));
            }
        }
    }
}
void prove_sources(PiecewiseSupportData& data,Work& w){
    w.progress.stage=PiecewiseSupportStage::Sources;
    for(std::size_t cell_index=0;cell_index<data.cells.size();++cell_index){
        w.node();auto& cell=data.cells[cell_index];if(!physical(cell))continue;
        auto vertices=boundary_vertices(data.geometry,cell,w);w.record(data.breaks.size());std::vector<std::size_t> ids;ids.reserve(data.breaks.size());
        for(std::size_t bi=0;bi<data.breaks.size();++bi){w.node();auto r=restriction(data,cell_index,bi,vertices,w);w.record();ids.push_back(data.restrictions.size());data.restrictions.push_back(std::move(r));}
        SupportSourceSamples samples;samples.surface_cell=cell_index;samples.contexts[0]=sample(data.material,cell.seed,w);
        for(unsigned side=0;side<2;++side){w.node();const auto& s=cell.two_sided->sides[side];if(s.kind==SideKind::MaterialComponent){samples.contexts[side+1]=sample(data.material,s.germ,w);const auto& q=*samples.contexts[side+1];require(q.state==PiecewiseMaterialPointState::Interior&&q.material==data.material.material(s.component->owner_slot).id(),"SUPPORT_SIDE","actual C1 germ differs from the selected component material");}}
        for(std::size_t si=0;si<data.sources.size();++si){w.node();auto e=source_fact(data,cell_index,si,samples,ids,w);w.record(2);cell.source_evidence.push_back(data.evidence.size());data.evidence.push_back(std::move(e));}
        if(cell.kind==SurfaceCellKind::InternalInterface){
            w.progress.stage=PiecewiseSupportStage::RuleSupport;LocalRuleSupportRequest request;
            std::array<std::vector<SourceEvidence>*,3> tables={&request.face,&request.minus,&request.plus};
            for(unsigned k=0;k<3;++k){w.record(data.sources.size());for(const auto& s:data.sources){w.node();const auto& value=source_value(*samples.contexts[k],s.source,w);tables[k]->push_back({s.source,value.sign,Domain::Valid,{}});}}
            for(auto ei:cell.source_evidence){w.node();if(data.evidence[ei].geometry==SourceGeometryClass::RegularGeometryCandidate){w.record();request.regular_geometry_candidates.push_back(data.sources[data.evidence[ei].c1_source_index].source);}}
            auto supported=local_rule_support_with_work(data.material.definition(),request,w.work);
            if(!supported)incomplete(supported.diagnostics);
            if(!supported.value->complete)incomplete(supported.value->diagnostics);
            require(supported.value->support.has_value(),"SUPPORT_RULE_EVIDENCE","complete C3 has no owning proof");cell.rule_support=std::move(*supported.value->support);
            for(unsigned k=0;k<3;++k)require(same_query(samples.contexts[k]->original_interpretation->query,cell.rule_support->actual_contexts()[k].interpretation.query,w),"SUPPORT_RULE_EVIDENCE","C3 actual context differs from original C1 interpretation");
            bool any=false;
            for(auto ei:cell.source_evidence){
                w.node();auto& e=data.evidence[ei];if(e.geometry!=SourceGeometryClass::RegularGeometryCandidate)continue;
                const auto& id=data.sources[e.c1_source_index].source;bool found=false;
                for(std::size_t di=0;di<cell.rule_support->decisions().size();++di){
                    w.comparison();const auto& decision=cell.rule_support->decisions()[di];
                    if(cell.rule_support->universe()[decision.universe_index].source!=id)continue;
                    require(!found,"SUPPORT_RULE_EVIDENCE","duplicate C3 source decision");found=true;e.rule_decision=di;
                    e.effective=decision.kind==LocalRuleSupportKind::Supported;e.logic=e.effective?LogicalDisposition::Supported:LogicalDisposition::Unsupported;
                    if(!e.effective){w.record();e.exclusions.push_back(SourceExclusion::LogicalUnsupported);}any|=e.effective;
                }
                require(found,"SUPPORT_RULE_EVIDENCE","C3 omitted a real geometry candidate");
            }
            cell.readiness=any?InterfaceReadiness::ReadyForLaterBinding:InterfaceReadiness::NoEffectiveDirection;w.progress.stage=PiecewiseSupportStage::Sources;
        }
        w.record();data.samples.push_back(std::move(samples));
    }
}
} // namespace algoplasma::geometry::implicit::detail::support_internal

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
