// SPDX-License-Identifier: GPL-3.0-only
#include "cartesian_faces_detail.hpp"
#include "regular_cell_section.hpp"
#include "regular_double_cap_mother.hpp"
#include <limits>
#include <tuple>
namespace algoplasma::geometry::implicit {
namespace {
auto key(const CellKey& k){return std::tie(k.grid,k.version,k.layer.ml,k.layer.mg,k.index);}
auto key(const GridFaceKey& k){return std::tie(k.grid,k.version,k.layer.ml,k.layer.mg,k.axis,k.fixed_index,k.tangent_index);}
}
bool operator==(const CellKey& a,const CellKey& b){return key(a)==key(b);}bool operator<(const CellKey& a,const CellKey& b){return key(a)<key(b);}
bool operator==(const GridFaceKey& a,const GridFaceKey& b){return key(a)==key(b);}bool operator<(const GridFaceKey& a,const GridFaceKey& b){return key(a)<key(b);}
Result<bool> compatible_grid_descriptors(const ExactGridDescriptor& a,const ExactGridDescriptor& b){try {
    const auto& x=a.original;const auto& y=b.original;
    if(std::tie(x.id,x.version,x.layer.ml,x.layer.mg)!=std::tie(y.id,y.version,y.layer.ml,y.layer.mg))return detail::success(false);
    if(a.exact_edges!=b.exact_edges||a.cell_shape!=b.cell_shape||x.first_cell!=y.first_cell||x.periodic!=y.periodic||x.halo!=y.halo||a.cell_count!=b.cell_count||a.face_count!=b.face_count)
        detail::fail("FACE_GRID_VERSION_MISMATCH","equal grid/version/layer has a different exact descriptor","grid");
    return detail::success(true);
}catch(const detail::Failure& e){return detail::failure<bool>(e);}}
}
namespace algoplasma::geometry::implicit::detail {
namespace {
std::size_t mul(std::size_t a,std::size_t b){if(b&&a>std::numeric_limits<std::size_t>::max()/b)fail("FACE_GRID_SIZE","grid count overflows size_t","grid");return a*b;}
std::size_t add(std::size_t a,std::size_t b){if(a>std::numeric_limits<std::size_t>::max()-b)fail("FACE_GRID_SIZE","grid count overflows size_t","grid");return a+b;}
std::int64_t index(std::int64_t first,std::size_t offset){if(offset>static_cast<std::size_t>(std::numeric_limits<std::int64_t>::max())||first>std::numeric_limits<std::int64_t>::max()-static_cast<std::int64_t>(offset))fail("FACE_GRID_INDEX","signed grid index overflows","grid");return first+static_cast<std::int64_t>(offset);}
std::size_t cell_id(const std::array<std::size_t,3>& p,const std::array<std::size_t,3>& n){return (p[0]*n[1]+p[1])*n[2]+p[2];}
}
ExactGridDescriptor validate_grid(const CheckedDefinition& d,const FaceAssemblyRequest& r,bool has_active_cells) {
    if(!r.worker_count)fail("FACE_WORKERS","worker_count must be positive","grid");
    if(d.input().coordinates!=Coordinates::XYZ)fail("FACE_COORDINATES","face assembly supports XYZ only","grid");
    bool found=false;for(const auto& f:d.input().functions)found|=f.id==r.source;if(!found)fail("FACE_SOURCE","source must be declared","grid");
    if(r.grid.id.empty()||r.grid.version.empty()||r.geometry_version.empty()||r.grid.id.size()>256||r.grid.version.size()>256||r.geometry_version.size()>256)fail("FACE_GRID_ID","bounded nonempty grid and geometry versions are required","grid");
    if(r.grid.periodic||r.grid.halo)fail("FACE_GRID_UNSUPPORTED","periodic and halo grids are unsupported","grid");
    if(r.preferred_cell_axis&&(*r.preferred_cell_axis<0||*r.preferred_cell_axis>2))fail("FACE_AXIS","preferred cell axis must be 0, 1 or 2","grid");
    ExactGridDescriptor out;
    for(int a=0;a<3;++a){if(r.grid.edges[a].size()<2)fail("FACE_GRID_EDGES","each physical axis requires at least two vertices","grid");out.cell_shape[a]=r.grid.edges[a].size()-1;index(r.grid.first_cell[a],out.cell_shape[a]);}
    auto n=out.cell_shape;out.cell_count=mul(mul(n[0],n[1]),n[2]);
    for(int a=0;a<3;++a)out.face_count=add(out.face_count,mul(mul(add(n[a],1),n[(a+1)%3]),n[(a+2)%3]));
    if(!has_active_cells&&(out.cell_count>r.maximum_cells||out.face_count>r.maximum_faces))fail("FACE_GRID_COUNT_BUDGET","grid exceeds request cell/face record limits before construction","grid");
    // This lower bound is checked before any geometry record is allocated.
    if(!has_active_cells&&add(out.cell_count,out.face_count)>r.budget.maximum_records)fail("FACE_GRID_RECORD_BUDGET","grid alone exceeds the parent record quota","grid");
    out.original=r.grid;
    if(r.roi)for(int a=0;a<3;++a)if(r.roi->lower[a]!=r.grid.first_cell[a]||r.roi->upper[a]!=index(r.grid.first_cell[a],n[a]))fail("FACE_ROI_UNSUPPORTED","ROI must cover the entire physical grid","grid");
    for(int a=0;a<3;++a)for(const auto& token:r.grid.edges[a]){
        auto q=original_rational(token,4096);if(!out.exact_edges[a].empty()&&Rational(out.exact_edges[a].back())>=q)fail("FACE_GRID_ORDER","physical vertices must be strictly increasing exact decimals","grid");charge_record();out.exact_edges[a].push_back(text(q));
    }
    return out;
}
bool CartesianCarrierLess::operator()(const CartesianCarrierIndex& a,const CartesianCarrierIndex& b)const{
    charge_comparison();
    return a<b;
}
ActiveCartesianGrid plan_active_cartesian_grid(const FaceAssemblyRequest& r,const ExactGridDescriptor& descriptor,
    const ActiveCartesianCells& supplied){
    if(supplied.empty()||supplied.size()>r.maximum_cells||supplied.size()>descriptor.cell_count)
        fail("FACE_GRID_COUNT_BUDGET","invalid number of active grid cells","active grid");
    ActiveCartesianGrid plan;
    charge_record(add(1,supplied.size()));
    plan.cells.reserve(supplied.size());
    for(const auto& cell:supplied){
        charge_node();
        if(!plan.cells.empty()&&!(plan.cells.back()<cell))
            fail("ML_DIRECT_CELL_ORDER","effective direct cells must be sorted and unique","active grid");
        for(int axis=0;axis<3;++axis)
            if(cell[axis]<r.grid.first_cell[axis]||cell[axis]>=index(r.grid.first_cell[axis],descriptor.cell_shape[axis]))
                fail("ML_DIRECT_CELL_SCOPE","effective direct cell is outside its physical lattice","active grid");
        const auto slot=plan.cells.size();
        plan.cells.push_back(cell);
        for(int axis=0;axis<3;++axis){
            std::array<int,2> tangent{};
            for(int a=0,k=0;a<3;++a)if(a!=axis)tangent[k++]=a;
            for(int upper:{0,1}){
                charge_node();
                const CartesianCarrierIndex key{axis,cell[axis]+upper,{cell[tangent[0]],cell[tangent[1]]}};
                auto place=plan.faces.lower_bound(key);
                if(place==plan.faces.end()||place->first!=key){
                    if(plan.faces.size()>=r.maximum_faces)
                        fail("FACE_GRID_COUNT_BUDGET","active face count exceeds its quota","active grid");
                    charge_record();
                    place=plan.faces.try_emplace(place,key);
                }
                place->second[1-upper]=slot;
            }
            for(int u:{0,1})for(int v:{0,1}){
                charge_node();
                const CartesianCarrierIndex key{axis,cell[axis],{cell[tangent[0]]+u,cell[tangent[1]]+v}};
                const auto place=plan.edges.lower_bound(key);
                if(place!=plan.edges.end()&&*place==key)continue;
                charge_record();
                plan.edges.emplace_hint(place,key);
            }
        }
    }
    return plan;
}
CellKey grid_cell_key(const FacesInput& input,std::size_t id) {
    const auto& r=input.request;const auto& n=input.descriptor.cell_shape;
    if(id>=input.cell_tasks())fail("FACE_CELL_INDEX","cell task is outside the validated grid","cell task");
    if(input.active)return {r.grid.id,r.grid.version,r.grid.layer,input.active->cells[id]};
    auto plane=mul(n[1],n[2]);std::array<std::size_t,3> p{id/plane,(id/n[2])%n[1],id%n[2]};
    return {r.grid.id,r.grid.version,r.grid.layer,{index(r.grid.first_cell[0],p[0]),index(r.grid.first_cell[1],p[1]),index(r.grid.first_cell[2],p[2])}};
}
FaceAssemblyCell grid_cell_with_regular_caps(const FacesInput& input,std::size_t id,AnalysisWork& work,
    FaceAssemblyFailure& failure,SingleSourceMaterialQuota* quota,std::optional<FaceAssemblyCell>* unresolved_root,
    RegularCellCapCache* cache) {
    const auto& r=input.request;const auto& n=input.descriptor.cell_shape;auto key=grid_cell_key(input,id);
    std::array<std::size_t,3> p;
    for(int a=0;a<3;++a)p[a]=static_cast<std::size_t>(key.index[a]-r.grid.first_cell[a]);
    failure.stage="cell";failure.cell=key;failure.face.reset();CellRequest request;request.source=r.source;request.preferred_axis=r.preferred_cell_axis;request.budget=work.budget;
    for(int a=0;a<3;++a){request.lower[a]=r.grid.edges[a][p[a]];request.upper[a]=r.grid.edges[a][p[a]+1];}
    std::optional<RegularCellCapUse> caps;
    if(cache){
        std::array<std::array<bool,2>,3> interior;
        for(int a=0;a<3;++a)interior[a]={p[a]>0,p[a]+1<n[a]};
        caps.emplace(RegularCellCapUse{*cache,key,interior});
    }
    auto cell=cell_with_regular_caps(input.definition,std::move(request),work,quota,caps?&*caps:nullptr);if(!cell){rethrow_numeric_environment_failure(cell.diagnostics);fail(cell.diagnostics.front().code,cell.diagnostics.front().message,"face cell");}
    failure.cell_attempts=cell.value->backend_attempts();
    if(cell.value->completeness()!=LineCompleteness::Complete){
        failure.diagnostics=cell.value->diagnostics();
        if(unresolved_root&&!work.failure&&
           ((failure.diagnostics.size()==1&&failure.diagnostics.front().code=="CELL_MONOTONICITY")||
            regular_double_cap_axis(*cell.value)))
            unresolved_root->emplace(FaceAssemblyCell{id,std::move(key),std::move(*cell.value)});
        fail("FACE_CELL_PARTIAL","a physical cell is incomplete","face cell");
    }
    // The caller owns the single output-record charge, either before a task
    // slot allocation or immediately before serial output growth.
    return {id,std::move(key),std::move(*cell.value)};
}
FaceAssemblyCell grid_cell(const FacesInput& input,std::size_t id,AnalysisWork& work,FaceAssemblyFailure& failure,SingleSourceMaterialQuota* quota,
    std::optional<FaceAssemblyCell>* unresolved_root) {
    return grid_cell_with_regular_caps(input,id,work,failure,quota,unresolved_root,nullptr);
}
std::vector<FaceSeed> grid_faces(const FacesInput& input) {
    const auto count=input.face_tasks();
    charge_record(count);std::vector<FaceSeed> out;out.reserve(count);const auto& r=input.request;const auto& n=input.descriptor.cell_shape;
    if(input.active){
        for(const auto& [carrier,cells]:input.active->faces){
            charge_node();
            const auto& [axis,fixed,tangent]=carrier;
            std::array<int,2> t{};
            for(int a=0,k=0;a<3;++a)if(a!=axis)t[k++]=a;
            const auto offset=[&](int a,std::int64_t i){return static_cast<std::size_t>(i-r.grid.first_cell[a]);};
            const auto& plane=r.grid.edges[axis][offset(axis,fixed)];
            const auto u=offset(t[0],tangent[0]),v=offset(t[1],tangent[1]);
            const auto& eu=r.grid.edges[t[0]];const auto& ev=r.grid.edges[t[1]];
            charge_record(7+r.grid.id.size()+r.grid.version.size()+plane.size()+eu[u].size()+eu[u+1].size()+ev[v].size()+ev[v+1].size());
            out.push_back({{r.grid.id,r.grid.version,r.grid.layer,axis,fixed,tangent},
                {axis,t,plane,{eu[u],ev[v]},{eu[u+1],ev[v+1]}},cells});
        }
        return out;
    }
    for(int axis=0;axis<3;++axis){std::array<int,2> t{};int q=0;for(int a=0;a<3;++a)if(a!=axis)t[q++]=a;
        for(std::size_t v=0;v<=n[axis];++v)for(std::size_t i=0;i<n[t[0]];++i)for(std::size_t j=0;j<n[t[1]];++j){
            FaceSeed f;f.key={r.grid.id,r.grid.version,r.grid.layer,axis,index(r.grid.first_cell[axis],v),{index(r.grid.first_cell[t[0]],i),index(r.grid.first_cell[t[1]],j)}};
            f.chart={axis,t,r.grid.edges[axis][v],{r.grid.edges[t[0]][i],r.grid.edges[t[1]][j]},{r.grid.edges[t[0]][i+1],r.grid.edges[t[1]][j+1]}};
            std::array<std::size_t,3> p{};p[t[0]]=i;p[t[1]]=j;if(v){p[axis]=v-1;f.cells[0]=cell_id(p,n);}if(v<n[axis]){p[axis]=v;f.cells[1]=cell_id(p,n);}out.push_back(std::move(f));
        }
    }
    return out;
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-01 20:08 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-11 18:19 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-11 18:30 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-17 11:00 +0800 | Kunpeng Zhong | edit (Codex-assisted)
