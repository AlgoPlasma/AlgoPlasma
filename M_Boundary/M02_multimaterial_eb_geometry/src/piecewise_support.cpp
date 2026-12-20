// SPDX-License-Identifier: GPL-3.0-only
#include "piecewise_support_internal.hpp"

namespace algoplasma::geometry::implicit::detail {
namespace support_internal {
void latch(AnalysisWork& work,const Diagnostic& d){
    if(work.failure)return;
    work.failure=work.shared&&work.shared->stopped()?analysis_failure_diagnostic(work.shared->failure_code()):d;
}
bool stopped(AnalysisWork& work){
    if(work.failure)return true;
    if(work.shared&&work.shared->stopped()){work.failure=analysis_failure_diagnostic(work.shared->failure_code());return true;}
    return false;
}
bool physical(const SurfaceCellRecord& cell){return cell.kind==SurfaceCellKind::InternalInterface||cell.kind==SurfaceCellKind::BoxBoundary;}
bool same_component(const ComponentAddress& a,const ComponentAddress& b){return a.owner_slot==b.owner_slot&&a.component==b.component;}
namespace {
[[noreturn]] void incomplete(const std::vector<Diagnostic>& ds){
    require(!ds.empty(),"SUPPORT_INCOMPLETE","incomplete dependency has no original diagnostic");
    const auto& d=ds.front();fail(d.code,d.message,d.location);
}
}
} // namespace support_internal
using namespace support_internal;

class PiecewiseSupportBuilder {
public:
    PiecewiseSupportBuilder(const PiecewiseMaterialRef& owner,const PiecewiseSupportRequest& request,
        AnalysisWork& work,PiecewiseSupportProgress& progress,PiecewiseSupportStatistics& statistics)
        :owner_(owner),request_(request),work_(work),progress_(progress),statistics_(statistics){}
    PiecewiseSupportRef run(){
        validate_limits();Work w{work_,request_.limits,statistics_,progress_};
        w.record();auto data=std::make_unique<PiecewiseSupportData>(owner_);data->limits=request_.limits;
        validate_owners(*data,w);
        collect_sources(*data,w);build_geometry(data->geometry,w);label_geometry(*data,w);
        prove_sources(*data,w);link_features(*data,w);validate_frozen(*data,w);
        progress_.stage=PiecewiseSupportStage::Freeze;w.record();data->statistics=statistics_;
        return PiecewiseSupportRef(std::shared_ptr<const PiecewiseSupportData>(std::move(data)));
    }
private:
    const PiecewiseMaterialRef& owner_;const PiecewiseSupportRequest& request_;
    AnalysisWork& work_;PiecewiseSupportProgress& progress_;
    PiecewiseSupportStatistics& statistics_;
    void validate_limits(){
        if(request_.limits.input_bits>1048576||request_.limits.derived_bits>1048576)
            reject("SUPPORT_LIMIT_INPUT","bit limits must be bounded by 1048576");
    }
    void validate_owners(PiecewiseSupportData& data,Work& w){
        progress_.stage=PiecewiseSupportStage::Owners;
        const auto n=owner_.material_count();const auto& supplied=request_.supplied_components;
        if(!supplied.empty()&&supplied.size()!=n)reject("SUPPORT_OWNER_INPUT","supplied components must cover every original material exactly once");
        w.record(n);std::vector<std::optional<PiecewiseComponentsRef>> normalized(n);
        for(const auto& c:supplied){
            w.node();w.comparison();
            if(c.material_owner().lifetime().lock()!=owner_.lifetime().lock()||c.material_index()>=n||normalized[c.material_index()])
                reject("SUPPORT_OWNER_INPUT","foreign C1 Data, duplicate or invalid material component owner");
            normalized[c.material_index()]=c;
        }
        w.record(2*n);data.components.reserve(n);data.geometry.native.reserve(n);
        for(std::size_t mi=0;mi<n;++mi){
            w.node();if(!normalized[mi]){
                auto result=piecewise_components_with_work(owner_,mi,{},work_);
                if(result.state!=PiecewiseComponentState::Complete||!result.components)incomplete(result.diagnostics);
                normalized[mi]=std::move(*result.components);
            }
            auto& component=*normalized[mi];BoundedNefExecution execution{work_,{}, {}};
            auto matched=bounded_nef_structure_matches(component.structure(),owner_.material(mi).open_set(),execution);
            if(matched.state==BoundedTruth::Unresolved)incomplete(matched.diagnostics);
            if(matched.state!=BoundedTruth::True)reject("SUPPORT_OWNER_INPUT","structure is not the actual original O_m Data");
            data.geometry.native.push_back(component.structure());data.components.push_back(std::move(component));
        }
        for(unsigned k=0;k<3;++k){data.geometry.lower[k]=w.parse(owner_.box().lower()[k]);data.geometry.upper[k]=w.parse(owner_.box().upper()[k]);}
        for(std::size_t oi=0;oi<data.geometry.native.size();++oi){
            const auto& patches=data.geometry.native[oi].patches();
            for(std::size_t pi=0;pi<patches.size();++pi){w.node();w.record();NativePatchUse use;use.owner_slot=oi;use.patch=pi;data.geometry.uses.push_back(std::move(use));}
        }
    }
    void validate_frozen(const PiecewiseSupportData& d,Work& w){
        for(std::size_t ci=0;ci<d.cells.size();++ci){
            w.node();const auto& c=d.cells[ci];require(c.face.chart<d.geometry.charts.size(),"SUPPORT_FREEZE","foreign cell chart");
            const auto& f=d.geometry.charts[c.face.chart].faces.at(c.face.ordinal);
            require(f.surface_cell&&*f.surface_cell==ci,"SUPPORT_FREEZE","cell/face inverse mapping");
            require((c.kind==SurfaceCellKind::InternalInterface)==c.rule_support.has_value(),"SUPPORT_FREEZE","C3 exists exactly for complete internal interfaces");
            if(c.rule_support)require(c.rule_support->matches_definition(d.material.definition()),"SUPPORT_FREEZE","foreign original rule owner");
            for(auto si:c.source_evidence){w.node();require(si<d.evidence.size()&&d.evidence[si].surface_cell==ci,"SUPPORT_FREEZE","cell/source inverse mapping");}
        }
        for(const auto& e:d.evidence)for(const auto& b:e.branches)for(auto ri:b.restrictions){
            w.node();require(ri<d.restrictions.size(),"SUPPORT_FREEZE","restriction range");const auto& r=d.restrictions[ri];
            require(r.surface_cell==e.surface_cell&&r.root_guard_occurrence<d.breaks.size(),"SUPPORT_FREEZE","restriction owner/cell domain");
            const auto& origin=d.breaks[r.root_guard_occurrence];require(origin.c1_source_index==e.c1_source_index&&origin.candidate==b.candidate,"SUPPORT_FREEZE","restriction original branch domain");
            const auto& chart=d.geometry.charts[d.cells[r.surface_cell].face.chart];
            for(const auto& v:r.boundary_vertex_values){w.node();require(v.first<chart.vertices.size(),"SUPPORT_FREEZE","restriction vertex outside its chart");}
        }
    }
};
const PiecewiseMaterialRef& PiecewiseSupportRef::material_owner()const noexcept{return data_->material;}
const std::vector<PiecewiseComponentsRef>& PiecewiseSupportRef::component_owners()const noexcept{return data_->components;}
bool PiecewiseSupportRef::matches_material_owner(const PiecewiseMaterialRef& r)const noexcept{return data_->material.lifetime().lock()==r.lifetime().lock();}
bool PiecewiseSupportRef::matches_component_owner(const PiecewiseComponentsRef& r)const noexcept{
    for(const auto& c:data_->components)if(c.lifetime().lock()==r.lifetime().lock())return true;
    return false;
}
bool PiecewiseSupportRef::same_owner(const PiecewiseSupportRef& r)const noexcept{return data_==r.data_;}
std::weak_ptr<const void> PiecewiseSupportRef::lifetime()const noexcept{return data_;}
const std::vector<SourceAddress>& PiecewiseSupportRef::sources()const noexcept{return data_->sources;}
const std::vector<NativePatchUse>& PiecewiseSupportRef::native_uses()const noexcept{return data_->geometry.uses;}
const std::vector<NativeOccurrence>& PiecewiseSupportRef::native_occurrences()const noexcept{return data_->geometry.occurrences;}
const std::vector<OccurrenceCoverage>& PiecewiseSupportRef::occurrence_coverage()const noexcept{return data_->geometry.coverage;}
const std::vector<SplitOrigin>& PiecewiseSupportRef::split_origins()const noexcept{return data_->geometry.origins;}
const std::vector<SupportEventRecord>& PiecewiseSupportRef::events()const noexcept{return data_->geometry.events;}
const std::vector<PlaneRecord>& PiecewiseSupportRef::planes()const noexcept{return data_->geometry.planes;}
const std::vector<ChartRecord>& PiecewiseSupportRef::charts()const noexcept{return data_->geometry.charts;}
const std::vector<SurfaceCellRecord>& PiecewiseSupportRef::cells()const noexcept{return data_->cells;}
const std::vector<RootGuardOccurrence>& PiecewiseSupportRef::root_guard_occurrences()const noexcept{return data_->breaks;}
const std::vector<AffineRestrictionProof>& PiecewiseSupportRef::restrictions()const noexcept{return data_->restrictions;}
const std::vector<SourceFaceEvidence>& PiecewiseSupportRef::source_evidence()const noexcept{return data_->evidence;}
const std::vector<SupportSourceSamples>& PiecewiseSupportRef::samples()const noexcept{return data_->samples;}
const std::vector<SupportEdgeRecord>& PiecewiseSupportRef::edges()const noexcept{return data_->edges;}
const std::vector<SupportVertexRecord>& PiecewiseSupportRef::vertices()const noexcept{return data_->vertices;}
const PiecewiseSupportStatistics& PiecewiseSupportRef::statistics()const noexcept{return data_->statistics;}
PiecewiseSurfaceCellRef PiecewiseSupportRef::cell(std::size_t i)const{require(i<data_->cells.size(),"SUPPORT_CELL_RANGE","cell ordinal outside its actual support");return {data_,i};}
PiecewiseSupportRef PiecewiseSurfaceCellRef::owner()const{return PiecewiseSupportRef(data_);}
const SurfaceCellRecord& PiecewiseSurfaceCellRef::record()const noexcept{return data_->cells[index_];}
std::weak_ptr<const void> PiecewiseSurfaceCellRef::lifetime()const noexcept{return data_;}

Result<PiecewiseSupportOutcome> piecewise_support_with_work(const PiecewiseMaterialRef& owner,
    const PiecewiseSupportRequest& request,AnalysisWork& work){
    const auto before=work.used;PiecewiseSupportProgress progress;PiecewiseSupportStatistics statistics;
    auto stop=[&](const Diagnostic& d){latch(work,d);PiecewiseSupportOutcome out;out.consumption=difference(work.used,before);out.progress=progress;out.statistics=statistics;out.diagnostics.push_back(*work.failure);return success(std::move(out));};
    if(stopped(work))return stop(*work.failure);
    try{
        AnalysisScope scope(work);
        try{
            PiecewiseSupportBuilder builder(owner,request,work,progress,statistics);auto ref=builder.run();
            PiecewiseSupportOutcome out;out.state=PiecewiseSupportState::Complete;out.statistics=ref.statistics();out.support=std::move(ref);
            out.consumption=difference(work.used,before);out.progress=progress;return success(std::move(out));
        }catch(const InputError& e){return {std::nullopt,{e.diagnostic}};}
        catch(const Failure& e){return stop(e.diagnostic);}
    }catch(const Failure& e){if(stopped(work))return stop(*work.failure);return failure<PiecewiseSupportOutcome>(e);}
    // Unexpected implementation/system exceptions and allocation failures propagate.
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
