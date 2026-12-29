// SPDX-License-Identifier: GPL-3.0-only
#include "nodal_complex.hpp"
#include "connectivity_location.hpp"
#include <algorithm>

namespace algoplasma::geometry::implicit::detail {
namespace {
using namespace nodal;
void containing_volumes(ConnectivityLocation& q,const NodalComplex& mesh,std::size_t row){
    Point u;
    for(unsigned k=0;k<3;++k){
        const auto& e=q.data.grid.exact_edges[k];
        const auto a=q.w.derived(e[q.index[k]]);
        u[k]=(q.point[k]-a)/(q.w.derived(e[q.index[k]+1])-a);
    }
    std::array<bool,8> present{};
    const auto& split=mesh.split.at(row);
    for(unsigned i=0;i<order.size();++i){
        const auto& p=order[i];
        q.w.comparison();q.w.comparison();
        if(u[p[0]]<u[p[1]]||u[p[1]]<u[p[2]])continue;
        const auto& s=split[i];
        const auto a=s.body[0],b=s.body[1];
        if(a==absent||b==absent)present.at(std::min(a,b))=true;
        else{
            q.w.node();
            const auto& origin=mesh.vertices[mesh.triangles[s.plane][0]];
            const auto test=dot(mesh.area_vector(s.plane),difference(q.point,origin));
            if(test<=0)present[a]=true;
            if(test>=0)present[b]=true;
        }
    }
    for(unsigned i=0;i<present.size();++i)if(present[i])q.volume(i);
}

bool contains(const NodalComplex& mesh,std::size_t id,const Point& point,const Point& ray,
              geometry_internal::Work& work){
    const auto& t=mesh.triangles[id];
    work.comparison();
    if(dot(ray,difference(point,mesh.vertices[t[0]]))!=0)return false;
    for(unsigned j=0;j<3;++j){
        work.comparison();
        const auto& a=mesh.vertices[t[j]];
        const auto edge=difference(mesh.vertices[t[(j+1)%3]],a);
        if(dot(ray,cross(edge,difference(point,a)))<0)return false;
    }
    return true;
}
} // namespace

void locate_nodal(ConnectivityLocation& q){
    const auto& mesh=*q.data.nodal;
    const auto row=q.data.row(q.index);
    const auto& cell=q.data.cells[row];
    if(cell.count==1)q.volume(0);
    else containing_volumes(q,mesh,row);
    for(unsigned side=0;side<=6;++side){
        if(!(side==6?(cell.special&64):(q.walls&(1u<<side))))continue;
        if(cell.derived&(1u<<side)){q.face(side,0);continue;}
        auto anchor=q.index;
        if(side%2)++anchor[side/2];
        const auto& group=q.data.exceptions.at({anchor,static_cast<int>(side/2)});
        for(std::size_t local=0;local<group.size();++local){
            const auto& f=group[local];
            const bool eb=f.role==FaceRole::MaterialInterface;
            std::vector<nodal::Point> rays;
            for(const auto id:f.patches){
                q.w.node();
                const auto ray=mesh.area_vector(id);
                if(!contains(mesh,id,q.point,ray,q.w))continue;
                if(!eb){q.face(side,local);break;}
                // Retain limiting directions at a crease, but only one ray
                // on triangulation edges internal to a planar sheet.
                const auto same=[&](const nodal::Point& r){
                    q.w.comparison();
                    return nodal::cross(ray,r)==nodal::Point{}&&nodal::dot(ray,r)>0;
                };
                if(std::none_of(rays.begin(),rays.end(),same))rays.push_back(ray);
            }
            if(!rays.empty()){
                auto& hit=q.face(side,local,&mesh.source);
                for(const auto& ray:rays)hit.reference_normals.push_back(q.normal(ray));
            }
        }
    }
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-12-26 21:41 +0800 | Kunpeng Zhong | create (Codex-assisted)
