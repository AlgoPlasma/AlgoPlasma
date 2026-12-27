// SPDX-License-Identifier: GPL-3.0-only
#include "convex_publish.hpp"
#include "convex_charts.hpp"
#include "implicit_logic_detail.hpp"
#include "mother_geometry_detail.hpp"

namespace algoplasma::geometry::implicit::detail::convex {
std::optional<ImplicitTopologySnapshot> try_publish(const CheckedDefinition& definition,const SourceId& source,
    ExactGridDescriptor grid,const MaterialTopologyRequest& request,SingleSourceMaterialQuota& quota,
    AnalysisWork& work,const AnalysisConsumption& before){
    mother_check(work);
    curve_view_internal::Ledger ledger(work);
    RootRelationLimits limits;
    root_relation::Algebra math(limits,ledger.w);
    // Lower the original checked polynomial DAG. Every denominator must
    // have a strict constant sign. The two-sided material interpretation
    // and all source occurrences keep the original ID and definition.
    auto field=lower(definition,source,math);
    mother_check(work);
    if(!field||field->terms.size()<2)return {};
    auto& w=ledger.w;
    mother_record(work,4);
    auto data=std::make_shared<ConnectivityData>();
    data->grid=std::move(grid);
    data->stats.cells=data->grid.cell_count;
    for(auto sign:{Sign::Negative,Sign::Positive}){
        mother_string(work,source.value);
        auto label=curve_view_internal::accept(interpret_with_work(definition,{{source,sign,Domain::Valid,{}}},work));
        mother_check(work);
        if(!label.complete||label.query.state!=MaterialState::Interior||!label.query.material)return {};
        data->labels.push_back(std::move(label.query));
    }
    if(data->labels[0].material==data->labels[1].material)return {};
    try{
        assemble(definition,source,std::move(*field),request,*data,w,{});
        auto geometry=parameterize(build_shell(std::move(data),request.limits,w),w);
        mother_check(work);
        return publish(std::move(geometry),request,quota,work,before);
    }catch(const Failure& error){
        // Unsupported carrier degeneracies may retain the existing route
        // only before publication, with the original parent charges intact.
        if(work.failure||is_numeric_environment_failure(error.diagnostic))throw;
        const auto& code=error.diagnostic.code;
        if(code=="CONVEX_PARTITION_UNRESOLVED"||code=="CONVEX_CONNECTIVITY_UNRESOLVED"||
           code=="CONVEX_COMPONENTS_UNRESOLVED"||code=="CONVEX_TRACE_UNRESOLVED")return {};
        throw;
    }
}
} // namespace algoplasma::geometry::implicit::detail::convex

// 2026-12-26 18:10 +0800 | Kunpeng Zhong | create (Codex-assisted)
