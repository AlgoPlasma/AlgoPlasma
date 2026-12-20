// SPDX-License-Identifier: GPL-3.0-only
#include "hierarchy_ml_detail.hpp"
#include <algorithm>
#include <limits>
#include <set>

namespace algoplasma::geometry::implicit::detail {
namespace {
void required(bool valid,const char* code,const char* message,const std::string& location) {
    if(!valid)fail(code,message,location);
}

std::int64_t shifted(std::int64_t first,std::size_t length,const std::string& location) {
    const auto cap=std::numeric_limits<std::int64_t>::max();
    required(length<=static_cast<std::size_t>(cap)&&first<=cap-static_cast<std::int64_t>(length),
        "ML_GRID_INDEX","physical axis indices exceed the signed index domain",location);
    return first+static_cast<std::int64_t>(length);
}

bool subset(const GridCellRange& scope,const GridCellRange& full) {
    for(std::size_t a=0;a<3;++a)
        if(scope.lower[a]<full.lower[a]||scope.upper[a]>full.upper[a]||scope.lower[a]>=scope.upper[a])return false;
    return true;
}

void validate_grid_layer(const CartesianGrid3& grid,LayerKey level,bool fine){
    required(ml_same_layer(grid.layer,level)&&!grid.periodic&&(!grid.halo||fine),"ML_GRID_LAYER",
        "static ML requires the actual adjacent MG0 Cartesian hosts and explicit effective cells",grid.id);
}
LayerKey fine_layer(const CartesianGrid3& coarse){
    const auto layer=coarse.layer;
    required(layer.mg==0&&layer.ml<std::numeric_limits<unsigned>::max(),"ML_GRID_LAYER",
        "the actual coarse Cartesian host must be MG0 and have a representable next ML layer",coarse.id);
    return {layer.ml+1,0};
}
MLGrid validate_grid(const CartesianGrid3& grid,LayerKey level,bool fine,std::size_t maximum_cells,geometry_internal::Work& w) {
    validate_grid_layer(grid,level,fine);
    required(!grid.id.empty()&&!grid.version.empty()&&grid.id.size()<=256&&grid.version.size()<=256,
        "ML_GRID_ID","bounded nonempty grid and background version are required",grid.id);
    MLGrid result{&grid,{grid.first_cell,{}},{}};
    for(std::size_t a=0;a<3;++a){
        const auto& supplied=grid.edges[a];
        required(supplied.size()>=2,"ML_GRID_EDGES","physical axis needs at least two original knots",grid.id);
        const auto cells=supplied.size()-1;
        required(cells<=maximum_cells,"ML_CELL_BUDGET","tensor-cell count exceeds its quota",grid.id);
        maximum_cells/=cells;
        result.range.upper[a]=shifted(grid.first_cell[a],cells,grid.id);
    }
    for(std::size_t a=0;a<3;++a){
        const auto& supplied=grid.edges[a];
        auto& edges=result.exact_edges[a];
        charge_record(supplied.size());
        edges.reserve(supplied.size());
        for(const auto& edge:supplied){
            charge_node();
            auto exact=geometry_internal::decimal_number(edge,w);
            charge_comparison();
            required(edges.empty()||edges.back()<exact,"ML_GRID_ORDER","original Cartesian knots must be strictly increasing",grid.id);
            edges.push_back(std::move(exact));
        }
    }
    return result;
}

HierarchyIndex first_child(const MLGrid& coarse,const MLGrid& fine,const HierarchyIndex& parent,
    const std::array<std::size_t,3>& ratio) {
    HierarchyIndex result;
    const auto location=hierarchy_cell_location(*coarse.declaration,parent);
    for(std::size_t a=0;a<3;++a){
        const auto& edges=fine.exact_edges[a];
        const auto& expected_low=coarse.edge(a,parent[a]);
        const auto& expected_high=coarse.edge(a,parent[a]+1);
        const auto k=std::lower_bound(edges.begin(),edges.end(),expected_low,[](const auto& left,const auto& right){
            charge_comparison();
            return left<right;
        });
        required(k!=edges.end()&&*k==expected_low,"ML_CHILD_ALIGNMENT","fine grid has no actual edge at the parent lower knot",location);
        const auto offset=static_cast<std::size_t>(k-edges.begin());
        required(ratio[a]<edges.size()-offset&&edges[offset+ratio[a]]==expected_high,
            "ML_CHILD_ALIGNMENT","fine grid does not span this parent with the specified integer ratio",location);
        result[a]=shifted(fine.range.lower[a],offset,location);
    }
    return result;
}
}

std::string hierarchy_cell_location(const CartesianGrid3& grid,const HierarchyIndex& index) {
    return grid.id+"/"+grid.version+"/"+std::to_string(grid.layer.ml)+"/"+std::to_string(grid.layer.mg)+"/"+
        std::to_string(index[0])+"/"+std::to_string(index[1])+"/"+std::to_string(index[2]);
}
bool ml_contains(const GridCellRange& range,const HierarchyIndex& index) noexcept {
    for(std::size_t a=0;a<3;++a)if(index[a]<range.lower[a]||index[a]>=range.upper[a])return false;
    return true;
}
bool ml_same_layer(LayerKey a,LayerKey b) noexcept {
    return a.ml==b.ml&&a.mg==b.mg;
}
const geometry_internal::Q& MLGrid::edge(std::size_t axis,std::int64_t index)const {
    return exact_edges[axis].at(static_cast<std::size_t>(index-range.lower[axis]));
}
CartesianGrid3 MLGrid::native_block(const GridCellRange& block)const {
    if(!subset(block,range))fail("ML_BLOCK_RANGE","native block lies outside its allocated grid",declaration->id);
    CartesianGrid3 result{declaration->id,declaration->version,{},{},block.lower,false,false};
    for(std::size_t a=0;a<3;++a){
        const auto first=block.lower[a]-range.lower[a];
        const auto last=block.upper[a]-range.lower[a];
        const auto& edges=declaration->edges[a];
        for(auto i=first;i<=last;++i){charge_node();charge_record(1+edges[static_cast<std::size_t>(i)].size());}
        result.edges[a].assign(edges.begin()+first,edges.begin()+last+1);
    }
    return result;
}

namespace {
HierarchyIndex enclosing_parent(const MLLayout& layout,const HierarchyIndex& child){
    HierarchyIndex parent;
    for(unsigned axis=0;axis<3;++axis){
        charge_node();
        const auto& edges=layout.coarse.exact_edges[axis];
        const auto& low=layout.fine.edge(axis,child[axis]);
        const auto& high=layout.fine.edge(axis,child[axis]+1);
        const auto upper=std::upper_bound(edges.begin(),edges.end(),low,
            [](const auto& left,const auto& right){charge_comparison();return left<right;});
        charge_comparison();
        if(upper==edges.begin()||upper==edges.end()||high>*upper)
            fail("ML_CHILD_ALIGNMENT","effective fine cell must lie within one actual parent",
                hierarchy_cell_location(*layout.fine.declaration,child));
        parent[axis]=layout.coarse.range.lower[axis]+static_cast<std::int64_t>(upper-edges.begin()-1);
    }
    return parent;
}

MLLayout validate_cell_coverage(const StaticMLLayoutView& view,const MaterialTopologyLimits& limits,MLGrid coarse,MLGrid fine,
    bool infer_parents=false,bool infer_direct=false){
    MLLayout result{std::move(coarse),std::move(fine),{},{},{},{view.fine_valid.upper,view.fine_valid.lower}};
    required(subset(view.fine_valid,result.fine.range),"ML_FINE_VALID_RANGE","effective fine block is outside its allocation",view.fine.id);
    const bool whole_allocation=view.fine_valid.lower==result.fine.range.lower&&view.fine_valid.upper==result.fine.range.upper;
    if(view.fine.halo&&!view.fine_inventory)
        required(!whole_allocation,
            "ML_FINE_HALO_SCOPE","declared fine ghost storage requires a smaller effective physical window",view.fine.id);
    required(std::any_of(view.refinement_ratio.begin(),view.refinement_ratio.end(),[](auto r){return r>1;}),
        "ML_RATIO","at least one axis must truly refine",view.fine.id);
    for(const auto r:view.refinement_ratio)
        required(r>0,"ML_RATIO","all refinement ratios must be positive",view.fine.id);
    if(!infer_parents)
        required(!view.covered_parents.empty()&&view.covered_parents.size()<=limits.maximum_cells,
            "ML_COVERED_PARENTS","layout must supply bounded explicit covered coarse cells",view.coarse.id);

    std::set<HierarchyIndex> effective;
    if(view.fine_inventory){
        required(view.fine_inventory->size()<=limits.maximum_cells,"ML_CELL_BUDGET","fine validity inventory exceeds its quota",view.fine.id);
        std::set<HierarchyIndex> declared;
        for(const auto& row:*view.fine_inventory){
            charge_node();
            const auto location=hierarchy_cell_location(view.fine,row.index);
            required(ml_contains(result.fine.range,row.index),"ML_CHILD_SCOPE","fine inventory index is outside its allocation",location);
            charge_record();
            required(declared.insert(row.index).second,"ML_CHILD_DUPLICATE","fine validity row is duplicated",location);
            if(row.effective){
                required(ml_contains(view.fine_valid,row.index),"ML_CHILD_SCOPE","effective child lies outside the valid physical window",location);
                charge_record();
                effective.insert(row.index);
            }
        }
        if(view.fine.halo&&whole_allocation){
            // validate_grid proved that this tensor capacity fits size_t.
            std::size_t allocation=1;
            for(std::size_t axis=0;axis<3;++axis)allocation*=view.fine.edges[axis].size()-1;
            required(effective.size()<allocation,"ML_FINE_HALO_SCOPE",
                "declared fine ghost storage requires cells outside the effective physical set",view.fine.id);
        }
    }

    const auto cover_parent=[&](const auto& parent){
        charge_node();
        const auto location=hierarchy_cell_location(view.coarse,parent);
        required(ml_contains(result.coarse.range,parent),"ML_PARENT_SCOPE","covered coarse index is outside its physical grid",location);
        const auto first=first_child(result.coarse,result.fine,parent,view.refinement_ratio);
        charge_record();
        required(result.covered.emplace(parent,first).second,"ML_PARENT_DUPLICATE","covered coarse index is listed twice",location);
        GridCellRange children{first,{}};
        for(std::size_t a=0;a<3;++a){
            children.upper[a]=shifted(first[a],view.refinement_ratio[a],location);
            result.fine_bounds.lower[a]=std::min(result.fine_bounds.lower[a],children.lower[a]);
            result.fine_bounds.upper[a]=std::max(result.fine_bounds.upper[a],children.upper[a]);
        }
        visit_ml_cells(children,[&](const auto& child){
            required(ml_contains(view.fine_valid,child)&&(!view.fine_inventory||effective.count(child)),
                "ML_CHILD_MISSING","complete parent coverage requires the named effective fine child",
                location+" from "+hierarchy_cell_location(view.fine,child));
            charge_record();
            required(result.fine_parent.emplace(child,parent).second,"ML_CHILD_DUPLICATE","two covered parents claim the same fine child",location);
        });
    };
    if(infer_parents){
        std::set<HierarchyIndex> parents;
        for(const auto& child:effective){
            charge_node();
            const auto parent=enclosing_parent(result,child);
            const auto position=parents.lower_bound(parent);
            if(position!=parents.end()&&*position==parent)continue;
            charge_record();
            parents.emplace_hint(position,parent);
        }
        for(const auto& parent:parents)cover_parent(parent);
    }else for(const auto& parent:view.covered_parents)cover_parent(parent);
    const auto require_parent=[&](const auto& child){
        required(result.fine_parent.count(child),"ML_CHILD_WITHOUT_PARENT","effective fine cell has no declared fully covered parent",
            hierarchy_cell_location(view.fine,child));
    };
    if(view.fine_inventory){
        for(const auto& child:effective){charge_node();require_parent(child);}
    }else visit_ml_cells(view.fine_valid,require_parent);

    for(const auto& block:view.coarse_direct_blocks){
        charge_node();
        required(subset(block,result.coarse.range),"ML_BLOCK_RANGE","direct coarse block lies outside its grid",view.coarse.id);
        visit_ml_cells(block,[&](const auto& cell){
            const auto location=hierarchy_cell_location(view.coarse,cell);
            required(!result.covered.count(cell),"ML_BLOCK_COVERED","a direct coarse block intersects a covered cell",location);
            charge_record();
            required(result.direct.insert(cell).second,"ML_BLOCK_OVERLAP","two direct blocks claim the same coarse cell",location);
        });
    }
    visit_ml_cells(result.coarse.range,[&](const auto& cell){
        if((infer_parents||infer_direct)&&!result.covered.count(cell)){
            charge_record();
            result.direct.insert(cell);
            return;
        }
        required(result.covered.count(cell)||result.direct.count(cell),"ML_BLOCK_MISSING","an uncovered coarse cell has no direct block",
            hierarchy_cell_location(view.coarse,cell));
    });
    return result;
}
}
MLLayout validate_ml_layout(const StaticMLLayoutView& view,const MaterialTopologyLimits& limits,geometry_internal::Work& w) {
    const auto next=fine_layer(view.coarse);
    auto coarse=validate_grid(view.coarse,view.coarse.layer,false,limits.maximum_cells,w);
    auto fine=validate_grid(view.fine,next,true,limits.maximum_cells,w);
    return validate_cell_coverage(view,limits,std::move(coarse),std::move(fine));
}
CartesianGrid3 cartesian_ml_crop(const CartesianGrid3& grid,const GridCellRange& box,geometry_internal::Work& w){
    GridCellRange allocation{grid.first_cell,{}};
    for(unsigned a=0;a<3;++a)allocation.upper[a]=shifted(grid.first_cell[a],grid.edges[a].size()-1,grid.id);
    auto result=MLGrid{&grid,allocation,{}}.native_block(box);
    result.layer=grid.layer;
    w.record(1+grid.id.size()+grid.version.size());
    return result;
}

CartesianMLStackPlan validate_cartesian_ml_stack(const std::vector<CartesianGrid3>& grids,
    const std::vector<CartesianMLCoverageView>& inventories,const MaterialTopologyLimits& limits,geometry_internal::Work& w){
    required(grids.size()>=2&&inventories.size()==grids.size()-1,"ML_STACK_LEVEL_COUNT",
        "a stack needs actual adjacent hosts and one inventory per pair","Cartesian ML stack");
    CartesianMLStackPlan plan{};
    w.record(grids.size());w.record(w.product(2,inventories.size()));
    plan.effective.reserve(grids.size());
    plan.adjacent.reserve(inventories.size());
    plan.bands.reserve(inventories.size());
    const auto whole=validate_grid(grids.front(),grids.front().layer,false,limits.maximum_cells,w);
    plan.effective.push_back(cartesian_ml_crop(grids.front(),whole.range,w));
    for(std::size_t rank=0;rank<inventories.size();++rank){
        const auto& coarse=plan.effective[rank];
        const auto& fine=grids[rank+1];
        const auto& inventory=inventories[rank];
        auto c=validate_grid(coarse,coarse.layer,false,limits.maximum_cells,w);
        auto f=validate_grid(fine,fine.layer,true,limits.maximum_cells,w);
        required(inventory.fine_inventory.size()<=limits.maximum_cells,"ML_CELL_BUDGET","fine validity inventory exceeds its quota",fine.id);
        GridCellRange valid{f.range.upper,f.range.lower};
        std::size_t effective_count=0;
        for(const auto& child:inventory.fine_inventory){
            charge_node();
            if(!child.effective)continue;
            const auto location=hierarchy_cell_location(fine,child.index);
            required(ml_contains(f.range,child.index),"ML_CHILD_SCOPE","fine inventory index is outside its allocation",location);
            ++effective_count;
            for(unsigned a=0;a<3;++a){
                valid.lower[a]=std::min(valid.lower[a],child.index[a]);
                valid.upper[a]=std::max(valid.upper[a],child.index[a]+1);
            }
        }
        required(effective_count!=0,"ML_FINE_VALID_RANGE","an actual stack host needs a nonempty effective window",fine.id);
        const auto use_blocks=[&]{
            // The inferred descriptors keep the caller's physical grids.
            c.declaration=&grids.front();
            const StaticMLLayoutView view{grids.front(),fine,valid,inventory.refinement_ratio,{},{},&inventory.fine_inventory};
            validate_grid_layer(fine,fine_layer(coarse),true);
            plan.blocks=validate_cell_coverage(view,limits,std::move(c),std::move(f),true);
        };
        GridCellRange covered;
        for(unsigned a=0;a<3;++a){
            const auto start=c.exact_edges[a].begin(),end=c.exact_edges[a].end();
            const auto locate=[&](std::int64_t index)->std::optional<std::int64_t>{
                const auto& wanted=f.edge(a,index);
                const auto found=std::lower_bound(start,end,wanted,[](const auto& x,const auto& y){charge_comparison();return x<y;});
                if(found==end||*found!=wanted){
                    if(grids.size()==2)return std::nullopt;
                    fail("ML_CHILD_ALIGNMENT","fine effective end is not a real edge of its active parent",
                        fine.id+"/axis/"+std::to_string(a)+"/edge/"+std::to_string(index));
                }
                return shifted(c.range.lower[a],static_cast<std::size_t>(found-start),fine.id);
            };
            const auto lower=locate(valid.lower[a]);
            const auto upper=lower?locate(valid.upper[a]):std::nullopt;
            if(!upper){
                // A shortened active bounding box can still have a complete
                // allocated parent span. Validate its children individually.
                use_blocks();
                return plan;
            }
            covered.lower[a]=*lower;covered.upper[a]=*upper;
        }
        std::vector<GridCellRange> direct;
        if(!plan.nested_blocks&&rank==0){
            plan.axis=3;
            auto band=c.range;
            bool rectangular_end=true;
            for(unsigned a=0;a<3;++a){
                const auto lower=covered.lower[a]==c.range.lower[a];
                const auto upper=covered.upper[a]==c.range.upper[a];
                if(lower&&upper)continue;
                if(plan.axis!=3||lower==upper){
                    rectangular_end=false;
                    break;
                }
                plan.axis=a;
                plan.fine_high=upper;
                if(upper)band.upper[a]=covered.lower[a];
                else band.lower[a]=covered.upper[a];
            }
            if(grids.size()==2){
                std::size_t window_cells=1;
                for(unsigned a=0;a<3;++a)window_cells*=static_cast<std::size_t>(valid.upper[a]-valid.lower[a]);
                if(!rectangular_end||plan.axis==3||effective_count!=window_cells){
                    use_blocks();
                    return plan;
                }
            }
            if(!rectangular_end||plan.axis>=3){
                plan.nested_blocks=true;
            }else{
                w.record();direct.push_back(band);
            }
        }else if(!plan.nested_blocks&&(covered.lower!=c.range.lower||covered.upper!=c.range.upper)){
            auto band=c.range;
            bool same_end=true;
            for(unsigned a=0;a<3;++a){
                if(a!=plan.axis){
                    same_end=same_end&&covered.lower[a]==c.range.lower[a]&&covered.upper[a]==c.range.upper[a];
                }else if(plan.fine_high){
                    same_end=same_end&&covered.upper[a]==c.range.upper[a]&&covered.lower[a]>c.range.lower[a];
                    band.upper[a]=covered.lower[a];
                }else{
                    same_end=same_end&&covered.lower[a]==c.range.lower[a]&&covered.upper[a]<c.range.upper[a];
                    band.lower[a]=covered.upper[a];
                }
            }
            if(!same_end){
                plan.nested_blocks=true;
            }else{
                w.record();
                direct.push_back(band);
            }
        }
        std::vector<HierarchyIndex> parents;
        visit_ml_cells(covered,[&](const auto& cell){w.record();parents.push_back(cell);});
        const StaticMLLayoutView view{coarse,fine,valid,inventory.refinement_ratio,parents,direct,&inventory.fine_inventory};
        // Both exact descriptors were already parsed to locate this effective
        // window. Check the adjacent layer and all actual children before cropping.
        validate_grid_layer(fine,fine_layer(coarse),true);
        plan.adjacent.push_back(validate_cell_coverage(view,limits,std::move(c),std::move(f),false,plan.nested_blocks));
        plan.bands.push_back({covered,direct.empty()?std::nullopt:std::optional<GridCellRange>(direct.front())});
        plan.effective.push_back(cartesian_ml_crop(fine,valid,w));
    }
    return plan;
}

}

// 2026-12-02 21:01 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 21:35 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 00:34 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 00:39 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 00:42 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 16:58 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 20:02 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 20:07 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-06 15:55 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-06 16:06 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-11 17:40 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 12:21 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 12:29 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
