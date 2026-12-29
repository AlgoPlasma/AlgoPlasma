// SPDX-License-Identifier: GPL-3.0-only
#include "convex_skeleton.hpp"
#include "mother_geometry_detail.hpp"
#include <algorithm>
#include <limits>
#include <numeric>

namespace algoplasma::geometry::implicit::detail::convex {
namespace {
constexpr std::size_t none=std::numeric_limits<std::size_t>::max();
void require(bool ok,const char* why){
    if(!ok)fail("ENVELOPE_BOUNDARY_UNPROVED",why,"finite quadratic skeleton");
}
using Edge=std::array<Point,2>;
struct Side {
    std::size_t flag,term;
    std::array<std::size_t,2> ends;
};
struct Joint {
    std::vector<Side> owners;
    std::optional<GridTrace> grid;
};

// Every edge in a strict mixed flag has either no event or exactly one
// crossing. The negative/positive order is independent of the clip plane,
// cell, active polynomial and use direction. Wall compatibility already
// checks identical physical partitions on the two incident cells.
struct Builder {
    const ConnectivityData& data;
    const Geometry& geometry;
    Work& w;
    EnvelopeSkeleton output;
    std::map<Edge,std::size_t> roots;
    std::map<Triangle,std::size_t> published;

    std::size_t root(const Cell& cell,Point negative,Point positive){
        w.comparison();
        auto prior=roots.find({negative,positive});
        if(prior!=roots.end())return prior->second;
        const auto& c=cell.values.at(negative).polynomial;
        const auto& end=cell.values.at(positive).polynomial;
        require(c<0&&end>0,"crossing needs strict opposite bracket sides");
        const auto d=support_internal::subtract3(positive,negative,w);
        Q a=0;
        for(unsigned i=0;i<3;++i)for(unsigned j=0;j<3;++j)
            a=w.add(a,w.mul(geometry.field.quadratic[i][j],w.mul(d[i],d[j])));
        const auto b=w.add(w.add(end,-c),-a);
        require(a>0&&b>=0,"edge lacks its increasing positive-curvature restriction");
        w.record(16);
        const auto id=output.roots.size();
        output.roots.push_back({negative,positive,a,b,c});
        roots.emplace(Edge{std::move(negative),std::move(positive)},id);
        return id;
    }

    // The order on the EB is the reverse of the zero trace in the
    // outward-oriented negative triangle. Signed cell incidence then
    // reverses both high-side uses without changing the carrier address.
    std::optional<Side> contribution(const Cell& cell,std::size_t owner,unsigned omit,const Triangle& tri){
        const auto& flag=cell.flags[owner];
        const auto edge=[&](const Point& p){return support_internal::subtract3(p,tri[0],w);};
        const auto x=edge(tri[1]),y=edge(tri[2]),z=edge(flag.corners[omit]);
        Q direction=0;
        for(unsigned i=0;i<3;++i){
            const auto j=(i+1)%3,k=(i+2)%3;
            const auto minor=w.add(w.mul(x[j],y[k]),-w.mul(x[k],y[j]));
            direction=w.add(direction,w.mul(minor,z[i]));
        }
        require(direction!=0,"flat branch carrier");
        const unsigned step=direction<0?1:2;
        Side use{owner,flag.term,{none,none}};
        for(unsigned i=0;i<3;++i){
            const auto& u=tri[i];
            const auto& v=tri[(i+step)%3];
            const bool high=cell.values.at(u).sign>0;
            if(high==(cell.values.at(v).sign>0))continue;
            use.ends[high?0:1]=high?root(cell,v,u):root(cell,u,v);
        }
        if(use.ends[0]==none&&use.ends[1]==none)return {};
        require(use.ends[0]!=none&&use.ends[1]!=none&&use.ends[0]!=use.ends[1],
                "triangle crossing requires two distinct addresses");
        return use;
    }

    void attach(const Triangle& tri,const Side& seed,std::size_t face,const std::optional<GridTrace>& grid){
        w.comparison();
        auto found=published.find(tri);
        if(found==published.end()){
            w.record(18);
            found=published.emplace(tri,output.spans.size()).first;
            output.spans.push_back({tri,seed.ends,{},grid});
        }
        auto& span=output.spans.at(found->second);
        require(bool(span.grid)==bool(grid),"a crease cannot also be a host carrier");
        if(grid)require(grid->key==span.grid->key&&grid->openings==span.grid->openings,
                        "the same wall span has different opening evidence");
        const auto endpoints=span.ends;
        const int direction=seed.ends==endpoints?1:-1;
        require(seed.ends[0]==endpoints[direction<0]&&seed.ends[1]==endpoints[direction>0],
                "independent restrictions disagree on a physical endpoint");
        if(!span.uses.empty())require(span.uses.size()==1&&span.uses[0].direction==-direction,
                                     "incident source patches do not use the common curve oppositely");
        w.record();
        span.uses.push_back({face,direction});
    }

