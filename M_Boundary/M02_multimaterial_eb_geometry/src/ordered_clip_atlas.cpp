// SPDX-License-Identifier: GPL-3.0-only
#include "ordered_clip_detail.hpp"
namespace algoplasma::geometry::implicit::detail {
    StrictSelector clip_selector(std::vector<std::pair<TraceKey,Sign>> atoms){
        StrictSelector out;
        for(const auto& atom:atoms){
            out.nodes.push_back({
                SelectorOp::Atom,atom.first,atom.second,0,0
            });
            auto current=out.nodes.size()-1;
            if(current){
                out.nodes.push_back({
                    SelectorOp::And,{
                    },Sign::Unresolved,out.root,current
                });
                out.root=out.nodes.size()-1;
            }
            else out.root=0;
        }
        return out;
    }
    void clipped_cell_atlas(ClipBuilder& b,std::size_t ci,AnalysisWork& work){
        if(geometry_internal::stopped(work))fail(work.failure->code,work.failure->message,work.failure->location);
        AnalysisScope scope(work);
        geometry_internal::Ledger ledger(work);
        ledger.limits.proof_records=std::numeric_limits<std::size_t>::max();
        auto& w=ledger.w;
        auto& cell=b.context->cells.at(ci);
        const auto& proof=*b.context->proof;
        AlgebraicRequest r;
        r.budget=work.budget;
        r.axes=proof.axes;
        for(unsigned a=0;a<2;++a){
            r.lower[a]=cell.lower[r.axes[a]];
            r.upper[a]=cell.upper[r.axes[a]];
        }
        for(std::size_t s=0;s<2;++s)for(unsigned end=0;end<2;++end){
            w.record(32);
            auto height=end?cell.upper[proof.axis]:cell.lower[proof.axis];
            r.planes.push_back({
                {
                    "clip-source-"+std::to_string(s)+"-"+std::to_string(end)
                },proof.sources[s].id,height,"original physical cell endpoint"
            });
            cell.traces.push_back({
                s,std::move(height),end
            });
        }
        cell.atlas=clip_accept(algebraic_with_work(b.context->definition,std::move(r),work));
        support_internal::require(cell.atlas->completeness()==LineCompleteness::Complete,"ORDERED_CLIP_ATLAS_UNRESOLVED","complete joint four-endpoint projection is required");
        auto sign=[&](std::size_t source,bool positive){
            return (positive?1:-1)*proof.sources[source].increasing>0?Sign::Positive:Sign::Negative;
        };
        auto trace=[&](std::size_t source,unsigned end){
            return cell.atlas->planes().at(source*2+end).spec.key;
        };
        auto low=proof.height_order[0],high=proof.height_order[1];
        std::array<StrictSelector,3> selectors{
            clip_selector({
                {
                    trace(low,0),sign(low,false)
                }
            }),clip_selector({
                {
                    trace(low,1),sign(low,true)
                },{
                    trace(high,0),sign(high,false)
                }
            }),clip_selector({
                {
                    trace(high,1),sign(high,true)
                }
            })
        };
        for(unsigned layer=0;layer<3;++layer){
            auto selected=clip_accept(select_with_work(*cell.atlas,std::move(selectors[layer]),work));
            support_internal::require(selected.completeness()==LineCompleteness::Complete,"ORDERED_CLIP_COMPONENT_UNRESOLVED","complete positive-fiber projection selection is required");
            for(const auto& component:selected.components()){
                b.reserve(work);
                auto area=clip_accept(area_with_work(*cell.atlas,selected,component.id,work));
                w.record(16);
                cell.pending_components[layer].push_back({
                    selected,std::move(area)
                });
            }
        }
    }
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
