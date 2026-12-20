// SPDX-License-Identifier: GPL-3.0-only
#include "convex_components.hpp"
#include <algorithm>
#include <limits>
#include <numeric>

namespace algoplasma::geometry::implicit::detail::convex {
namespace {
constexpr auto none=std::numeric_limits<std::size_t>::max();
void require(bool ok,const char* why){
    if(!ok)fail("CONVEX_CONNECTIVITY_UNRESOLVED",why,"finite component adjacency");
}
struct Forest {
    std::vector<std::size_t> parent;
    std::size_t root(std::size_t i){
        while(i!=parent[i]){parent[i]=parent[parent[i]];i=parent[i];}
        return i;
    }
    void join(std::size_t i,std::size_t j){
        const auto a=root(i),b=root(j);
        if(a!=b)parent[std::max(a,b)]=std::min(a,b);
    }
};
template<std::size_t N>
std::array<bool,3> present(const std::array<Point,N>& simplex,const Cell& cell,Work& w){
    bool neg=false,pos=false;
    for(const auto& x:simplex){
        w.comparison();
        const auto q=cell.values.at(x).sign;
        neg=neg||q<0;pos=pos||q>0;
    }
    return {neg,pos,neg&&pos};
}
using Row=std::array<std::size_t,3>;
struct Groups {
    std::vector<Row> addresses;
    std::array<std::size_t,3> counts{};
};
// A common vertex or an isolated zero on a facet cannot connect two open
// sectors. A material crossing on a facet has both strict signs there.
template<std::size_t N,class Item>
Groups group(const std::vector<Item>& items,const Cell& cell,Work& w){
    constexpr unsigned sectors=N==4?3:2;
    const auto n=items.size();
    w.record(w.product(n,3+sectors));
    std::array<Forest,sectors> forests;
    for(auto& tree:forests){
        tree.parent.resize(n);
        std::iota(tree.parent.begin(),tree.parent.end(),0);
    }
    using Side=std::array<Point,N-1>;
    std::map<Side,std::size_t> incident;
    for(std::size_t i=0;i<n;++i){
        for(unsigned omit=0;omit<N;++omit){
            Side facet;
            for(unsigned j=0,a=0;j<N;++j)if(j!=omit)facet[a++]=items[i].corners[j];
            w.record(N);
            auto [it,first]=incident.emplace(facet,i);
            if(first)continue;
            require(it->second!=none,"non-manifold simplex incidence");
            const auto shares=present(facet,cell,w);
            for(unsigned s=0;s<sectors;++s)if(shares[s])forests[s].join(i,it->second);
            it->second=none;
        }
    }
    Groups out;
    out.addresses.resize(n,Row{none,none,none});
    for(std::size_t i=0;i<n;++i){
        auto has=present(items[i].corners,cell,w);
        for(unsigned s=0;s<sectors;++s)if(has[s]){
            auto root=forests[s].root(i);
            auto& label=out.addresses[root][s];
            if(label==none)label=out.counts[s]++;
            out.addresses[i][s]=label;
        }
    }
    for(auto& id:out.addresses)if(id[1]!=none)id[1]+=out.counts[0];
    return out;
}
}

Layout components(const Cell& cell,Work& w){
    const auto region=group<4>(cell.flags,cell,w);
    const auto& n=region.counts;
    w.record(n[0]+n[1]+n[2]);
    Layout out;
    out.negative=n[0];
    out.volumes.resize(n[0]+n[1]);
    out.surfaces.resize(n[2]);
    for(std::size_t i=0;i<region.addresses.size();++i){
        const auto& id=region.addresses[i];
        for(unsigned s=0;s<2;++s)if(id[s]!=none){
            w.record();out.volumes[id[s]].push_back(i);
        }
        if(id[2]==none)continue;
        auto& eb=out.surfaces[id[2]];
        const std::array<std::size_t,2> pair{id[0],id[1]};
        require(eb.flags.empty()||eb.volumes==pair,"inconsistent EB sides");
        w.record();
        eb.volumes=pair;
        eb.flags.push_back(i);
    }
    for(unsigned side=0;side<6;++side){
        const auto& wall=cell.walls[side];
        const auto patches=group<3>(wall,cell,w);
        const auto count=patches.counts[0]+patches.counts[1];
        w.record(count);
        auto& openings=out.openings[side];
        openings.resize(count);
        for(std::size_t j=0;j<wall.size();++j){
            const auto& id=patches.addresses[j];
            const auto& owner=region.addresses.at(wall[j].owner);
            for(unsigned s=0;s<2;++s)if(id[s]!=none){
                auto& opening=openings[id[s]];
                require(owner[s]!=none&&(opening.flags.empty()||opening.volume==owner[s]),
                        "wall channel has inconsistent volume ownership");
                w.record();
                opening.volume=owner[s];
                opening.flags.push_back(j);
            }
        }
    }
    return out;
}
void compatible(const Cell& left,const Layout& a,const Cell& right,const Layout& b,unsigned axis,Work& w){
    const auto l=2*axis+1,r=2*axis;
    const auto& lo=left.walls.at(l);
    const auto& hi=right.walls.at(r);
    require(lo.size()==hi.size(),"different finite subdivisions of the same wall");
    for(std::size_t i=0;i<lo.size();++i){
        w.comparison();
        require(lo[i].corners==hi[i].corners,"unmatched positive-area support");
        for(const auto& x:lo[i].corners){
            w.comparison();
            const auto& a0=left.values.at(x);
            const auto& b0=right.values.at(x);
            require(a0.polynomial==b0.polynomial&&a0.sign==b0.sign,"sign values do not match");
        }
        // Shared smooth terms cancel. Equal polynomial values on a
        // nondegenerate triangle fix the entire affine branch difference.
    }
    const auto& x=a.openings[l];const auto& y=b.openings[r];
    require(x.size()==y.size(),"unmatched number of openings");
    for(std::size_t i=0;i<x.size();++i){
        w.comparison();
        require(x[i].flags==y[i].flags&&((x[i].volume<a.negative)==(y[i].volume<b.negative)),
                "opening support or label mismatch");
    }
    const auto& u=a.traces[l];const auto& v=b.traces[r];
    require(u.size()==v.size(),"unmatched wall traces");
    for(std::size_t i=0;i<u.size();++i){
        w.comparison();
        require(u[i].flags==v[i].flags&&u[i].openings==v[i].openings&&u[i].interior==v[i].interior&&
            u[i].corners==v[i].corners,"wall traces differ in support, orientation or corners");
    }
}
} // namespace algoplasma::geometry::implicit::detail::convex

// 2026-12-19 23:50 +0800 | Kunpeng Zhong | create (Codex-assisted)

// 2026-12-19 23:55 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 00:28 +0800 | Kunpeng Zhong | edit (Codex-assisted)
