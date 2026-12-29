// SPDX-License-Identifier: GPL-3.0-only
#include "convex_shell.hpp"
#include "mother_geometry_detail.hpp"
#include <algorithm>
#include <limits>

namespace algoplasma::geometry::implicit::detail::convex {
namespace {
using Id=std::size_t;
using EdgeKey=SectionFaceKey;
using Pair=std::array<Id,2>;
using Faces=std::vector<Id>;
using Use=CarrierSpan::Use;
constexpr auto none=std::numeric_limits<Id>::max();
void require(bool ok,const char* why){
    if(!ok)fail("ENVELOPE_SHELL_UNRESOLVED",why,"finite quadratic shell");
}
void limit(Id count,Id maximum,const char* code){
    if(count>maximum)fail(code,"finite shell exceeds request capacity","quadratic topology");
}
struct Range {
    Id first,count,cell;
    unsigned side;
};
struct Link {
    ShellArc arc;
    std::vector<Use> uses;
    bool hidden=false;
};
struct Segment {Id arc;Q witness;};

struct Builder {
    const ConnectivityData& data;
    const Geometry& geometry;
    const MaterialTopologyLimits& limits;
    Work& w;
    Shell shell;
    std::array<std::vector<Q>,3> knots;
    std::vector<Id> base;
    std::map<SectionFaceKey,Range> ranges;
    std::map<EdgeKey,Faces> cuts;
    std::map<LocalIndex,Id> corners;
    std::map<EdgeKey,std::vector<Segment>> segments;
    std::vector<Link> links;
    Id incidences=0;

    Builder(const ConnectivityData& source,const MaterialTopologyLimits& capacities,Work& work)
        :data(source),geometry(*data.convex),limits(capacities),w(work){}

