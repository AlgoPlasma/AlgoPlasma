// SPDX-License-Identifier: GPL-3.0-only
#include "convex_components.hpp"
#include <algorithm>
#include <limits>

namespace algoplasma::geometry::implicit::detail::convex {
namespace {
constexpr auto none=std::numeric_limits<std::size_t>::max();
using Edge=std::array<Point,2>;
using Pair=std::array<std::size_t,2>;
void require(bool condition,const char* why){
    if(!condition)fail("CONVEX_TRACE_UNRESOLVED",why,"finite wall trace");
}
// An edge of a flag has a unique root if and only if the endpoint signs
// differ. Its ordered exact bracket identifies that root on both triangles.
struct Node {
    bool boundary=false;
    std::size_t to=none,from=none;
};
struct Span {
    Pair ends;
    std::size_t triangle;
    Pair openings;
    bool visited=false;
};
struct Wall {
    const Field& field;
    const Box& box;
    const Cell& cell;
    Layout& layout;
    Work& w;
    unsigned side;
    unsigned u,v;
    std::map<Edge,std::size_t> roots;
    std::vector<Node> nodes;
    std::vector<Span> spans;
    std::vector<bool> border;

    bool perimeter(const Point& a,const Point& b)const{
        for(auto i:{u,v})
            if(a[i]==b[i]&&(a[i]==box.lower[i]||a[i]==box.upper[i]))return true;
        return false;
    }
    std::size_t root(const Point& a,const Point& b,bool outer){
        w.comparison();
        const Edge key{a,b}; // Negative first.
        const auto found=roots.find(key);
        if(found!=roots.end())return found->second;
        w.record(4);
        const auto id=nodes.size();
        roots.emplace(key,id);
        nodes.push_back({outer,none,none});
        return id;
    }
    void triangle(std::size_t index,const Pair& adjacent){
        const auto& t=cell.walls[side][index].corners;
        const auto d=[&](unsigned i,unsigned k){return w.add(t[i][k],-t[0][k]);};
        const auto ccw=w.add(w.mul(d(1,u),d(2,v)),-w.mul(d(2,u),d(1,v)));
        require(ccw!=0,"flat physical wall triangle");
        const auto order=ccw>0?std::array{0,1,2}:std::array{0,2,1};
        Pair ends{none,none};
        for(unsigned i=0;i<3;++i){
            const auto& a=t[order[i]];const auto& b=t[order[(i+1)%3]];
            const bool s=cell.values.at(a).sign>0,r=cell.values.at(b).sign>0;
            const auto outer=perimeter(a,b);
            if(outer){border.at(adjacent[s])=true;border.at(adjacent[r])=true;}
            if(s==r)continue;
            require(ends[s]==none,"ambiguous trace orientation");
            ends[s]=s?root(b,a,outer):root(a,b,outer);
        }
        if(ends[0]==none&&ends[1]==none)return;
        require(ends[0]!=none&&ends[1]!=none&&adjacent[0]!=none&&adjacent[1]!=none,
                "incomplete trace or missing open side");
        auto& from=nodes.at(ends[0]);auto& to=nodes.at(ends[1]);
        require(from.to==none&&to.from==none,"inconsistent directed uses at a crossing");
        from.to=to.from=spans.size();
        w.record(4);spans.push_back({ends,index,adjacent,false});
    }
    bool corner(std::size_t a,std::size_t b)const{
        const auto term=[&](std::size_t i){
            const auto flag=cell.walls[side][i].owner;
            return cell.flags[flag].term;
        };
        const auto& x=field.terms[term(a)].linear;
        const auto& y=field.terms[term(b)].linear;
        // The branch difference vanishes on the common edge. The
        // derivative along it is equal and nonzero at its strict root, so
        // parallel projected gradients there are necessarily equal.
        w.comparison();
        return x[u]!=y[u]||x[v]!=y[v];
    }
    void walk(std::size_t first,bool closed){
        const auto head=first;
        w.record();
        auto& trace=layout.traces[side].emplace_back();
        trace.openings=spans.at(first).openings;
        for(;;){
            auto& arc=spans.at(first);
            require(!arc.visited&&arc.openings==trace.openings,"trace changes neighbors or repeats a span");
            arc.visited=true;
            w.record();
            if(!trace.flags.empty()&&corner(trace.flags.back(),arc.triangle)){
                w.record();trace.corners.push_back(trace.flags.size());
            }
            trace.flags.push_back(arc.triangle);
            first=nodes.at(arc.ends[1]).to;
            if(first==head||first==none)break;
        }
        require(closed==(first==head),"trace endpoints disagree with wall perimeter");
        if(!closed)return;
        if(corner(trace.flags.back(),trace.flags.front())){
            w.record();trace.corners.insert(trace.corners.begin(),0);
        }
        trace.interior=LoopInterior::Negative; // Resolve the actual inner side below.
    }
    // The perimeter is the exterior seed. Removing a closed trace must
    // separate exactly one of its two adjacent channels from the seed.
    // Graph distance through nested simple loops gives their nesting depth.
    void orient(){
        auto& traces=layout.traces[side];
        const auto n=border.size();
        w.record(w.product(3,n));
        std::vector<std::vector<std::size_t>> adjacent(n);
        std::vector<std::size_t> depth(n,none),queue;
        for(const auto& t:traces){
            const auto x=t.openings[0],y=t.openings[1];
            require(x!=y,"one opening used on both sides of a zero trace");
            w.record(2);adjacent[x].push_back(y);adjacent[y].push_back(x);
        }
        for(std::size_t i=0;i<n;++i)if(border[i]){depth[i]=0;queue.push_back(i);}
        for(std::size_t i=0;i<queue.size();++i){
            const auto x=queue[i];
            for(const auto y:adjacent[x])if(depth[y]==none){
                depth[y]=depth[x]+1;
                queue.push_back(y);
            }
        }
        require(queue.size()==n,"unreachable open part of the wall");
        for(auto& t:traces)if(t.interior!=LoopInterior::Open){
            const auto x=depth[t.openings[0]],y=depth[t.openings[1]];
            require(x+1==y||y+1==x,"closed trace does not separate the wall");
            t.interior=x>y?LoopInterior::Negative:LoopInterior::Positive;
        }
    }
    void run(){
        const auto& wall=cell.walls[side];
        const auto& openings=layout.openings[side];
        if(openings.size()==1)return;
        w.record(wall.size()+openings.size());
        border.resize(openings.size());
        std::vector<Pair> labels(wall.size(),Pair{none,none});
        for(std::size_t j=0;j<openings.size();++j){
            const auto& opening=openings[j];
            const auto s=opening.volume>=layout.negative;
            for(auto i:opening.flags)labels[i][s]=j;
        }
        for(std::size_t i=0;i<wall.size();++i)triangle(i,labels[i]);
        for(const auto& node:nodes){
            const bool has_entry=node.from!=none,has_exit=node.to!=none;
            require(node.boundary?(has_entry!=has_exit):(has_entry&&has_exit),"stray endpoint on the wall");
            if(!has_entry)walk(node.to,false);
        }
        for(std::size_t i=0;i<spans.size();++i)if(!spans[i].visited)walk(i,true);
        orient();
    }
};
}
void trace_boundaries(const Field& field,const Box& box,const Cell& cell,Layout& layout,Work& w){
    for(unsigned side=0;side<6;++side){
        const auto axis=side/2;
        Wall{field,box,cell,layout,w,side,(axis+1)%3,(axis+2)%3,{},{},{},{}}.run();
    }
}
} // namespace algoplasma::geometry::implicit::detail::convex

// 2026-12-19 23:55 +0800 | Kunpeng Zhong | create (Codex-assisted)

// 2026-12-20 00:28 +0800 | Kunpeng Zhong | edit (Codex-assisted)
