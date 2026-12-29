// SPDX-License-Identifier: GPL-3.0-only
#include "topology_detail.hpp"
#include <boost/graph/adjacency_list.hpp>
#include <boost/graph/connected_components.hpp>
#include <algorithm>
#include <exception>
#include <numeric>
#include <set>
#include <thread>

namespace algoplasma::geometry {
using namespace topology_detail;
const std::string& TopologyView::version() const noexcept{return data_->version;}
const std::string& TopologyView::grid_version() const noexcept{return data_->grid_version;}
GeometryKind TopologyView::geometry_kind() const noexcept{return data_->kind;}
TopologyPurpose TopologyView::purpose() const noexcept{return data_->purpose;}
LayerKey TopologyView::layer() const noexcept{return data_->layer;}
const std::vector<CellRecord>& TopologyView::cells() const noexcept{return data_->cells;}
const std::vector<FragmentRecord>& TopologyView::fragments() const noexcept{return data_->fragments;}
const std::vector<FaceRecord>& TopologyView::faces() const noexcept{return data_->faces;}
const std::vector<IncidenceRecord>& TopologyView::incidences() const noexcept{return data_->incidences;}
const std::vector<FeatureRecord>& TopologyView::features() const noexcept{return data_->features;}
const BuildStatistics& TopologyView::statistics() const noexcept{return data_->stats;}
const std::vector<FragmentParent>& LocalDecomposition::fragment_parents() const noexcept{return data_->fragment_parents;}
const std::vector<FaceParent>& LocalDecomposition::face_parents() const noexcept{return data_->face_parents;}
const CellId& LocalDecomposition::root_cell() const noexcept{return data_->root_cell;}
const std::string& LocalDecomposition::path() const noexcept{return data_->path;}
const std::vector<ConvexSupport2>& TopologyAccess::volumes(const TopologyView& v){return v.data_->volume_supports;}
const std::vector<FaceSupport2>& TopologyAccess::faces(const TopologyView& v){return v.data_->face_supports;}
const std::vector<FeatureSupport2>& TopologyAccess::features(const TopologyView& v){return v.data_->feature_supports;}
const std::vector<Box2>& TopologyAccess::boxes(const TopologyView& v){return v.data_->boxes;}
const PreparedGeometry& TopologyAccess::geometry(const TopologyView& v){return v.data_->geometry;}
namespace {
std::vector<Exact> coordinates(const std::vector<std::string>& input) {
    std::vector<Exact> result;
    for(const auto& x:input) {
        result.push_back(take(exact_number(x)));
        if(result.size()>1&&result[result.size()-2]>=result.back())fail("INVALID_GRID","grid edges must be strictly increasing","grid");
    }
    return result;
}
void validate_request(const PreparedGeometry& g,const BuildRequest& r) {
    if(r.topology_version.empty()||r.grid.version.empty())fail("INVALID_VERSION","explicit topology and grid versions required","request");
    if(r.purpose!=TopologyPurpose::FormalLayer||r.layer.ml!=0||r.layer.mg!=0)
        fail("TOPOLOGY_CAPABILITY","only a complete formal ML0/MG0 layer is implemented","request/layer");
    if(r.grid.periodic||r.grid.halo||r.grid.partial_coverage||r.membranes)
        fail("TOPOLOGY_CAPABILITY","periodic, halo, partial coverage and membranes are unsupported","request");
    const auto cap=g.capabilities();
    if(!cap.cartesian2_topology_support&&!cap.full_revolution_rz_topology_support)
        fail("TOPOLOGY_CAPABILITY","requires Cartesian2 or explicitly full-revolution RZ (no sector theta faces)","geometry");
    if(r.threads==0)fail("INVALID_REQUEST","thread count must be positive","request/threads");
    if(r.grid.x.size()<2||r.grid.y.size()<2)fail("INVALID_GRID","both coordinate arrays need two edges","grid");
    auto nx=r.grid.x.size()-1,ny=r.grid.y.size()-1;
    if(nx>r.budget.max_cells/ny)fail("BUDGET_EXHAUSTED","cell count exceeds the request budget","grid");
    auto x=coordinates(r.grid.x);auto y=coordinates(r.grid.y);(void)y;
    if(g.definition().input().coordinates.kind==Coordinates::CylindricalRZ&&x.front()<0)
        fail("INVALID_GRID","RZ radial coordinates must be nonnegative","grid/r");
}
}
Result<TopologySnapshot> build_topology(const PreparedGeometry& g,const BuildRequest& r) {
    try {
        validate_request(g,r);auto nx=r.grid.x.size()-1,ny=r.grid.y.size()-1,n=nx*ny;
        auto threads=static_cast<unsigned>(std::min<std::size_t>(r.threads,n));
        std::vector<PreparedGeometry> contexts;contexts.reserve(threads);
        // Rebuild sequentially; copying PreparedGeometry or Exact operands is not isolation.
        for(unsigned i=0;i<threads;++i)contexts.push_back(take(g.independent_context()));
        std::vector<std::optional<CellWork>> cells(n);std::vector<std::exception_ptr> errors(n);
        auto worker=[&](unsigned thread) {
          try {
            // Raw canonical/input strings are immutable. All lazy numbers and boxes are built
            // inside this worker, independent of every other worker's grid and geometry operands.
            auto x=coordinates(r.grid.x),y=coordinates(r.grid.y);
            for(std::size_t task=thread;task<n;task+=threads) {
                auto k=r.reverse_cell_order?n-1-task:task;auto i=k%nx,j=k/nx;
                try{cells[k]=partition_cell(contexts[thread],{x[i],y[j],x[i+1],y[j+1]},r.budget);}
                catch(...){errors[k]=std::current_exception();}
            }
          } catch(...) {
            auto k=r.reverse_cell_order?n-1-thread:thread;errors[k]=std::current_exception();
          }
        };
        if(threads==1)worker(0);
        else {
            std::vector<std::thread> pool;pool.reserve(threads);
            try{for(unsigned i=0;i<threads;++i)pool.emplace_back(worker,i);}
            catch(...){for(auto& t:pool)t.join();throw;}
            for(auto& t:pool)t.join();
        }
        std::vector<Diagnostic> diagnostics;
        for(std::size_t k=0;k<n;++k)if(errors[k])try{std::rethrow_exception(errors[k]);}
            catch(const Failure& e){auto d=e.diagnostic;d.location="cell/"+std::to_string(k)+"/"+d.location;diagnostics.push_back(std::move(d));}
        if(!diagnostics.empty())return {std::nullopt,std::move(diagnostics)};
        std::vector<CellWork> work;std::vector<CellId> ids;std::size_t pieces=0;
        for(std::size_t k=0;k<n;++k) {
            if(!cells[k])fail("BACKEND_RESULT","cell task returned no result","cell/"+std::to_string(k));
            pieces+=cells[k]->pieces.size();
            if(pieces>r.budget.max_total_pieces)fail("BUDGET_EXHAUSTED","total convex-piece budget exceeded","grid");
            work.push_back(std::move(*cells[k]));
            ids.push_back({packed(r.grid.version)+"ML0MG0C"+std::to_string(k%nx)+","+std::to_string(k/nx)});
        }
        auto result=assemble(g,std::move(work),ids,r.topology_version,r.grid.version,r.layer,TopologyPurpose::FormalLayer);
        result->stats.threads=threads;validate_storage(*result);
        return {TopologySnapshot(std::move(result)),{}};
    }catch(const Failure& f){return bad<TopologySnapshot>(f);}
}
Result<LocalDecomposition> subdivide(const TopologySnapshot& p,std::size_t cell,const SubdivisionRequest& r) {
    try{return {LocalDecomposition(subdivide_storage(p.data_,cell,r)),{}};}
    catch(const Failure& f){return bad<LocalDecomposition>(f);}
}
Result<LocalDecomposition> subdivide(const LocalDecomposition& p,std::size_t block,const SubdivisionRequest& r) {
    try{return {LocalDecomposition(subdivide_storage(p.data_,block,r)),{}};}
    catch(const Failure& f){return bad<LocalDecomposition>(f);}
}
Result<MaterialComponents> material_components(const TopologyView& v,const MaterialId& material,
                              const std::optional<std::vector<std::size_t>>& cells) {
    try {
        const auto& declared=TopologyAccess::geometry(v).definition().input().materials;
        if(std::find(declared.begin(),declared.end(),material)==declared.end())fail("UNKNOWN_MATERIAL","query material is not declared",material.value);
        std::vector<bool> allowed(v.cells().size(),!cells);
        if(cells)for(auto c:*cells){if(c>=allowed.size())fail("NEED_SOURCE_DATA","requested cell is outside the available view",std::to_string(c));allowed[c]=true;}
        using Graph=boost::adjacency_list<boost::vecS,boost::vecS,boost::undirectedS>;
        Graph graph(v.fragments().size());std::vector<bool> selected(v.fragments().size(),false);
        for(std::size_t i=0;i<selected.size();++i)selected[i]=allowed[v.fragments()[i].cell]&&v.fragments()[i].material==material;
        for(const auto& f:v.faces())if(f.role==FaceRole::OrdinaryChannel&&f.sides[0].kind==SideKind::Fragment&&f.sides[1].kind==SideKind::Fragment)
            if(selected[f.sides[0].index]&&selected[f.sides[1].index])boost::add_edge(f.sides[0].index,f.sides[1].index,graph);
        std::vector<std::size_t> labels(selected.size());boost::connected_components(graph,labels.data());
        MaterialComponents result;result.labels.resize(selected.size());std::map<std::size_t,std::size_t> compact;
        for(std::size_t i=0;i<selected.size();++i)if(selected[i]) {
            auto [it,inserted]=compact.emplace(labels[i],compact.size());(void)inserted;result.labels[i]=it->second;
        }
        result.count=compact.size();return {std::move(result),{}};
    }catch(const Failure& f){return bad<MaterialComponents>(f);}
}
Result<bool> validate_topology(const TopologyView& v) {
    try{validate_storage(*v.data_);return {true,{}};}catch(const Failure& f){return bad<bool>(f);}
}
std::string TopologyView::semantic_signature() const {
    const auto& s=*data_;std::string out="AlgoPlasmaTopology2-v1"+packed(s.version)+packed(s.grid_version)+std::to_string(static_cast<int>(s.kind))+std::to_string(static_cast<int>(s.purpose));
    for(const auto& c:s.cells)out+="C"+packed(c.id.value);
    for(std::size_t i=0;i<s.fragments.size();++i) {
        const auto& f=s.fragments[i];out+="F"+packed(f.id.value)+packed(f.material.value);
        for(const auto& r:f.regions)out+="R"+packed(r.value);
        for(auto p:f.supports)out+="V"+packed(polygon_key(s.volume_supports[p].vertices))+packed(s.volume_supports[p].region.region.value);
        if(s.parent)out+="P"+packed(s.fragment_parents[i].parent.value)+packed(s.fragment_parents[i].root.value);
    }
    for(const auto& f:s.faces) {
        out+="G"+packed(f.id.value)+std::to_string(static_cast<int>(f.role))+packed(f.grid_support);
        for(const auto& side:f.sides)out+=std::to_string(static_cast<int>(side.kind))+packed(side.entity)+packed(side.material.value)+std::to_string(side.sigma);
        for(const auto& tag:f.surfaces)out+="T"+packed(tag.value);
        for(auto p:f.supports) {
            const auto& a=s.face_supports[p];out+="S"+packed(point_key(a.first))+packed(point_key(a.second));
            out+=a.positive_grid_axis?std::to_string(static_cast<int>(*a.positive_grid_axis)):"E";
            for(const auto& use:a.interface_uses) {
                out+="U"+packed(use.use.value)+packed(use.expression.value)+packed(use.negative.region.value)+packed(use.positive.region.value);
                for(const auto& branch:use.active)out+=packed(branch.source.value)+std::to_string(branch.orientation);
            }
            if(s.parent) {
                const auto& m=s.face_parents[p];out+="M"+std::to_string(static_cast<int>(m.origin));
                out+=packed(m.parent?m.parent->value:"")+packed(m.root?m.root->value:"")+std::to_string(m.parent_direction)+std::to_string(m.root_direction);
                out+=packed(m.parent_support?std::to_string(*m.parent_support):"")+packed(m.root_support?std::to_string(*m.root_support):"");
            }
        }
    }
    for(const auto& feature:s.features) {
        out+="X"+std::to_string(static_cast<int>(feature.kind));for(const auto& p:s.feature_supports[feature.support].points)out+=packed(point_key(p));
        for(auto f:feature.fragments)out+="f"+std::to_string(f);
        for(auto f:feature.faces)out+="g"+std::to_string(f);
    }
    return out;
}
} // namespace algoplasma::geometry

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
