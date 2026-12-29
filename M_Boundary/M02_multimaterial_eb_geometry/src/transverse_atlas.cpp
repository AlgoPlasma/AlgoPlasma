// SPDX-License-Identifier: GPL-3.0-only
#include "transverse_detail.hpp"
namespace algoplasma::geometry::implicit::detail {
StrictSelector transverse_selector(const std::vector<std::pair<TraceKey,Sign>>& atoms,geometry_internal::Work& w){
    support_internal::require(!atoms.empty(),"TRANSVERSE_SELECTOR","a real trace atom is required");
    w.record(w.product(2,atoms.size()));StrictSelector out;
    for(const auto& atom:atoms){
        out.nodes.push_back({SelectorOp::Atom,atom.first,atom.second,0,0});auto current=out.nodes.size()-1;
        if(current){out.nodes.push_back({SelectorOp::And,{},Sign::Unresolved,out.root,current});out.root=out.nodes.size()-1;}
    }
    return out;
}
void transverse_cell_atlas(TransverseBuilder& b,std::size_t ci,AnalysisWork& work){
    if(geometry_internal::stopped(work))fail(work.failure->code,work.failure->message,work.failure->location);
    AnalysisScope scope(work);geometry_internal::Ledger ledger(work);ledger.limits.proof_records=std::numeric_limits<std::size_t>::max();auto& w=ledger.w;
    auto& cell=b.context->cells.at(ci);const auto& proof=*b.context->proof;
    AlgebraicRequest request;request.budget=work.budget;request.axes=proof.axes;
    for(unsigned a=0;a<2;++a){request.lower[a]=cell.lower[proof.axes[a]];request.upper[a]=cell.upper[proof.axes[a]];}
    for(unsigned s=0;s<2;++s)for(unsigned end=0;end<2;++end){
        w.record(32);request.planes.push_back({{"transverse-original-"+std::to_string(s)+"-"+std::to_string(end)},proof.sources[s].id,end?cell.upper[proof.axis]:cell.lower[proof.axis],"actual original physical-cell endpoint"});
    }
    w.record(proof.equality_source.value.size()+16);
    request.planes.push_back({{"transverse-equality"},proof.equality_source,"0","derived original-root equality; analysis coordinate only"});
    cell.atlas=transverse_accept(algebraic_with_work(*proof.analysis,std::move(request),work));
    support_internal::require(cell.atlas->completeness()==LineCompleteness::Complete,"TRANSVERSE_ATLAS_UNSUPPORTED","complete four-endpoint plus true rho atlas required");
    const auto equality=cell.atlas->planes()[4].spec.key;
    for(unsigned region=0;region<4;++region){
        std::vector<std::pair<TraceKey,Sign>> atoms;w.record(6);std::array<bool,2> above;
        for(unsigned source=0;source<2;++source){
            above[source]=b.context->regions[region].signs[source]==transverse_sign(proof.sources[source].increasing);
            const auto end=above[source]?1u:0u;
            const auto wanted=transverse_sign((above[source]?1:-1)*proof.sources[source].increasing);
            atoms.push_back({cell.atlas->planes()[2*source+end].spec.key,wanted});
        }
        // Cross-source bounds need one strict root-order inequality. Bounds on
        // the same side do not depend on rho: those artificial seams restore.
        if(above[0]!=above[1])atoms.push_back({equality,transverse_sign((above[0]?1:-1)*proof.root_difference_factor)});
        auto selected=transverse_accept(select_with_work(*cell.atlas,transverse_selector(atoms,w),work));
        support_internal::require(selected.completeness()==LineCompleteness::Complete,"TRANSVERSE_COMPONENT_UNSUPPORTED","complete strict positive-width fiber selection required");
        for(const auto& component:selected.components()){
            b.reserve(work);auto area=transverse_accept(area_with_work(*cell.atlas,selected,component.id,work));
            w.record(16);cell.pending[region].push_back({selected,std::move(area)});
        }
    }
}
void transverse_components(TransverseBuilder& b){
    auto& c=*b.context;
    for(std::size_t ci=0;ci<c.cells.size();++ci)for(unsigned region=0;region<4;++region){
        auto& cell=c.cells[ci];
        for(auto& projection:cell.pending[region]){
            b.limit(c.components.size(),b.request.limits.maximum_fragments,"TOPOLOGY_FRAGMENT_BUDGET");b.w().record(32);
            cell.components[region].push_back(c.components.size());c.components.push_back({ci,region,std::move(projection)});
        }
        cell.pending[region].clear();
    }
}
std::optional<std::size_t> transverse_component(const TransverseContext& c,std::size_t ci,std::size_t region,
    const std::array<std::string,2>& point,AnalysisWork& work,bool closure){
    std::optional<std::size_t> out;
    for(auto id:c.cells.at(ci).components.at(region)){
        auto q=transverse_accept(area_query_with_work(c.components[id].projection.area,point,work));
        if(q.state==AreaPointState::Unresolved){if(!q.diagnostics.empty()){const auto& d=q.diagnostics.front();fail(d.code,d.message,d.location);}fail("TRANSVERSE_COMPONENT_QUERY","real component support unresolved","transverse");}
        if(q.state==AreaPointState::Interior||(closure&&q.state==AreaPointState::Boundary)){
            support_internal::require(!out,"TRANSVERSE_GERM_AMBIGUOUS","single component lookup requires one actual relative-open germ; closure inventory is enumerated separately");out=id;
        }
    }
    return out;
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
