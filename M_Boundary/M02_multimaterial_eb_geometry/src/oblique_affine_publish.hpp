// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "oblique_affine_support.hpp"
#include <algorithm>
#include <map>

namespace algoplasma::geometry::implicit::detail::oblique_internal {
using PlaneRef=std::shared_ptr<const ObliquePlane>;

// Grid corners are already exact. All other vertices of one oblique
// plane in a Cartesian grid lie on a grid edge. Check the computed root
// against the original occurrence before treating it as an exact point.
inline P3 vertex_point(TopologyBuilder& b,const BoundaryVertexRef& vertex,
                       const ObliquePlane& plane,Work& w){
    P3 p{};
    int free_axis=-1;
    const auto& coords=vertex.coordinates();
    for(int i=0;i<3;++i){
        if(auto q=coords[i].rational())p[i]=w.derived(*q);
        else{
            b.require(free_axis<0,"OBLIQUE_VERTEX_SCOPE","only one grid-edge coordinate may be free");
            free_axis=i;
        }
    }
    if(free_axis>=0){
        p[free_axis]=w.div(-support_internal::equation(plane.coefficients,p,w),plane.coefficients[free_axis]);
        RootEquivalence compare(ComplexAccess::get(vertex).input->comparisons,b.work,b.request().boundary.maximum_proofs);
        auto exact=BoundaryAccess::rational(w.text(p[free_axis]));
        b.require(compare.compare(coords[free_axis],exact)==RootOrder::Equal,
                  "OBLIQUE_VERTEX_SOURCE","computed edge root must be the original vertex");
    }
    return p;
}

inline const ObliqueFeature& support(const ImplicitFeatureRecord& feature){
    return *ImplicitTopologyAccess::get(feature.geometry).oblique;
}
inline void feature_evidence(TopologyBuilder& b,const PlaneRef& plane,Work& w){
    // Resolve real endpoints first, independent of published row ordering.
    for(int dimension:{0,1})for(auto& f:b.out.features){
        w.node();
        if(dimension!=f.dimension)continue;
        const auto& stored=ImplicitTopologyAccess::get(f.geometry);
        w.record(w.sum(6,stored.key.size()));
        auto data=std::make_shared<FeatureGeometryData>(stored);
        auto proof=std::make_shared<ObliqueFeature>();
        proof->plane=plane;
        proof->dimension=dimension;
        if(dimension==0){
            const auto* vertex=f.geometry.boundary_vertex();
            b.require(vertex,"OBLIQUE_VERTEX","original boundary vertex required");
            proof->endpoints[0]=vertex_point(b,*vertex,*plane,w);
        }else{
            const auto* curve=f.geometry.boundary_curve();
            b.require(curve&&curve->end_occurrences()&&f.boundary_features.size()==2,
                      "OBLIQUE_ENDPOINTS","the actual grid or plane segment must have two ends");
            for(unsigned i=0;i<2;++i){
                const auto& v=b.out.features.at(f.boundary_features[i].ordinal());
                b.require(v.dimension==0&&v.geometry.boundary_vertex()->id()==curve->end_occurrences()->at(i).vertex.id(),
                          "OBLIQUE_ENDPOINTS","segment endpoint must match its true vertex");
                proof->endpoints[i]=support(v).endpoints[0];
            }
            w.comparison();
            b.require(proof->endpoints[0]!=proof->endpoints[1],"OBLIQUE_SEGMENT","nonzero segment required");
        }
        data->oblique=std::move(proof);
        f.geometry=ImplicitTopologyAccess::feature(std::move(data));
    }
}

// Walk ports (edge occurrence, endpoint occurrence), not feature keys.
// A convex plane section has one simple outer cycle and no isolated uses.
using Port=std::pair<std::size_t,std::size_t>;
struct Step {std::size_t edge,end,vertex;};
inline std::vector<Step> walk(TopologyBuilder& b,const ImplicitFaceRecord& face,
                              const ObliquePlane& plane,Work& w){
    auto& out=b.out;
    const auto n=face.edge_uses.size();
    b.require(n>=3&&face.point_uses.size()==n,"OBLIQUE_RING","one vertex per polygon edge required");
    w.record(w.product(5,n));
    const auto less=[&](const auto& a,const auto& z){w.comparison();return a<z;};
    std::map<Port,std::pair<Port,std::size_t>,decltype(less)> next(less);
    for(auto id:face.point_uses){
        w.node();
        const auto& v=out.point_uses.at(id.ordinal());
        b.require(v.original_use&&!v.isolated&&v.branches.size()==2,"OBLIQUE_PORT","exactly two real branches required");
        for(unsigned i=0;i<2;++i){
            const auto& a=v.branches[i];
            const auto& z=v.branches[1-i];
            const Port from{a.use.ordinal(),a.end_occurrence},to{z.use.ordinal(),z.end_occurrence};
            b.require(from.second<2&&from.first!=to.first&&next.emplace(from,std::make_pair(to,id.ordinal())).second,
                      "OBLIQUE_PORT","endpoint occurrence must have a unique continuation");
        }
    }
    int axis=0,sign=1;
    if(face.direction.kind==ImplicitDirectionKind::GridAxis){
        b.require(face.direction.axis.has_value(),"OBLIQUE_AXIS","grid normal must have its original axis");
        axis=*face.direction.axis;
    }else{
        b.require(face.direction.source&&*face.direction.source==plane.source,"OBLIQUE_GRADIENT","wrong wall source");
        sign=plane.coefficients[0]>0?1:-1;
    }
    const int u=(axis+1)%3,v=(axis+2)%3;
    std::vector<Step> path;
    path.reserve(n);
    std::set<std::size_t,decltype(less)> seen(less);
    const Port start{face.edge_uses.front().ordinal(),0};
    Port port=start;
    Q twice_area=0;
    for(std::size_t i=0;i<n;++i){
        w.node();
        const auto& edge=out.edge_uses.at(port.first);
        const auto entry=next.find(port),exit=next.find({port.first,1-port.second});
        b.require(edge.original_use&&edge.face==face.id&&seen.insert(port.first).second&&
                  entry!=next.end()&&exit!=next.end(),"OBLIQUE_CYCLE","each face occurrence must be used once");
        const auto& ends=support(out.features.at(edge.feature.ordinal())).endpoints;
        const auto& a=ends[port.second];const auto& z=ends[1-port.second];
        twice_area=w.add(twice_area,w.add(w.mul(a[u],z[v]),-w.mul(a[v],z[u])));
        path.push_back({port.first,port.second,entry->second.second});
        port=exit->second.first;
    }
    b.require(port==start&&twice_area!=0,"OBLIQUE_CYCLE","directed polygon must close with nonzero projected area");
    if((twice_area>0)!=(sign>0)){
        std::reverse(path.begin(),path.end());
        for(auto& step:path){
            w.node();
            step.end=1-step.end;
            step.vertex=next.at({step.edge,step.end}).second;
        }
    }
    return path;
}

// Use the material construction ledger for all cells together. A local
// per-piece ledger would impose its own cap on the sum of the graph keys.
inline void publish(TopologyBuilder& b,const SourceId& source,const ExactAffine3& coefficients,Work& w){
    b.location.stage="oblique affine original supports";
    w.record(w.sum(6,source.value.size()));
    auto raw=std::make_shared<ObliquePlane>();
    raw->source=source;
    for(unsigned i=0;i<4;++i){
        raw->coefficients[i]=w.derived(coefficients[i]);
        b.require(i==3||raw->coefficients[i]!=0,"OBLIQUE_COEFFICIENT","three nonzero signed coefficients required");
    }
    const PlaneRef plane=std::move(raw);
    for(auto& body:b.out.fragments){
        w.node();
        const auto* native=body.volume.single_cell_support();
        b.require(native&&native->request().source==source&&
                  (native->sign()==Sign::Negative||native->sign()==Sign::Positive),
                  "OBLIQUE_VOLUME","each strict volume must retain the admitted original source");
        const auto& stored=ImplicitTopologyAccess::get(body.volume);
        w.record(w.sum(10,stored.key.size()));
        w.record(w.sum(stored.scope.cell.grid.size(),stored.scope.cell.version.size()));
        for(const auto* limits:{&stored.scope.lower,&stored.scope.upper})
            for(const auto& bound:*limits)w.record(bound.size());
        auto data=std::make_shared<FragmentVolumeData>(stored);
        data->oblique=plane;
        body.volume=ImplicitTopologyAccess::volume(std::move(data));
    }
    feature_evidence(b,plane,w);
    b.location.stage="oblique affine directed face rings";
    for(auto& face:b.out.faces){
        w.node();b.location.face=face.geometry.id();
        auto path=walk(b,face,*plane,w);
        const auto& original=BoundaryAccess::get(face.geometry);
        w.record(w.sum(original.key.size(),w.sum(10,w.product(4,path.size()))));
        if(original.grid_face)w.record(w.sum(original.grid_face->grid.size(),original.grid_face->version.size()));
        if(original.cell)w.record(w.sum(original.cell->grid.size(),original.cell->version.size()));
        auto r=std::make_shared<ObliqueRing>(face.geometry);
        r->edges.reserve(path.size());r->vertices.reserve(path.size());
        b.require(face.geometry.grid_patch()||face.geometry.cell_root(),
                  "OBLIQUE_FACE_SOURCE","original grid or root surface patch required");
        for(const auto& step:path){
            const auto& e=b.out.edge_uses.at(step.edge);
            const auto& v=b.out.point_uses.at(step.vertex);
            const auto& curve=b.out.features.at(e.feature.ordinal()).geometry;
            const auto& vertex=b.out.features.at(v.feature.ordinal()).geometry;
            r->edges.push_back({ImplicitTopologyAccess::owned(curve),step.end==0?1:-1});
            r->vertices.push_back({ImplicitTopologyAccess::owned(vertex),0});
        }
        auto data=std::make_shared<PreparationFaceData>(original);
        data->oblique=std::move(r);
        face.geometry=BoundaryAccess::face(std::move(data));
        const auto finite=face.geometry.finite_support();
        for(std::size_t i=0;i<path.size();++i){
            b.out.edge_uses.at(path[i].edge).finite_occurrence=finite.cycle_use(0,i);
            b.out.point_uses.at(path[i].vertex).finite_occurrence=FiniteAccess::occurrence(finite,4,0,i);
        }
    }
    b.location.face.reset();
}
} // namespace algoplasma::geometry::implicit::detail::oblique_internal

// 2026-12-14 13:37 +0800 | Kunpeng Zhong | create (Codex-assisted)
