// SPDX-License-Identifier: GPL-3.0-only
#include "boundary_handoff_detail.hpp"
#include <algorithm>
namespace algoplasma::geometry::implicit::detail {
namespace {
int fixed_axis(int active,int axis){
    if(active<0||active>2||axis<0||axis>2||active==axis)fail("HANDOFF_CARRIER_AXIS","invalid physical carrier axis","handoff");
    return axis<active?axis:axis-1;
}
bool face_incident(const BoundaryCarrier& carrier,const GridFaceKey& face){
    return std::visit([&](const auto& key){using T=std::decay_t<decltype(key)>;
        if(key.grid!=face.grid||key.version!=face.version||key.layer.ml!=face.layer.ml||key.layer.mg!=face.layer.mg)return false;
        if constexpr(std::is_same_v<T,GridFaceKey>)return key==face;
        else if constexpr(std::is_same_v<T,GridEdgeKey>){
            if(key.axis==face.axis||key.fixed_index.at(fixed_axis(key.axis,face.axis))!=face.fixed_index)return false;
            for(int a=0;a<3;++a)if(a!=face.axis){const auto j=fixed_axis(face.axis,a);
                if(a==key.axis){if(face.tangent_index.at(j)!=key.interval_index)return false;}
                else{const auto coordinate=key.fixed_index.at(fixed_axis(key.axis,a));if(coordinate!=face.tangent_index.at(j)&&coordinate!=face.tangent_index.at(j)+1)return false;}}
            return true;
        }else{if(key.index[face.axis]!=face.fixed_index)return false;
            for(int a=0;a<3;++a)if(a!=face.axis){const auto j=fixed_axis(face.axis,a);if(key.index[a]!=face.tangent_index.at(j)&&key.index[a]!=face.tangent_index.at(j)+1)return false;}
            return true;
        }
    },carrier);
}
bool edge_incident(const BoundaryCarrier& carrier,const GridEdgeKey& edge){
    if(const auto* key=std::get_if<GridEdgeKey>(&carrier))return edge_address(*key)==edge_address(edge);
    const auto* vertex=std::get_if<GridVertexKey>(&carrier);if(!vertex||vertex->grid!=edge.grid||vertex->version!=edge.version||vertex->layer.ml!=edge.layer.ml||vertex->layer.mg!=edge.layer.mg)return false;
    if(vertex->index[edge.axis]!=edge.interval_index&&vertex->index[edge.axis]!=edge.interval_index+1)return false;
    for(int a=0;a<3;++a)if(a!=edge.axis&&vertex->index[a]!=edge.fixed_index.at(fixed_axis(edge.axis,a)))return false;
    return true;
}
}
HandoffBuildContext::HandoffBuildContext(ComplexBuilder& b,RefinementExecution& e):builder(b),execution(e){
    if(&b.work!=&e.work()||(b.planned_execution&&b.planned_execution!=&e))fail("HANDOFF_WORK","handoff requires the actual common construction work","handoff");
    if(b.handoff)fail("HANDOFF_CONTEXT","a construction already has its actual handoff context","handoff");
    b.planned_execution=&e;b.handoff=this;
}
HandoffBuildContext::~HandoffBuildContext(){if(builder.handoff==this)builder.handoff=nullptr;}
void HandoffBuildContext::require_execution(RefinementExecution& actual,const std::vector<BoundaryPreparation>& inputs)const{
    // The authority's existing first failure wins over a fresh foreign ledger.
    execution.check();
    if(&actual!=&execution||&actual.work()!=&builder.work||builder.handoff!=this||builder.planned_execution!=&execution)
        fail("HANDOFF_EXECUTION","handoff consumers must use the exact original execution object","handoff entry");
    if(!ledger||ledger->inputs().size()!=1)
        fail("HANDOFF_LEDGER","handoff consumption requires the complete original single-input ledger","handoff entry");
    if(inputs.size()!=1)fail("HANDOFF_INPUT_COUNT","handoff consumers accept exactly one original preparation occurrence","handoff entry");
    const auto& owner=builder.preparation();
    if(BoundaryAccess::input(inputs.front())!=BoundaryAccess::input(owner)||&inputs.front().atoms()!=&owner.atoms()||
       BoundaryAccess::input(ledger->inputs().front())!=BoundaryAccess::input(owner)||&ledger->inputs().front().atoms()!=&owner.atoms())
        fail("HANDOFF_INPUT_OWNER","handoff consumers require their exact original preparation owner","handoff entry");
}
void HandoffBuildContext::collect(){
    try{
    execution.check();auto& b=builder;const auto& prep=b.preparation();
    if(b.point_map.size()!=prep.points().size())fail("HANDOFF_POINT_REGISTRY","complete original points must be registered before handoff proof","handoff");
    charge_record(2);auto data=std::make_shared<HandoffLedgerData>();charge_record();data->inputs.push_back(prep);
    auto append=[&](HandoffOriginalAddress address,std::optional<BoundaryCarrier> carrier={}){execution.reserve(RefinementCapacity::Uses);charge_record();data->original.push_back({std::move(address),std::move(carrier)});};
    for(std::size_t i=0;i<prep.faces().size();++i){charge_node();append({0,HandoffOriginalKind::Face,i,{},{},{}});}
    for(std::size_t i=0;i<prep.points().size();++i){charge_node();append({0,HandoffOriginalKind::Point,i,{},{},{}},prep.points()[i].carrier());}
    for(std::size_t i=0;i<prep.atoms().size();++i){charge_node();append({0,HandoffOriginalKind::Atom,i,{},{},{}},prep.atoms()[i].carrier());}
    for(std::size_t i=0;i<prep.edges().size();++i){charge_node();append({0,HandoffOriginalKind::Edge,i,{},{},{}},prep.edges()[i].key);}
    for(std::size_t i=0;i<prep.edge_events().size();++i){charge_node();append({0,HandoffOriginalKind::EdgeEvent,i,{},{},{}},prep.edge_events()[i].edge);}
    for(std::size_t o=0;o<prep.original_boundaries().size();++o)for(std::size_t a=0;a<prep.original_boundaries()[o].ancestors().size();++a){const auto& ancestor=prep.original_boundaries()[o].ancestors()[a];
        for(std::size_t w=0;w<ancestor.walks.size();++w)for(std::size_t u=0;u<ancestor.walks[w].uses.size();++u){charge_node();const auto& use=ancestor.walks[w].uses[u];append({0,HandoffOriginalKind::WalkUse,o,a,w,u},use.atom?std::optional<BoundaryCarrier>(use.atom->carrier()):std::nullopt);}
        for(std::size_t u=0;u<ancestor.isolated_points.size();++u){charge_node();const auto& use=ancestor.isolated_points[u];append({0,HandoffOriginalKind::IsolatedUse,o,a,{},u},use.atom?std::optional<BoundaryCarrier>(use.atom->carrier()):std::nullopt);}}
    // The existing exact point registry is constructed once before planning.
    // Its source class and per-root refinement states are reused in publication.
    for(const auto& point:b.points){execution.reserve(RefinementCapacity::PointUses);charge_record(4);
        HandoffPointClass value{point.carrier,point.coordinates,{},{},{},{},{},std::holds_alternative<GridVertexKey>(point.carrier),false};
        for(const auto& origin:point.origins){execution.reserve(RefinementCapacity::PointUses);value.origins.push_back({0,origin.id().value});}
        for(const auto& equality:point.equalities){charge_equality_copy(equality);value.equalities.push_back(equality);}
        for(const auto& face:prep.assembly().faces()){charge_node();if(face_incident(point.carrier,face.key)){execution.reserve(RefinementCapacity::PointUses);value.incident_faces.push_back(face.key);}}
        for(const auto& edge:prep.edges()){charge_node();if(!edge_incident(point.carrier,edge.key))continue;execution.reserve(RefinementCapacity::PointUses);value.incident_edges.push_back({0,edge.id});
            for(std::size_t ordinal=0;ordinal<edge.analysis.partition().roots().size();++ordinal){b.candidate();const auto root=actual_root(edge.analysis,ordinal);bool source=false;for(const auto& contribution:root.sources()){charge_node();source|=contribution.source==prep.request().faces.source;}
                if(source&&b.order(point.coordinates[edge.key.axis],BoundaryAccess::coordinate(root))==0)value.original_edge_root=true;}}
        data->points.push_back(std::move(value));
    }
    for(const auto& atom:prep.atoms())if(atom.endpoints())for(std::size_t end=0;end<2;++end){charge_node();const auto point=(*atom.endpoints())[end].id().value;if(point>=b.point_map.size()||b.point_map[point]>=data->points.size())fail("HANDOFF_POINT_INDEX","original endpoint is absent from the common exact point registry","handoff");execution.reserve(RefinementCapacity::PointUses);data->points[b.point_map[point]].ends.push_back({0,atom.id().value,end});}
    execution.reserve(RefinementCapacity::Candidates,prep.atoms().size());data->side_by_atom.resize(prep.atoms().size());
    for(const auto& atom:prep.atoms()){
        charge_node();if(atom.dimension()!=1||!std::holds_alternative<GridFaceKey>(atom.carrier()))continue;
        if(atom.lift()!=BoundaryLiftKind::SideRoot&&(!atom.area_boundary()||!atom.area_boundary()->ordinary_curve())&&
           !endpoint_ordinary_candidate(b,atom))continue;
        auto proof=bind_side_arc_with_work(b,atom);execution.reserve(RefinementCapacity::Proofs);data->side_by_atom[atom.id().value]=data->sides.size();data->sides.push_back(std::move(proof));
    }
    ledger=HandoffLedgerRef(std::move(data));
    }catch(const Failure& error){const auto& first=execution.retain_failure(error.diagnostic);fail(first.code,first.message,first.location);}
}
bool HandoffBuildContext::legacy_face_atom(const BoundaryPreparation& prep,const BoundaryAtomRef& atom)const{
    execution.check();charge_node();if(ledger&&ledger->inputs().size()!=1)fail("HANDOFF_INPUT_COUNT","single-preparation handoff indexing requires exactly one actual input","handoff");
    if(!ledger||BoundaryAccess::input(prep)!=BoundaryAccess::input(builder.preparation())||atom.id().value>=prep.atoms().size()||BoundaryAccess::owned(atom)!=BoundaryAccess::owned(prep.atoms()[atom.id().value]))return false;
    return HandoffAccess::get(*ledger).side_by_atom.at(atom.id().value).has_value();
}
std::optional<std::size_t> HandoffBuildContext::point_class(const JointPointRef& point){
    execution.check();if(!ledger)fail("HANDOFF_LEDGER","original inventory must precede boundary proof","handoff");
    charge_record(3);const std::array<BoundaryCoordinate,3> coordinates{BoundaryAccess::coordinate(JointCoordinateView{point,0}),BoundaryAccess::coordinate(JointCoordinateView{point,1}),BoundaryAccess::coordinate(JointCoordinateView{point,2})};
    std::optional<std::size_t> found;
    for(std::size_t i=0;i<ledger->points().size();++i){charge_node();const auto& candidate=ledger->points()[i];if(std::holds_alternative<GridFaceKey>(candidate.carrier))continue;builder.candidate();bool equal=true;for(int axis=0;axis<3;++axis)if(builder.order(candidate.coordinates[axis],coordinates[axis])){equal=false;break;}if(equal){if(found)fail("HANDOFF_POINT_AMBIGUOUS","one boundary point matches different full physical classes","handoff");found=i;}}
    return found;
}
const std::vector<BoundaryPreparation>& HandoffLedgerRef::inputs()const noexcept{return data_->inputs;}
const std::vector<HandoffOriginalRow>& HandoffLedgerRef::original()const noexcept{return data_->original;}
const std::vector<HandoffPointClass>& HandoffLedgerRef::points()const noexcept{return data_->points;}
const std::vector<SideArcBindingRef>& HandoffLedgerRef::sides()const noexcept{return data_->sides;}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
