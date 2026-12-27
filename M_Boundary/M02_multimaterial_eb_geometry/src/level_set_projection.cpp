// SPDX-License-Identifier: GPL-3.0-only
#include <algoplasma/geometry/level_set_projection.hpp>
#include "implicit_logic_detail.hpp"
#include "level_set_projection_proof.hpp"
#include "nodal_contract.hpp"
#include "scoped_mpfr_detail.hpp"
#include <cstdint>
#include <utility>

namespace algoplasma::geometry::implicit {
namespace detail::projection {
namespace {
void check_work(const AnalysisWork& work){
    if(work.failure)raise(*work.failure);
}

NodalLevelSet phases(const CheckedDefinition& def,AnalysisWork& work){
    const auto& input=def.input();
    const auto source=unwrap(rule_sources_with_work(def,work));
    check_work(work);
    if(!source.complete||source.sources.size()!=1||input.rules.size()!=2||input.materials.size()!=2)
        fail("PROJECTION_RULES","requires one sign source and two explicit regions and materials","rules");
    NodalLevelSet field;
    field.source=source.sources.front();
    const auto phase=[&](Sign sign,MaterialId& material,RegionTag& region){
        const auto proof=unwrap(interpret_with_work(def,{{field.source,sign,Domain::Valid,{}}},work));
        check_work(work);
        const auto& q=proof.query;
        if(!proof.complete||q.state!=MaterialState::Interior||!q.material||q.confirmed_regions.size()!=1)
            fail("PROJECTION_RULES","each strict sign requires one unambiguous material","rules");
        material=*q.material;
        region=q.confirmed_regions.front();
    };
    phase(Sign::Negative,field.negative,field.negative_region);
    phase(Sign::Positive,field.positive,field.positive_region);
    if(field.negative==field.positive||field.negative_region==field.positive_region)
        fail("PROJECTION_RULES","opposite signs require distinct regions and materials","rules");
    auto tags=unwrap(surfaces_with_work(def,field.source,field.negative,field.positive,work));
    check_work(work);
    if(!tags.complete)fail("PROJECTION_SURFACE","incomplete surface selector evidence","surfaces");
    field.tags=std::move(tags.tags);
    return field;
}

using Axis=std::vector<std::string>;
using Index=std::array<std::size_t,3>;
struct Mesh {
    std::array<const Axis*,3> knots;
    std::array<std::int64_t,3> first;
    std::size_t sectors;
    bool cylindrical() const{return !knots[1];}
};

std::size_t product(std::size_t count,std::size_t extent){
    if(extent>std::numeric_limits<std::size_t>::max()/count)
        fail("FACE_GRID_SIZE","grid index product overflows","level set projection");
    return count*extent;
}

void shape_check(const Mesh& mesh,const MaterialTopologyLimits& limits,Index& shape,
                 std::size_t& nodes,std::size_t& cells){
    nodes=cells=1;
    for(unsigned d=0;d<3;++d){
        const auto* axis=mesh.knots[d];
        if(axis&&axis->size()<2)fail("FACE_GRID_EDGES","two or more knots required","level set projection");
        const auto extent=axis?axis->size()-1:mesh.sectors;
        constexpr auto last=std::numeric_limits<std::int64_t>::max();
        if(!extent||extent>static_cast<std::size_t>(last)||mesh.first[d]>last-static_cast<std::int64_t>(extent))
            fail("FACE_GRID_INDEX","invalid physical grid extent","level set projection");
        shape[d]=axis?extent:1;
        nodes=product(nodes,axis?axis->size():1);
        cells=product(cells,shape[d]);
    }
    if(product(cells,mesh.sectors)>limits.maximum_cells)
        fail("TOPOLOGY_CELL_BUDGET","physical cell quota before sampling","level set projection");
    if(nodes>std::vector<double>{}.max_size()||cells>std::vector<CellProjection>{}.max_size())
        fail("FACE_GRID_SIZE","projection arrays exceed container capacity","level set projection");
}

std::array<std::vector<Bounds>,3> enclose_knots(const Mesh& mesh,LevelSetLattice& binding){
    binding.first=mesh.first;
    binding.sectors=mesh.cylindrical()?mesh.sectors:0;
    std::array<std::vector<Bounds>,3> bounds;
    for(unsigned d=0;d<3;++d){
        const auto* axis=mesh.knots[d];
        if(!axis){bounds[d].push_back({0,0});continue;}
        charge_record(axis->size());
        bounds[d].reserve(axis->size());
        std::optional<Rational> previous;
        for(const auto& token:*axis){
            charge_node();charge_record(token.size());
            auto q=original_rational(token,4096);
            if(previous&&q<=*previous)fail("FACE_GRID_ORDER","strictly increasing edges required","level set projection");
            if(d==0&&mesh.cylindrical()&&q<0)fail("CYLINDRICAL_RADIUS","negative radial edge","level set projection");
            bounds[d].push_back(outward(q,q));
            charge_record();
            binding.coordinates[d].push_back(q);
            previous=std::move(q);
        }
    }
    return bounds;
}

// An uncertain interval never warrants rounding to zero. Reuse the bounded
// one-dimensional exact source route at the original decimal coordinates.
Sign point_sign(const CheckedDefinition& def,const SourceId& source,const Mesh& mesh,
                const Index& index,AnalysisWork& work){
    charge_line_analysis();
    LineBinding line;
    const auto& x=*mesh.knots[0];
    line.lower=x.front();line.upper=x.back();
    for(unsigned d=1;d<3;++d)if(mesh.knots[d])line.fixed[d]=mesh.knots[d]->at(index[d]);
    const auto budget=remaining_line_budget(work);
    const auto restricted=unwrap(restrict_source(def,source,std::move(line),budget));
    LineConsumption used;
    auto sign=sign_at(restricted,original_coordinate(x[index[0]]),used,
                      budget.maximum_evaluations);
    check_work(work);
    // Structural predicates can succeed without a range evaluation. If
    // they cannot, preserve the quota that prevented the fallback.
    if(sign==Sign::Unresolved&&!budget.maximum_evaluations){
        if(!remaining_resource(work,AnalysisResource::Evaluations))charge_evaluation();
        fail("LINE_EVALUATION_BUDGET","range call budget exhausted",source.value);
    }
    return sign;
}

Sample sample(const CheckedDefinition& def,const SourceId& source,const Mesh& mesh,const Index& index,
              const FunctionRange& range,AnalysisWork& work){
    auto sign=range.sign;
    if(sign==Sign::Unresolved)sign=point_sign(def,source,mesh,index,work);
    if(sign==Sign::Zero)return {};
    if(sign==Sign::Unresolved)
        fail("PROJECTION_NODE_SIGN","cannot certify the original sign at this node","node/"+std::to_string(index[0])+
             "/"+std::to_string(index[1])+"/"+std::to_string(index[2]));
    const auto [a,b]=*range.value;
    // For a strict sign in an interval touching zero, even halving a
    // subnormal midpoint can lose that sign. Use the outward endpoint.
    const double value=(a<=0&&b>=0)?(sign==Sign::Positive?b:a):a+(b-a)/2;
    if(!std::isfinite(value)||(sign==Sign::Positive?value<=0:value>=0))
        fail("PROJECTION_NODE_RANGE","no finite sign-preserving sample","level set projection");
    return {value,std::max(span(value,a),span(b,value))};
}

template<class Policy>
LevelSetProjection convert(const CheckedDefinition& def,const Mesh& mesh,const std::string& id,
        const std::string& version,LayerKey layer,const Policy& request,ProjectionQuality quality){
    AnalysisWork work{request.budget,{}};
    AnalysisScope scope(work);
    ScopedMpfrEnvironment mpfr("level set projection","node enclosures require thread-local MPFR state");
    if(!std::isfinite(quality.maximum_error)||quality.maximum_error<0)
        fail("PROJECTION_QUALITY","maximum field error must be finite and nonnegative","level set projection");
    if(request.roi||!request.worker_count)
        fail("PROJECTION_SCOPE","supply the full physical domain and a positive worker count","level set projection");
    for(const auto* key:{&id,&version,&request.geometry_version,&request.version}){
        if(key->empty()||key->size()>256)
            fail("LEVEL_SET_VERSION","supply bounded grid and geometry versions","level set projection");
        charge_record(key->size());
    }
    const auto& parsed=SupportAccess::definition(def);
    const auto count=parsed.nodes.size();
    charge_record(count);
    if(mesh.cylindrical()!=cylindrical_coordinates(def.input().coordinates))
        fail("PROJECTION_COORDINATES","grid and source coordinates disagree","level set projection");
    std::size_t nodes,cells;
    Index shape{};
    shape_check(mesh,request.limits,shape,nodes,cells);
    LevelSetProjection output;
    auto& field=output.field;
    field=phases(def,work);
    bool analytic=true;
    {
        // Only the active rule source matters. Follow its references in
        // the checked DAG without inheriting unrelated named functions.
        const auto root=parsed.roots.at(parsed.functions.at(field.source.value));
        std::vector<bool> live(count);
        live[root]=true;
        for(std::size_t i=root+1;i-- >0;){
            if(!live[i])continue;
            charge_node();
            const auto& node=parsed.nodes[i];
            switch(node.op){
            case Op::Coordinate:
                if(mesh.cylindrical()&&node.coordinate==1)
                    fail("PROJECTION_ANGLE","axisymmetric projection requires an angle-independent field","level set projection");
                break;
            case Op::Number:case Op::Pi:break;
            case Op::Sqrt:case Op::Abs:
                analytic=false;live[node.a]=true;break;
            case Op::Min:case Op::Max:
                analytic=false;
                [[fallthrough]];
            case Op::Add:case Op::Subtract:case Op::Multiply:case Op::Divide:
            case Op::Power:
                live[node.b]=true;
                [[fallthrough]];
            default:live[node.a]=true;
            }
        }
    }
    field.grid_id=id;field.grid_version=version;field.geometry_version=request.geometry_version;field.layer=layer;
    auto lattice=std::make_shared<LevelSetLattice>();
    const auto bounds=enclose_knots(mesh,*lattice);
    field.lattice=std::move(lattice);
    const auto prepared=unwrap(prepare(def));
    auto workspace=prepared.make_workspace();

    charge_record(nodes);charge_record(nodes);charge_record(cells);
    field.values.reserve(nodes);
    std::vector<double> errors;
    errors.reserve(nodes);
    output.cells.reserve(cells);
    Cell cell;
    cell.analytic=analytic;
    cell.active=mesh.cylindrical()?5:7;
    const Index stride{bounds[1].size()*bounds[2].size(),bounds[2].size(),1};
    for(std::size_t i=0;i<bounds[0].size();++i)
    for(std::size_t j=0;j<bounds[1].size();++j)
    for(std::size_t k=0;k<bounds[2].size();++k){
        charge_location();
        const Box point{bounds[0][i],bounds[1][j],bounds[2][k]};
        const auto range=Evidence(cell,workspace,field.source,count).range(point);
        const auto node=sample(def,field.source,mesh,{i,j,k},range,work);
        field.values.push_back(node.value);
        errors.push_back(node.error);
    }
    for(std::size_t i=0;i<shape[0];++i)
    for(std::size_t j=0;j<shape[1];++j)
    for(std::size_t k=0;k<shape[2];++k){
        const Index index{i,j,k};
        for(unsigned d=0;d<3;++d){
            cell.ends[0][d]=bounds[d][index[d]];
            cell.ends[1][d]=bounds[d][index[d]+((cell.active>>d)&1)];
        }
        const auto first=i*stride[0]+j*stride[1]+k;
        for(unsigned vertex=0;vertex<=cell.active;++vertex)if(!(vertex&~cell.active)){
            auto p=first;
            for(unsigned d=0;d<3;++d)if(vertex&(1u<<d))p+=stride[d];
            cell.corners[vertex]={field.values[p],errors[p]};
        }
        const auto proof=Evidence(cell,workspace,field.source,count).inspect();
        if(proof.error_bound>quality.maximum_error)
            fail("PROJECTION_TOLERANCE","cell scalar error bound exceeds requested tolerance","cell/"+std::to_string(output.cells.size()));
        if(proof.proof==ProjectionProof::Unresolved&&!quality.allow_unresolved_cells)
            fail("PROJECTION_UNRESOLVED_CELL","a zero component or contact may be missed","cell/"+std::to_string(output.cells.size()));
        output.cells.push_back(proof);
        output.maximum_error=std::max(output.maximum_error,proof.error_bound);
    }
    output.consumption=work.used;
    return output;
}
} // namespace
} // namespace detail::projection

Result<LevelSetProjection> project_level_set(const CheckedDefinition& def,
        const MaterialTopologyRequest& request,ProjectionQuality quality)try{
    const auto& grid=request.grid;
    if(grid.periodic||grid.halo||grid.layer.ml||grid.layer.mg)
        detail::fail("PROJECTION_SCOPE","requires a physical Cartesian base grid","level set projection");
    const detail::projection::Mesh mesh{{&grid.edges[0],&grid.edges[1],&grid.edges[2]},grid.first_cell,1};
    return detail::success(detail::projection::convert(def,mesh,grid.id,grid.version,grid.layer,request,quality));
}catch(const detail::Failure& e){return detail::failure<LevelSetProjection>(e);}

Result<LevelSetProjection> project_level_set(const CheckedDefinition& def,const CylindricalGridView& grid,
        const MaterialTopologyOptions& options,ProjectionQuality quality)try{
    const auto* turn=std::get_if<FullTurnUniformSectors>(&grid.angular);
    if(grid.halo||!turn||!turn->sectors)
        detail::fail("PROJECTION_SCOPE","requires physical uniform sectors over a complete revolution","level set projection");
    const detail::projection::Mesh mesh{{&grid.radial_edges,nullptr,&grid.axial_edges},grid.first_cell,turn->sectors};
    return detail::success(detail::projection::convert(def,mesh,grid.id,grid.version,grid.layer,options,quality));
}catch(const detail::Failure& e){return detail::failure<LevelSetProjection>(e);}
} // namespace algoplasma::geometry::implicit

// 2026-12-26 21:41 +0800 | Kunpeng Zhong | create (Codex-assisted)
