// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "cylindrical_height_arithmetic.hpp"
#include <map>

namespace algoplasma::geometry::implicit::detail::height_diagonal {
namespace {
using Q=Rational;
using Exact=height_arithmetic::Exact;
using XY=std::array<Q,2>;
using Polygon=std::vector<XY>;
using Partition=CylindricalHeightChordPartition;
using Kind=CylindricalHeightChordEdgeKind;
using Use=CylindricalHeightChordUse;
using HeightRange=CylindricalHeightInterval;
using Id=std::size_t;
void require(bool condition,const char* why){
    if(!condition)fail("CYLINDRICAL_HEIGHT_DIAGONAL",why,"quadratic height projection");
}

// In one quadrant the map (x,y) -> (x²,y²) is a homeomorphism, reversing
// orientation precisely in quadrants II and IV. Both circles and native
// rays are lines here. H=C+Ax²+By² makes each axial clip a half-plane.
class Atlas {
    const CylindricalGrid& grid;
    const Exact& q;
    Q c,a,b;
    Partition result;
    std::vector<Q> circles;
    std::map<std::tuple<Q,Q,int,int>,Id> vertices;
    std::map<std::pair<Id,Id>,Id> edges;
    Q height(const XY& p)const{return q.add(c,q.add(q.mul(a,p[0]),q.mul(b,p[1])));}
    Q radius2(const XY& p)const{return q.add(p[0],p[1]);}
    Q cosine2(Id j)const{
        // Every native ray in this atlas has rational squared cosines.
        // Its exact turn remains attached for point queries and the seam.
        const Id n=grid.shape[1];
        Id index=j%(n/2);
        if(index>n/4)index=n/2-index;
        if(!index)return 1;
        if(4*index==n)return 0;
        if(8*index==n)return q.div(1,2);
        if(12*index==n)return q.div(3,4);
        if(6*index==n)return q.div(1,4);
        fail("CYLINDRICAL_HEIGHT_DIAGONAL_GRID","nonrational squared ray projection","diagonal height");
    }
    XY corner(Id r,Id j)const{
        const Q u=q.mul(circles[r],cosine2(j));
        return {u,q.add(circles[r],-u)};
    }
    Polygon clip(const Polygon& input,const Q& level,bool below)const{
        Polygon out;
        if(input.empty())return out;
        auto last=input.back();
        Q previous=q.add(height(last),-level);
        for(const auto& p:input){
            charge_node();charge_comparison();
            const Q d=q.add(height(p),-level);
            if(CORE::sign(previous)*CORE::sign(d)<0){
                // Interpolate only on the finite certified segment.
                const Q t=q.div(previous,q.add(previous,-d));
                XY contact;
                for(unsigned i=0;i<2;++i)contact[i]=q.add(last[i],q.mul(t,q.add(p[i],-last[i])));
                charge_record(3);out.push_back(std::move(contact));
            }
            if(below?d<=0:d>=0){charge_record(3);out.push_back(p);}
            previous=d;last=p;
        }
        return out;
    }
    bool on_ray(const XY& p,Id j)const{
        charge_comparison();return p[0]==q.mul(cosine2(j),radius2(p));
    }
    Id vertex(const XY& p,Id sector){
        const int sx=p[0]==0?0:(sector<grid.shape[1]/4||sector>=3*grid.shape[1]/4?1:-1);
        const int sy=p[1]==0?0:(sector<grid.shape[1]/2?1:-1);
        charge_comparison();
        const auto key=std::make_tuple(p[0],p[1],sx,sy);
        auto it=vertices.find(key);
        if(it!=vertices.end())return it->second;
        charge_record(15);
        const auto id=result.points.size();
        vertices.emplace(key,id);
        CylindricalHeightChordPoint point{{},{},radius2(p)};
        if(!point.axis()){
            point.squared_xy=CylindricalChordSquaredXY{p,{sx,sy}};
            for(Id j:{sector,sector+1})if(on_ray(p,j)){
                point.ray=CylindricalChordNativeRay{grid.turn(j%grid.shape[1]),{}};
                break;
            }
        }
        result.points.push_back(std::move(point));
        const auto z=height(p);
        const auto& knots=grid.axial_edges;
        const auto k=std::lower_bound(knots.begin(),knots.end(),z,[](const Q& u,const Q& v){
            charge_comparison();return u<v;
        });
        result.point_caps.push_back(k!=knots.end()&&*k==z?std::optional<Id>{Id(k-knots.begin())}:std::nullopt);
        return id;
    }
    Use connect(Id ring,Id sector,Id band,const XY& u,const XY& v,Id i,Id j){
        charge_node();
        const std::pair<Id,Id> key=std::minmax(i,j);
        const auto old=edges.find(key);
        if(old!=edges.end()){
            const auto& edge=result.edges[old->second];
            require(edge.cap||edge.band==band,"two neighbours disagree on a finite shared edge");
            return {old->second,edge.endpoints[0]==i};
        }
        const auto r=radius2(u),s=radius2(v);
        CylindricalHeightChordEdge edge{Kind::Chord,sector,{i,j},false,ring,band,{}};
        bool forward=true;
        if(r==s){
            edge.kind=Kind::Circle;
            require(r==circles[ring]||r==circles[ring+1],"arc outside the host radii");
            forward=r==circles[ring+1];
            edge.radial=ring+unsigned(forward);
        }else if(on_ray(u,sector)&&on_ray(v,sector)){
            edge.kind=Kind::Ray;
        }else if(on_ray(u,sector+1)&&on_ray(v,sector+1)){
            edge.kind=Kind::Ray;
            edge.carrier=(sector+1)%grid.shape[1];
            forward=false;
        }else{
            require(result.point_caps[i]&&result.point_caps[i]==result.point_caps[j],
                    "an internal level arc lost its exact cap");
            edge.cap=result.point_caps[i];
            const auto cross=compare(u,v,sector);
            require(cross!=0,"a level contour coincides with a radial generator");
            forward=cross>0;
        }
        if(!forward)std::swap(edge.endpoints[0],edge.endpoints[1]);
        const Id id=result.edges.size();
        charge_record(10);edges.emplace(key,id);result.edges.push_back(std::move(edge));
        return {id,forward};
    }
    int compare(const XY& p,const XY& r,Id sector)const{
        const auto sign_y=(sector/(grid.shape[1]/4))%2?-1:1;
        const Q det=q.add(q.mul(p[0],r[1]),-q.mul(p[1],r[0]));
        charge_comparison();
        return sign_y*CORE::sign(det);
    }
    void patch(Id ring,Id sector,Id band,const Polygon& polygon){
        if(polygon.size()<3)return;
        Q twice=0;
        for(Id i=0;i<polygon.size();++i){
            const auto& u=polygon[i];
            const auto& v=polygon[(i+1)%polygon.size()];
            twice=q.add(twice,q.add(q.mul(u[0],v[1]),-q.mul(u[1],v[0])));
        }
        charge_comparison();if(twice==0)return;
        require(CORE::sign(twice)==((sector/(grid.shape[1]/4))%2?-1:1),"reversed projected cell orientation");
        charge_record(5);
        CylindricalHeightChordRegion region{band,{},{}};
        std::optional<Id> first,last;
        for(Id i=0;i<polygon.size();++i){
            const auto& u=polygon[i];
            const auto& v=polygon[(i+1)%polygon.size()];
            const auto k=vertex(u,sector),l=vertex(v,sector);
            if(k==l)continue;
            charge_record(2);region.boundary.push_back(connect(ring,sector,band,u,v,k,l));
            if(result.points[k].axis())continue;
            if(!first||compare(u,polygon[*first],sector)>0)first=i;
            if(!last||compare(polygon[*last],u,sector)>0)last=i;
        }
        require(first&&last&&compare(polygon[*first],polygon[*last],sector)>0,"empty angular projection");
        region.angular_limits={vertex(polygon[*first],sector),vertex(polygon[*last],sector)};
        result.rings[ring][sector].push_back(std::move(region));
    }
public:
    Atlas(const CylindricalGrid& g,const CylindricalHeightLaw& h,const Exact& exact,const HeightRange& range)
        :grid(g),q(exact),c(q.div(-h.constant,h.axial)),
         a(q.div(-q.add(h.radial_squared,h.anisotropy),h.axial)),
         b(q.div(q.add(h.anisotropy,-h.radial_squared),h.axial)),result{range,0,0,{},{},{}}{}
    Partition build(){
        const auto nr=grid.shape[0],n=grid.shape[1];
        charge_record(grid.axial_edges.size()+nr+grid.radial_edges.size());
        for(Id k=0;k<grid.axial_edges.size();++k)result.caps.push_back(k);
        for(const auto& r:grid.radial_edges)circles.push_back(q.mul(r,r));
        result.rings.resize(nr);
        for(Id ring=0;ring<nr;++ring){
            charge_record(n);result.rings[ring].resize(n);
            for(Id j=0;j<n;++j){
                Polygon host{corner(ring,j),corner(ring+1,j),corner(ring+1,j+1)};
                if(circles[ring]!=0)host.push_back(corner(ring,j+1));
                charge_record(12);
                for(Id band=0;band<=result.caps.size();++band){
                    charge_node();auto poly=host;
                    if(band)poly=clip(poly,grid.axial_edges[band-1],false);
                    if(band<result.caps.size())poly=clip(poly,grid.axial_edges[band],true);
                    patch(ring,j,band,poly);
                }
            }
        }
        return std::move(result);
    }
};
} // namespace
} // namespace algoplasma::geometry::implicit::detail::height_diagonal

// 2026-12-26 17:35 +0800 | Kunpeng Zhong | create (Codex-assisted)
