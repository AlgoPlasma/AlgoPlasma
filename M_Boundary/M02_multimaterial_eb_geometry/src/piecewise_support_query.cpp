// SPDX-License-Identifier: GPL-3.0-only
#include "piecewise_support_internal.hpp"

namespace algoplasma::geometry::implicit::detail {
namespace {
using namespace support_internal;
bool contains(const std::vector<std::size_t>& xs,std::size_t n,Work& w){for(auto x:xs){w.comparison();if(x==n)return true;}return false;}
class Query {
public:
    Query(const PiecewiseSupportRef& owner,const P3& point,std::optional<std::size_t> selected,Work& w)
        :owner_(owner),data_(PiecewiseSupportAccess::get(owner)),point_(point),selected_(selected),w_(w){}
    PiecewiseSupportPointOutcome run(){
        PiecewiseSupportPointOutcome out;for(const auto& q:point_)w_.number(q);
        out.outside_box=outside_box(data_.geometry,point_,w_);
        for(std::size_t ci=0;ci<data_.geometry.charts.size();++ci){
            w_.node();if(selected_&&data_.cells[*selected_].face.chart!=ci)continue;
            if(equation(data_.geometry.planes[ci].canonical,point_,w_)!=0)continue;
            auto hit=locate(data_.geometry,ci,point_,w_);hit_record();out.atlas_hits.push_back(hit);
        }
        const bool allowed=!selected_||physical(data_.cells[*selected_]);
        if(!out.outside_box&&allowed)for(const auto& hit:out.atlas_hits){
            w_.node();const auto& chart=data_.geometry.charts[hit.chart];
            if(hit.dimension==2){
                auto cell=chart.faces[hit.ordinal].surface_cell;
                if(cell)append_cell(out,*cell,FiniteRelation::RelativeDomain);
            }else if(hit.dimension==1){
                for(std::size_t ei=0;ei<data_.edges.size();++ei){
                    w_.node();const auto& edge=data_.edges[ei];bool matches=false;
                    for(const auto& h:edge.chart_halfedges){w_.comparison();matches|=h.chart==hit.chart&&(h.ordinal==hit.ordinal||chart.halfedges[h.ordinal].twin==hit.ordinal);}
                    if(!matches)continue;
                    bool admitted=selected_?contains(edge.incident_surface_cells,*selected_,w_):edge.independent_contact||!edge.incident_surface_cells.empty();
                    if(!admitted)continue;
                    auto relation=!selected_&&!edge.finite_membership.relative_interior_uses.empty()?FiniteRelation::RelativeDomain:FiniteRelation::ClosureOnly;
                    append_atom(out,FiniteHitKind::Edge,ei,relation,1);append_index(out.edges,ei);
                    for(auto c:edge.incident_surface_cells)append_cell(out,c,FiniteRelation::ClosureOnly);
                }
            }else{
                for(std::size_t vi=0;vi<data_.vertices.size();++vi){
                    w_.node();const auto& vertex=data_.vertices[vi];bool matches=false;
                    for(const auto& v:vertex.chart_vertices){w_.comparison();matches|=v.chart==hit.chart&&v.ordinal==hit.ordinal;}
                    if(!matches)continue;
                    bool admitted=selected_?contains(vertex.incident_surface_cells,*selected_,w_):vertex.independent_contact||!vertex.incident_surface_cells.empty();
                    if(!admitted)continue;
                    auto relation=!selected_&&!vertex.finite_membership.relative_interior_uses.empty()?FiniteRelation::RelativeDomain:FiniteRelation::ClosureOnly;
                    append_atom(out,FiniteHitKind::Vertex,vi,relation,0);append_index(out.vertices,vi);
                    for(auto c:vertex.incident_surface_cells)append_cell(out,c,FiniteRelation::ClosureOnly);
                }
            }
        }
        // Only the admitted actual cells supply directions, including at seams
        // and creases. A selected cell never leaks another cell's direction.
        for(auto ci:out.interface_cells)for(auto ei:data_.cells[ci].source_evidence){
            w_.node();if(!data_.evidence[ei].effective||contains(out.incident_effective_source_evidence,ei,w_))continue;
            hit_record();out.incident_effective_source_evidence.push_back(ei);
        }
        w_.record();out.owner=owner_;out.complete=true;
        out.location=out.finite_hits.empty()?PiecewiseSupportLocation::OutsideFiniteClosure:PiecewiseSupportLocation::InFiniteClosure;
        return out;
    }
private:
    const PiecewiseSupportRef& owner_;const PiecewiseSupportData& data_;const P3& point_;
    std::optional<std::size_t> selected_;Work& w_;std::size_t hit_count_=0;
    void hit_record(){require(hit_count_<w_.limits.query_hits,"SUPPORT_QUERY_HITS","all query hit records before append");++hit_count_;w_.record();}
    void append_index(std::vector<std::size_t>& xs,std::size_t id){if(!contains(xs,id,w_)){w_.record();xs.push_back(id);}}
    void append_atom(PiecewiseSupportPointOutcome& out,FiniteHitKind kind,std::size_t id,FiniteRelation relation,int dimension){
        for(const auto& old:out.finite_hits){w_.comparison();if(old.kind==kind&&old.ordinal==id)return;}
        hit_record();out.finite_hits.push_back({kind,id,relation});
        if(out.lowest_finite_dimension<0||dimension<out.lowest_finite_dimension)out.lowest_finite_dimension=dimension;
    }
    void append_cell(PiecewiseSupportPointOutcome& out,std::size_t id,FiniteRelation relation){
        w_.node();if(selected_&&id!=*selected_)return;const auto& cell=data_.cells[id];if(!physical(cell))return;
        append_atom(out,FiniteHitKind::SurfaceCell,id,relation,2);
        append_index(cell.kind==SurfaceCellKind::InternalInterface?out.interface_cells:out.box_cells,id);
    }
};
Result<PiecewiseSupportPointOutcome> query(const PiecewiseSupportRef& ref,const P3& point,
    std::optional<std::size_t> selected,AnalysisWork& work,const PiecewiseMaterialRef* expected){
    const auto before=work.used;PiecewiseSupportStatistics stats;PiecewiseSupportProgress progress;progress.stage=PiecewiseSupportStage::Query;
    auto stop=[&](const Diagnostic& d){latch(work,d);PiecewiseSupportPointOutcome out;out.consumption=difference(work.used,before);out.statistics=stats;out.diagnostics.push_back(*work.failure);return success(std::move(out));};
    if(stopped(work))return stop(*work.failure);
    try{
        AnalysisScope scope(work);
        try{
            const auto& data=PiecewiseSupportAccess::get(ref);Work w{work,data.limits,stats,progress};w.comparison();
            if(expected&&!ref.matches_material_owner(*expected))reject("SUPPORT_QUERY_OWNER","query owner is not this actual C1 Data");
            if(selected&&*selected>=data.cells.size())reject("SUPPORT_QUERY_OWNER","selected cell outside its support owner");
            Query evaluator(ref,point,selected,w);auto out=evaluator.run();out.consumption=difference(work.used,before);out.statistics=stats;return success(std::move(out));
        }catch(const InputError& e){return {std::nullopt,{e.diagnostic}};}
        catch(const Failure& e){return stop(e.diagnostic);}
    }catch(const Failure& e){if(stopped(work))return stop(*work.failure);return failure<PiecewiseSupportPointOutcome>(e);}
}
}
Result<PiecewiseSupportPointOutcome> piecewise_support_query_with_work(const PiecewiseSupportRef& ref,
    const SupportPoint3& point,AnalysisWork& work,const PiecewiseMaterialRef* expected){return query(ref,point,{},work,expected);}
Result<PiecewiseSupportPointOutcome> piecewise_support_query_with_work(const PiecewiseSurfaceCellRef& cell,
    const SupportPoint3& point,AnalysisWork& work,const PiecewiseMaterialRef* expected){
    // Do not create even an owning alias before the pre-environment stop guard.
    if(support_internal::stopped(work)){PiecewiseSupportPointOutcome out;out.diagnostics.push_back(*work.failure);return success(std::move(out));}
    auto owner=cell.owner();return query(owner,point,cell.ordinal(),work,expected);
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
