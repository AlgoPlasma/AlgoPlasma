// SPDX-License-Identifier: GPL-3.0-only
#include "coupled_fiber_mosaic.hpp"
#include "algebraic_joint.hpp"
#include "curve_view_detail.hpp"
#include "planar_algebraic_rectangles.hpp"
#include "piecewise_geometry_detail.hpp"
#include <algorithm>
#include <map>

namespace algoplasma::geometry::implicit::detail {
namespace {

struct WallInventory {std::vector<std::size_t> points,arcs;};

class MosaicBuilder {
public:
    MosaicBuilder(const ExactGridDescriptor& grid,std::array<int,2> axes,const MaterialTopologyLimits& limits,AnalysisWork& work)
        :grid_(grid),axes_(axes),limits_(limits),work_(work){}

    CoupledFiberMosaic build(AlgebraicRectangles rectangles,std::vector<CoupledRootKnot> root_knots){
        result_.shape=rectangles.shape;
        result_.root_knots=std::move(root_knots);
        result_.original_plane_analyses=rectangles.original_plane_analyses;
        keep(3*rectangles.partitions.size());
        result_.strips.reserve(rectangles.partitions.size());
        const auto axial_count=result_.shape[1];
        for(auto& partition:rectangles.partitions){
            charge_node();const auto i=result_.strips.size();
            keep(partition.strata().size());
            result_.strips.push_back({std::move(partition),{}});
            auto& current=result_.strips.back();current.canonical.resize(current.partition.strata().size());
            if(const auto profile=i/axial_count)join(i-axial_count,i,0,profile);
            if(const auto axial=i%axial_count)join(i-1,i,1,axial);
            for(std::size_t s=0;s<current.canonical.size();++s){
                charge_node();auto& id=current.canonical[s];
                if(id)continue;
                keep(2);id=result_.representatives.size();result_.representatives.push_back({i,s});
            }
        }
        return std::move(result_);
    }

private:
    const ExactGridDescriptor& grid_;std::array<int,2> axes_;
    const MaterialTopologyLimits& limits_;
    AnalysisWork& work_;
    CoupledFiberMosaic result_;
    std::size_t relations_=0;
    std::int64_t wall_=0;
    unsigned wall_axis_=0;

