// SPDX-License-Identifier: GPL-3.0-only
#include "piecewise_components_detail.hpp"
#include "planar_affine_detail.hpp"
#include <algorithm>
#include <numeric>
#include <set>
namespace algoplasma::geometry::implicit::detail {
struct PiecewiseComponentsData {
    PiecewiseMaterialRef material_owner;
    std::size_t material_index;
    BoundedNefStructureRef structure;
    PiecewiseComponentLimits limits;
    BoundedNefExportStatistics statistics;
    std::vector<PiecewiseComponentRecord> components;
    std::vector<std::optional<std::size_t>> volume_components;
    std::size_t internal_selected_facets=0;
    PiecewiseComponentsData(PiecewiseMaterialRef p,std::size_t i,BoundedNefStructureRef s,PiecewiseComponentLimits l)
        :material_owner(std::move(p)),material_index(i),structure(std::move(s)),limits(l),statistics(structure.statistics()){}
};
class PiecewiseComponentsAccess {
public:
    static const PiecewiseComponentsData& get(const PiecewiseComponentsRef& r){return *r.data_;}
    static PiecewiseComponentsRef save(std::shared_ptr<const PiecewiseComponentsData> p){return PiecewiseComponentsRef(std::move(p));}
};
const PiecewiseMaterialRef& PiecewiseComponentsRef::material_owner()const noexcept{return data_->material_owner;}
std::size_t PiecewiseComponentsRef::material_index()const noexcept{return data_->material_index;}
const BoundedNefStructureRef& PiecewiseComponentsRef::structure()const noexcept{return data_->structure;}
const std::vector<PiecewiseComponentRecord>& PiecewiseComponentsRef::components()const noexcept{return data_->components;}
const std::vector<std::optional<std::size_t>>& PiecewiseComponentsRef::volume_components()const noexcept{return data_->volume_components;}
const BoundedNefExportStatistics& PiecewiseComponentsRef::statistics()const noexcept{return data_->statistics;}
std::size_t PiecewiseComponentsRef::internal_selected_facets()const noexcept{return data_->internal_selected_facets;}
std::weak_ptr<const void> PiecewiseComponentsRef::lifetime()const noexcept{return data_;}
PiecewiseComponentSupportRef PiecewiseComponentsRef::component(std::size_t i)const{
    if(i>=data_->components.size())fail("PWC_INDEX","component ordinal is outside its owner","piecewise components");
    return PiecewiseComponentSupportRef(data_,i);
}
PiecewiseComponentsRef PiecewiseComponentSupportRef::owner()const{return PiecewiseComponentsRef(data_);}
const PiecewiseComponentRecord& PiecewiseComponentSupportRef::record()const noexcept{return data_->components[index_];}
std::weak_ptr<const void> PiecewiseComponentSupportRef::lifetime()const noexcept{return data_;}
namespace {
void gate(AnalysisWork& w){if(w.failure)fail(w.failure->code,w.failure->message,w.failure->location);if(w.shared)(void)remaining_resource(w,AnalysisResource::Nodes);}
void retain(AnalysisWork& w,const Diagnostic& d){if(!w.failure)w.failure=d;}
void records(PiecewiseComponentsData& d,std::size_t n=1){
    charge_node();if(n>d.limits.output.records-d.statistics.records)fail("BOUNDED_EXPORT_RECORD_LIMIT","component records exhausted before allocation","piecewise components");charge_record(n);d.statistics.records+=n;
}
template<class T>void append(PiecewiseComponentsData& d,std::vector<T>& x,T v){records(d);x.push_back(std::move(v));}
template<class Incidences>std::vector<std::size_t> associations(const PiecewiseComponentsData& d,const Incidences& incident){
    std::vector<std::size_t> out;
    for(auto v:incident){
        charge_node();if(v>=d.volume_components.size())fail("PWC_VOLUME","local star references a foreign volume","piecewise components");
        if(d.volume_components[v]){auto c=*d.volume_components[v];bool present=false;for(auto old:out){charge_comparison();if(old==c)present=true;}if(!present){charge_record();out.push_back(c);}}
    }
    std::sort(out.begin(),out.end(),[](auto a,auto b){charge_comparison();return a<b;});return out;
}
template<class Incidences>void open_cell(const PiecewiseComponentsData& d,bool mark,const Incidences& incident){
    charge_node();
    if(!mark)return;
    for(auto v:incident){charge_node();if(v>=d.volume_components.size()||!d.volume_components[v])fail("PWC_OPEN","a selected lower-dimensional cell adjoins a nonselected volume","piecewise components");}
    if(associations(d,incident).size()!=1)fail("PWC_OPEN","a selected cell lacks a unique open component","piecewise components");
}
}
PiecewiseComponentsOutcome piecewise_components_with_work(const PiecewiseMaterialRef& owner,std::size_t material_index,const PiecewiseComponentLimits& limits,AnalysisWork& work,const BoundedNefStructureRef* supplied){
    const auto before=work.used;PiecewiseComponentsOutcome out;BoundedNefExecution execution{work,limits.native,{}};
    try{
        gate(work);AnalysisScope scope(work);charge_node();
        if(material_index>=owner.material_count())fail("PWC_MATERIAL_INDEX","selected material index is outside its actual C1 owner","piecewise components");
        auto material=owner.material(material_index);
        auto structure=supplied?*supplied:bounded_nef_structure_with_work(material.open_set(),limits.output,execution);
        auto matches=bounded_nef_structure_matches(structure,material.open_set(),execution);
        if(matches.state!=BoundedTruth::True){if(matches.state==BoundedTruth::Unresolved)fail(work.failure->code,work.failure->message,work.failure->location);fail("PWC_ACTUAL_OWNER","structure does not retain the selected actual O_m data","piecewise components");}
        if(structure.statistics().records>=limits.output.records)fail("BOUNDED_EXPORT_RECORD_LIMIT","no component owner record remains","piecewise components");
        if(structure.statistics().coordinate_characters>limits.output.coordinate_characters)fail("BOUNDED_EXPORT_TEXT_LIMIT","supplied export exceeds tighter coordinate text cap","piecewise components");
        charge_record();auto d=std::make_shared<PiecewiseComponentsData>(owner,material_index,std::move(structure),limits);++d->statistics.records;
        const auto& volumes=d->structure.volumes();const auto& patches=d->structure.patches();
        records(*d,volumes.size());d->volume_components.resize(volumes.size());records(*d,volumes.size());std::vector<std::size_t> parent(volumes.size());for(std::size_t i=0;i<parent.size();++i){charge_node();parent[i]=i;}
        auto root=[&](std::size_t x){std::size_t steps=0;while(parent[x]!=x){charge_node();if(++steps>parent.size())fail("PWC_GRAPH","component parent cycle","piecewise components");x=parent[x];}return x;};
        for(std::size_t i=0;i<patches.size();++i){
            charge_node();const auto& f=patches[i];if(f.volume>=volumes.size()||f.opposite_volume>=volumes.size()||f.twin>=patches.size())fail("PWC_PATCH","patch side or twin leaves its export owner","piecewise components");
            if(volumes[f.volume].mark&&volumes[f.opposite_volume].mark){
                if(!f.mark)fail("PWC_OPEN","unselected facet separates selected volumes in recovered O_m","piecewise components");
                parent[root(f.volume)]=root(f.opposite_volume);++d->internal_selected_facets;
            }
        }
        records(*d,volumes.size());std::vector<std::optional<std::size_t>> root_component(volumes.size());
        for(std::size_t i=0;i<volumes.size();++i){
            charge_node();if(!volumes[i].mark)continue;
            const auto r=root(i);if(!root_component[r]){root_component[r]=d->components.size();append(*d,d->components,PiecewiseComponentRecord{});}
            const auto c=*root_component[r];d->volume_components[i]=c;append(*d,d->components[c].volumes,i);
            for(auto sh:volumes[i].shells){charge_node();if(sh>=d->structure.shells().size()||d->structure.shells()[sh].volume!=i||d->structure.shells()[sh].auxiliary)fail("PWC_SHELL","selected volume has a foreign or auxiliary shell","piecewise components");append(*d,d->components[c].shells,sh);}
        }
        for(std::size_t i=0;i<patches.size();++i){
            charge_node();const auto& f=patches[i];const auto a=d->volume_components[f.volume],b=d->volume_components[f.opposite_volume];
            if(a&&a!=b)append(*d,d->components[*a].boundary_patches,i);
            open_cell(*d,f.mark,std::array<std::size_t,2>{f.volume,f.opposite_volume});
        }
        for(const auto& v:d->structure.vertices())open_cell(*d,v.mark,v.incident_volumes);
        for(const auto& h:d->structure.edges())open_cell(*d,h.mark,h.incident_volumes);
        for(std::size_t c=0;c<d->components.size();++c){
            charge_node();
            const auto& part=d->components[c];if(part.volumes.empty()||part.shells.empty()||part.boundary_patches.empty())fail("PWC_COMPONENT","nonempty bounded component has incomplete support","piecewise components");
            for(auto v:part.volumes){charge_node();if(d->volume_components[v]!=c)fail("PWC_COMPONENT","component volume inverse map disagrees","piecewise components");}
        }
        out.components=PiecewiseComponentsAccess::save(std::move(d));out.state=PiecewiseComponentState::Complete;
    }catch(const Failure& x){retain(work,x.diagnostic);out.diagnostics={*work.failure};}
    catch(const std::exception& x){retain(work,{"PWC_EXCEPTION",x.what(),"piecewise components"});out.diagnostics={*work.failure};}
    out.consumption=difference(work.used,before);out.native_statistics=execution.statistics;return out;
}
PiecewiseComponentPointOutcome piecewise_component_query_with_work(const PiecewiseComponentsRef& ref,const std::array<std::string,3>& point,AnalysisWork& work,const PiecewiseMaterialRef* expected){
    const auto before=work.used;PiecewiseComponentPointOutcome out;const auto& d=PiecewiseComponentsAccess::get(ref);BoundedNefExecution execution{work,d.limits.native,{}};
    try{
        gate(work);AnalysisScope scope(work);charge_node();
        if(expected){charge_comparison();if(expected->lifetime().lock()!=d.material_owner.lifetime().lock())fail("PWC_ACTUAL_OWNER","query expects a different actual C1 owner","piecewise component query");}
        auto location=bounded_nef_structure_locate(d.structure,point,execution);
        if(location.member==BoundedTruth::Unresolved)fail(work.failure->code,work.failure->message,work.failure->location);
        out.outside_box=location.outside_box;out.native_dimension=location.dimension;out.native_ordinal=location.ordinal;
        out.closure_components=associations(d,location.incident_volumes);
        if(location.member==BoundedTruth::True){
            if(out.closure_components.size()!=1)fail("PWC_LOCATE","selected cell has no unique incident component","piecewise component query");
            out.interior_component=out.closure_components.front();out.state=PiecewiseComponentPointState::Interior;
        }else out.state=out.closure_components.empty()?PiecewiseComponentPointState::Outside:PiecewiseComponentPointState::Boundary;
    }catch(const Failure& x){retain(work,x.diagnostic);out=PiecewiseComponentPointOutcome{};out.diagnostics={*work.failure};}
    catch(const std::exception& x){retain(work,{"PWC_EXCEPTION",x.what(),"piecewise component query"});out=PiecewiseComponentPointOutcome{};out.diagnostics={*work.failure};}
    out.consumption=difference(work.used,before);out.native_statistics=execution.statistics;return out;
}
PiecewiseComponentPointOutcome piecewise_component_query_with_work(const PiecewiseComponentSupportRef& ref,const std::array<std::string,3>& point,AnalysisWork& work,const PiecewiseMaterialRef* expected){
    const auto before=work.used;
    auto out=piecewise_component_query_with_work(ref.owner(),point,work,expected);
    const auto native_statistics=out.native_statistics;
    if(out.state!=PiecewiseComponentPointState::Unresolved){
        try{
            gate(work);AnalysisScope scope(work);charge_comparison();
            bool boundary=false;for(auto c:out.closure_components){charge_comparison();if(c==ref.ordinal())boundary=true;}
            if(out.interior_component==ref.ordinal())out.state=PiecewiseComponentPointState::Interior;
            else out.state=boundary?PiecewiseComponentPointState::Boundary:PiecewiseComponentPointState::Outside;
        }catch(const Failure& x){retain(work,x.diagnostic);out=PiecewiseComponentPointOutcome{};out.diagnostics={*work.failure};}
    }
    out.native_statistics=native_statistics;
    out.consumption=difference(work.used,before);
    return out;
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
