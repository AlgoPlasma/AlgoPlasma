// SPDX-License-Identifier: GPL-3.0-only
#include "boundary_handoff_detail.hpp"
#include "boundary_planned_detail.hpp"
#include "boundary_handoff_product.hpp"
namespace algoplasma::geometry::implicit::detail {
BoundaryEndCertificateRef certify_boundary_end_with_work(HandoffBuildContext& context,
    const PointStarRef& star,const UseTransportProofRef& transport){
    auto& e=context.execution;auto& b=context.builder;e.check();
    if(!context.ledger||context.ledger->inputs().size()!=1||&e.work()!=&b.work)
        fail("HANDOFF_INPUT_COUNT","boundary certification requires its single actual input and work","handoff");
    if(&transport.star().germs()!=&star.germs()||!transport.complete())
        fail("HANDOFF_TARGET_INCOMPLETE","all actual target ends and original fans must be associated","handoff");
    auto index=context.point_class(star.point());
    if(!index)fail("HANDOFF_POINT_UNRESOLVED","boundary endpoint has no complete original physical point class","handoff");
    const auto& ledger=*context.ledger;const auto& point=ledger.points().at(*index);
    if(!point.grid_vertex&&!point.original_edge_root)
        fail("HANDOFF_STOP_UNRESOLVED","boundary point has neither a true grid vertex nor an original edge root stopping certificate","handoff");
    if(point.incident_faces.empty()||point.incident_edges.empty())
        fail("HANDOFF_INCIDENCE_INCOMPLETE","boundary point lacks actual canonical face/edge incidence","handoff");
    charge_record(4);auto result=std::make_shared<BoundaryEndCertificateData>(BoundaryEndCertificateData{ledger,star,transport,*index,{},{},{},{},true});
    for(int axis=0;axis<3;++axis){
        const auto current=BoundaryAccess::coordinate(JointCoordinateView{star.point(),axis});
        charge_record(3);if(b.roots.compare(current,point.coordinates[axis],&result->coordinates[axis])!=RootOrder::Equal)
            fail("HANDOFF_POINT_UNRESOLVED","full star point differs from its original physical point class","handoff");
    }
    const auto& prep=ledger.inputs().front();const auto& ref=star.refinement();
    for(std::size_t port=0;port<transport.ports().size();++port){
        charge_node();e.reserve(RefinementCapacity::PointUses);result->target_ports.push_back(port);
    }
    // This is the complete physical endpoint inventory, not just the qualified
    // target ports. All actual legacy edges/side graphs and their raw repeated
    // walk occurrences remain visible in the immutable certificate.
    for(const auto& end:point.ends){
        charge_node();if(end.input!=0)fail("HANDOFF_INPUT_COUNT","foreign endpoint input ordinal","handoff");
        const auto& atom=prep.atoms().at(end.atom);bool target=false;
        e.reserve(RefinementCapacity::PointUses);charge_record();HandoffBranchAudit audit{end,atom,false,{},{},{}};
        for(std::size_t port=0;port<transport.ports().size();++port){
            charge_node();e.reserve(RefinementCapacity::Candidates);
            const auto& value=transport.ports()[port];const auto& source=ref.sources().at(value.source);
            if(!source.atom()||BoundaryAccess::owned(*source.atom())!=BoundaryAccess::owned(atom))continue;
            target=true;e.reserve(RefinementCapacity::PointUses);audit.ports.push_back(port);
        }
        audit.target=target;
        if(!target&&std::holds_alternative<GridFaceKey>(atom.carrier())){
            if(context.legacy_face_atom(prep,atom))
                audit.side_binding=HandoffAccess::get(ledger).side_by_atom.at(end.atom);
            else if(context.neighbors&&context.neighbors->by_atom.at(end.atom)){
                const auto& neighbor=context.neighbors->arcs.at(*context.neighbors->by_atom.at(end.atom));
                audit.neighbor=bind_neighbor_end_with_work(context,star,atom,end.end,neighbor);
            }else
                fail("HANDOFF_LEGACY_BRANCH_UNRESOLVED","an incident physical face branch lacks its whole-graph correspondence","handoff");
        }else if(!target&&!std::holds_alternative<GridEdgeKey>(atom.carrier()))
            fail("HANDOFF_LEGACY_BRANCH_UNRESOLVED","incident branch is neither a certified side graph nor the actual grid edge","handoff");
        for(std::size_t o=0;o<prep.original_boundaries().size();++o){const auto& original=prep.original_boundaries()[o];
            for(std::size_t a=0;a<original.ancestors().size();++a){const auto& ancestor=original.ancestors()[a];
                for(std::size_t w=0;w<ancestor.walks.size();++w)for(std::size_t u=0;u<ancestor.walks[w].uses.size();++u){
                    charge_node();const auto& use=ancestor.walks[w].uses[u];
                    if(use.atom&&BoundaryAccess::owned(*use.atom)==BoundaryAccess::owned(atom)){
                        e.reserve(RefinementCapacity::Uses);audit.occurrences.push_back({0,HandoffOriginalKind::WalkUse,o,a,w,u});
                    }
                }
            }
        }
        result->branches.push_back(std::move(audit));
    }
    for(std::size_t o=0;o<prep.original_boundaries().size();++o)for(std::size_t a=0;a<prep.original_boundaries()[o].ancestors().size();++a){
        const auto& isolated=prep.original_boundaries()[o].ancestors()[a].isolated_points;
        for(std::size_t u=0;u<isolated.size();++u){charge_node();const auto& use=isolated[u];if(!use.atom||!use.atom->point())continue;
            const auto original_point=use.atom->point()->id().value;
            if(b.point_map.at(original_point)!=*index)continue;
            e.reserve(RefinementCapacity::PointUses);result->isolated.push_back({0,HandoffOriginalKind::IsolatedUse,o,a,{},u});
        }
    }
    for(auto port:result->target_ports){charge_node();bool found=false;
        for(const auto& branch:result->branches){charge_node();for(auto actual:branch.ports){charge_node();e.reserve(RefinementCapacity::Candidates);found|=actual==port;}}
        if(!found)fail("HANDOFF_TARGET_COVERAGE","target port is absent from complete physical branch inventory","handoff");
    }
    e.reserve(RefinementCapacity::Proofs);return BoundaryEndCertificateRef(std::move(result));
}
bool handoff_point_use_owner(ComplexBuilder& b,const BoundaryVertexRef& vertex){
    if(!b.out.input->planned)return true;
    // Original owner membership is explicit. Publication ordinals are not a
    // certificate of legacy provenance or of a mixed local fan.
    for(const auto& point:b.points){charge_node();if(!point.vertex||point.vertex->id()!=vertex.id())continue;
        for(const auto& origin:point.origins){charge_node();if(legacy_point(b,origin.id().value))return true;}
    }
    for(const auto& face:b.out.input->planned->plan.scope().faces()){charge_node();if(face.stars)
        for(const auto& point:face.stars->points()){
            charge_node();if(!point.handoff)continue;const auto& actual=point.handoff->get();
            if(!actual.semantic_stop)continue;
            const auto& coordinates=actual.ledger.points().at(actual.point_class).coordinates;
            bool equal=true;for(int axis=0;axis<3;++axis){
                // The shared comparator owns cumulative per-root work. This
                // read-only dispatch is called only during mutable construction.
                if(b.order(coordinates[axis],vertex.coordinates()[axis])){equal=false;break;}
            }
            if(equal)return true;
        }
    }return false;
}
namespace {
bool branch_has_atom(ComplexBuilder& b,const FacePointBranch& branch,const BoundaryAtomRef& atom){
    const auto& use=b.out.uses.at(branch.use.value);
    if(use.face.id()!=atom.face().id())return false;
    bool found=false;for(const auto& piece:use.pieces){charge_node();b.planned_execution->reserve(RefinementCapacity::Candidates);found|=BoundaryAccess::owned(piece.atom())==BoundaryAccess::owned(atom);}
    return found;
}
}
bool mixed_handoff_use_with_work(HandoffBuildContext& context,const FaceBoundaryUse& use){
    context.execution.check();
    bool mixed=ComplexAccess::get(use.curve.charts().front()).query.kind==CurveQueryKind::Algebraic;
    for(const auto& piece:use.pieces){
        charge_node();const auto& atom=piece.atom();mixed|=atom.lift()==BoundaryLiftKind::SideRoot;
        if(!context.ledger||!context.legacy_face_atom(context.builder.preparation(),atom))continue;
        const auto index=HandoffAccess::get(*context.ledger).side_by_atom.at(atom.id().value);
        mixed|=bool(context.ledger->sides().at(*index).get().endpoint);
    }return mixed;
}
void certify_handoff_point_use_with_work(ComplexBuilder& b,const GeometricFaceRef& face,
    const BoundaryVertexRef& vertex,const std::vector<FacePointBranch>& branches,std::size_t public_use){
    auto& context=*b.handoff;auto& e=context.execution;try{e.check();
    if(!context.ledger||context.ledger->inputs().size()!=1)
        fail("HANDOFF_LEDGER","mixed local fans need their complete actual original ledger","handoff fan");
    const auto& prep=b.preparation();
    if(BoundaryAccess::get(face).input!=BoundaryAccess::input(prep))
        fail("HANDOFF_FAN_OWNER","local fan face has another actual owner","handoff fan");
    const OriginalBoundaryRef* original=nullptr;
    for(const auto& candidate:prep.original_boundaries()){charge_node();if(candidate.face().id()==face.id()){if(original)fail("HANDOFF_FAN_OWNER","duplicate original face owner","handoff fan");original=&candidate;}}
    // Build one real point-membership index after all curve uses exist. This
    // is a dispatch qualification, not a proof of any local fan. Pure legacy
    // vertices retain their original backend's established sector path.
    if(!context.mixed_membership_ready){
        e.reserve(RefinementCapacity::Candidates,b.points.size());
        for(std::size_t i=0;i<b.points.size();++i)charge_node();
        context.mixed_membership.assign(b.points.size(),false);
        for(const auto& use:b.out.uses){
            charge_node();const bool mixed=mixed_handoff_use_with_work(context,use);
            if(!mixed||!use.curve.end_occurrences())continue;
            for(const auto& end:*use.curve.end_occurrences()){
                charge_node();if(end.vertex.origins().empty())fail("HANDOFF_POINT_OWNER","actual mixed vertex has no original owner","handoff fan");
                context.mixed_membership.at(b.point_map.at(end.vertex.origins().front().id().value))=true;
            }
        }
        context.mixed_membership_ready=true;
    }
    if(vertex.origins().empty())fail("HANDOFF_POINT_OWNER","actual vertex has no original owner","handoff fan");
    if(!context.mixed_membership.at(b.point_map.at(vertex.origins().front().id().value)))return;
    if(vertex.id().value>=b.out.vertices.size()||&ComplexAccess::get(vertex)!=&ComplexAccess::get(b.out.vertices[vertex.id().value])||
       public_use>b.out.point_uses.size())fail("HANDOFF_FAN_TARGET","fan target must be an actual vertex and point-use slot of this construction","handoff fan");
    if(branches.empty())fail("HANDOFF_FAN_ISOLATED_UNRESOLVED","mixed independent0D needs its separate complete isolated occurrence proof","handoff fan");
    for(std::size_t i=0;i<branches.size();++i){
        charge_node();e.reserve(RefinementCapacity::Candidates);const auto& branch=branches[i];
        if(branch.use.value>=b.out.uses.size()||branch.end_occurrence>1)fail("HANDOFF_FAN_BRANCH","invalid actual branch address","handoff fan");
        const auto& use=b.out.uses[branch.use.value];const auto& ends=use.curve.end_occurrences();
        if(use.face.id()!=face.id()||!ends||ComplexAccess::get(use.curve).input!=b.out.input||
           ComplexAccess::get((*ends)[branch.end_occurrence].vertex).input!=b.out.input||(*ends)[branch.end_occurrence].vertex.id()!=vertex.id())
            fail("HANDOFF_FAN_BRANCH","branch must be this actual face's endpoint occurrence at the complete target vertex","handoff fan");
        for(std::size_t j=0;j<i;++j){charge_node();e.reserve(RefinementCapacity::Candidates);
            if(branches[j].use.value==branch.use.value&&branches[j].end_occurrence==branch.end_occurrence)
                fail("HANDOFF_FAN_DUPLICATE","one actual branch endpoint cannot occur twice in a local fan","handoff fan");
        }
    }
    charge_record(3);auto proof=std::make_shared<HandoffFanCertificateData>(HandoffFanCertificateData{public_use,face,vertex,{},{},0,0,{},{},{},{}});
    if(original){
        const AlgebraicPointSupport* point=nullptr;
        for(const auto& origin:vertex.origins()){
            charge_node();const auto& evidence=origin.evidence();if(origin.face().id()!=face.id()||!evidence.algebraic||!evidence.stratum)continue;
            if(&evidence.algebraic->strata()!=&original->algebraic_partition()->strata())continue;
            const auto& support=evidence.algebraic->supports().at(*evidence.stratum);if(support.point){point=&*support.point;break;}
        }
        if(!point)fail("HANDOFF_FAN_POINT","actual original point/stratum evidence is required for a mixed raw fan","handoff fan");
        auto raw=selected_fan_worker(*original,*point,joint_limits(original->algebraic_partition()->request()),e);
        if(!raw.fan)fail("HANDOFF_FAN_UNRESOLVED","complete original selected local fan is unresolved","handoff fan");
        proof->raw=std::move(*raw.fan);const auto& fan=*proof->raw;
        std::optional<std::size_t> selected; e.reserve(RefinementCapacity::Candidates,branches.size());std::vector<bool> seen(branches.size(),false);
        for(std::size_t i=0;i<fan.occurrences().size();++i){
            charge_node();const auto& occurrence=fan.occurrences()[i];if(occurrence.isolated||occurrence.interior_backing)continue;
            const auto& use=original->ancestors().at(occurrence.ancestor).walks.at(occurrence.walk).uses.at(occurrence.use);
            if(!use.atom)fail("HANDOFF_FAN_ATOM","raw target occurrence lacks its actual original atom","handoff fan");
            std::optional<std::size_t> local;bool incident=false;
            for(std::size_t j=0;j<fan.branches().size();++j){
                charge_node();e.reserve(RefinementCapacity::Candidates);const auto& germ=fan.branches()[j];if(germ.arc!=use.source_stratum)continue;incident=true;
                const auto sector=use.direction*germ.direction==1?j:(j+fan.branches().size()-1)%fan.branches().size();
                const auto& value=fan.sectors().at(sector);if(value.selected&&value.face==occurrence.source_face&&value.fan){
                    if(local)fail("HANDOFF_FAN_BRANCH","one raw walk occurrence has ambiguous outgoing germs","handoff fan");
                    local=*value.fan;
                }
            }
            if(!incident){e.reserve(RefinementCapacity::PointUses);proof->nonincident.push_back(i);continue;}
            if(!local)fail("HANDOFF_FAN_SECTOR","actual boundary occurrence lacks its selected local sector","handoff fan");
            if(selected&&selected!=local)fail("HANDOFF_FAN_MULTIPLE","multiple local selected sectors require distinct point uses","handoff fan");
            selected=local;
            std::optional<std::size_t> actual;
            for(std::size_t j=0;j<branches.size();++j){charge_node();e.reserve(RefinementCapacity::Candidates);if(branch_has_atom(b,branches[j],*use.atom)){if(actual)fail("HANDOFF_FAN_BRANCH","raw occurrence maps to multiple formal branch ends","handoff fan");actual=j;}}
            if(!actual||seen[*actual])fail("HANDOFF_FAN_COVERAGE","each raw boundary occurrence needs one distinct actual formal branch","handoff fan");
            seen[*actual]=true;e.reserve(RefinementCapacity::PointUses);proof->occurrences.push_back({i,branches[*actual]});
        }
        for(bool actual:seen){charge_node();if(!actual)fail("HANDOFF_FAN_COVERAGE","formal branch has no actual original selected-fan occurrence","handoff fan");}
        if(!branches.empty()&&(!selected||branches.size()!=2))fail("HANDOFF_FAN_UNRESOLVED","supported local fan requires its complete two boundary occurrences","handoff fan");
        proof->fan=selected.value_or(0);proof->component=original->component();
    }else if(face.cell_root()&&face.cell_root()->projection().backend()==AreaBackend::Product){
        proof->product_root=product_root_fan_with_work(b,face,vertex,branches);
        proof->component=proof->product_root->rectangle.component;
        proof->fan=proof->product_root->corner;
    }else{
        const auto* area=face.grid_patch()?&face.grid_patch()->area():face.cell_root()?&face.cell_root()->projection():nullptr;
        if(!area||area->backend()!=AreaBackend::Ordinary)
            fail("HANDOFF_FAN_BACKEND","mixed non-A1 face needs its actual complete ordinary region","handoff fan");
        const PlanarPartition* owner=nullptr;const PlanarBoundaryPoint* point=nullptr;
        for(const auto& origin:vertex.origins()){
            charge_node();const auto& evidence=origin.evidence();if(origin.face().id()!=face.id()||!evidence.ordinary||!evidence.ordinary_point)continue;
            owner=&*evidence.ordinary;point=&owner->boundary_points().at(*evidence.ordinary_point);break;
        }
        if(!owner||!point||owner->completeness()!=LineCompleteness::Complete||!owner->monotonicity())
            fail("HANDOFF_B1_FAN","ordinary local fan lacks its actual complete strict-fiber boundary point","handoff fan");
        bool region=false;for(auto id:point->negative_regions){charge_node();region|=id==area->component();}for(auto id:point->positive_regions){charge_node();region|=id==area->component();}
        if(!region)fail("HANDOFF_B1_REGION","ordinary boundary point is not incident to this actual region","handoff fan");
        charge_record();proof->ordinary=*owner;proof->component=area->component();
        for(const auto& branch:branches){
            charge_node();const auto& use=b.out.uses.at(branch.use.value);bool found=false;
            for(const auto& piece:use.pieces){
                charge_node();const auto& atom=piece.atom();if(atom.face().id()!=face.id()||!atom.area_boundary()||!atom.endpoints())continue;
                const auto& boundary=*atom.area_boundary();if(!boundary.ordinary_partition()||&boundary.ordinary_partition()->regions()!=&owner->regions())continue;
                bool associated=false;for(auto component:boundary.associated_components()){charge_node();associated|=component==area->component();}if(!associated)continue;
                e.reserve(RefinementCapacity::Candidates);
                for(std::size_t end=0;end<2;++end){charge_node();e.reserve(RefinementCapacity::Candidates);const auto& actual=(*atom.endpoints())[end];
                    const auto id=b.point_map.at(actual.id().value);const auto& registered=b.points.at(id);
                    if(registered.vertex&&registered.vertex->id()==vertex.id()){
                        e.reserve(RefinementCapacity::PointUses);proof->ordinary_ends.push_back({0,atom.id().value,end});found=true;
                    }
                }
            }
            if(!found)fail("HANDOFF_B1_BRANCH","formal B1 branch has no actual region/endpoint occurrence","handoff fan");
        }
        if(branches.size()!=2)fail("HANDOFF_B1_FAN","ordinary strict region needs two actual boundary germs","handoff fan");
    }
    e.reserve(RefinementCapacity::Proofs);b.out.planned_relations->handoff_fans.push_back(std::move(proof));
    }catch(const Failure& error){const auto& first=e.retain_failure(error.diagnostic);fail(first.code,first.message,first.location);}
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