    void keep(std::size_t count){
        if(count>limits_.maximum_relations-relations_)
            fail("TOPOLOGY_RELATION_BUDGET","profile projection addresses exceed the shared relation limit",grid_.original.id);
        relations_+=count;charge_record(count);
    }
    void require(bool valid,const char* message)const{
        if(!valid)fail("COUPLED_FIBER_MOSAIC_WALL",message,grid_.original.id+(wall_axis_==0?"/profile/":"/axial/")+
            std::to_string(wall_));
    }
    static bool on_wall(const AlgebraicCellSupport& support,RectangleEdge side){
        return std::find(support.request_edges.begin(),support.request_edges.end(),side)!=support.request_edges.end();
    }
    WallInventory inventory(const AlgebraicPartition& partition,bool upper,AlgebraicJointWorkspace& workspace){
        WallInventory out;
        const auto side=static_cast<RectangleEdge>(2*wall_axis_+upper);
        const auto varying=1-wall_axis_;
        for(const auto& support:partition.supports()){
            charge_node();
            if(!on_wall(support,side))continue;
            keep(1);
            if(support.point)out.points.push_back(support.stratum);
            else if(support.arc&&support.arc->vertical==(wall_axis_==0))out.arcs.push_back(support.stratum);
            else require(false,"a physical rectangle side contains only points and arcs that follow its tangent axis");
        }
        const auto& lookup=partition.supports();
        std::sort(out.points.begin(),out.points.end(),[&](auto a,auto b){
            charge_comparison();
            return curve_view_internal::accept(workspace.compare_coordinates(*lookup[a].point,varying,*lookup[b].point,varying))<0;
        });
        require(out.points.size()>=2&&out.arcs.size()+1==out.points.size()&&
            on_wall(lookup[out.points.front()],static_cast<RectangleEdge>(2*varying))&&
            on_wall(lookup[out.points.back()],static_cast<RectangleEdge>(2*varying+1)),
            "each side must supply the complete closed physical line between its true tangent limits");
        std::map<std::size_t,std::size_t> outgoing;
        for(auto row:out.arcs){
            charge_node();keep(2);
            require(outgoing.emplace(lookup[row].arc->endpoints[0],row).second,"one finite wall point has two outgoing tangent arcs");
        }
        for(std::size_t i=0;i<out.arcs.size();++i){
            charge_node();const auto arc=outgoing.find(out.points[i]);
            require(arc!=outgoing.end()&&lookup[arc->second].arc->endpoints[1]==out.points[i+1],
                "adjacent exact wall vertices need one complete finite interval without a gap or overlap");
            out.arcs[i]=arc->second;
        }
        return out;
    }
    void equal_signs(const StratifiedCell& a,const StratifiedCell& b)const{
        require(a.dimension==b.dimension&&std::equal(a.signs.begin(),a.signs.end(),b.signs.begin(),b.signs.end(),
            [](const auto& x,const auto& y){charge_comparison();return x.trace==y.trace&&x.sign==y.sign;}),
            "coincident actual wall strata must retain the same original restrictions on both sides");
    }
    void join(std::size_t lower,std::size_t upper,unsigned axis,std::size_t knot){
        wall_axis_=axis;const auto physical_axis=axes_[axis],varying=1-static_cast<int>(axis);
        wall_=grid_.original.first_cell[physical_axis]+static_cast<std::int64_t>(knot);
        const auto& low=result_.strips[lower];auto& high=result_.strips[upper];
        AlgebraicJointWorkspace workspace(work_,low.partition.request());
        const auto a=inventory(low.partition,true,workspace);
        const auto b=inventory(high.partition,false,workspace);
        require(a.points.size()==b.points.size(),"the adjacent physical windows have different exact wall subdivisions");
        keep(6+3*(a.points.size()+a.arcs.size()));
        CoupledMosaicJoin result{physical_axis,wall_,{lower,upper},{},{}};
        const auto share=[&](std::size_t first,std::size_t second){
            equal_signs(low.partition.strata()[first],high.partition.strata()[second]);
            const auto canonical=low.canonical[first];
            require(canonical&&(!high.canonical[second]||high.canonical[second]==canonical),
                "the same physical corner must keep its canonical identity through either prior wall");
            high.canonical[second]=canonical;
            return CoupledMosaicAtom{*canonical,{first,second}};
        };
        for(std::size_t i=0;i<a.points.size();++i){
            charge_comparison();
            require(curve_view_internal::accept(workspace.compare_coordinates(*low.partition.supports()[a.points[i]].point,varying,
                *high.partition.supports()[b.points[i]].point,varying))==0,"the two sides have unequal finite tangent endpoints");
            result.points.push_back(share(a.points[i],b.points[i]));
        }
        for(std::size_t i=0;i<a.arcs.size();++i)result.arcs.push_back(share(a.arcs[i],b.arcs[i]));
        result_.joins.push_back(std::move(result));
    }
};

} // namespace

Result<CoupledFiberMosaic> build_coupled_fiber_mosaic_with_work(const CoupledSectionProof& proof,const ExactGridDescriptor& grid,
    const MaterialTopologyLimits& limits,AnalysisWork& work,CoupledAxialWindows axial_windows){
    try{
        AnalysisScope scope(work);
        if(grid.cell_count>limits.maximum_cells)fail("TOPOLOGY_CELL_BUDGET","profile mosaic exceeds the physical cell limit",grid.original.id);
        geometry_internal::Ledger ledger(work);auto& w=ledger.w;
        std::array<bool,3> used{};
        for(auto axis:proof.axes){
            if(axis<0||axis>2||used[axis])fail("COUPLED_FIBER_MOSAIC_GRID","the source proof needs distinct physical axes",grid.original.id);
            used[axis]=true;
            const auto& edges=grid.exact_edges[axis];
            w.comparison();w.comparison();
            if(edges.size()<2||edges.size()-1!=grid.cell_shape[axis]||edges.size()!=grid.original.edges[axis].size()||
                w.derived(edges.front())!=w.derived(proof.lower[axis])||w.derived(edges.back())!=w.derived(proof.upper[axis]))
                fail("COUPLED_FIBER_MOSAIC_GRID","the actual physical grid must cover the certified source box",grid.original.id);
        }
        const auto [root,profile,axial]=proof.axes;
        const auto axial_count=grid.cell_shape[axial],root_count=grid.cell_shape[root];
        if(root_count<2||grid.cell_count%axial_count||grid.cell_count/axial_count%root_count||
            grid.cell_count/axial_count/root_count!=grid.cell_shape[profile])
            fail("COUPLED_FIBER_MOSAIC_GRID","the mosaic requires multiple root intervals and a consistent physical grid",grid.original.id);
        const auto own_axial_cells=axial_windows==CoupledAxialWindows::PhysicalCells;
        if(!own_axial_cells&&axial_count>2)
            fail("COUPLED_FIBER_MOSAIC_GRID","a whole axial window supports at most one internal axial knot",grid.original.id);
        if(!own_axial_cells&&axial_count==2){
            w.comparison();
            if(w.derived(grid.exact_edges[axial][1])!=w.derived(proof.plane.cut))
                fail("COUPLED_FIBER_MOSAIC_GRID","the internal axial knot must coincide with the original source plane",grid.original.id);
        }
        auto sections=coupled_fiber_restrictions(proof,grid,work);
        const auto* axial_knots=own_axial_cells?&grid.original.edges[axial]:nullptr;
        auto rectangles=curve_view_internal::accept(algebraic_rectangles_with_work(proof.definition,std::move(sections.request),
            grid.original.edges[profile],axial_knots,work));
        return success(MosaicBuilder(grid,{profile,axial},limits,work).build(std::move(rectangles),std::move(sections.root_knots)));
    }catch(const Failure& e){return failure<CoupledFiberMosaic>(e);}
}

} // namespace algoplasma::geometry::implicit::detail

// 2026-12-04 19:31 +08:00 | Kunpeng Zhong | create (Codex-assisted)

// 2026-12-04 20:00 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 20:12 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 20:59 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
