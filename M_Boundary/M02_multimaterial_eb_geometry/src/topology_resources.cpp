// SPDX-License-Identifier: GPL-3.0-only
#include <algoplasma/geometry/topology_resources.hpp>
#include "analysis_preflight.hpp"
#include "implicit_support_detail.hpp"
#include <algorithm>
#include <cstdint>
#include <limits>
#include <optional>
#include <utility>

namespace algoplasma::geometry::implicit {
namespace {
using detail::fail;
using detail::AnalysisRoute;
constexpr auto cap=std::numeric_limits<std::size_t>::max();

void validate_names(const std::string& id,const std::string& grid_version,
                    const std::string& geometry_version,const std::string& version){
    for(const auto* name:{&id,&grid_version,&geometry_version,&version})
        if(name->empty()||name->size()>256)
            fail("TOPOLOGY_INPUT_VERSION","grid id and versions require 1 to 256 bytes","topology resources");
}

std::size_t check_extent(std::size_t count,std::int64_t first){
    constexpr auto last=std::numeric_limits<std::int64_t>::max();
    if(!count)fail("FACE_GRID_EDGES","a physical axis requires two or more edges","topology resources");
    if(count>static_cast<std::size_t>(last)||first>last-static_cast<std::int64_t>(count))
        fail("FACE_GRID_INDEX","signed grid index overflows","topology resources");
    return count;
}

// Read each stored decimal exactly once. This pass uses only a pair of
// rationals and never constructs a physical table or enumerates sectors.
bool check_axis(const std::vector<std::string>& edges,std::size_t& characters,bool radial=false){
    std::optional<detail::Rational> previous;
    bool has_axis=false;
    for(const auto& token:edges){
        if(token.size()>cap-characters)
            fail("FACE_GRID_SIZE","edge character count overflows","topology resources");
        characters+=token.size();
        auto value=detail::original_rational(token,4096);
        if(previous&&value<=*previous)
            fail("FACE_GRID_ORDER","physical edges must strictly increase","topology resources");
        if(radial&&!previous){
            if(value<0)fail("CYLINDRICAL_RADIUS","negative first radial edge","topology resources");
            has_axis=value==0;
        }
        previous=std::move(value);
    }
    return has_axis;
}

std::size_t syntax_size(const CheckedDefinition& field){
    const auto& parsed=detail::SupportAccess::definition(field);
    return parsed.nodes.size()+parsed.logic.size();
}

template<class Policy>
void configure(Policy& policy,AnalysisRoute route,std::array<std::size_t,3> shape,
               std::size_t names,std::size_t characters,std::size_t expression_nodes,bool has_axis=false){
    if(!expression_nodes)
        fail("TOPOLOGY_INPUT_SIZE","expression size must be positive","topology resources");
    const auto estimate=detail::estimate_analysis(route,shape,names,characters,expression_nodes,has_axis);
    if(!estimate)fail("FACE_GRID_SIZE","grid or analysis allowance overflows","topology resources");
    policy.budget=estimate->suggested;

    // Keep the stock headroom per 4096 cells, extended linearly to larger
    // physical domains. All limits are independent of the analysis ledger.
    auto& limits=policy.limits;
    const auto baseline=limits.maximum_cells;
    if(estimate->cells<=baseline)return;
    const auto scale=[&](std::size_t& quota){
        // The stock quotas are exact multiples of the stock cell quota.
        const auto rate=quota/baseline;
        if(rate&&estimate->cells>(cap-1)/rate)
            fail("TOPOLOGY_RESOURCE_SIZE","topology allowance overflows","topology resources");
        quota=std::max(quota,estimate->cells*rate);
    };
    limits.maximum_cells=estimate->cells;
    scale(limits.maximum_fragments);
    scale(limits.maximum_faces);
    scale(limits.maximum_features);
    scale(limits.maximum_incidences);
    scale(limits.maximum_relations);
    scale(limits.maximum_pieces);
    scale(limits.maximum_source_bindings);
    // One source identity has the same bounded encoding on every grid.
    // The source builder rejects an allowance above its 4 MiB maximum.
    // The complete graph signature, in contrast, grows with the mesh.
    scale(limits.maximum_signature_characters);
}
} // namespace

Result<MaterialTopologyRequest> make_topology_request(const CartesianGrid3& grid,
        std::string geometry_version,std::string version,TopologyRoute route,std::size_t nodes)try{
    detail::NumericExecutionScope scope;
    validate_names(grid.id,grid.version,geometry_version,version);
    if(grid.periodic||grid.halo||grid.layer.ml||grid.layer.mg)
        fail("MATERIAL_TOPOLOGY_SCOPE_UNSUPPORTED","requires a nonperiodic physical base grid","topology resources");
    if(route!=TopologyRoute::Connectivity&&route!=TopologyRoute::Snapshot)
        fail("TOPOLOGY_INPUT_ROUTE","unknown Cartesian representation","topology resources");
    std::array<std::size_t,3> shape{};
    std::size_t characters=0;
    for(unsigned a=0;a<3;++a){
        const auto& edges=grid.edges[a];
        shape[a]=check_extent(edges.empty()?0:edges.size()-1,grid.first_cell[a]);
        check_axis(edges,characters);
    }
    MaterialTopologyRequest request;
    const auto path=route==TopologyRoute::Connectivity?AnalysisRoute::Connectivity:AnalysisRoute::Snapshot;
    configure(request,path,shape,grid.id.size()+grid.version.size(),characters,nodes);
    request.grid=grid;
    request.geometry_version=std::move(geometry_version);
    request.version=std::move(version);
    return detail::success(std::move(request));
}catch(const detail::Failure& error){return detail::failure<MaterialTopologyRequest>(error);}

Result<MaterialTopologyOptions> make_topology_options(const CylindricalGridView& grid,
        std::string geometry_version,std::string version,std::size_t nodes)try{
    detail::NumericExecutionScope scope;
    validate_names(grid.id,grid.version,geometry_version,version);
    if(grid.halo)
        fail("CYLINDRICAL_HALO_UNSUPPORTED","requires a physical grid without halo cells","topology resources");
    const auto* turn=std::get_if<FullTurnUniformSectors>(&grid.angular);
    if(!turn)fail("CYLINDRICAL_ANGULAR_LAYOUT_UNSUPPORTED","requires a full turn of equal sectors","topology resources");
    if(!turn->sectors)fail("CYLINDRICAL_SECTORS","at least one sector is required","topology resources");
    const auto& r=grid.radial_edges;
    const auto& z=grid.axial_edges;
    const std::array<std::size_t,3> shape{
        check_extent(r.empty()?0:r.size()-1,grid.first_cell[0]),
        check_extent(turn->sectors,grid.first_cell[1]),
        check_extent(z.empty()?0:z.size()-1,grid.first_cell[2])};
    std::size_t characters=0;
    const bool axis=check_axis(r,characters,true);
    check_axis(z,characters);
    MaterialTopologyOptions options;
    configure(options,AnalysisRoute::Cylinder,shape,grid.id.size()+grid.version.size(),characters,nodes,axis);
    options.geometry_version=std::move(geometry_version);
    options.version=std::move(version);
    return detail::success(std::move(options));
}catch(const detail::Failure& error){return detail::failure<MaterialTopologyOptions>(error);}

Result<MaterialTopologyRequest> make_topology_request(const CartesianGrid3& grid,
        std::string geometry_version,std::string version,const CheckedDefinition& field,TopologyRoute route){
    return make_topology_request(grid,std::move(geometry_version),std::move(version),route,syntax_size(field));
}
Result<MaterialTopologyOptions> make_topology_options(const CylindricalGridView& grid,
        std::string geometry_version,std::string version,const CheckedDefinition& field){
    return make_topology_options(grid,std::move(geometry_version),std::move(version),syntax_size(field));
}
} // namespace algoplasma::geometry::implicit

// 2026-12-26 21:41 +0800 | Kunpeng Zhong | create (Codex-assisted)
