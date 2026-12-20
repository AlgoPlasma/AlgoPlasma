// SPDX-License-Identifier: GPL-3.0-only
#include "boundary_star_detail.hpp"
#include <algorithm>
#include <numeric>
namespace algoplasma::geometry::implicit::detail {
namespace {
bool selected(const RawFanInput& input,std::size_t id){const auto& ids=input.original?input.original->selected_strata():input.selection->components().at(input.component).strata;return std::binary_search(ids.begin(),ids.end(),id);}
void occurrence_room(RefinementExecution& e){e.reserve(RefinementCapacity::Uses);}
std::shared_ptr<RawFanInput> original_input(const OriginalBoundaryRef& original,RefinementExecution& e){
    if(!original.algebraic_partition()||original.algebraic_partition()->completeness()!=LineCompleteness::Complete)fail("STAR_RAW_OWNER","raw fan requires its complete actual original partition","selected fan");
    e.check();charge_record(2);auto input=std::make_shared<RawFanInput>(RawFanInput{*original.algebraic_partition(),original,std::nullopt,std::nullopt,original.component(),{}});
    for(std::size_t a=0;a<original.ancestors().size();++a){const auto& ancestor=original.ancestors()[a];charge_node();
        for(std::size_t w=0;w<ancestor.walks.size();++w)for(std::size_t u=0;u<ancestor.walks[w].uses.size();++u){charge_node();const auto& use=ancestor.walks[w].uses[u];occurrence_room(e);input->occurrences.push_back({a,w,u,ancestor.source_face,use.source_stratum,use.direction,false,use.role==OriginalUseRole::InteriorBacking});}
        for(std::size_t u=0;u<ancestor.isolated_points.size();++u){charge_node();const auto& use=ancestor.isolated_points[u];occurrence_room(e);input->occurrences.push_back({a,0,u,ancestor.source_face,use.source_point,0,true,use.role==OriginalUseRole::InteriorBacking});}
    }return input;
}
std::shared_ptr<RawFanInput> selected_input(const AlgebraicPartition& partition,const StratifiedSelection& selection,const PlanarAreaSupport& area,RefinementExecution& e){
    e.check();charge_record(2);auto input=std::make_shared<RawFanInput>(RawFanInput{partition,std::nullopt,selection,area,area.component(),{}});
    struct Sink final:OriginalAreaImportSink {
        RawFanInput& input;RefinementExecution& e;std::size_t ancestor_=0,face_=0,walk_=0;
        Sink(RawFanInput& i,RefinementExecution& execution):input(i),e(execution){}
        void ancestor(std::size_t ordinal,std::size_t face)override{ancestor_=ordinal;face_=face;}
        void walk(std::size_t ordinal)override{walk_=ordinal;}
        void use(std::size_t ordinal,std::size_t stratum,int direction,bool boundary)override{occurrence_room(e);input.occurrences.push_back({ancestor_,walk_,ordinal,face_,stratum,direction,false,!boundary});}
        void isolated(std::size_t ordinal,std::size_t point,bool boundary)override{occurrence_room(e);input.occurrences.push_back({ancestor_,0,ordinal,face_,point,0,true,!boundary});}
    }sink(*input,e);
    import_original_area_occurrences(partition,selection,area.component(),area,sink,e.work());return input;
}
RawFanOutcome build_fan(std::shared_ptr<const RawFanInput> input,const AlgebraicPointSupport& point,const JointLimits& operation,RefinementExecution& e){
    e.check();auto limits=intersect_limits(operation,joint_limits(input->partition.request()));AlgebraicJointWorkspace kernel(e.work(),limits);
    auto restored=e.invoke([&]{return kernel.restore_point(point);});const auto& p=input->partition;
    charge_record();auto data=std::make_shared<RawFanData>(RawFanData{input,std::move(restored),{LocalPointKind::AtlasEvent,{},{},{}},false,false,{}, {},{},{},{},0});
    std::optional<std::size_t> vertex;
    for(const auto& cell:p.strata())if(cell.dimension==0){e.reserve(RefinementCapacity::Candidates);if(e.invoke([&]{return kernel.compare_points(data->point,*p.supports().at(cell.id).point);})==0){if(vertex)fail("STAR_RAW_VERTEX","multiple original vertices equal one point","selected fan");vertex=cell.id;}}
    if(vertex){data->location.point_stratum=*vertex;data->interior=p.strata().at(*vertex).request_interior;data->selected_point=selected(*input,*vertex);
        auto event=std::find_if(p.events().begin(),p.events().end(),[&](const auto& ev){charge_node();return ev.point==*vertex;});
        if(event==p.events().end())fail("STAR_RAW_EVENT","actual point stratum lacks its raw event","selected fan");
        data->location.event=static_cast<std::size_t>(event-p.events().begin());data->isolated_face=event->isolated_face;
        for(const auto& branch:event->branches){e.reserve(RefinementCapacity::Candidates);e.reserve(RefinementCapacity::PointUses);data->branches.push_back({branch.arc,branch.direction});}
        for(const auto& sector:event->sectors){e.reserve(RefinementCapacity::Candidates);e.reserve(RefinementCapacity::PointUses);data->sectors.push_back({sector.face,sector.face&&selected(*input,*sector.face),{}});}
        for(std::size_t i=0;i<input->occurrences.size();++i){const auto& occurrence=input->occurrences[i];if(occurrence.isolated&&occurrence.stratum==*vertex){e.reserve(RefinementCapacity::Uses);data->isolated.push_back(i);}}
    }else{
        std::optional<std::size_t> arc;
        for(const auto& cell:p.strata())if(cell.dimension==1){const auto& a=*p.supports().at(cell.id).arc;const auto& lo=*p.supports().at(a.endpoints[0]).point;const auto& hi=*p.supports().at(a.endpoints[1]).point;
            charge_record(1+a.carrier.terms.size());charge_record(6+lo.carrier.terms.size()+lo.x.polynomial.size()+hi.carrier.terms.size()+hi.x.polynomial.size());JointArcSupport support{a.carrier,{lo,hi},a.vertical,a.interior_branch,a.endpoint_branches};
            e.reserve(RefinementCapacity::Candidates);auto where=e.invoke([&]{return kernel.classify_point(support,data->point);});if(where==JointContainment::Interior){if(arc)fail("STAR_RAW_ARC","point belongs to two interiors without an event","selected fan");arc=cell.id;}else if(where!=JointContainment::Outside)fail("STAR_RAW_EVENT","an original endpoint was not exported as a point","selected fan");}
        if(!arc){charge_record();return {std::nullopt,{{"STAR_RAW_LOCATION_UNPROVED",{}}}};}
        data->location={LocalPointKind::ArcInterior,{},{},*arc};data->interior=p.strata().at(*arc).request_interior;data->selected_point=selected(*input,*arc);
        e.reserve(RefinementCapacity::Candidates,4);e.reserve(RefinementCapacity::PointUses,4);data->branches={{*arc,1},{*arc,-1}};data->sectors={{std::nullopt,false,{}},{std::nullopt,false,{}}};
        for(const auto& cell:p.strata())if(cell.dimension==2)for(const auto& walk:p.supports().at(cell.id).face->walks)for(const auto& use:walk){charge_node();if(use.stratum!=*arc)continue;const auto slot=use.direction==1?0u:1u;
            if(data->sectors[slot].face)fail("STAR_RAW_SIDE","one directed raw edge has multiple face occurrences","selected fan");
            data->sectors[slot]={cell.id,selected(*input,cell.id),{}};}
    }
    const auto count=data->branches.size();
    if(!count){if(data->isolated_face&&selected(*input,*data->isolated_face))data->fans=1;e.reserve(RefinementCapacity::Proofs);return {StarsAccess::fan(std::move(data)),{}};}
    if(data->sectors.size()!=count)fail("STAR_RAW_SECTORS","raw branch/sector occurrence counts differ","selected fan");
    e.reserve(RefinementCapacity::Candidates,count);std::vector<std::size_t> parent(count);std::iota(parent.begin(),parent.end(),0);
    auto root=[&](std::size_t i){while(parent[i]!=i){parent[i]=parent[parent[i]];i=parent[i];}return i;};
    for(std::size_t j=0;j<count;++j){const auto left=j,right=(j+count-1)%count;const auto& branch=data->branches[j];
        if(!selected(*input,branch.arc)||!data->sectors[left].selected||!data->sectors[right].selected)continue;
        std::optional<std::size_t> first,second;
        for(std::size_t i=0;i<input->occurrences.size();++i){charge_node();const auto& occurrence=input->occurrences[i];if(occurrence.isolated||!occurrence.interior_backing||occurrence.stratum!=branch.arc)continue;
            e.reserve(RefinementCapacity::Candidates);const auto q=occurrence.direction*branch.direction;
            if(q==1&&data->sectors[left].face==occurrence.source_face){if(first)fail("STAR_RAW_IB_OCCURRENCE","duplicate left raw halfedge occurrence","selected fan");first=i;}
            if(q==-1&&data->sectors[right].face==occurrence.source_face){if(second)fail("STAR_RAW_IB_OCCURRENCE","duplicate right raw halfedge occurrence","selected fan");second=i;}}
        if(!first||!second||first==second){charge_record();return {std::nullopt,{{"STAR_RAW_IB_UNPROVED",branch.arc}}};}
        e.reserve(RefinementCapacity::Candidates);e.reserve(RefinementCapacity::Proofs);e.reserve(RefinementCapacity::Uses,2);e.reserve(RefinementCapacity::PointUses);data->bridges.push_back({j,left,right,{*first,*second}});parent[root(left)]=root(right);
    }
    e.reserve(RefinementCapacity::Candidates,count);std::vector<std::optional<std::size_t>> names(count);
    for(std::size_t i=0;i<count;++i)if(data->sectors[i].selected){auto representative=root(i);if(!names[representative])names[representative]=data->fans++;data->sectors[i].fan=names[representative];}
    e.reserve(RefinementCapacity::Proofs);return {StarsAccess::fan(std::move(data)),{}};
}
}
RawFanOutcome selected_fan_worker(const OriginalBoundaryRef& original,const AlgebraicPointSupport& point,const JointLimits& limits,RefinementExecution& e){return build_fan(original_input(original,e),point,limits,e);}
RawFanOutcome selected_fan_worker(const AlgebraicPartition& p,const StratifiedSelection& s,const PlanarAreaSupport& a,const AlgebraicPointSupport& point,const JointLimits& limits,RefinementExecution& e){return build_fan(selected_input(p,s,a,e),point,limits,e);}
JointOperation<RawFanOutcome> analyze_selected_fan_with_work(const OriginalBoundaryRef& o,const AlgebraicPointSupport& p,const JointLimits& l,RefinementExecution& e){return star_operation<RawFanOutcome>(e,[&]{return selected_fan_worker(o,p,l,e);});}
JointOperation<RawFanOutcome> analyze_selected_fan_with_work(const AlgebraicPartition& p,const StratifiedSelection& s,const PlanarAreaSupport& a,const AlgebraicPointSupport& point,const JointLimits& l,RefinementExecution& e){return star_operation<RawFanOutcome>(e,[&]{return selected_fan_worker(p,s,a,point,l,e);});}
#define GET(R,M) R RawSelectedFanRef::M()const noexcept{return data_->M;}
const AlgebraicPartition& RawSelectedFanRef::partition()const noexcept{return data_->input->partition;}
const OriginalBoundaryRef* RawSelectedFanRef::original()const noexcept{return data_->input->original?&*data_->input->original:nullptr;}
const StratifiedSelection* RawSelectedFanRef::selection()const noexcept{return data_->input->selection?&*data_->input->selection:nullptr;}
const PlanarAreaSupport* RawSelectedFanRef::area()const noexcept{return data_->input->area?&*data_->input->area:nullptr;}
std::size_t RawSelectedFanRef::component()const noexcept{return data_->input->component;}
GET(const AlgebraicPointSupport&,point)
GET(const LocalPointAddress&,location)
bool RawSelectedFanRef::request_interior()const noexcept{return data_->interior;}
GET(bool,selected_point)
GET(const std::optional<std::size_t>&,isolated_face)
GET(const std::vector<RawFanBranch>&,branches)
GET(const std::vector<RawFanSector>&,sectors)
const std::vector<RawFanOccurrence>& RawSelectedFanRef::occurrences()const noexcept{return data_->input->occurrences;}
GET(const std::vector<RawFanBridge>&,bridges)
const std::vector<std::size_t>& RawSelectedFanRef::isolated_occurrences()const noexcept{return data_->isolated;}
std::size_t RawSelectedFanRef::fan_count()const noexcept{return data_->fans;}
#undef GET
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