    void surface(std::size_t row,const Region& region,std::size_t index,
                 const std::map<Triangle,GridTrace>& wall){
        const auto& eb=region.layout.surfaces.at(index);
        const auto& cell=region.support;
        const auto n=cell.flags.size();
        w.record(w.product(n,2));
        std::vector<std::size_t> parent(n),published_face(n,none);
        std::iota(parent.begin(),parent.end(),0);
        const auto representative=[&](std::size_t i){
            while(i!=parent[i]){
                w.node();parent[i]=parent[parent[i]];i=parent[i];
            }
            return i;
        };
        std::map<Triangle,Joint> edges;
        for(auto id:eb.flags)for(unsigned skip=0;skip<4;++skip){
            w.node();
            Triangle tri;
            for(unsigned j=0,k=0;j<4;++j)if(j!=skip)tri[k++]=cell.flags.at(id).corners[j];
            const auto use=contribution(cell,id,skip,tri);
            if(!use)continue;
            w.record(6);
            auto& edge=edges[tri];
            edge.owners.push_back(*use);
            const auto cut=wall.find(tri);
            if(cut!=wall.end())edge.grid=cut->second;
        }
        for(const auto& [triangle,edge]:edges){
            w.node();
            require(edge.owners.size()==(edge.grid?1:2),"missing exposed side or repeated internal arc");
            if(edge.grid)continue;
            const auto& a=edge.owners[0];
            const auto& b=edge.owners[1];
            require(a.ends[0]==b.ends[1]&&a.ends[1]==b.ends[0],"one-sided arc reversal failed");
            if(a.term==b.term){
                const auto i=representative(a.flag),j=representative(b.flag);
                parent[std::max(i,j)]=std::min(i,j);
            }
        }
        for(auto flag:eb.flags){
            auto& address=published_face[representative(flag)];
            if(address==none){
                w.record();
                address=output.patches.size();
                output.patches.push_back({row,index,cell.flags[flag].term,{}});
            }
            w.record();
            output.patches[address].flags.push_back(flag);
        }
        for(const auto& [triangle,edge]:edges){
            w.node();
            // The physical branch changes only at a difference plane.
            // A smooth internal flag subdivision is not a finite curve.
            if(!edge.grid&&edge.owners.front().term==edge.owners.back().term)continue;
            for(const auto& use:edge.owners)
                attach(triangle,use,published_face[representative(use.flag)],edge.grid);
        }
    }

    void region(std::size_t row,const Region& local){
        const auto cell=data.index(row);
        std::map<Triangle,GridTrace> walls;
        for(unsigned side=0;side<6;++side){
            const auto axis=side/2;
            auto knot=cell;
            knot[axis]+=side%2;
            for(const auto& path:local.layout.traces.at(side))for(auto id:path.flags){
                w.node();w.record(8);
                const auto& triangle=local.support.walls.at(side).at(id);
                require(walls.emplace(triangle.corners,GridTrace{{knot,int(axis)},path.openings,path.interior}).second,
                        "one wall triangle owns repeated traces");
            }
        }
        for(std::size_t i=0;i<local.layout.surfaces.size();++i)surface(row,local,i,walls);
    }

    void validate(){
        w.record(output.patches.size());
        using Degree=std::array<unsigned,2>;
        std::vector<std::map<std::size_t,Degree>> ends(output.patches.size());
        for(const auto& span:output.spans){
            w.node();
            unsigned expected=2;
            if(span.grid){
                const auto& [key,axis]=span.grid->key;
                expected=1+(key[axis]>0&&key[axis]<data.grid.cell_shape[axis]);
            }
            require(span.uses.size()==expected,"unmatched finite wall restriction");
            for(const auto& use:span.uses){
                w.record(2);
                auto& boundary=ends.at(use.face);
                ++boundary[span.ends[use.direction<0]][0];
                ++boundary[span.ends[use.direction>0]][1];
            }
        }
        for(const auto& patch:ends)for(const auto& [root,degree]:patch){
            w.node();
            require(degree[0]==1&&degree[1]==1,"physical patch does not have simple closed boundary");
        }
    }
};
}

EnvelopeSkeleton trace_envelope(const ConnectivityData& data,Work& w){
    require(data.convex&&!data.convex->field.profiles,"strict polynomial branch partition required");
    const auto& geometry=*data.convex;
    Builder builder{data,geometry,w,{},{},{}};
    for(const auto& [row,region]:geometry.regions)builder.region(row,region);
    builder.validate();
    return std::move(builder.output);
}
} // namespace algoplasma::geometry::implicit::detail::convex

// 2026-12-26 17:48 +0800 | Kunpeng Zhong | create (Codex-assisted)
