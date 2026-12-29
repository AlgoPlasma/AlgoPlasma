// SPDX-License-Identifier: GPL-3.0-only
#include "convex_queries.hpp"

namespace algoplasma::geometry::implicit::detail::convex {
namespace {
using Id=std::size_t;
using curve_view_internal::accept;
template<class Query,class Operation>
Result<Query> query(AnalysisWork& work,Operation run){
    const auto before=work.used;
    try{
        AnalysisScope scope(work);
        geometry_internal::Ledger ledger(work);
        mother_check(work);
        Query out;
        run(out,ledger.w);
        mother_check(work);
        out.consumption=difference(work.used,before);
        return success(std::move(out));
    }catch(const support_internal::InputError& e){
        return {std::nullopt,{e.diagnostic}};
    }catch(const Failure& e){
        if(is_numeric_environment_failure(e.diagnostic)||!work.failure)return failure<Query>(e);
        return success(finite_internal::stopped<Query>(work,before));
    }
}
bool in_cell(const ConnectivityData& data,Id row,const Point& point,bool& boundary,Work& w){
    const auto index=data.index(row);
    for(unsigned a=0;a<3;++a){
        const auto& values=data.grid.exact_edges[a];
        const auto lower=w.derived(values[index[a]]),upper=w.derived(values[index[a]+1]);
        w.comparison();
        if(point[a]<lower||point[a]>upper)return false;
        boundary|=point[a]==lower||point[a]==upper;
    }
    return true;
}
bool on_patch(const Shell& shell,Id index,const Point& p,Work& w){
    const auto& geometry=*shell.data->convex;
    const auto& patch=shell.skeleton.patches[index];
    const auto& cell=geometry.regions.at(patch.cell).support;
    if(polynomial_part(geometry.field,patch.term,p,w)!=0)return false;
    // A branch tie can occur on a physical fold. Closed flag membership
    // proves which side actually owns this particular finite face there.
    for(auto flag:patch.flags)if(contains(cell.flags[flag].corners,p,w))return true;
    return false;
}
bool on_wall(const Shell& shell,Id index,Id row,const Point& p,Work& w){
    const auto& data=*shell.data;
    const auto& face=shell.faces[index];
    const auto& [key,axis]=face.key;
    if(p[axis]!=w.derived(data.grid.exact_edges[axis][key[axis]]))return false;
    const auto& g=*data.convex;
    const auto region=g.regions.find(row);
    if(region==g.regions.end())return true;
    const auto wall=2*axis+(data.index(row)[axis]<key[axis]);
    const auto location=locate(g.field,region->second,p,w);
    for(auto opening:location.openings[wall])if(opening==face.opening)return true;
    return false;
}
void boundary(FiniteFaceQuery& out,const FiniteFaceSupportRef& support,const Atlas& atlas,
              Id face,const Point& p,Work& w){
    const auto& cycles=atlas.shell.cycles[face];
    for(Id i=0;i<cycles.size();++i)for(Id j=0;j<cycles[i].uses.size();++j){
        w.node();
        const auto dim=curve_hit(atlas,cycles[i].uses[j].curve,p,w);
        if(dim<0)continue;
        w.record();
        out.boundary_occurrences.push_back(support.cycle_use(i,j));
        out.lowest_atom_dimension=std::min(dim,out.lowest_atom_dimension);
    }
    out.boundary=!out.boundary_occurrences.empty();
    out.location=out.boundary?FacePointState::Boundary:FacePointState::Interior;
}
}

Result<FragmentPointQuery> volume_query(const MotherVolumeAddress& address,const Point& p,AnalysisWork& work){
    return query<FragmentPointQuery>(work,[&](auto& out,Work& w){
        const auto& shell=address.owner->envelope->shell;
        const auto& data=*shell.data;
        const auto& body=shell.bodies.at(address.volume);
        out.state=FragmentPointState::Outside;
        bool boundary=false;
        if(!in_cell(data,body.cell,p,boundary,w))return;
        const auto& g=*data.convex;
        const auto region=g.regions.find(body.cell);
        if(region!=g.regions.end()){
            const auto at=locate(g.field,region->second,p,w);
            if(at.volumes[body.phase]!=body.local)return;
            boundary|=at.surface.has_value();
        }
        out.state=boundary?FragmentPointState::Boundary:FragmentPointState::Interior;
    });
}
Result<FiniteFaceQuery> face_query(const FiniteFaceSupportRef& support,const MotherFaceAddress& address,
                                  const Point& p,AnalysisWork& work){
    return query<FiniteFaceQuery>(work,[&](auto& out,Work& w){
        const auto& atlas=*address.owner->envelope;
        const auto& shell=atlas.shell;
        const auto& face=shell.faces.at(address.face);
        const auto body=face.bodies[0]?*face.bodies[0]:*face.bodies[1];
        const auto row=shell.bodies[body].cell;
        out.state=GeometryQueryState::Complete;
        out.location=FacePointState::Outside;
        out.boundary_provenance=FiniteCapability::Complete;
        w.record();out.owner=support;
        bool border=false;
        if(!in_cell(*shell.data,row,p,border,w)){
            out.outside_scope=!face.bodies[0]||!face.bodies[1]||face.key.second==3;
            return;
        }
        const bool source=face.key.second==3;
        if(source?!on_patch(shell,address.face,p,w):!on_wall(shell,address.face,row,p,w))return;
        out.lowest_atom_dimension=2;
        boundary(out,support,atlas,address.face,p,w);
        auto piece=support.piece(0);w.record(2);
        out.pieces.push_back({piece,out.boundary?SupportRelation::ClosureOnly:SupportRelation::RelativeDomain,{}});
        if(source){w.record();out.pieces.back().sources.push_back(piece.source(0));}
    });
}
Result<PiecewiseFeatureQuery> feature_query(const MotherFeatureAddress& address,const Point& p,AnalysisWork& work){
    return query<PiecewiseFeatureQuery>(work,[&](auto& out,Work& w){
        const auto& atlas=*address.owner->envelope;
        const auto n=atlas.shell.vertices.size();
        out.state=GeometryQueryState::Complete;
        if(address.feature<n)out.hit=node_hit(atlas,address.feature,p,w);
        else{
            const auto dim=curve_hit(atlas,address.feature-n,p,w);
            out.hit=dim>=0;out.boundary=dim==0;
        }
        if(out.hit){
            out.position.exact=geometry_internal::point(p,w);
            out.position.target_reached=true;
        }
    });
}
Result<FiniteOriginalNormalQuery> patch_normals(const FiniteFaceSupportRef& support,const MotherFaceAddress& address,
                      const Point& p,const NormalQueryRequest& request,AnalysisWork& work){
    return query<FiniteOriginalNormalQuery>(work,[&](auto& out,Work& w){
        geometry_internal::validate_normal_request(request,w);
        const auto hit=accept(face_query(support,address,p,work));
        w.record();out.owner=support;out.state=hit.state;
        const auto& shell=address.owner->envelope->shell;
        if(hit.pieces.empty()||address.face>=shell.skeleton.patches.size())return;
        const auto& patch=shell.skeleton.patches[address.face];
        const auto& geometry=*shell.data->convex;
        auto piece=hit.pieces.front().piece;
        const auto source=piece.source(0);
        // At a crease the original envelope need not be differentiable.
        // One finite use owns only its limiting ray. The source query keeps
        // the differentiability of the original complete expression.
        auto original=accept(finite_internal::original_point_with_work(address.owner->definition,
                            source.source(),p,work));
        const auto smooth=original.smoothness==Smoothness::Smooth;
        auto ray=gradient(geometry.field,patch.term,p,w);
        if(smooth&&original.exact_gradient)
            for(unsigned axis=0;axis<3;++axis)ray[axis]=w.derived((*original.exact_gradient)[axis]);
        const auto normal=geometry_internal::normalize(ray,request,w);
        if(!normal.target_reached)out.state=GeometryQueryState::Unresolved;
        w.record(5);
        out.uses.push_back({piece,source,finite_internal::normal_value(normal,w),
                smooth?PiecewiseDifferentiability::Differentiable:PiecewiseDifferentiability::NotProven});
    });
}
} // namespace algoplasma::geometry::implicit::detail::convex

// 2026-12-26 18:06 +0800 | Kunpeng Zhong | create (Codex-assisted)
