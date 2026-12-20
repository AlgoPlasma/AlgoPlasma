// SPDX-License-Identifier: GPL-3.0-only
#include "boundary_handoff_detail.hpp"
#include "boundary_planned_detail.hpp"
#include <algorithm>

namespace algoplasma::geometry::implicit::detail {
namespace {
void require(bool value,const char* code,const char* message){
    if(!value)fail(code,message,"neighbor handoff");
}
std::array<BoundaryCoordinate,3> coordinates(const JointPointRef& point){
    charge_record(3);
    return {BoundaryAccess::coordinate(JointCoordinateView{point,0}),
        BoundaryAccess::coordinate(JointCoordinateView{point,1}),
        BoundaryAccess::coordinate(JointCoordinateView{point,2})};
}
std::array<CoordinateProof,3> equal_point(ComplexBuilder& b,
    const std::array<BoundaryCoordinate,3>& first,const std::array<BoundaryCoordinate,3>& second){
    b.planned_execution->reserve(RefinementCapacity::Candidates);
    std::array<CoordinateProof,3> result;
    for(int axis=0;axis<3;++axis){
        charge_record(3);
        const auto order=b.roots.compare(first[axis],second[axis],&result[axis]);
        if(order==RootOrder::Unresolved){
            b.planned_execution->check();
            fail("HANDOFF_NEIGHBOR_POINT_UNRESOLVED",
                "the actual endpoint comparison needs more certified work","neighbor handoff");
        }
        require(order==RootOrder::Equal,
            "HANDOFF_NEIGHBOR_POINT","neighbor evidence must bind the complete actual physical endpoint");
    }
    return result;
}
bool same_point(ComplexBuilder& b,const std::array<BoundaryCoordinate,3>& a,
    const std::array<BoundaryCoordinate,3>& c){
    b.planned_execution->reserve(RefinementCapacity::Candidates);
    for(int axis=0;axis<3;++axis)if(b.order(a[axis],c[axis]))return false;
    return true;
}
bool same_source(const RefinementSourceArcRef& a,const RefinementSourceArcRef& c){
    return &RefinementAccess::get(a)==&RefinementAccess::get(c);
}
void validate_occurrences(HandoffBuildContext& context,const RefinementSourceArcRef& source,
    const std::vector<std::size_t>& selected){
    auto& e=context.execution;
    require(selected.size()==source.occurrences().size()&&!selected.empty(),
        "HANDOFF_NEIGHBOR_USES","all actual original walk occurrences must be retained");
    for(std::size_t i=0;i<selected.size();++i){
        charge_node();e.reserve(RefinementCapacity::Candidates);
        require(selected[i]==i,"HANDOFF_NEIGHBOR_USES","occurrences must retain their complete original order");
        const auto& occurrence=source.occurrences()[i];
        require(!occurrence.isolated&&occurrence.input==0,
            "HANDOFF_NEIGHBOR_USES","an open neighbor arc requires its actual walk occurrences");
        const auto& prep=context.ledger->inputs().front();
        require(occurrence.original<prep.original_boundaries().size(),
            "HANDOFF_NEIGHBOR_OWNER","invalid original boundary owner");
        const auto& original=prep.original_boundaries()[occurrence.original];
        require(&original.ancestors()==&occurrence.owner.ancestors(),
            "HANDOFF_NEIGHBOR_OWNER","neighbor occurrence belongs to another actual original owner");
        const auto& use=original.ancestors().at(occurrence.ancestor).walks.at(occurrence.walk).uses.at(occurrence.use);
        require(use.atom&&source.atom()&&BoundaryAccess::owned(*use.atom)==BoundaryAccess::owned(*source.atom())&&
            use.direction==occurrence.direction,"HANDOFF_NEIGHBOR_USES","raw walk address must retain this actual source atom and direction");
    }
}
void validate_pieces(HandoffBuildContext& context,const NeighborArcCandidate& candidate,
    const std::array<BoundaryCoordinate,2>& full){
    auto& e=context.execution;auto& b=context.builder;
    const auto& ref=candidate.geometry.refinement();const auto& source=ref.sources().at(candidate.source);
    std::size_t count=0;
    // The expected table is derived independently from the immutable factory
    // result. A candidate cannot hide a missing backing by shortening its list.
    for(std::size_t m=0;m<ref.micros().size();++m){
        for(std::size_t k=0;k<ref.micros()[m].backings().size();++k){
            charge_node();const auto& backing=ref.micros()[m].backings()[k];
            if(backing.source_ordinal!=candidate.source)continue;
            e.reserve(RefinementCapacity::Candidates);
            require(count<candidate.pieces.size()&&candidate.pieces[count].micro==m&&candidate.pieces[count].backing==k,
                "HANDOFF_NEIGHBOR_PIECES","candidate must retain every actual micro/backing in factory order");
            require(same_source(backing.fragment.source(),source)&&backing.parameter_direction==backing.fragment.parameter_direction(),
                "HANDOFF_NEIGHBOR_SOURCE","whole-overlap backing must retain the actual source and transport direction");
            require(backing.parameter_direction==1||backing.parameter_direction==-1,
                "HANDOFF_NEIGHBOR_DIRECTION","native parameter direction must be explicit");
            ++count;
        }
    }
    require(count==candidate.pieces.size()&&count>0,
        "HANDOFF_NEIGHBOR_PIECES","neighbor source has missing or foreign backing pieces");
    e.reserve(RefinementCapacity::Candidates,count);
    std::vector<std::size_t> order;order.reserve(count);
    for(std::size_t i=0;i<count;++i){charge_node();order.push_back(i);}
    const auto domain=[&](std::size_t index)->const std::array<BoundaryCoordinate,2>&{
        const auto address=candidate.pieces[index];
        return ref.micros()[address.micro].backings()[address.backing].fragment.original_domain();
    };
    std::sort(order.begin(),order.end(),[&](auto a,auto c){return b.order(domain(a)[0],domain(c)[0])<0;});
    require(b.order(domain(order.front())[0],full[0])==0&&b.order(domain(order.back())[1],full[1])==0,
        "HANDOFF_NEIGHBOR_DOMAIN","whole neighbor coverage must reach both actual original endpoints");
    for(std::size_t i=0;i<count;++i){
        charge_node();const auto& current=domain(order[i]);
        require(b.order(current[0],current[1])<0,"HANDOFF_NEIGHBOR_DOMAIN","neighbor piece must have a positive native domain");
        if(i)require(b.order(domain(order[i-1])[1],current[0])==0,
            "HANDOFF_NEIGHBOR_DOMAIN","neighbor pieces cannot overlap or leave a native-domain gap");
    }
}
NeighborArcEnd source_end(HandoffBuildContext& context,const NeighborArcCandidate& candidate,std::size_t end){
    auto& e=context.execution;auto& b=context.builder;
    const auto& source=candidate.geometry.refinement().sources().at(candidate.source);
    const auto& expected=source.atom()->endpoints()->at(end).coordinates();
    std::optional<NeighborArcEnd> found;
    for(const auto& point:candidate.geometry.points()){
        charge_node();
        if(!point.geometry||!point.transport||!point.transport->complete())continue;
        bool incident=false;
        for(const auto& port:point.transport->ports()){charge_node();incident|=port.source==candidate.source;}
        if(!incident||!same_point(b,coordinates(point.geometry->point()),expected))continue;
        require(!found,"HANDOFF_NEIGHBOR_POINT","a source endpoint cannot belong to two actual point classes");
        e.reserve(RefinementCapacity::Proofs);
        NeighborArcEnd actual{point.point_index,*point.geometry,*point.transport,{},equal_point(b,expected,coordinates(point.geometry->point()))};
        e.reserve(RefinementCapacity::Candidates,source.occurrences().size());
        std::vector<bool> seen(source.occurrences().size(),false);
        for(std::size_t i=0;i<point.transport->ports().size();++i){
            charge_node();const auto& port=point.transport->ports()[i];
            if(port.source!=candidate.source)continue;
            require(port.occurrence<seen.size()&&!seen[port.occurrence],
                "HANDOFF_NEIGHBOR_PORTS","every actual original occurrence needs one endpoint port");
            seen[port.occurrence]=true;
            e.reserve(RefinementCapacity::PointUses);actual.ports.push_back(i);
        }
        for(bool value:seen){charge_node();require(value,"HANDOFF_NEIGHBOR_PORTS","neighbor endpoint lost an original occurrence");}
        found=std::move(actual);
    }
    require(found.has_value(),"HANDOFF_NEIGHBOR_POINT","actual source endpoint lacks complete geometry and original transport");
    return std::move(*found);
}
}
std::vector<NeighborArcCandidate> neighbor_arc_candidates_with_work(
    HandoffBuildContext& context,const FaceStarGeometryRef& geometry)try{
    auto& e=context.execution;context.require_execution(e,geometry.refinement().inventory().inputs());
    std::vector<NeighborArcCandidate> result;const auto& ref=geometry.refinement();
    for(std::size_t s=0;s<ref.sources().size();++s){
        charge_node();const auto& source=ref.sources()[s];const auto* atom=source.atom();
        if(!atom||!std::holds_alternative<GridFaceKey>(atom->carrier())||
           !(std::get<GridFaceKey>(atom->carrier())==ref.atlas().key()))continue;
        e.reserve(RefinementCapacity::Candidates);
        NeighborArcCandidate candidate{geometry,s,{},{}};
        for(std::size_t m=0;m<ref.micros().size();++m)for(std::size_t k=0;k<ref.micros()[m].backings().size();++k){
            charge_node();if(ref.micros()[m].backings()[k].source_ordinal!=s)continue;
            e.reserve(RefinementCapacity::Candidates);candidate.pieces.push_back({m,k});
        }
        e.reserve(RefinementCapacity::Uses,source.occurrences().size());
        for(std::size_t i=0;i<source.occurrences().size();++i){charge_node();candidate.occurrences.push_back(i);}
        result.push_back(std::move(candidate));
    }
    return result;
}catch(const Failure& error){
    const auto& first=context.execution.retain_failure(error.diagnostic);
    fail(first.code,first.message,first.location);
}
NeighborArcRef certify_neighbor_arc_with_work(HandoffBuildContext& context,const NeighborArcCandidate& candidate)try{
    auto& e=context.execution;const auto& ref=candidate.geometry.refinement();
    context.require_execution(e,ref.inventory().inputs());
    require(candidate.source<ref.sources().size(),"HANDOFF_NEIGHBOR_SOURCE","source address is outside its actual refinement");
    const auto& source=ref.sources()[candidate.source];const auto* atom=source.atom();
    const auto& prep=context.ledger->inputs().front();
    require(atom&&atom->id().value<prep.atoms().size()&&source.input_ordinal()==0&&
        BoundaryAccess::owned(*atom)==BoundaryAccess::owned(prep.atoms()[atom->id().value])&&
        atom->dimension()==1&&atom->endpoints()&&atom->parameter_axis(),
        "HANDOFF_NEIGHBOR_OWNER","neighbor requires its complete actual original open atom");
    require(std::holds_alternative<GridFaceKey>(atom->carrier())&&std::get<GridFaceKey>(atom->carrier())==ref.atlas().key()&&
        source.context()->carrier==ref.atlas().key()&&source.context()->input==BoundaryAccess::input(prep),
        "HANDOFF_NEIGHBOR_FACE","neighbor must be on its own actual canonical physical face and source");
    const auto axis=*atom->parameter_axis();charge_record(2);
    std::array<BoundaryCoordinate,2> domain{atom->endpoints()->at(0).coordinates()[axis],atom->endpoints()->at(1).coordinates()[axis]};
    validate_occurrences(context,source,candidate.occurrences);
    validate_pieces(context,candidate,domain);
    auto lower=source_end(context,candidate,0),upper=source_end(context,candidate,1);
    e.reserve(RefinementCapacity::Proofs);charge_record(2+candidate.pieces.size()+candidate.occurrences.size());
    return NeighborArcRef(std::make_shared<const NeighborArcData>(NeighborArcData{prep,candidate.geometry,
        candidate.source,*atom,ref.atlas().key(),std::move(domain),candidate.pieces,candidate.occurrences,{std::move(lower),std::move(upper)}}));
}catch(const Failure& error){
    const auto& first=context.execution.retain_failure(error.diagnostic);
    fail(first.code,first.message,first.location);
}
void collect_neighbor_arcs_with_work(HandoffBuildContext& context,const std::vector<FaceStarGeometryRef>& geometry)try{
    auto& e=context.execution;e.check();
    require(context.ledger.has_value(),"HANDOFF_LEDGER","complete original inventory must precede neighbor registration");
    context.require_execution(e,context.ledger->inputs());
    require(!context.neighbors,"HANDOFF_NEIGHBOR_REGISTRY","neighbor inventory can only be constructed once");
    NeighborRegistry registry;
    const auto count=context.ledger->inputs().front().atoms().size();
    e.reserve(RefinementCapacity::Candidates,count);registry.by_atom.resize(count);
    for(const auto& face:geometry){
        charge_node();auto candidates=neighbor_arc_candidates_with_work(context,face);
        for(const auto& candidate:candidates){
            auto proof=certify_neighbor_arc_with_work(context,candidate);const auto atom=proof.get().atom.id().value;
            require(!registry.by_atom.at(atom),"HANDOFF_NEIGHBOR_DUPLICATE","an original atom has more than one own-face proof");
            e.reserve(RefinementCapacity::Proofs);registry.by_atom[atom]=registry.arcs.size();registry.arcs.push_back(std::move(proof));
        }
    }
    context.neighbors=std::move(registry);
}catch(const Failure& error){
    const auto& first=context.execution.retain_failure(error.diagnostic);
    fail(first.code,first.message,first.location);
}
NeighborEndBinding bind_neighbor_end_with_work(HandoffBuildContext& context,const PointStarRef& point,
    const BoundaryAtomRef& atom,std::size_t end,const NeighborArcRef& proof)try{
    auto& e=context.execution;context.require_execution(e,point.refinement().inventory().inputs());
    const auto& actual=proof.get();
    require(end<2&&BoundaryAccess::owned(atom)==BoundaryAccess::owned(actual.atom)&&
        &actual.owner.atoms()==&context.ledger->inputs().front().atoms(),
        "HANDOFF_NEIGHBOR_OWNER","neighbor endpoint must retain its original owner, atom and end");
    require(!(actual.face==point.refinement().atlas().key()),
        "HANDOFF_NEIGHBOR_FACE","a missing current-face port cannot be replaced by a neighbor proof");
    auto equality=equal_point(context.builder,coordinates(point.point()),coordinates(actual.ends[end].geometry.point()));
    e.reserve(RefinementCapacity::Proofs);
    return {proof,end,std::move(equality)};
}catch(const Failure& error){
    const auto& first=context.execution.retain_failure(error.diagnostic);
    fail(first.code,first.message,first.location);
}

namespace {
bool same_piece(const NeighborPieceAddress& a,const NeighborPieceAddress& c){return a.micro==c.micro&&a.backing==c.backing;}
void publish_neighbor_arc(ComplexBuilder& b,const NeighborArcRef& arc,std::vector<NeighborConsumerAddress> consumers){
    auto& e=*b.planned_execution;const auto& source=arc.get();
    const auto& plan=b.out.input->planned->plan;
    const auto& coverage=b.out.coverage.at(source.atom.id().value);
    require(BoundaryAccess::owned(coverage.atom)==BoundaryAccess::owned(source.atom),
        "HANDOFF_NEIGHBOR_PUBLICATION","published coverage has another actual source owner");
    e.reserve(RefinementCapacity::Proofs);charge_record();
    auto published=std::make_shared<NeighborPublicationData>(NeighborPublicationData{arc,std::move(consumers),{},{}});
    e.reserve(RefinementCapacity::Candidates,source.pieces.size());std::vector<bool> seen(source.pieces.size(),false);
    for(const auto& restriction:coverage.open_intervals){
        charge_node();
        // An owning reference may outlive its registry entry. It is evidence
        // of final publication only while it is the actual registered object.
        const auto curve_id=restriction.curve().id().value;
        require(curve_id<b.out.curves.size()&&
            &ComplexAccess::get(restriction.curve())==&ComplexAccess::get(b.out.curves[curve_id])&&
            ComplexAccess::get(restriction.curve()).input==b.out.input,
            "HANDOFF_NEIGHBOR_PUBLICATION","neighbor restriction must name its actual registered curve");
        const auto& chart=restriction.chart();
        require(restriction.chart_index()<restriction.curve().charts().size()&&
            &ComplexAccess::get(chart)==&ComplexAccess::get(restriction.curve().charts()[restriction.chart_index()])&&
            ComplexAccess::get(chart).input==b.out.input,
            "HANDOFF_NEIGHBOR_PUBLICATION","neighbor restriction must name its actual registered chart");
        const auto& query=ComplexAccess::get(chart).query;
        require(query.kind==CurveQueryKind::Algebraic&&query.algebraic,
            "HANDOFF_NEIGHBOR_PUBLICATION","neighbor must have a real published planned chart");
        const auto& path=plan.curves().at(query.algebraic->curve);
        const auto& visit=path.visits().at(query.algebraic->visit);
        const auto& ref=plan.scope().faces().at(visit.face).stars->refinement();
        require(&ref.sources()==&source.geometry.refinement().sources(),
            "HANDOFF_NEIGHBOR_PUBLICATION","actual chart must retain the registered own-face refinement");
        std::optional<std::size_t> backing;
        for(std::size_t k=0;k<chart.backing_pieces().size();++k){
            charge_node();e.reserve(RefinementCapacity::Candidates);
            if(BoundaryAccess::owned(chart.backing_pieces()[k].atom)!=BoundaryAccess::owned(source.atom))continue;
            require(!backing,"HANDOFF_NEIGHBOR_PUBLICATION","source atom has duplicate actual backing in one chart");backing=k;
        }
        require(backing.has_value(),"HANDOFF_NEIGHBOR_PUBLICATION","published chart lost the original neighbor backing");
        const NeighborPieceAddress address{visit.micro,query.algebraic->evidence.at(*backing)};
        std::optional<std::size_t> registered;
        for(std::size_t k=0;k<source.pieces.size();++k){charge_node();e.reserve(RefinementCapacity::Candidates);if(same_piece(address,source.pieces[k]))registered=k;}
        require(registered&&!seen[*registered],"HANDOFF_NEIGHBOR_PUBLICATION","actual chart must cover exactly one registered micro/backing");
        seen[*registered]=true;
        const auto& actual=ref.micros().at(address.micro).backings().at(address.backing);
        require(actual.source_ordinal==source.source&&same_source(actual.fragment.source(),ref.sources().at(source.source))&&
            restriction.parameter_direction()==actual.parameter_direction,
            "HANDOFF_NEIGHBOR_PUBLICATION","published backing must preserve its actual source and native direction");
        for(std::size_t end=0;end<2;++end)
            require(b.order(restriction.original_domain()[end],actual.fragment.original_domain()[end])==0,
                "HANDOFF_NEIGHBOR_PUBLICATION","actual restriction changed the certified native domain");
        e.reserve(RefinementCapacity::Restrictions);
        NeighborPublishedPiece piece{address,*backing,restriction,{}};
        for(auto occurrence:source.occurrences){
            charge_node();std::optional<NeighborPublishedUse> found;
            for(const auto& logical:b.out.planned_relations->uses){
                charge_node();if(logical.plan_curve!=query.algebraic->curve)continue;
                for(auto claim_id:logical.claims){
                    charge_node();e.reserve(RefinementCapacity::Candidates);
                    const auto& claim=path.use_proof().claims.at(claim_id);
                    if(claim.visit!=query.algebraic->visit||claim.source!=source.source||claim.occurrence!=occurrence||claim.backing!=address.backing)continue;
                    require(!found,"HANDOFF_NEIGHBOR_USES","one original occurrence cannot publish duplicate actual logical uses");
                    require(logical.public_use<b.out.uses.size(),
                        "HANDOFF_NEIGHBOR_USES","logical neighbor use must have its actual public registry slot");
                    const auto& use=b.out.uses[logical.public_use];
                    require(use.id.value==logical.public_use&&
                        &BoundaryAccess::get(use.face)==&BoundaryAccess::get(source.atom.face())&&
                        &ComplexAccess::get(use.curve)==&ComplexAccess::get(restriction.curve()),
                        "HANDOFF_NEIGHBOR_USES","actual use must keep its own original face and published curve");
                    bool member=false;
                    for(const auto& used:use.pieces){charge_node();e.reserve(RefinementCapacity::Candidates);
                        member|=(used.id()==restriction.id() && &ComplexAccess::get(used)==&ComplexAccess::get(restriction));}
                    require(member,"HANDOFF_NEIGHBOR_USES","actual complete-curve use lost the source restriction");
                    e.reserve(RefinementCapacity::Uses);charge_record(use.pieces.size());
                    found=NeighborPublishedUse{occurrence,logical.plan_curve,query.algebraic->visit,claim_id,use};
                }
            }
            require(found.has_value(),"HANDOFF_NEIGHBOR_USES","every raw neighbor occurrence needs its actual published use");
            piece.uses.push_back(std::move(*found));
        }
        published->pieces.push_back(std::move(piece));
    }
    for(bool value:seen){charge_node();require(value,"HANDOFF_NEIGHBOR_PUBLICATION","registered whole neighbor coverage lost a final chart/backing");}
    // Only ends actually consumed as boundary stops must become formal ends.
    // Other source endpoints may remain certified interior chart seams.
    for(std::size_t end=0;end<2;++end){
        bool required=false;
        for(const auto& consumer:published->consumers){charge_node();required|=consumer.end==end;}
        if(!required)continue;
        std::optional<NeighborPublishedEnd> found;
        const auto expected=coordinates(source.ends[end].geometry.point());
        for(const auto& piece:published->pieces){
            for(std::size_t chart_end=0;chart_end<2;++chart_end){
                charge_node();if(!same_point(b,expected,planned_coordinates(piece.restriction.endpoint_geometry()[chart_end])))continue;
                const auto& curve=piece.restriction.curve();
                require(curve.end_occurrences().has_value(),"HANDOFF_NEIGHBOR_PUBLICATION","a registered physical stop cannot disappear inside a Closed curve");
                for(std::size_t curve_end=0;curve_end<2;++curve_end){
                    const auto& actual=curve.end_occurrences()->at(curve_end);
                    if(actual.chart!=piece.restriction.chart_index()||std::size_t(actual.end==ChartEnd::Upper)!=chart_end)continue;
                    require(!found,"HANDOFF_NEIGHBOR_PUBLICATION","one source stop has duplicate formal endpoint occurrences");
                    require(actual.vertex.id().value<b.out.vertices.size()&&
                        &ComplexAccess::get(actual.vertex)==&ComplexAccess::get(b.out.vertices[actual.vertex.id().value])&&
                        ComplexAccess::get(actual.vertex).input==b.out.input,
                        "HANDOFF_NEIGHBOR_PUBLICATION","consumed neighbor end must retain its actual registered vertex");
                    e.reserve(RefinementCapacity::PointUses);
                    found=NeighborPublishedEnd{end,curve_end,actual.end,piece.restriction,actual.vertex,equal_point(b,expected,actual.vertex.coordinates())};
                }
            }
        }
        require(found.has_value(),"HANDOFF_NEIGHBOR_PUBLICATION","consumed neighbor stop lacks its actual final curve endpoint");
        published->ends.push_back(std::move(*found));
    }
    b.out.planned_relations->neighbor_publications.push_back(std::move(published));
}
}
void validate_neighbor_publication_with_work(ComplexBuilder& b)try{
    if(!b.out.input->planned)return;
    auto& e=*b.planned_execution;e.check();
    const auto& plan=b.out.input->planned->plan;
    struct Pending {NeighborArcRef arc;std::vector<NeighborConsumerAddress> consumers;};
    std::vector<Pending> pending;
    for(const auto& face:plan.scope().faces()){
        charge_node();if(!face.stars)continue;
        for(const auto& point:face.stars->points()){
            charge_node();if(!point.handoff)continue;
            for(const auto& branch:point.handoff->get().branches){
                charge_node();if(!branch.neighbor)continue;
                const auto& binding=*branch.neighbor;
                std::optional<std::size_t> found;
                for(std::size_t i=0;i<pending.size();++i){charge_node();e.reserve(RefinementCapacity::Candidates);if(&pending[i].arc.get()==&binding.arc.get())found=i;}
                if(!found){e.reserve(RefinementCapacity::Candidates);found=pending.size();pending.push_back({binding.arc,{}});}
                e.reserve(RefinementCapacity::PointUses);
                pending[*found].consumers.push_back({face.key,point.point_index,binding.end});
            }
        }
    }
    for(auto& item:pending){charge_node();publish_neighbor_arc(b,item.arc,std::move(item.consumers));}
}catch(const Failure& error){
    const auto& first=b.planned_execution->retain_failure(error.diagnostic);
    fail(first.code,first.message,first.location);
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