    void bodies(){
        const auto n=data.grid.cell_count;
        limit(data.stats.fragments,limits.maximum_fragments,"TOPOLOGY_FRAGMENT_BUDGET");
        w.record(n);
        for(unsigned axis=0;axis<3;++axis)
            for(const auto& edge:data.grid.exact_edges[axis])knots[axis].push_back(w.derived(edge));
        for(Id row=0;row<n;++row){
            w.node();base.push_back(shell.bodies.size());
            const auto cell=geometry.cell(row);
            w.record(w.product(3,cell.count));
            for(Id local=0;local<cell.count;++local){
                const auto phase=cell.count==1?cell.first:data.multiple.at(cell.first+local);
                shell.bodies.push_back({row,local,unsigned(phase)});
            }
        }
        require(shell.bodies.size()==data.stats.fragments,"missing finite body address");
    }
    void face(ShellFace item){
        const auto& sides=item.bodies;
        require(sides[0]!=sides[1],"identical or missing fragment incidence");
        incidences=mother_sum(incidences,Id(bool(sides[0]))+Id(bool(sides[1])));
        limit(incidences,limits.maximum_incidences,"TOPOLOGY_INCIDENCE_BUDGET");
        limit(mother_sum(shell.faces.size(),1),limits.maximum_faces,"TOPOLOGY_FACE_BUDGET");
        w.record(10);
        shell.faces.push_back(std::move(item));
    }
    void wall(LocalIndex key,unsigned axis){
        const auto knot=key[axis];
        auto low=key;
        if(knot)--low[axis];
        const std::array<std::optional<Id>,2> hosts{
            knot?std::optional<Id>{data.row(low)}:std::nullopt,
            knot<data.grid.cell_shape[axis]?std::optional<Id>{data.row(key)}:std::nullopt};
        const SectionFaceKey label{key,int(axis)};
        Range range{shell.faces.size(),1,none,0};
        std::array<const std::vector<Opening>*,2> patch{};
        for(unsigned side=0;side<2;++side)if(hosts[side]){
            auto region=geometry.regions.find(*hosts[side]);
            if(region==geometry.regions.end())continue;
            const unsigned wall=2*axis+1-side;
            patch[side]=&region->second.layout.openings[wall];
            range={shell.faces.size(),patch[side]->size(),*hosts[side],wall};
        }
        require(range.count>0,"grid wall without a channel");
        w.record(9);ranges.emplace(label,range);
        for(Id k=0;k<range.count;++k){
            ShellFace item{label,k,{}};
            for(unsigned side=0;side<2;++side)if(hosts[side]){
                const auto local=patch[side]?patch[side]->at(k).volume:0;
                item.bodies[side]=base[*hosts[side]]+local;
            }
            if(hosts[0]&&hosts[1])
                require(shell.bodies[*item.bodies[0]].phase==shell.bodies[*item.bodies[1]].phase,
                        "an ordinary channel must retain the same phase");
            face(std::move(item));
        }
    }
    void faces(){
        for(const auto& patch:shell.skeleton.patches){
            w.node();
            const auto& surface=geometry.regions.at(patch.cell).layout.surfaces[patch.surface];
            face({{data.index(patch.cell),3},patch.surface,
                  {base[patch.cell]+surface.volumes[0],base[patch.cell]+surface.volumes[1]}});
        }
        for(Id row=0;row<data.grid.cell_count;++row){
            auto index=data.index(row);
            for(unsigned axis=0;axis<3;++axis){
                w.node();
                if(!index[axis])wall(index,axis);
                auto key=index;++key[axis];
                wall(key,axis);
            }
        }
        const auto extra=shell.skeleton.patches.size();
        limit(extra,limits.maximum_source_bindings,"TOPOLOGY_SOURCE_BINDING_BUDGET");
        limit(shell.faces.size(),limits.maximum_pieces,"TOPOLOGY_PIECE_BUDGET");
    }
    // A root that is on two distinct coordinate walls of its physical
    // host belongs to a true grid edge. The strict bracket fixes its order
    // along this edge, even when two crossings occupy the same grid segment.
    void collect(const LocalIndex& key,unsigned wall,Id id){
        const auto& root=shell.skeleton.roots[id];
        for(unsigned axis:{(wall+1)%3,(wall+2)%3}){
            const unsigned fixed=3-axis-wall;
            if(root.negative[fixed]!=root.positive[fixed])continue;
            auto index=key;
            if(root.negative[fixed]==knots[fixed][index[fixed]+1])++index[fixed];
            if(root.negative[fixed]!=knots[fixed][index[fixed]])continue;
            w.record(6);
            cuts[{index,int(axis)}].push_back(id);
        }
    }
    void carriers(){
        const auto& skeleton=shell.skeleton;
        w.record(skeleton.spans.size());
        for(Id id=0;id<skeleton.spans.size();++id){
            const auto& span=skeleton.spans[id];
            w.node();w.record(6+2*span.uses.size());
            auto& link=links.emplace_back(Link{{id,span.ends},span.uses});
            if(!span.grid)continue;
            const auto& grid=*span.grid;
            const auto& [index,axis]=grid.key;
            const auto& range=ranges.at(grid.key);
            const auto use=span.uses.front();
            const auto cell=data.index(skeleton.patches[use.face].cell);
            // Relative to +axis the low cell uses this wall positively
            // and the high cell negatively. The EB closes its negative body.
            const int negative=cell[axis]==index[axis]?use.direction:-use.direction;
            w.record(4);
            for(unsigned phase=0;phase<2;++phase){
                require(grid.openings[phase]<range.count,"missing wall opening");
                link.uses.push_back({range.first+grid.openings[phase],phase?-negative:negative});
            }
            for(auto end:span.ends)collect(index,axis,end);
        }
    }
    Point at(LocalIndex key)const{
        return {knots[0][key[0]],knots[1][key[1]],knots[2][key[2]]};
    }
    Id corner(LocalIndex key){
        w.comparison();
        auto saved=corners.find(key);
        if(saved!=corners.end())return saved->second;
        w.record(8);
        auto point=shell.skeleton.roots.size()+shell.corners.size();
        corners.emplace(key,point);
        shell.corners.push_back(at(key));
        return point;
    }
    const std::vector<Segment>& edge(LocalIndex key,unsigned axis){
        const EdgeKey address{key,int(axis)};
        auto prior=segments.find(address);
        if(prior!=segments.end())return prior->second;
        w.record(6);
        auto& path=segments[address];
        auto& events=cuts[address];
        const auto bracket=[&](Id i){
            const auto& root=shell.skeleton.roots[i];
            return std::minmax(root.negative[axis],root.positive[axis]);
        };
        std::sort(events.begin(),events.end(),[&](Id a,Id b){
            w.comparison();return bracket(a).first<bracket(b).first;
        });
        events.erase(std::unique(events.begin(),events.end()),events.end());
        auto high=key;++high[axis];
        auto start=corner(key);
        auto left=knots[axis][key[axis]];
        const auto append=[&](Id end,const Q& right){
            require(left<=right,"overlapping distinct zero brackets on a physical edge");
            w.record(6);
            const auto id=links.size();
            ShellArc arc{{},{start,end}};
            links.push_back({arc,{}});
            path.push_back({id,w.div(w.add(left,right),2)});
            start=end;
        };
        for(auto event:events){
            const auto [lo,hi]=bracket(event);
            append(event,lo);
            left=hi;
        }
        append(corner(high),knots[axis][high[axis]]);
        return path;
    }
    Id opening(const Range& range,const Point& point){
        if(range.count==1)return range.first;
        const auto& region=geometry.regions.at(range.cell);
        const auto& wall=region.support.walls[range.side];
        const auto& groups=region.layout.openings[range.side];
        // The component witness is a strict rational point between two
        // consecutive physical events. A shared bracket vertex also works.
        const auto& cell=region.support;
        const auto value=cell.values.find(point);
        if(value!=cell.values.end()){
            const bool phase=value->second.sign>0;
            for(Id k=0;k<groups.size();++k)if((groups[k].volume>=region.layout.negative)==phase){
                for(auto flag:groups[k].flags){
                    w.comparison();
                    const auto& t=wall[flag].corners;
                    if(std::find(t.begin(),t.end(),point)!=t.end())return range.first+k;
                }
            }
        }
        const auto hit=locate(geometry.field,region,point,w).openings[range.side];
        require(bool(hit[0])!=bool(hit[1]),"wall perimeter lacks one strict opening");
        return range.first+(hit[0]?*hit[0]:*hit[1]);
    }
    void lines(){
        for(const auto& [label,range]:ranges){
            const auto& [key,normal]=label;
            // The two tangent directions form a positive orthogonal frame.
            for(unsigned offset=1;offset<=2;++offset)for(unsigned high=0;high<2;++high){
                const auto axis=(normal+offset)%3;
                auto start=key;start[3-normal-axis]+=high;
                const int direction=(offset==1)!=(high==1)?1:-1;
                for(const auto& part:edge(start,axis)){
                    w.node();w.record(2);
                    auto witness=at(start);witness[axis]=part.witness;
                    links[part.arc].uses.push_back({opening(range,witness),direction});
                }
            }
        }
    }
    void verify(Link& link){
        w.node();
        std::sort(link.uses.begin(),link.uses.end(),[&](const Use& a,const Use& b){
            w.comparison();return a.face<b.face;
        });
        // Each physical body closes independently. At a shared edge the
        // two incident shell uses must be paired with opposite signs.
        std::map<Id,Pair> counts;
        Id prior=none;
        for(const auto& use:link.uses){
            require(prior!=use.face,"self-adjacent finite edge");
            prior=use.face;
            const auto& faces=shell.faces.at(use.face);
            for(unsigned side=0;side<2;++side)if(faces.bodies[side]){
                w.record(3);
                ++counts[*faces.bodies[side]][(use.direction<0)!=bool(side)];
            }
        }
        require(!counts.empty(),"empty physical link");
        for(const auto& [body,count]:counts)
            require(count[0]==1&&count[1]==1,"incident finite shell does not cancel");
    }
    using Fans=std::vector<Faces>;
    void curves(std::vector<std::vector<ShellCycle::Use>>& boundaries){
        const auto n=mother_sum(shell.skeleton.roots.size(),shell.corners.size());
        w.record(w.product(2,n));
        Fans fan(n);
        for(Id id=0;id<links.size();++id){
            auto& link=links[id];verify(link);
            for(auto point:link.arc.ends){w.record();fan.at(point).push_back(id);}
        }
        Faces vertex(n,none);
        for(Id point=0;point<n;++point){
            const auto& incident=fan[point];
            w.node();
            if(incident.empty())continue;
            if(incident.size()==2){
                const auto& a=links[incident[0]];
                const auto& b=links[incident[1]];
                require(a.arc.span&&b.arc.span,"a host knot must be a physical vertex");
                require(a.uses.size()==b.uses.size(),"open curve changes face incidence");
                for(Id k=0;k<a.uses.size();++k)
                    require(a.uses[k].face==b.uses[k].face,"ordinary carrier joint changes support");
                continue;
            }
            require(incident.size()>=3,"unpaired zero endpoint");
            limit(shell.vertices.size()+1,limits.maximum_features,"TOPOLOGY_FEATURE_BUDGET");
            w.record();vertex[point]=shell.vertices.size();shell.vertices.push_back(point);
        }
        const auto visit=[&](Id first,Id start){
            w.node();
            const auto id=shell.curves.size();
            limit(mother_sum(shell.vertices.size(),id+1),limits.maximum_features,"TOPOLOGY_FEATURE_BUDGET");
            w.record(3);auto& curve=shell.curves.emplace_back();
            const auto reverse=links[first].arc.ends[1]==start;
            for(const auto& use:links[first].uses){
                w.record(2);
                boundaries[use.face].push_back({id,reverse?-use.direction:use.direction});
            }
            auto at=start,index=first;
            for(;;){
                auto& link=links[index];
                require(!link.hidden,"carrier span reused by two finite curves");
                link.hidden=true;
                auto arc=link.arc;
                if(arc.ends[1]==at){
                    std::swap(arc.ends[0],arc.ends[1]);
                    arc.line_direction=-1;
                }
                require(arc.ends[0]==at,"curve path misses its chart endpoint");
                w.record(3);curve.arcs.push_back(arc);
                at=arc.ends[1];
                if(vertex[at]!=none){
                    require(vertex[start]!=none,"a closed path has a stray vertex");
                    w.record(2);curve.vertices={vertex[start],vertex[at]};
                    break;
                }
                if(at==start)break;
                const auto& row=fan[at];index=row[0]==index?row[1]:row[0];
            }
        };
        for(auto point:shell.vertices)for(const auto first:fan[point])
            if(!links[first].hidden)visit(first,point);
        for(Id i=0;i<links.size();++i)if(!links[i].hidden)visit(i,links[i].arc.ends[0]);
    }
    void boundary(Id index,const std::vector<ShellCycle::Use>& boundary){
        auto& cycles=shell.cycles[index];
        const auto& face=shell.faces[index];
        std::map<Id,Id> outgoing;
        const auto ends=[&](const auto& use)->Pair{
            const auto& v=shell.curves[use.curve].vertices;
            if(v.empty())return {none,none};
            return {v[use.direction<0],v[use.direction>0]};
        };
        w.record(w.product(3,boundary.size()));
        for(Id i=0;i<boundary.size();++i){
            const auto first=ends(boundary[i])[0];
            if(first!=none)require(outgoing.emplace(first,i).second,"boundary has a repeated outgoing use");
        }
        std::vector<bool> seen(boundary.size());
        for(Id seed=0;seed<boundary.size();++seed)if(!seen[seed]){
            w.record(2);auto& cycle=cycles.emplace_back();
            auto current=seed;
            do{
                w.node();require(!seen[current],"boundary walk joins another cycle");
                seen[current]=true;
                w.record(2);cycle.uses.push_back(boundary[current]);
                const auto tail=ends(boundary[current])[1];
                if(tail==none)break;
                const auto next=outgoing.find(tail);
                require(next!=outgoing.end(),"face has an open boundary walk");
                current=next->second;
            }while(current!=seed);
            if(index<shell.skeleton.patches.size()){
                // Project the complement on the opposite side of the
                // first loop to infinity. A smooth positive-definite shell
                // patch lies on a sphere after an invertible affine map.
                cycle.inner=cycles.size()>1;
                continue;
            }
            const auto& arc=shell.curves[cycle.uses.front().curve].arcs.front();
            if(!arc.span)continue;
            const auto& trace=*shell.skeleton.spans[*arc.span].grid;
            if(trace.interior==LoopInterior::Open)continue;
            const unsigned phase=trace.interior==LoopInterior::Positive;
            cycle.inner=trace.openings[phase]!=face.opening;
        }
        if(index>=shell.skeleton.patches.size()){
            const auto outer=std::count_if(cycles.begin(),cycles.end(),[](const auto& c){return !c.inner;});
            require(outer==1,"a connected planar opening needs a single perimeter");
            auto first=std::find_if(cycles.begin(),cycles.end(),[](const auto& c){return !c.inner;});
            std::iter_swap(first,cycles.begin());
        }
    }
    void close(){
        w.record(w.product(2,shell.faces.size()));
        std::vector<std::vector<ShellCycle::Use>> boundaries(shell.faces.size());
        curves(boundaries);
        shell.cycles.resize(shell.faces.size());
        for(Id i=0;i<shell.faces.size();++i)boundary(i,boundaries[i]);
    }
};
}

Shell build_shell(std::shared_ptr<const ConnectivityData> data,const MaterialTopologyLimits& limits,Work& w){
    require(data&&data->convex&&!data->convex->field.profiles,"strict quadratic shell requires a convex partition");
    Builder builder{*data,limits,w};
    builder.shell.data=data;
    builder.shell.skeleton=trace_envelope(*data,w);
    builder.bodies();
    builder.faces();
    builder.carriers();
    builder.lines();
    builder.close();
    return std::move(builder.shell);
}
} // namespace algoplasma::geometry::implicit::detail::convex

// 2026-12-26 18:03 +0800 | Kunpeng Zhong | create (Codex-assisted)
