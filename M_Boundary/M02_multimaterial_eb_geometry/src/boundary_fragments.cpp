// SPDX-License-Identifier: GPL-3.0-only
#include "boundary_atlas_detail.hpp"
#include <algorithm>
namespace algoplasma::geometry::implicit::detail {
RefinementExecution::RefinementExecution(AnalysisWork& w,RefinementLimits l):work_(w),limits_(l){}
const Diagnostic& RefinementExecution::retain_failure(const Diagnostic& diagnostic)const{
    if(!failure_)failure_=diagnostic;
    return *failure_;
}
void RefinementExecution::check()const{
    try{
        if(failure_)fail(failure_->code,failure_->message,failure_->location);
        if(work_.failure)fail(work_.failure->code,work_.failure->message,work_.failure->location);
        if(work_.shared)(void)remaining_resource(work_,AnalysisResource::Nodes);
    }catch(const Failure& e){const auto& first=retain_failure(e.diagnostic);fail(first.code,first.message,first.location);}
}
void RefinementExecution::reserve(RefinementCapacity kind,std::size_t n){
    try{check();std::size_t* used=nullptr;std::size_t limit=0;const char* code="REFINEMENT_CAPACITY";
    switch(kind){
#define CAP(K,F,C) case RefinementCapacity::K:used=&used_.F;limit=limits_.F;code=C;break
    CAP(Candidates,candidates,"REFINEMENT_CANDIDATE_BUDGET");CAP(Charts,charts,"REFINEMENT_CHART_BUDGET");
    CAP(Restrictions,restrictions,"REFINEMENT_RESTRICTION_BUDGET");CAP(Uses,uses,"REFINEMENT_USE_BUDGET");
    CAP(PointUses,point_uses,"REFINEMENT_POINT_USE_BUDGET");CAP(Proofs,proofs,"REFINEMENT_PROOF_BUDGET");
#undef CAP
    }
    if(!used||*used>limit||n>limit-*used){failure_=Diagnostic{code,"cumulative private refinement capacity exhausted","face refinement"};check();}
    charge_record(n);*used+=n;
    }catch(const Failure& e){const auto& first=retain_failure(e.diagnostic);fail(first.code,first.message,first.location);}
}
#define GET(C,R,M) R C::M()const noexcept{return data_->M;}
GET(RefinementInventoryRef,const std::vector<BoundaryPreparation>&,inputs)
GET(RefinementInventoryRef,const GridFaceKey&,face)
GET(RefinementInventoryRef,const std::vector<RefinementInventoryEntry>&,entries)
GET(RefinementInventoryRef,const std::vector<RefinementHandoff>&,handoffs)
std::size_t PhysicalFaceAtlasRef::input_ordinal()const noexcept{return data_->input;}
GET(PhysicalFaceAtlasRef,const FaceAnalysis&,analysis)
GET(PhysicalFaceAtlasRef,const AlgebraicPartition&,partition)
GET(PhysicalFaceAtlasRef,const FaceChart&,chart)
const GridFaceKey& PhysicalFaceAtlasRef::key()const noexcept{return data_->analysis.key();}
GET(PhysicalFaceAtlasRef,const std::shared_ptr<const JointSourceContext>&,context)
GET(RefinementSourceArcRef,RefinementSourceKind,kind)
std::size_t RefinementSourceArcRef::input_ordinal()const noexcept{return data_->input;}
const BoundaryAtomRef* RefinementSourceArcRef::atom()const noexcept{return data_->atom?&*data_->atom:nullptr;}
const OriginalBoundaryRef* RefinementSourceArcRef::original_boundary()const noexcept{return data_->original?&*data_->original:nullptr;}
GET(RefinementSourceArcRef,const AlgebraicPartition&,partition)
GET(RefinementSourceArcRef,std::size_t,stratum)
GET(RefinementSourceArcRef,const FaceChart&,chart)
const JointArcSupport& RefinementSourceArcRef::support()const noexcept{return *data_->support;}
int RefinementSourceArcRef::parameter_axis()const noexcept{return data_->axis;}
int RefinementSourceArcRef::embedding_direction()const noexcept{return data_->embedding;}
GET(RefinementSourceArcRef,const std::vector<RefinementUseOccurrence>&,occurrences)
GET(RefinementSourceArcRef,const std::shared_ptr<const JointSourceContext>&,context)
GET(QualifiedArcFragmentRef,const RefinementSourceArcRef&,source)
GET(QualifiedArcFragmentRef,const FaceChart&,chart)
const JointArcSupport& QualifiedArcFragmentRef::support()const noexcept{return *data_->support;}
const std::array<JointPointRef,2>& QualifiedArcFragmentRef::endpoints()const noexcept{return data_->endpoints;}
const std::array<BoundaryCoordinate,2>& QualifiedArcFragmentRef::original_domain()const noexcept{return data_->original_domain;}
const std::array<BoundaryCoordinate,2>& QualifiedArcFragmentRef::chart_domain()const noexcept{return data_->chart_domain;}
int QualifiedArcFragmentRef::parameter_direction()const noexcept{return data_->direction;}
FragmentProofKind QualifiedArcFragmentRef::proof_kind()const noexcept{return data_->kind;}
const QualifiedArcFragmentRef* QualifiedArcFragmentRef::parent()const noexcept{return data_->parent?&*data_->parent:nullptr;}
const JointArcTransport* QualifiedArcFragmentRef::transport()const noexcept{return data_->transport.get();}
GET(GeometricMicroRef,const QualifiedArcFragmentRef&,atlas_fragment)
GET(GeometricMicroRef,const std::vector<RefinementBacking>&,backings)
GET(GeometricMicroRef,bool,active)
GET(FaceRefinementRef,const RefinementInventoryRef&,inventory)
GET(FaceRefinementRef,const PhysicalFaceAtlasRef&,atlas)
GET(FaceRefinementRef,const std::vector<RefinementSourceArcRef>&,sources)
GET(FaceRefinementRef,const std::vector<RefinementPointRecord>&,points)
GET(FaceRefinementRef,const std::vector<GeometricMicroRef>&,micros)
GET(FaceRefinementRef,const std::vector<RefinementSourceCoverage>&,coverage)
#undef GET
JointGeometryView atlas_leaf_geometry(const AtlasEventLeaf& p){
    const auto& partition=p.atlas.partition();
    if(partition.completeness()!=LineCompleteness::Complete||p.stratum>=partition.strata().size()||partition.strata()[p.stratum].dimension!=0||!partition.supports().at(p.stratum).point)
        fail("REFINEMENT_ATLAS_POINT","leaf is not an actual complete atlas event","face refinement");
    return {&*partition.supports()[p.stratum].point,&p.atlas.chart(),p.atlas.context()};
}
JointGeometryView fragment_leaf_geometry(const FragmentPointLeaf& p){
    auto context=std::visit([](const auto& s){if constexpr(std::is_same_v<std::decay_t<decltype(s)>,RefinementSourceArcRef>)return s.context();else return s.source().context();},p.origin);
    return {&p.point,&p.chart,std::move(context)};
}
std::string atlas_leaf_description(const AtlasEventLeaf& p){return "atlas-event:"+std::to_string(p.stratum);}
std::string fragment_leaf_description(const FragmentPointLeaf& p){return std::visit([](const auto& s){if constexpr(std::is_same_v<std::decay_t<decltype(s)>,RefinementSourceArcRef>)return "source-point:"+std::to_string(s.stratum());else return "fragment-point:"+std::to_string(s.source().stratum());},p.origin);}
void AtlasBuilder::proof(){execution_.reserve(RefinementCapacity::Proofs);}
void AtlasBuilder::candidate(){execution_.reserve(RefinementCapacity::Candidates);}
void AtlasBuilder::copy_point(const AlgebraicPointSupport& p){execution_.check();charge_record(3+p.carrier.terms.size()+p.x.polynomial.size());}
void AtlasBuilder::copy_arc(const JointArcSupport& p){execution_.check();charge_record(1+p.carrier.terms.size());for(const auto& e:p.endpoints)copy_point(e);}
JointLimits AtlasBuilder::limits(const RefinementSourceArcRef& s)const{return intersect_limits(active_,s.context()->limits);}
[[noreturn]] void AtlasBuilder::need(const char* code,FaceRefinementState state,std::optional<std::size_t> id){throw RefinementNeed{state,code,id};}
JointPointRef AtlasBuilder::atlas_point(const PhysicalFaceAtlasRef& atlas,std::size_t stratum){
    proof();execution_.reserve(RefinementCapacity::PointUses,2);charge_record();
    auto leaf=std::shared_ptr<const AtlasEventLeaf>(new AtlasEventLeaf(atlas,stratum));
    auto point=BoundaryAccess::joint(std::make_shared<const JointPointData>(JointPointData{atlas.context(),std::move(leaf)}));
    (void)joint_geometry(point);return point;
}
JointPointRef AtlasBuilder::associated_point(std::variant<RefinementSourceArcRef,QualifiedArcFragmentRef> origin,const AlgebraicPointSupport& point,const FaceChart& chart){
    auto source=std::visit([](const auto& p)->RefinementSourceArcRef{if constexpr(std::is_same_v<std::decay_t<decltype(p)>,RefinementSourceArcRef>)return p;else return p.source();},origin);
    const auto* arc=std::visit([](const auto& p)->const JointArcSupport*{return &p.support();},origin);
    candidate();
    AlgebraicJointWorkspace kernel(execution_.work(),limits(source));
    if(execution_.invoke([&]{return kernel.classify_point(*arc,point);})==JointContainment::Outside)
        fail("REFINEMENT_POINT_ASSOCIATION","new point is outside its actual prior source/fragment closure","face refinement");
    proof();copy_point(point);execution_.reserve(RefinementCapacity::PointUses,2);charge_record();
    auto leaf=std::shared_ptr<const FragmentPointLeaf>(new FragmentPointLeaf(std::move(origin),point,chart));
    return BoundaryAccess::joint(std::make_shared<const JointPointData>(JointPointData{source.context(),std::move(leaf)}));
}
AlgebraicPointSupport point_in_chart_with_work(const JointPointRef& point,const FaceChart& target,const JointLimits& operation,RefinementExecution& execution){
    execution.check();auto view=joint_geometry(point);
    if(view.chart->normal_axis!=target.normal_axis||!same_coordinate(view.chart->fixed,target.fixed))fail("REFINEMENT_POINT_PLANE","point has a different actual physical plane","face refinement");
    AlgebraicJointWorkspace kernel(execution.work(),intersect_limits(operation,view.context->limits));
    if(view.chart->axes==target.axes)return execution.invoke([&]{return kernel.restore_point(*view.point);});
    if(view.chart->axes[0]!=target.axes[1]||view.chart->axes[1]!=target.axes[0])fail("REFINEMENT_POINT_CHART","incompatible physical point axes","face refinement");
    auto transport=execution.invoke([&]{return kernel.swap_point(*view.point);});return std::move(transport.swapped);
}
AlgebraicPointSupport AtlasBuilder::encoding(const JointPointRef& point,const FaceChart& target){
    return point_in_chart_with_work(point,target,active_,execution_);
}
std::size_t AtlasBuilder::point_class(const JointPointRef& point,const FaceChart& chart,std::optional<std::size_t> event){
    auto p=encoding(point,chart);AlgebraicJointWorkspace kernel(execution_.work(),active_);
    for(std::size_t i=0;i<points_.size();++i){candidate();auto q=encoding(points_[i].point,chart);if(execution_.invoke([&]{return kernel.compare_points(p,q);})==0){
        proof();if(event){if(points_[i].atlas_event&&points_[i].atlas_event!=event)fail("REFINEMENT_EVENT_ID","distinct atlas events have the same exact point","face refinement");points_[i].atlas_event=event;}return i;}}
    execution_.reserve(RefinementCapacity::PointUses);points_.push_back({point,event,{}});return points_.size()-1;
}
void AtlasBuilder::point_origin(std::size_t p,std::size_t row){auto& origins=points_.at(p).inventory;if(std::find(origins.begin(),origins.end(),row)!=origins.end())return;execution_.reserve(RefinementCapacity::PointUses);origins.push_back(row);}
QualifiedArcFragmentRef AtlasBuilder::fragment(const RefinementSourceArcRef& source,const FaceChart& chart,std::shared_ptr<const JointArcSupport> support,std::array<JointPointRef,2> endpoints,int direction,FragmentProofKind kind,std::optional<QualifiedArcFragmentRef> parent,std::shared_ptr<const JointArcTransport> transport){
    if(direction!=1&&direction!=-1)fail("REFINEMENT_DIRECTION","fragment direction must be certified +/-1","face refinement");
    execution_.reserve(RefinementCapacity::Charts);execution_.reserve(RefinementCapacity::PointUses,2);charge_record(8);
    const int current=chart.axes[support->vertical?1:0];
    std::array<BoundaryCoordinate,2> native,canonical;
    for(int i=0;i<2;++i){canonical[i]=BoundaryAccess::coordinate(JointCoordinateView{endpoints[i],current});native[i]=BoundaryAccess::coordinate(JointCoordinateView{endpoints[direction>0?i:1-i],source.parameter_axis()});}
    return RefinementAccess::fragment(std::make_shared<const QualifiedArcFragmentData>(QualifiedArcFragmentData{source,chart,std::move(support),std::move(endpoints),std::move(native),std::move(canonical),direction,kind,std::move(parent),std::move(transport)}));
}
QualifiedArcFragmentRef AtlasBuilder::whole(const RefinementSourceArcRef& source){
    const auto& data=RefinementAccess::get(source);
    auto endpoint=[&](int i){if(source.kind()==RefinementSourceKind::AtlasStratum){const auto& a=*source.partition().supports().at(source.stratum()).arc;return atlas_point(*data.atlas,a.endpoints[i]);}return associated_point(source,source.support().endpoints[i],source.chart());};
    std::array<JointPointRef,2> ends{endpoint(0),endpoint(1)};
    return fragment(source,source.chart(),data.support,std::move(ends),1,FragmentProofKind::WholeSource);
}
std::vector<QualifiedArcFragmentRef> AtlasBuilder::split(const QualifiedArcFragmentRef& parent,const JointPointRef& point){
    candidate();auto p=encoding(point,parent.chart());AlgebraicJointWorkspace kernel(execution_.work(),limits(parent.source()));
    auto result=execution_.invoke([&]{return kernel.split(parent.support(),p);});
    if(result.kind!=JointSplitKind::Interior){candidate();charge_record();return {parent};}
    if(result.pieces.size()!=2)fail("REFINEMENT_SPLIT","interior split must return two exact children","face refinement");
    execution_.reserve(RefinementCapacity::Candidates,2);proof();charge_record(4);std::vector<QualifiedArcFragmentRef> children;
    for(int i=0;i<2;++i){auto support=std::make_shared<const JointArcSupport>(std::move(result.pieces[i]));std::array<JointPointRef,2> ends=i==0?std::array<JointPointRef,2>{parent.endpoints()[0],point}:std::array<JointPointRef,2>{point,parent.endpoints()[1]};
        children.push_back(fragment(parent.source(),parent.chart(),std::move(support),std::move(ends),parent.parameter_direction(),FragmentProofKind::Split,parent));}
    return children;
}
std::vector<QualifiedArcFragmentRef> AtlasBuilder::canonical(const QualifiedArcFragmentRef& input,const FaceChart& chart){
    if(input.chart().axes==chart.axes){candidate();charge_record();return {input};}
    candidate();AlgebraicJointWorkspace kernel(execution_.work(),limits(input.source()));auto result=execution_.invoke([&]{return kernel.swap_arc(input.support());});
    if(auto transport=std::get_if<JointArcTransport>(&result)){
        candidate();proof();charge_record(3);auto owned=std::make_shared<const JointArcTransport>(std::move(*transport));
        std::shared_ptr<const JointArcSupport> support(owned,&owned->swapped);auto ends=input.endpoints();if(owned->direction<0)std::swap(ends[0],ends[1]);
        return {fragment(input.source(),chart,std::move(support),std::move(ends),input.parameter_direction()*owned->direction,FragmentProofKind::Transport,input,std::move(owned))};
    }
    std::vector<QualifiedArcFragmentRef> pieces;candidate();charge_record();pieces.push_back(input);
    for(const auto& event:std::get<JointNeedsSubdivision>(result).events){
        if(event.evidence!=JointCriticalEvidence::OriginalArcInterior||!event.original_point)need("REFINEMENT_CARRIER_ONLY_SUBDIVISION",FaceRefinementState::NeedsSubdivision);
        auto point=associated_point(input,*event.original_point,input.chart());std::vector<QualifiedArcFragmentRef> next;
        for(const auto& piece:pieces){auto children=split(piece,point);execution_.reserve(RefinementCapacity::Candidates,children.size());charge_record(children.size());for(auto& child:children)next.push_back(std::move(child));}pieces=std::move(next);
    }
    if(pieces.size()==1)need("REFINEMENT_UNRESOLVED_TRANSPORT",FaceRefinementState::NeedsSubdivision);
    std::vector<QualifiedArcFragmentRef> output;
    for(const auto& piece:pieces){auto converted=canonical(piece,chart);execution_.reserve(RefinementCapacity::Candidates,converted.size());charge_record(converted.size());for(auto& p:converted)output.push_back(std::move(p));}return output;
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
