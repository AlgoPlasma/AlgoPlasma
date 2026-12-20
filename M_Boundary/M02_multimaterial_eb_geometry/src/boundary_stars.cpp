// SPDX-License-Identifier: GPL-3.0-only
#include "boundary_star_detail.hpp"
#include "boundary_handoff_detail.hpp"
#include <algorithm>
namespace algoplasma::geometry::implicit::detail {
namespace {
JointArcSupport raw_arc(const AlgebraicPartition& p,std::size_t id,RefinementExecution& e){const auto& a=*p.supports().at(id).arc;const auto& lo=*p.supports().at(a.endpoints[0]).point;const auto& hi=*p.supports().at(a.endpoints[1]).point;
    e.check();charge_record(7+a.carrier.terms.size()+lo.carrier.terms.size()+lo.x.polynomial.size()+hi.carrier.terms.size()+hi.x.polynomial.size());return {a.carrier,{lo,hi},a.vertical,a.interior_branch,a.endpoint_branches};}
PointRoles roles(const FaceRefinementRef& ref,std::size_t point){PointRoles result;
    for(auto row:ref.points().at(point).inventory){charge_node();const auto& entry=ref.inventory().entries().at(row);if(entry.kind!=RefinementInventoryKind::IsolatedUse||!entry.original||!entry.ancestor||!entry.use)continue;
        const auto& original=ref.inventory().inputs().at(entry.input).original_boundaries().at(*entry.original);const auto& occurrence=original.ancestors().at(*entry.ancestor).isolated_points.at(*entry.use);
        if(occurrence.role==OriginalUseRole::InteriorBacking)result.auxiliary_isolated=true;
        else if(occurrence.atom&&occurrence.atom->dimension()==0&&entry.disposition==RefinementDisposition::RequiredPoint)result.active_zero_dimensional=true;
    }return result;
}
std::optional<std::size_t> arc_side(const AlgebraicPartition& p,std::size_t arc,int direction){
    std::optional<std::size_t> found;
    for(const auto& cell:p.strata())if(cell.dimension==2){
        for(const auto& walk:p.supports().at(cell.id).face->walks)for(const auto& use:walk){
            charge_node();if(use.stratum!=arc||use.direction!=direction)continue;
            if(found)fail("STAR_ATLAS_SIDE","one directed atlas halfedge has multiple occurrences","face stars");
            found=cell.id;
        }
    }
    return found;
}
FaceStarsOutcome build_stars(const FaceRefinementRef& ref,const JointLimits& operation,RefinementExecution& e,HandoffBuildContext* handoff,
    std::shared_ptr<const FaceStarsData>* geometry_only=nullptr){
    const auto& atlas=ref.atlas();const auto& p=atlas.partition();if(p.completeness()!=LineCompleteness::Complete)fail("STAR_ATLAS","requires the actual complete P2a atlas","face stars");
    e.check();charge_record();auto out=std::make_shared<FaceStarsData>(FaceStarsData{ref,{},{},{}});FaceStarsOutcome result;result.interior_geometry_complete=true;result.all_interior_decisions_resolved=true;
    e.reserve(RefinementCapacity::Candidates,2*ref.micros().size());std::vector<std::size_t> end_count(2*ref.micros().size(),0);
    for(std::size_t id=0;id<ref.points().size();++id){e.reserve(RefinementCapacity::Candidates);e.reserve(RefinementCapacity::PointUses);const auto& point=ref.points()[id];
        auto limits=intersect_limits(intersect_limits(operation,atlas.context()->limits),joint_geometry(point.point).context->limits);AlgebraicJointWorkspace kernel(e.work(),limits);auto q=point_in_chart_with_work(point.point,atlas.chart(),limits,e);
        PointStarAnalysis analysis{ref,id,PointDomain::Interior,roles(ref,id),std::nullopt,std::nullopt,std::nullopt,std::nullopt,std::nullopt,{}, {}};
        std::vector<GeometricGerm> incident;
        for(std::size_t m=0;m<ref.micros().size();++m){const auto& micro=ref.micros()[m];const auto& fragment=micro.atlas_fragment();if(fragment.chart().axes!=atlas.chart().axes||!same_coordinate(fragment.chart().fixed,atlas.chart().fixed))fail("STAR_ATLAS_CHART","micro uses another physical chart","face stars");
            for(std::size_t end=0;end<2;++end){e.reserve(RefinementCapacity::Candidates);if(e.invoke([&]{return kernel.compare_points(q,fragment.support().endpoints[end]);})!=0)continue;
                e.reserve(RefinementCapacity::PointUses);e.reserve(RefinementCapacity::Candidates);incident.push_back({m,end==0?JointArcEnd::Lower:JointArcEnd::Upper,micro.active()});++end_count[2*m+end];analysis.roles.active_germs|=micro.active();}}
        std::optional<std::size_t> event_index;std::optional<std::size_t> original_arc;
        if(point.atlas_event){const auto vertex=*point.atlas_event;if(vertex>=p.strata().size()||p.strata()[vertex].dimension!=0||!p.supports().at(vertex).point)fail("STAR_ATLAS_POINT","claimed atlas event is not an actual point stratum","face stars");
            e.reserve(RefinementCapacity::Candidates);if(e.invoke([&]{return kernel.compare_points(q,*p.supports()[vertex].point);})!=0)fail("STAR_ATLAS_POINT","point differs from its actual atlas event","face stars");
            for(std::size_t ev=0;ev<p.events().size();++ev){charge_node();if(p.events()[ev].point==vertex){if(event_index)fail("STAR_ATLAS_EVENT","duplicate event for a point stratum","face stars");event_index=ev;}}
            if(!event_index)fail("STAR_ATLAS_EVENT","point stratum has no event","face stars");
            analysis.location=LocalPointAddress{LocalPointKind::AtlasEvent,*event_index,vertex,{}};
            if(!p.strata()[vertex].request_interior)analysis.domain=PointDomain::BoundaryHandoff;
        }else{
            for(const auto& cell:p.strata())if(cell.dimension==0){e.reserve(RefinementCapacity::Candidates);if(e.invoke([&]{return kernel.compare_points(q,*p.supports().at(cell.id).point);})==0)fail("STAR_ATLAS_POINT","unregistered cut equals an actual atlas event","face stars");}
            for(const auto& cell:p.strata())if(cell.dimension==1){e.reserve(RefinementCapacity::Candidates);auto support=raw_arc(p,cell.id,e);auto where=e.invoke([&]{return kernel.classify_point(support,q);});if(where==JointContainment::Interior){if(original_arc)fail("STAR_ATLAS_CUT","cut is interior to multiple atlas arcs","face stars");original_arc=cell.id;}else if(where!=JointContainment::Outside)fail("STAR_ATLAS_CUT","cut is an unregistered atlas endpoint","face stars");}
            if(original_arc){analysis.location=LocalPointAddress{LocalPointKind::ArcInterior,{},{},original_arc};if(!p.strata()[*original_arc].request_interior)analysis.domain=PointDomain::BoundaryHandoff;}
        }
        if(analysis.domain==PointDomain::BoundaryHandoff&&(!handoff||(!analysis.roles.active_germs&&!analysis.roles.active_zero_dimensional))){charge_record();analysis.issues.push_back({"STAR_BOUNDARY_HANDOFF",{}});out->points.push_back(std::move(analysis));continue;}
        if(!analysis.location){charge_record();analysis.issues.push_back({"STAR_LOCATION_UNPROVED",{}});analysis.decision=JunctionDecision::Unresolved;result.interior_geometry_complete=false;result.all_interior_decisions_resolved=false;out->points.push_back(std::move(analysis));continue;}
        e.reserve(RefinementCapacity::PointUses);auto geometry=std::make_shared<StarGeometryData>(StarGeometryData{ref,id,*analysis.location,{},{},{},0});
        if(event_index){const auto& event=p.events()[*event_index];if(event.branches.size()!=event.sectors.size())fail("STAR_ATLAS_SECTORS","atlas branch/sector counts differ","face stars");geometry->isolated_face=event.isolated_face;
            if(analysis.domain==PointDomain::Interior&&event.branches.size()!=incident.size())fail("STAR_GEOMETRY_COVERAGE","interior atlas branches and actual micro ends differ","face stars");
            for(std::size_t j=0;j<event.branches.size();++j){const auto& branch=event.branches[j];std::optional<std::size_t> found;
                for(std::size_t i=0;i<incident.size();++i){e.reserve(RefinementCapacity::Candidates);const auto& germ=incident[i];const auto& source=ref.micros()[germ.micro].atlas_fragment().source();const int direction=germ.end==JointArcEnd::Lower?1:-1;if(source.stratum()==branch.arc&&direction==branch.direction){if(found)fail("STAR_GEOMETRY_GERM","ambiguous geometric endpoint occurrence","face stars");found=i;}}
                if(!found){
                    if(analysis.domain==PointDomain::BoundaryHandoff&&!p.supports().at(branch.arc).request_edges.empty())continue;
                    fail("STAR_GEOMETRY_GERM","actual target atlas branch has no micro end","face stars");
                }
                e.reserve(RefinementCapacity::Candidates,2);e.reserve(RefinementCapacity::PointUses,2);geometry->germs.push_back(incident[*found]);geometry->sectors.push_back({j,event.sectors[j].face});}
        }else{
            if(incident.size()!=2||!original_arc)fail("STAR_CUT_COVERAGE","interior cut lacks two exact adjacent micro ends","face stars");
            for(int direction:{1,-1}){std::optional<std::size_t> found;for(std::size_t i=0;i<incident.size();++i){e.reserve(RefinementCapacity::Candidates);const auto& germ=incident[i];if(ref.micros()[germ.micro].atlas_fragment().source().stratum()==*original_arc&&(germ.end==JointArcEnd::Lower?1:-1)==direction){if(found)fail("STAR_CUT_COVERAGE","duplicate cut side","face stars");found=i;}}
                if(!found)fail("STAR_CUT_COVERAGE","cut has no opposite adjacent original parameter side","face stars");
                e.reserve(RefinementCapacity::Candidates,2);e.reserve(RefinementCapacity::PointUses,2);geometry->germs.push_back(incident[*found]);geometry->sectors.push_back({geometry->sectors.size(),arc_side(p,*original_arc,direction)});}
        }
        for(const auto& germ:geometry->germs)geometry->active+=germ.active;
        e.reserve(RefinementCapacity::Proofs);analysis.geometry=StarsAccess::star(std::move(geometry));
        analysis.transport=transport_star_uses(*analysis.geometry,limits,e);
        if(analysis.domain==PointDomain::BoundaryHandoff){
            if(!geometry_only){
            auto certificate=certify_boundary_end_with_work(*handoff,*analysis.geometry,*analysis.transport);
            charge_record();analysis.handoff=std::make_shared<const BoundaryEndCertificateRef>(std::move(certificate));
            analysis.decision=JunctionDecision::Mandatory;
            }
        }else decide_star(analysis,limits,e);
        if(analysis.decision==JunctionDecision::Unresolved)result.all_interior_decisions_resolved=false;
        out->points.push_back(std::move(analysis));
    }
    for(auto count:end_count)if(count!=1)fail("STAR_END_COVERAGE","a geometric micro end has no unique P2a point-class occurrence","face stars");
    // One seed per original row, then one visit per actual local audit. Never
    // repeat the complete point/audit scan separately for every global row.
    const auto rows=ref.inventory().entries().size();e.reserve(RefinementCapacity::Uses,rows);out->inventory.reserve(rows);
    for(std::size_t row=0;row<rows;++row){charge_node();SourceOccurrenceAudit audit{row,{},"OriginalInventory"};const auto& entry=ref.inventory().entries()[row];
        if(entry.disposition==RefinementDisposition::OwnedHandoff)audit.disposition="OwnedHandoff";else if(entry.disposition==RefinementDisposition::OtherCarrier)audit.disposition="NonTargetOriginalDomain";else if(entry.disposition==RefinementDisposition::InventoryOnly)audit.disposition="OwnerContext";
        if(entry.kind==RefinementInventoryKind::IsolatedUse&&entry.disposition==RefinementDisposition::RequiredPoint)audit.disposition="ActiveZeroDimensional";
        out->inventory.push_back(std::move(audit));}
    // Charged construction and storage of the inventory->original point index.
    // An absent mapping stays optional; it never becomes a fabricated point 0.
    e.reserve(RefinementCapacity::Candidates,rows);for(std::size_t i=0;i<rows;++i)charge_node();std::vector<std::optional<std::size_t>> original_points(rows);
    for(const auto& analysis:out->points){charge_node();if(analysis.point_index>=ref.points().size())fail("STAR_POINT_INDEX","invalid original point-class index","face stars");
        for(auto row:ref.points()[analysis.point_index].inventory){charge_node();if(row>=rows)fail("STAR_INVENTORY_ID","point origin has an invalid inventory index","face stars");
            auto& point=original_points[row];if(point&&*point!=analysis.point_index)fail("STAR_HANDOFF_POINT","an original point occurrence links multiple point classes","face stars");point=analysis.point_index;}
        if(analysis.transport)for(const auto& item:analysis.transport->audit()){charge_node();if(item.inventory>=rows)fail("STAR_INVENTORY_ID","local audit has an invalid inventory index","face stars");merge_star_audit_with_work(out->inventory[item.inventory],item,e);}
    }
    for(const auto& handoff:ref.inventory().handoffs()){charge_node();if(handoff.inventory>=rows)fail("STAR_INVENTORY_ID","handoff has an invalid inventory index","face stars");
        e.reserve(RefinementCapacity::PointUses);out->boundary.push_back({handoff.inventory,original_points[handoff.inventory]});}
    if(geometry_only)*geometry_only=std::move(out);
    else result.stars=StarsAccess::face(std::move(out));
    return result;
}
}
void merge_star_audit_with_work(SourceOccurrenceAudit& global,const SourceOccurrenceAudit& local,RefinementExecution& execution){
    execution.check();charge_node();if(global.inventory!=local.inventory)fail("STAR_INVENTORY_ID","cannot merge different original occurrence rows","face stars");
    const auto neutral=[](const std::string& value){return value=="OriginalInventory"||value=="NonincidentOriginalUse";};
    if(local.disposition=="NonincidentOriginalUse"){
        if(!local.ports.empty())fail("STAR_INVENTORY_ROLE","nonincident occurrence carries target ports","face stars");
        if(global.disposition=="OriginalInventory")global.disposition=local.disposition;
        return;
    }
    const bool target=local.disposition=="TargetBoundaryEnd"||local.disposition=="TargetInteriorBacking";
    if(target!=!local.ports.empty())fail("STAR_INVENTORY_ROLE","target disposition and actual port inventory disagree","face stars");
    if(!neutral(global.disposition)&&global.disposition!=local.disposition)fail("STAR_INVENTORY_ROLE","one original occurrence has contradictory proved roles or scopes","face stars");
    for(const auto& port:local.ports){charge_node();for(const auto& old:global.ports){charge_node();execution.reserve(RefinementCapacity::Candidates);if(old.point==port.point&&old.port==port.port)fail("STAR_INVENTORY_PORT","duplicate target-end occurrence in global audit","face stars");}
        execution.reserve(RefinementCapacity::Uses);global.ports.push_back(port);}
    global.disposition=local.disposition;
}
JointOperation<FaceStarsOutcome> analyze_face_stars_with_work(const FaceRefinementRef& ref,const JointLimits& limits,RefinementExecution& e,HandoffBuildContext* handoff){return star_operation_checked<FaceStarsOutcome>(e,[&]{return build_stars(ref,limits,e,handoff);},[&]{if(handoff)handoff->require_execution(e,ref.inventory().inputs());});}
JointOperation<FaceStarGeometryOutcome> prepare_face_star_geometry_with_work(
    const FaceRefinementRef& ref,const JointLimits& limits,RefinementExecution& e,
    HandoffBuildContext& handoff){
    return star_operation_checked<FaceStarGeometryOutcome>(e,[&]{
        std::shared_ptr<const FaceStarsData> geometry;
        auto built=build_stars(ref,limits,e,&handoff,&geometry);
        FaceStarGeometryOutcome out;
        out.geometry=StarsAccess::geometry(std::move(geometry));
        out.interior_geometry_complete=built.interior_geometry_complete;
        out.all_interior_decisions_resolved=built.all_interior_decisions_resolved;
        out.issues=std::move(built.issues);
        return out;
    },[&]{handoff.require_execution(e,ref.inventory().inputs());});
}
JointOperation<FaceStarsOutcome> certify_face_star_boundaries_with_work(
    const FaceStarGeometryRef& geometry,RefinementExecution& e,HandoffBuildContext& handoff){
    return star_operation_checked<FaceStarsOutcome>(e,[&]{
        if(!handoff.neighbors)
            fail("HANDOFF_NEIGHBOR_REGISTRY","all actual faces must be registered before boundary certification","handoff");
        const auto& raw=StarsAccess::get(geometry);
        // Shared geometry/transport stay immutable. Only the per-point stop
        // records are copied, with storage charged before allocating the copy.
        charge_record(1+raw.points.size()+raw.boundary.size()+raw.inventory.size());
        for(const auto& point:raw.points){charge_node();charge_record(point.issues.size());}
        for(const auto& row:raw.inventory){charge_node();charge_record(row.ports.size());}
        auto out=std::make_shared<FaceStarsData>(raw);
        FaceStarsOutcome result;
        result.interior_geometry_complete=true;
        result.all_interior_decisions_resolved=true;
        for(auto& point:out->points){
            charge_node();
            if(point.domain==PointDomain::BoundaryHandoff&&
               (point.roles.active_germs||point.roles.active_zero_dimensional)){
                if(!point.geometry||!point.transport)
                    fail("HANDOFF_TARGET_INCOMPLETE","active boundary geometry and transport are required","handoff");
                auto certificate=certify_boundary_end_with_work(handoff,*point.geometry,*point.transport);
                charge_record();
                point.handoff=std::make_shared<const BoundaryEndCertificateRef>(std::move(certificate));
                point.decision=JunctionDecision::Mandatory;
            }else if(point.domain==PointDomain::Interior){
                result.interior_geometry_complete&=point.geometry.has_value();
                result.all_interior_decisions_resolved&=point.decision!=JunctionDecision::Unresolved;
            }
        }
        result.stars=StarsAccess::face(std::move(out));
        return result;
    },[&]{handoff.require_execution(e,geometry.refinement().inventory().inputs());});
}
#define GET(C,R,M) R C::M()const noexcept{return data_->M;}
GET(PointStarRef,const FaceRefinementRef&,refinement)
GET(PointStarRef,std::size_t,point_index)
const JointPointRef& PointStarRef::point()const noexcept{return data_->refinement.points()[data_->point_index].point;}
GET(PointStarRef,const LocalPointAddress&,location)
GET(PointStarRef,const std::vector<GeometricGerm>&,germs)
GET(PointStarRef,const std::vector<StarSector>&,sectors)
GET(PointStarRef,const std::optional<std::size_t>&,isolated_face)
std::size_t PointStarRef::active_germs()const noexcept{return data_->active;}
GET(FaceStarGeometryRef,const FaceRefinementRef&,refinement)
GET(FaceStarGeometryRef,const std::vector<PointStarAnalysis>&,points)
GET(FaceStarGeometryRef,const std::vector<SourceOccurrenceAudit>&,inventory)
GET(FaceStarsRef,const FaceRefinementRef&,refinement)
GET(FaceStarsRef,const std::vector<PointStarAnalysis>&,points)
const std::vector<BoundaryStarObligation>& FaceStarsRef::boundary_obligations()const noexcept{return data_->boundary;}
GET(FaceStarsRef,const std::vector<SourceOccurrenceAudit>&,inventory)
#undef GET
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
