// SPDX-License-Identifier: GPL-3.0-only
#include "material_shared_face_internal.hpp"
namespace algoplasma::geometry::implicit::detail::shared_internal {
namespace {
int sign(const Q& q){return q<0?-1:q>0?1:0;}
bool satisfies(const Q& q,PiecewiseRelation r){return r==PiecewiseRelation::LessEqualZero?q<=0:q>=0;}
template<class T>void unique(std::vector<T>& rows,const T& value,Work& w){for(const auto& r:rows){w.comparison();if(r==value)return;}w.record();rows.push_back(value);}
const PiecewiseMaterialSourceValue& value(const PiecewiseMaterialPointOutcome& p,const SourceId& id,Work& w){const PiecewiseMaterialSourceValue* found=nullptr;for(const auto& x:p.sources){w.comparison();if(x.source==id){require(!found,"SHARED_SOURCE_OBSERVATION","duplicate actual source");found=&x;}}require(found,"SHARED_SOURCE_OBSERVATION","actual C1 context omitted source");return *found;}
PiecewiseMaterialPointOutcome sample(const PiecewiseSupportRef& donor,const P3& p,Work& w){
    auto coordinates=w.codec(p);w.location();auto q=piecewise_material_query_with_work(donor.material_owner(),coordinates,w.work,&donor.material_owner().definition());
    if(q.state==PiecewiseMaterialPointState::Unresolved)dependency(q.diagnostics);
    require(!q.outside_box&&q.original_interpretation,"SHARED_SOURCE_OBSERVATION","in-scope actual C1 context required");return q;
}
bool same_query(const MaterialQuery& a,const MaterialQuery& b,Work& w){
    w.comparison();if(a.state!=b.state||a.material!=b.material||a.confirmed_regions!=b.confirmed_regions||a.zero_sources!=b.zero_sources||a.unresolved_sources!=b.unresolved_sources||a.diagnostics.size()!=b.diagnostics.size())return false;
    for(std::size_t i=0;i<a.diagnostics.size();++i){w.comparison();if(a.diagnostics[i].code!=b.diagnostics[i].code||a.diagnostics[i].message!=b.diagnostics[i].message||a.diagnostics[i].location!=b.diagnostics[i].location)return false;}return true;
}
SharedRestrictionProof restrict_origin(const SharedFaceData& d,const SharedPairedCertificate& cert,unsigned side,std::size_t oi,const std::vector<std::size_t>& vertices,Work& w){
    const auto& data=PiecewiseSupportAccess::get(d.owners[side].support);const auto& original=data.breaks[oi];const auto& plane=d.geometry.planes[0];const auto& a=original.original_coefficients;
    SharedRestrictionProof out;out.cell_side=side;out.original_root_guard=oi;out.overlay_face=cert.overlay_face;
    for(unsigned k=0;k<2;++k)out.coefficients[k]=w.add(a[plane.kept_axes[k]],-w.div(w.mul(a[plane.drop_axis],plane.canonical[plane.kept_axes[k]]),plane.canonical[plane.drop_axis]));
    out.coefficients[2]=w.add(a[3],-w.div(w.mul(a[plane.drop_axis],plane.canonical[3]),plane.canonical[plane.drop_axis]));
    out.seed_value=equation(a,cert.donor_germs[0].seed,w);auto s=sign(out.seed_value);
    if(out.coefficients[0]==0&&out.coefficients[1]==0)out.kind=out.coefficients[2]==0?RestrictionKind::WholeZero:RestrictionKind::ConstantNonzero;
    else{require(s!=0,"SHARED_UNSPLIT_RESTRICTION","open overlay domain contains an omitted root/guard zero");out.kind=s<0?RestrictionKind::StrictNegative:RestrictionKind::StrictPositive;}
    w.record(vertices.size());bool strict=false;
    for(auto vi:vertices){auto q=equation(a,d.geometry.charts[0].vertices[vi].point3,w);require((s<0&&q<=0)||(s>0&&q>=0)||(s==0&&q==0),"SHARED_UNSPLIT_RESTRICTION","complete overlay closure crosses a missing root/guard line");strict|=s!=0&&sign(q)==s;out.boundary_vertex_values.push_back({vi,std::move(q)});}
    require(out.kind==RestrictionKind::WholeZero||strict,"SHARED_RESTRICTION_DIMENSION","nonzero affine restriction lacks full-dimensional closure proof");return out;
}
std::size_t original_break(const PiecewiseSupportData& data,std::size_t source,std::size_t candidate,std::optional<std::size_t> guard,Work& w){for(std::size_t i=0;i<data.breaks.size();++i){w.comparison();const auto& o=data.breaks[i];if(o.c1_source_index==source&&o.candidate==candidate&&o.guard==guard)return i;}fail("SHARED_SOURCE_ORIGIN","actual C4 root/guard occurrence missing","shared paired source");}
SharedPairedSourceEvidence prove_source(SharedFaceData& d,SharedPairedCertificate& cert,const SourceAddress& declared,const std::array<std::vector<std::size_t>,2>& restrictions,Work& w){
    w.record(w.sum(declared.source.value.size(),1));SharedPairedSourceEvidence out;out.source=declared.source;out.declaration_index=declared.declaration_index;std::optional<SupportAffine2> face_value;bool whole_zero=true,body_plane=false,zero_gradient=false;
    const auto& plane=d.geometry.planes[0];
    for(unsigned side=0;side<2;++side){
        const auto& data=PiecewiseSupportAccess::get(d.owners[side].support);std::optional<std::size_t> si;
        for(std::size_t i=0;i<data.sources.size();++i){w.comparison();if(data.sources[i].source==declared.source){require(!si&&data.sources[i].declaration_index==declared.declaration_index,"SHARED_SOURCE_OWNER","actual source/declaration mismatch");si=i;}}
        require(si.has_value(),"SHARED_SOURCE_OWNER","same original source missing from one donor");out.original_c1_sources[side]=*si;
        const auto& cell=data.cells[cert.original_surface_cells[side]];std::optional<std::size_t> old_evidence;
        for(auto ei:cell.source_evidence){w.comparison();if(data.evidence[ei].c1_source_index==*si){require(!old_evidence,"SHARED_SOURCE_OWNER","duplicate donor source evidence");old_evidence=ei;}}
        require(old_evidence.has_value(),"SHARED_SOURCE_OWNER","real donor box-face source evidence missing");out.original_c4_evidence[side]=*old_evidence;
        const auto& face_sample=value(cert.original_face_contexts[side],declared.source,w);const auto& body_sample=value(cert.original_body_contexts[side],declared.source,w);
        if(side==0)out.actual_signs[0]=face_sample.sign;else require(out.actual_signs[0]==face_sample.sign,"SHARED_SOURCE_VALUE","same original function disagrees across physical face");out.actual_signs[side+1]=body_sample.sign;
        std::vector<std::size_t> face_active,body_active;std::optional<A3> body_root;
        const auto& candidates=data.material.sources()[*si].proof.candidates();w.record(candidates.size());
        for(std::size_t candidate=0;candidate<candidates.size();++candidate){
            w.node();const auto& branch=candidates[candidate];SharedCandidateFact fact;fact.cell_side=side;fact.original_candidate=candidate;bool fa=true,ba=true;
            const auto root_id=original_break(data,*si,candidate,{},w);const auto& root=data.breaks[root_id].original_coefficients;
            w.record(branch.constraints.size()+1);fact.restrictions.push_back(restrictions[side][root_id]);
            for(std::size_t gi=0;gi<branch.constraints.size();++gi){
                const auto oi=original_break(data,*si,candidate,gi,w);const auto& original=data.breaks[oi];const auto& restriction=cert.restrictions[restrictions[side][oi]];
                fa&=satisfies(restriction.seed_value,*original.original_relation);ba&=satisfies(equation(original.original_coefficients,cert.donor_germs[side].sides[side].germ,w),*original.original_relation);fact.restrictions.push_back(restrictions[side][oi]);
            }
            require(!ba||fa,"SHARED_SOURCE_EXPOSURE","body-active weak branch lacks limiting face activation");fact.face_active=fa;fact.body_active=ba;fact.original_gradient={root[0],root[1],root[2]};
            if(fa){
                w.record();face_active.push_back(candidate);const auto& restricted=cert.restrictions[restrictions[side][root_id]];
                if(face_value)require(*face_value==restricted.coefficients,"SHARED_SOURCE_VALUE","all complete face-active roots must agree on the entire overlay atom");
                face_value=restricted.coefficients;whole_zero&=restricted.kind==RestrictionKind::WholeZero;
            }
            if(root[plane.drop_axis]!=0){auto ratio=w.div(root[plane.drop_axis],plane.canonical[plane.drop_axis]);bool matches=true;for(unsigned k=0;k<4;++k){w.node();matches&=root[k]==w.mul(ratio,plane.canonical[k]);}if(matches)fact.root_to_shared_plane=ratio;}
            if(ba){
                w.record();body_active.push_back(candidate);if(body_root)require(*body_root==root,"SHARED_SOURCE_BODY_VALUE","whole chamber active complete roots disagree");body_root=root;body_plane|=fact.root_to_shared_plane.has_value();unique(out.distinct_body_gradients,fact.original_gradient,w);
                unsigned first=0;while(first<3&&root[first]==0){w.node();++first;}
                if(first==3)zero_gradient=true;else{P3 ray;auto divisor=root[first]<0?-root[first]:root[first];for(unsigned k=0;k<3;++k)ray[k]=w.div(root[k],divisor);unique(out.positive_ray_keys,ray,w);}
            }
            out.candidates.push_back(std::move(fact));
        }
        require(face_active==face_sample.active_candidates&&body_active==body_sample.active_candidates,"SHARED_SOURCE_ACTIVATION","whole-domain root/guard proof disagrees with actual C0/C1 activation");
        require(!body_active.empty(),"SHARED_SOURCE_ACTIVATION","no actual complete branch covers the inward chamber");
    }
    require(face_value.has_value()&&whole_zero==(out.actual_signs[0]==Sign::Zero),"SHARED_SOURCE_VALUE","whole face proof disagrees with actual original function");out.whole_face_value=*face_value;
    out.differentiability=out.distinct_body_gradients.size()==1?SourceDifferentiability::Differentiable:SourceDifferentiability::NotDifferentiable;
    auto exclude=[&](SourceExclusion x){w.record();out.exclusions.push_back(x);};
    if(!whole_zero){out.geometry=SourceGeometryClass::NonzeroOnFace;exclude(SourceExclusion::NonzeroFace);}
    else if(out.actual_signs[1]==Sign::Zero&&out.actual_signs[2]==Sign::Zero){out.geometry=SourceGeometryClass::BothSidesZeroPlatform;exclude(SourceExclusion::ZeroPlatform);}
    else if(out.actual_signs[1]==Sign::Zero||out.actual_signs[2]==Sign::Zero){out.geometry=SourceGeometryClass::OneSidedZeroPlatform;exclude(SourceExclusion::ZeroPlatform);}
    else if(out.actual_signs[1]==out.actual_signs[2]){out.geometry=SourceGeometryClass::SameSignTouch;exclude(SourceExclusion::SameSignTouch);}
    else if(!body_plane){out.geometry=SourceGeometryClass::NoExposedNonzeroPlaneRoot;exclude(SourceExclusion::NoBodyPlaneRoot);}
    else{require(!zero_gradient&&out.positive_ray_keys.size()==1,"SHARED_SOURCE_DIRECTION","strict crossing has no single consistent original ray");out.geometry=SourceGeometryClass::RegularGeometryCandidate;out.source_negative_positive_cell_sides=out.actual_signs[1]==Sign::Negative?std::array<unsigned,2>{0,1}:std::array<unsigned,2>{1,0};}
    return out;
}
}
void paired_sources(SharedFaceData& d,SharedPairedCertificate& cert,Work& w){
    const auto seed=cert.donor_germs[0].seed;const auto vertices=face_vertices(d.geometry.charts[0],cert.overlay_face,w);std::array<std::vector<std::size_t>,2> restrictions;
    for(unsigned side=0;side<2;++side){
        const auto& donor=d.owners[side].support;const auto& data=PiecewiseSupportAccess::get(donor);
        cert.original_face_contexts[side]=sample(donor,seed,w);cert.original_body_contexts[side]=sample(donor,cert.donor_germs[side].sides[side].germ,w);
        const auto& body=cert.original_body_contexts[side];require(body.state==PiecewiseMaterialPointState::Interior&&body.material==material(d,cert.components[side]),"SHARED_MATERIAL_GERM","actual inward C1 material differs from selected C2a component");
        w.record(data.breaks.size());restrictions[side].reserve(data.breaks.size());
        for(std::size_t oi=0;oi<data.breaks.size();++oi){auto proof=restrict_origin(d,cert,side,oi,vertices,w);w.record();restrictions[side].push_back(cert.restrictions.size());cert.restrictions.push_back(std::move(proof));}
    }
    const auto& declared=d.owners[0].support.sources();require(declared.size()==d.owners[1].support.sources().size(),"SHARED_SOURCE_OWNER","actual source inventories differ");w.record(declared.size());
    for(const auto& source:declared)cert.sources.push_back(prove_source(d,cert,source,restrictions,w));
    if(material(d,cert.components[0])==material(d,cert.components[1]))return; // Ordinary opening has no invented C3.
    LocalRuleSupportRequest request;std::array<std::vector<SourceEvidence>*,3> contexts{&request.face,&request.minus,&request.plus};
    for(unsigned k=0;k<3;++k){const auto& sample=k==0?cert.original_face_contexts[0]:cert.original_body_contexts[k-1];w.record(cert.sources.size());for(const auto& source:cert.sources)contexts[k]->push_back({source.source,value(sample,source.source,w).sign,Domain::Valid,{}});}
    for(const auto& source:cert.sources)if(source.geometry==SourceGeometryClass::RegularGeometryCandidate){w.record();request.regular_geometry_candidates.push_back(source.source);}
    auto result=local_rule_support_with_work(d.owners[0].support.material_owner().definition(),request,w.work);if(!result)dependency(result.diagnostics);if(!result.value->complete)dependency(result.value->diagnostics);require(result.value->support.has_value(),"SHARED_RULE_SUPPORT","complete paired C3 missing owning proof");cert.rule_support=std::move(*result.value->support);
    for(unsigned k=0;k<3;++k){const auto& sample=k==0?cert.original_face_contexts[0]:cert.original_body_contexts[k-1];require(same_query(sample.original_interpretation->query,cert.rule_support->actual_contexts()[k].interpretation.query,w),"SHARED_RULE_CONTEXT","paired C3 differs from actual original C1 context");}
    bool any=false;
    for(auto& source:cert.sources)if(source.geometry==SourceGeometryClass::RegularGeometryCandidate){
        bool found=false;for(std::size_t i=0;i<cert.rule_support->decisions().size();++i){w.node();const auto& decision=cert.rule_support->decisions()[i];if(cert.rule_support->universe()[decision.universe_index].source!=source.source)continue;require(!found,"SHARED_RULE_SUPPORT","duplicate source decision");found=true;source.rule_decision=i;source.effective=decision.kind==LocalRuleSupportKind::Supported;if(!source.effective){w.record();source.exclusions.push_back(SourceExclusion::LogicalUnsupported);}any|=source.effective;}require(found,"SHARED_RULE_SUPPORT","paired C3 omitted regular geometry candidate");
    }
    require(any,"SHARED_UNREADY_INTERFACE","unlike material neighbors have no effective original paired source");
}
} // namespace algoplasma::geometry::implicit::detail::shared_internal

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
