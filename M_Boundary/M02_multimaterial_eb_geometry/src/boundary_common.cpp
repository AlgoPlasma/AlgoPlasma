// SPDX-License-Identifier: GPL-3.0-only
#include "boundary_common_detail.hpp"
#include "boundary_overlap_coverage.hpp"
#include <algorithm>
#include <numeric>
namespace algoplasma::geometry::implicit::detail {
namespace {
void room(std::size_t n,const JointLimits& limits){if(n>limits.entities)fail("JOINT_ENTITY_BUDGET","common descriptor exceeds structural entity bound","common analysis");charge_record(n);}
void append_room(std::size_t count,const JointLimits& limits){if(count>=limits.entities)fail("JOINT_ENTITY_BUDGET","common output exceeds cumulative entity bound","common analysis");charge_record();}
void copy_point(const AlgebraicPointSupport& point,const JointLimits& limits){room(3,limits);room(point.carrier.terms.size(),limits);room(point.x.polynomial.size(),limits);}
void copy_arc(const JointArcSupport& arc,const JointLimits& limits){room(1,limits);room(arc.carrier.terms.size(),limits);for(const auto& p:arc.endpoints)copy_point(p,limits);}
Sign sign(const StratifiedCell& stratum,const TraceKey& trace){for(const auto& s:stratum.signs)if(s.trace==trace)return s.sign;return Sign::Unresolved;}
bool same_physical_chart(const FaceChart& a,const FaceChart& b){
    if(a.normal_axis!=b.normal_axis||!same_coordinate(a.fixed,b.fixed))return false;
    for(int i=0;i<2;++i){int j=b.axes[0]==a.axes[i]?0:b.axes[1]==a.axes[i]?1:-1;if(j<0||!same_coordinate(a.lower[i],b.lower[j])||!same_coordinate(a.upper[i],b.upper[j]))return false;}return true;
}
void source_compatible(const PhysicalArcBinding& first,const PhysicalArcBinding& second,const FaceChart& chart){
    if(!first||!second||!first->context||!second->context)fail("COMMON_SOURCE","common operands must own their actual original sources","common analysis");
    const auto& a=*first->context;const auto& b=*second->context;
    if(*a.input->identity!=*b.input->identity||a.input->request.faces.geometry_version!=b.input->request.faces.geometry_version)
        fail("COMMON_SOURCE","original definitions or geometry versions differ","common analysis");
    if(!(a.carrier==b.carrier)||!same_physical_chart(first->chart,second->chart)||!same_physical_chart(first->chart,chart))
        fail("COMMON_PHYSICAL_FACE","operands are not on the same actual physical face","common analysis");
}
JointPointRef event_point(const std::shared_ptr<CommonAnalysisInput>& input,JointDerivationKind kind,const AlgebraicPointSupport& point,const FaceChart& chart,std::size_t operand,AnalysisWork& work,std::optional<JointCriticalEvent> critical=std::nullopt){
    copy_point(point,input->limits);room(1,input->limits);
    return derived_joint(std::make_shared<const JointDerivationData>(JointDerivationData{input,kind,point,chart,operand,std::move(critical)}),work);
}
void validate_binding(const PhysicalArcBinding& b){
    if(!b||!b->context||!b->context->input||!b->boundary.algebraic_partition()||!b->atom.area_boundary())fail("COMMON_BINDING","binding has no actual algebraic atom source","common analysis");
    if(b->atom.dimension()!=1||!std::holds_alternative<GridFaceKey>(b->atom.carrier())||!(std::get<GridFaceKey>(b->atom.carrier())==b->context->carrier)||!b->partition.strata().at(b->boundary.entity()).request_interior||sign(b->partition.strata().at(b->boundary.entity()),b->zero_trace)!=Sign::Zero)
        fail("COMMON_BINDING","binding no longer describes an eligible original zero arc","common analysis");
}
}
JointOperation<PhysicalArcBinding> bind_original_arc(const BoundaryPreparation& preparation,const BoundaryAtomRef& atom,const JointLimits& operation_limits,AnalysisWork& work){
    return physical_operation<PhysicalArcBinding>(work,[&](JointMetrics& metrics)->PhysicalArcBinding{
        charge_node();auto index=atom.id().value;
        if(index>=preparation.atoms().size()||BoundaryAccess::owned(preparation.atoms()[index])!=BoundaryAccess::owned(atom))fail("COMMON_ATOM_OWNER","atom is not the actual occurrence in the supplied preparation","common binding");
        const auto* boundary=atom.area_boundary();
        if(atom.dimension()!=1||!boundary||!boundary->algebraic_partition()||!std::holds_alternative<GridFaceKey>(atom.carrier())||atom.lift()==BoundaryLiftKind::SideRoot)
            fail("COMMON_ATOM_UNSUPPORTED","only GridFace-interior original algebraic zero arcs are eligible; other inventories remain on their original routes","common binding");
        const auto partition=*boundary->algebraic_partition();const auto entity=boundary->entity();
        if(partition.completeness()!=LineCompleteness::Complete||entity>=partition.strata().size()||entity>=partition.supports().size()||partition.strata()[entity].dimension!=1||!partition.strata()[entity].request_interior||!partition.supports()[entity].arc||!boundary->request_edges().empty())
            fail("COMMON_ATOM_UNSUPPORTED","request edges or incomplete/noninterior algebraic strata are not physical zero arc bindings","common binding");
        PhysicalRectangle rectangle;std::optional<TraceKey> role;
        if(atom.lift()==BoundaryLiftKind::Embedded&&atom.face().grid_patch())rectangle=face_rectangle(atom.face());
        else if((atom.lift()==BoundaryLiftKind::MinimumEndpoint||atom.lift()==BoundaryLiftKind::MaximumEndpoint)&&atom.face().cell_root()&&atom.endpoint_trace()&&atom.lifted_surface()){
            role=atom.endpoint_trace();rectangle=endpoint_rectangle(atom.face(),*role);const auto& cell=*atom.face().owning_cell();
            if(!cell.monotonicity()||atom.lifted_surface()->gradient_source()!=preparation.request().faces.source)
                fail("COMMON_ENDPOINT_SOURCE","endpoint lift lacks its original strict fiber/source","common binding");
        }else fail("COMMON_ATOM_UNSUPPORTED","unsupported original boundary lifting role","common binding");
        if(!(rectangle.key==std::get<GridFaceKey>(atom.carrier()))||partition.request().axes!=rectangle.chart.axes)
            fail("COMMON_PHYSICAL_FACE","original atom carrier/chart differs from its physical plane","common binding");
        const auto source=preparation.request().faces.source;std::optional<TraceKey> trace;
        for(const auto& plane:partition.planes()){
            if(role&&plane.spec.key!=*role)continue;
            if(plane.spec.source!=source||!same_coordinate(plane.spec.fixed,rectangle.chart.fixed))continue;
            if(sign(partition.strata()[entity],plane.spec.key)==Sign::Zero){trace=plane.spec.key;break;}
        }
        if(!trace)fail("COMMON_ZERO_TRACE_UNSUPPORTED","a carrier alone does not prove the original source zero on this whole arc","common binding");
        const auto limits=intersect_limits(operation_limits,joint_limits(partition.request()));const auto& support=*partition.supports()[entity].arc;
        room(4,limits);room(support.carrier.terms.size(),limits);
        const auto& lower=partition.supports().at(support.endpoints[0]).point;const auto& upper=partition.supports().at(support.endpoints[1]).point;
        if(!lower||!upper)fail("COMMON_ARC_ENDPOINT","original arc has missing actual endpoint support","common binding");
        copy_point(*lower,limits);copy_point(*upper,limits);
        JointArcSupport arc{support.carrier,{*lower,*upper},support.vertical,support.interior_branch,support.endpoint_branches};
        AlgebraicJointWorkspace kernel(work,limits);arc=require_joint(kernel.restore_arc(arc),metrics);
        const auto input=BoundaryAccess::get(atom.face()).input;
        auto context=std::make_shared<const JointSourceContext>(JointSourceContext{input,rectangle.key,limits});
        std::vector<OriginalArcOccurrence> occurrences;int embedding=0;
        for(const auto& original:preparation.original_boundaries()){
            charge_node();
            if(original.face().id()!=atom.face().id()||BoundaryAccess::get(original.face()).input!=input)continue;
            if(AlgebraicAccess::owned(*original.algebraic_partition())!=AlgebraicAccess::owned(partition))fail("COMMON_WALK_OWNER","original use has a different partition owner","common binding");
            embedding=original.embedding_direction();
            for(std::size_t a=0;a<original.ancestors().size();++a)for(std::size_t w=0;w<original.ancestors()[a].walks.size();++w){const auto& walk=original.ancestors()[a].walks[w];
                for(std::size_t u=0;u<walk.uses.size();++u){charge_node();const auto& use=walk.uses[u];if(use.role!=OriginalUseRole::BoundaryAtom||!use.atom||BoundaryAccess::owned(*use.atom)!=BoundaryAccess::owned(atom))continue;
                    if(use.source_stratum!=entity||(use.direction!=1&&use.direction!=-1))fail("COMMON_WALK_SOURCE","directed original occurrence differs from its atom","common binding");
                    append_room(occurrences.size(),limits);occurrences.push_back({original,a,w,u,use.direction});}
            }
        }
        if(occurrences.empty()||(embedding!=1&&embedding!=-1))fail("COMMON_WALK_SOURCE","actual atom lacks its complete original directed occurrences","common binding");
        charge_record(2);PhysicalArcBinding result(new PhysicalArcData(atom,*boundary,partition,std::move(context),rectangle.chart,source,*trace,std::move(arc),std::move(occurrences),embedding));
        validate_binding(result);return result;
    });
}
JointOperation<CommonAnalysisResult> analyze_common_arcs(const PhysicalArcBinding& first,const PhysicalArcBinding& second,const CommonAnalysisRequest& request,AnalysisWork& work){
    return physical_operation<CommonAnalysisResult>(work,[&](JointMetrics& metrics){
        charge_node();validate_binding(first);validate_binding(second);source_compatible(first,second,request.chart);
        auto limits=intersect_limits(intersect_limits(request.limits,first->context->limits),second->context->limits);
        room(2,limits);auto input=std::make_shared<CommonAnalysisInput>(CommonAnalysisInput{{first,second},request.chart,limits,{},{},{0,0}});
        CommonAnalysisResult result;result.input=input;AlgebraicJointWorkspace kernel(work,limits);
        for(std::size_t i=0;i<2;++i){const auto& binding=*input->bindings[i];
            if(binding.chart.axes==request.chart.axes){copy_arc(binding.arc,limits);input->canonical_arcs[i]=require_joint(kernel.restore_arc(binding.arc),metrics);input->parameter_directions[i]=1;continue;}
            auto swap=require_joint(kernel.swap_arc(binding.arc),metrics);
            if(auto transport=std::get_if<JointArcTransport>(&swap)){
                copy_arc(transport->swapped,limits);input->canonical_arcs[i]=transport->swapped;input->parameter_directions[i]=transport->direction;room(1,limits);input->transports[i]=std::move(*transport);
            }else{
                result.state=CommonAnalysisState::NeedsSubdivision;
                for(auto& event:std::get<JointNeedsSubdivision>(swap).events){append_room(result.subdivision.size(),limits);std::optional<JointPointRef> point;
                    if(event.evidence==JointCriticalEvidence::OriginalArcInterior&&event.original_point){
                        if(require_joint(kernel.classify_point(binding.arc,*event.original_point),metrics)!=JointContainment::Interior)
                            fail("COMMON_EVENT_ASSOCIATION","candidate is not an actual original arc interior point","common analysis");
                        copy_point(*event.original_point,limits);room(event.swapped_u.polynomial.size()+3,limits);
                        point=event_point(input,JointDerivationKind::SwapInterior,*event.original_point,binding.chart,i,work,event);
                    }
                    result.subdivision.push_back({i,std::move(event),std::move(point)});
                }
            }
        }
        if(result.state==CommonAnalysisState::NeedsSubdivision)return result;
        auto intersections=require_joint(kernel.intersect(*input->canonical_arcs[0],*input->canonical_arcs[1]),metrics);
        for(auto& intersection:intersections){charge_node();
            if(auto contact=std::get_if<JointPointContact>(&intersection)){
                append_room(result.contacts.size(),limits);std::array<JointContainment,2> closure;
                for(int i=0;i<2;++i){closure[i]=require_joint(kernel.classify_point(*input->canonical_arcs[i],contact->point),metrics);if(closure[i]==JointContainment::Outside)fail("COMMON_CONTACT_INVARIANT","native contact is outside an operand closure","common analysis");}
                auto point=event_point(input,JointDerivationKind::Contact,contact->point,request.chart,0,work);result.contacts.push_back({std::move(point),contact->multiplicity,closure});
            }else{
                append_room(result.overlaps.size(),limits);auto support=std::move(std::get<JointArcSupport>(intersection));
                for(const auto& endpoint:support.endpoints)for(int i=0;i<2;++i)if(require_joint(kernel.classify_point(*input->canonical_arcs[i],endpoint),metrics)==JointContainment::Outside)
                    fail("COMMON_OVERLAP_INVARIANT","native overlap endpoint is outside its original operands","common analysis");
                std::array<JointPointRef,2> endpoints{event_point(input,JointDerivationKind::OverlapEndpoint,support.endpoints[0],request.chart,0,work),event_point(input,JointDerivationKind::OverlapEndpoint,support.endpoints[1],request.chart,0,work)};
                room(4,limits);std::array<std::array<BoundaryCoordinate,2>,2> domains;
                for(int i=0;i<2;++i)for(int e=0;e<2;++e)domains[i][e]=BoundaryAccess::coordinate(JointCoordinateView{endpoints[input->parameter_directions[i]>0?e:1-e],*input->bindings[i]->atom.parameter_axis()});
                result.overlaps.push_back({std::move(support),std::move(endpoints),std::move(domains)});
            }
        }
        if(!result.overlaps.empty()){
            const int axis=input->canonical_arcs[0]->vertical?1:0;
            auto compare=[&](const AlgebraicPointSupport& a,const AlgebraicPointSupport& b){return require_joint(kernel.compare_coordinates(a,axis,b,axis),metrics);};
            result.coverage=native_overlap_union_coverage(input->canonical_arcs,result.overlaps.size(),
                [&](auto id)->const JointArcSupport&{return result.overlaps[id].support;},compare,
                [&](std::size_t n){room(n,limits);});
        }
        return result;
    });
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
