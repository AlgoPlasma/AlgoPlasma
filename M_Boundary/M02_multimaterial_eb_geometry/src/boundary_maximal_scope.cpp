// SPDX-License-Identifier: GPL-3.0-only
#include "boundary_maximal_detail.hpp"
#include "boundary_handoff_detail.hpp"
#include <algorithm>
#include <map>
#include <limits>
#include <tuple>
namespace algoplasma::geometry::implicit::detail {
namespace {
struct FaceLess {bool operator()(const GridFaceKey&a,const GridFaceKey&b)const{charge_node();return a<b;}};
using OriginalKey=std::tuple<std::size_t,int,std::size_t,std::optional<std::size_t>,std::optional<std::size_t>,std::optional<std::size_t>>;
struct KeyLess {bool operator()(const OriginalKey&a,const OriginalKey&b)const{charge_node();return a<b;}};
OriginalKey key(const PlanOriginalAddress&a){return {a.input,int(a.kind),a.entity,a.ancestor,a.walk,a.use};}
PlanOriginalAddress address(const RefinementInventoryEntry& row){
    switch(row.kind){
    case RefinementInventoryKind::Face:return {row.input,PlanOriginalKind::Face,*row.face,{},{},{}};
    case RefinementInventoryKind::Atom:return {row.input,PlanOriginalKind::Atom,*row.atom,{},{},{}};
    case RefinementInventoryKind::Point:return {row.input,PlanOriginalKind::Point,*row.point,{},{},{}};
    case RefinementInventoryKind::EdgeEvent:return {row.input,PlanOriginalKind::EdgeEvent,*row.edge_event,{},{},{}};
    case RefinementInventoryKind::WalkUse:return {row.input,PlanOriginalKind::WalkUse,*row.original,row.ancestor,row.walk,row.use};
    case RefinementInventoryKind::IsolatedUse:return {row.input,PlanOriginalKind::IsolatedUse,*row.original,row.ancestor,{},row.use};
    }fail("MAXIMAL_ORIGINAL_KIND","invalid original inventory kind","maximal scope");
}
void same_chart(const FaceChart&a,const FaceChart&b){
    if(a.normal_axis<0||a.normal_axis>2||a.normal_axis!=b.normal_axis||a.axes!=b.axes||!same_coordinate(a.fixed,b.fixed))fail("MAXIMAL_FACE_CHART","actual face charts differ","maximal scope");
    int n=0;for(int axis=0;axis<3;++axis){charge_node();if(axis!=a.normal_axis&&a.axes[n++]!=axis)fail("MAXIMAL_FACE_CHART","requires ascending physical free axes","maximal scope");}
    for(int j=0;j<2;++j){charge_node();if(!same_coordinate(a.lower[j],b.lower[j])||!same_coordinate(a.upper[j],b.upper[j]))fail("MAXIMAL_FACE_CHART","complete physical rectangles differ","maximal scope");}
}
}
MaximalBuilder::MaximalBuilder(const std::vector<BoundaryPreparation>& inputs,const std::vector<FaceStarsRef>& supplied,JointLimits limits,RefinementExecution&e,HandoffBuildContext* handoff)
    :inputs_(inputs),supplied_(supplied),operation_(limits),e_(e),handoff_(handoff){}
void MaximalBuilder::need(MaximalPlanState state,const char* code,std::optional<std::size_t> face,std::optional<std::size_t> point){throw MaximalNeed{state,code,face,point};}
MaximalScopeRef MaximalBuilder::scope(){
    e_.check();if(inputs_.empty())fail("MAXIMAL_INPUT","requires actual expected preparations","maximal scope");
    if(inputs_.size()==std::numeric_limits<std::size_t>::max())fail("MAXIMAL_SCOPE_BUDGET","input size overflows","maximal scope");
    charge_record(1+inputs_.size());auto data=std::make_shared<MaximalScopeData>(MaximalScopeData{inputs_,{}, {}});
    std::map<GridFaceKey,std::size_t,FaceLess> keys;
    const auto& first=inputs_.front();const auto& grid=first.assembly().descriptor();
    for(std::size_t i=0;i<inputs_.size();++i){charge_node();const auto& input=inputs_[i];
        if(input.definition_key()!=first.definition_key()||input.request().faces.geometry_version!=first.request().faces.geometry_version)fail("MAXIMAL_SOURCE","expected preparations have different definitions or geometry versions","maximal scope");
        auto compatible=compatible_grid_descriptors(grid,input.assembly().descriptor());if(!compatible){const auto&d=compatible.diagnostics.front();fail(d.code,d.message,d.location);}
        if(!*compatible.value)fail("MAXIMAL_GRID","expected complete grid descriptors differ","maximal scope");
        if(input.assembly().faces().size()!=first.assembly().faces().size())fail("MAXIMAL_FACE_DOMAIN","expected canonical face counts differ","maximal scope");
        e_.reserve(RefinementCapacity::Candidates,input.assembly().faces().size());std::vector<bool> seen(first.assembly().faces().size(),false);
        for(const auto& face:input.assembly().faces()){charge_node();same_chart(face.chart,face.analysis.chart());
            if(!(face.key==face.analysis.key()))fail("MAXIMAL_FACE_DOMAIN","canonical face and analysis keys differ","maximal scope");
            if(i==0){charge_node();e_.reserve(RefinementCapacity::Candidates);if(!keys.emplace(face.key,keys.size()).second)fail("MAXIMAL_FACE_DUPLICATE","duplicate face in expected assembly","maximal scope");}
            auto found=keys.find(face.key);if(found==keys.end()||seen[found->second])fail("MAXIMAL_FACE_DOMAIN","missing, foreign or duplicated expected face","maximal scope");seen[found->second]=true;
            same_chart(face.chart,first.assembly().faces()[found->second].chart);
        }
    }
    e_.reserve(RefinementCapacity::Candidates,keys.size());std::vector<std::optional<std::size_t>> supplied(keys.size());
    for(std::size_t s=0;s<supplied_.size();++s){charge_node();const auto& ref=supplied_[s].refinement();const auto& in=ref.inventory();auto found=keys.find(in.face());
        if(found==keys.end())fail("MAXIMAL_FACE_FOREIGN","supplied star belongs to a face outside the expected complete domain","maximal scope");
        if(supplied[found->second])fail("MAXIMAL_FACE_DUPLICATE","more than one supplied star for one physical face","maximal scope");
        if(!(in.face()==ref.atlas().key()))fail("MAXIMAL_FACE_OWNER","refinement inventory and atlas carriers differ","maximal scope");
        if(in.inputs().size()!=inputs_.size())fail("MAXIMAL_INPUT_OCCURRENCES","supplied star has a different input occurrence count","maximal scope");
        for(std::size_t i=0;i<inputs_.size();++i){charge_node();if(BoundaryAccess::input(in.inputs()[i]).get()!=BoundaryAccess::input(inputs_[i]).get()||&in.inputs()[i].atoms()!=&inputs_[i].atoms())fail("MAXIMAL_INPUT_OCCURRENCES","supplied input occurrences have different actual owners or order","maximal scope");}
        same_chart(ref.atlas().chart(),first.assembly().faces()[found->second].chart);supplied[found->second]=s;
    }
    for(std::size_t f=0;f<first.assembly().faces().size();++f){charge_node();const auto& face=first.assembly().faces()[f];charge_node();e_.reserve(RefinementCapacity::Candidates);
        if(supplied[f]){const auto& star=supplied_[*supplied[f]];charge_record();data->faces.push_back({face.key,star.refinement().inventory(),star,MaximalFaceState::Analyzed,{}});continue;}
        e_.check();auto operation=refine_face_boundaries_with_work(inputs_,face.key,operation_,e_,handoff_);
        if(!operation){const auto&d=operation.diagnostics.front();fail(d.code,d.message,d.location);}
        auto& outcome=*operation.value;if(!outcome.inventory)fail("MAXIMAL_SCOPE_INVENTORY","P2a omitted its original scope inventory","maximal scope");
        bool required=false,unsupported=false;
        for(const auto& row:outcome.inventory->entries()){charge_node();required|=row.disposition==RefinementDisposition::RequiredArc||row.disposition==RefinementDisposition::RequiredPoint||row.disposition==RefinementDisposition::InteriorBacking;unsupported|=row.disposition==RefinementDisposition::UnsupportedRequired;}
        auto state=!required&&!unsupported?MaximalFaceState::NoTargetInterior:unsupported?MaximalFaceState::UnsupportedInterior:outcome.refinement?MaximalFaceState::MissingStars:MaximalFaceState::NeedJointAtlas;
        charge_record();data->faces.push_back({face.key,*outcome.inventory,{},state,std::move(outcome.issues)});
    }
    // Keep one global original occurrence and all of its face-incidence rows.
    // Canonical edge analyses are independent obligations, including an edge
    // with no imported root or trim event.
    std::map<OriginalKey,std::size_t,KeyLess> legacy;
    auto append=[&](PlanOriginalAddress original,const BoundaryCarrier& carrier,std::optional<PlanScopeRow> row){
        auto found=legacy.find(key(original));if(found==legacy.end()){e_.reserve(RefinementCapacity::Uses);charge_node();e_.reserve(RefinementCapacity::Candidates);const auto id=data->legacy.size();legacy.emplace(key(original),id);data->legacy.push_back({original,carrier,{},inputs_.at(original.input)});found=legacy.find(key(original));}
        if(row){e_.reserve(RefinementCapacity::PointUses);data->legacy[found->second].occurrences.push_back(*row);}
    };
    for(std::size_t i=0;i<inputs_.size();++i)for(std::size_t edge=0;edge<inputs_[i].edges().size();++edge){charge_node();append({i,PlanOriginalKind::Edge,edge,{},{},{}},inputs_[i].edges()[edge].key,{});}
    for(std::size_t f=0;f<data->faces.size();++f){const auto& inv=data->faces[f].inventory;
        for(const auto& h:inv.handoffs()){charge_node();if(h.inventory>=inv.entries().size())fail("MAXIMAL_HANDOFF","handoff has invalid original inventory ordinal","maximal scope");const auto& row=inv.entries()[h.inventory];if(row.disposition!=RefinementDisposition::OwnedHandoff)fail("MAXIMAL_HANDOFF","handoff lacks its actual scope proof","maximal scope");append(address(row),h.carrier,PlanScopeRow{f,h.inventory});}
    }
    charge_record();return MaximalScopeRef(std::move(data));
}
MaximalPlanOutcome MaximalBuilder::run(){
    MaximalPlanOutcome out;scope_=scope();out.scope=scope_;
    for(std::size_t f=0;f<scope_->faces().size();++f){charge_node();const auto state=scope_->faces()[f].state;if(state==MaximalFaceState::Analyzed||state==MaximalFaceState::NoTargetInterior)continue;
        auto status=state==MaximalFaceState::MissingStars?MaximalPlanState::MissingFaceCoverage:state==MaximalFaceState::NeedJointAtlas?MaximalPlanState::NeedJointAtlas:MaximalPlanState::UnsupportedInterior;
        charge_record();out.issues.push_back({status,state==MaximalFaceState::MissingStars?"MAXIMAL_MISSING_FACE":state==MaximalFaceState::NeedJointAtlas?"MAXIMAL_NEED_JOINT_ATLAS":"MAXIMAL_UNSUPPORTED_INTERIOR",f,{}});
    }
    e_.reserve(RefinementCapacity::Candidates,scope_->faces().size());face_work_.resize(scope_->faces().size());
    for(std::size_t f=0;f<scope_->faces().size();++f)if(scope_->faces()[f].stars){
        try{validate_face(f);}catch(const MaximalNeed& n){charge_record();out.issues.push_back({n.state,n.code,n.face,n.point});}
    }
    if(!out.issues.empty()){out.state=out.issues.front().state;for(const auto& issue:out.issues){charge_node();if(issue.state==MaximalPlanState::NeedBoundaryResolution)out.state=issue.state;}return out;}
    try{
        for(std::size_t f=0;f<scope_->faces().size();++f)if(scope_->faces()[f].stars)build_paths(f);
        sort_paths();std::vector<MaximalCurvePlanRef> curves;
        for(auto& path:paths_){charge_node();auto proof=prove_uses(*path);charge_record(2);curves.push_back(MaximalCurvePlanRef(std::make_shared<const MaximalCurveData>(MaximalCurveData{path,std::move(proof)})));}
        auto original=prove_original(curves);e_.check();charge_record(2);out.plan=MaximalPlanRef(std::make_shared<const MaximalPlanData>(MaximalPlanData{*scope_,std::move(curves),std::move(zero_),std::move(original)}));out.state=MaximalPlanState::CompleteRelativeInterior;
    }catch(const MaximalNeed& n){out.state=n.state;charge_record();out.issues.push_back({n.state,n.code,n.face,n.point});}
    return out;
}
JointOperation<MaximalPlanOutcome> plan_maximal_curves_with_work(const std::vector<BoundaryPreparation>& inputs,const std::vector<FaceStarsRef>& stars,const JointLimits& limits,RefinementExecution& e,HandoffBuildContext* handoff){
    return star_operation_checked<MaximalPlanOutcome>(e,[&]{MaximalBuilder builder(inputs,stars,limits,e,handoff);return builder.run();},[&]{if(handoff)handoff->require_execution(e,inputs);});
}
#define GET(C,R,M,F) R C::M()const noexcept{return data_->F;}
GET(MaximalScopeRef,const std::vector<BoundaryPreparation>&,expected_inputs,inputs)
GET(MaximalScopeRef,const std::vector<PlanFaceScope>&,faces,faces)
GET(MaximalScopeRef,const std::vector<PlanLegacyTransfer>&,legacy,legacy)
GET(MaximalPlanRef,const MaximalScopeRef&,scope,scope)
GET(MaximalPlanRef,const std::vector<MaximalCurvePlanRef>&,curves,curves)
GET(MaximalPlanRef,const std::vector<PlanPointAddress>&,zero_dimensional,zero)
GET(MaximalPlanRef,const std::vector<PlanOriginalCoverage>&,original_coverage,coverage)
#undef GET
const MaximalScopeRef& MaximalCurvePlanRef::scope()const noexcept{return data_->path->scope;}
MaximalCurveTopology MaximalCurvePlanRef::topology()const noexcept{return data_->path->topology;}
const JointPointRef& MaximalCurvePlanRef::anchor()const noexcept{return data_->path->anchor;}
const PlanEndAddress& MaximalCurvePlanRef::start_germ()const noexcept{return data_->path->start;}
const std::vector<PlanVisit>& MaximalCurvePlanRef::visits()const noexcept{return data_->path->visits;}
const std::optional<std::array<PlanStopOccurrence,2>>& MaximalCurvePlanRef::end_occurrences()const noexcept{return data_->path->ends;}
const MaximalUseProof& MaximalCurvePlanRef::use_proof()const noexcept{return data_->proof;}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
