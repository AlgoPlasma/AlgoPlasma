// SPDX-License-Identifier: GPL-3.0-only
#include "coupled_fiber_geometry.hpp"
#include "piecewise_geometry_detail.hpp"
#include <algorithm>
#include <deque>
#include <map>

namespace algoplasma::geometry::implicit::detail {
namespace {

void require(bool ok,const char* message){
    if(!ok)fail("COUPLED_FIBER_BOUNDARY_UNRESOLVED",message,"coupled fiber boundary");
}
Sign wall_sign(const CoupledFiberGeometry& geometry,std::size_t stratum,FiberLevel knot){
    const auto& role=geometry.topology.mosaic.root_knots[knot];
    return role.trace?geometry.topology.projected_stratum(stratum).signs[*role.trace].sign:role.certified_sign;
}
FiberLevel canonical(const CoupledFiberGeometry& geometry,std::size_t stratum,FiberLevel level){
    charge_comparison();
    return level==geometry.root_level()?geometry.root_at_stratum[stratum]:level;
}

} // namespace

std::array<FiberLevel,2> coupled_body_interval(const CoupledFiberGeometry& geometry,const CoupledFiberBody& body,
    std::size_t stratum){
    const auto& topology=geometry.topology;
    const auto root=topology.proof.axes[0];
    const auto cell=topology.hosts[body.host].index[root]-topology.grid.original.first_cell[root];
    const auto low=static_cast<FiberLevel>(cell);
    const auto high=static_cast<FiberLevel>(cell+1);
    const auto phase=body.phase%2?Sign::Positive:Sign::Negative;
    charge_comparison();
    const bool right=(phase==Sign::Positive)==geometry.increasing;
    if(right){
        charge_comparison();
        return {wall_sign(geometry,stratum,low)==phase?low:canonical(geometry,stratum,geometry.root_level()),high};
    }
    charge_comparison();
    return {low,wall_sign(geometry,stratum,high)==phase?high:canonical(geometry,stratum,geometry.root_level())};
}

std::array<FiberVertex,2> coupled_edge_ends(const CoupledFiberGeometry& geometry,const FiberEdge& edge){
    charge_node();
    if(!edge.projected())return {{{edge.stratum,edge.levels[0]},{edge.stratum,edge.levels[1]}}};
    const auto& topology=geometry.topology;
    const auto& address=topology.mosaic.representatives[edge.stratum];
    const auto& native=topology.partition(address.strip).supports()[address.stratum].arc;
    require(native.has_value(),"a lifted edge needs an actual original projected arc");
    const auto first=topology.projected_id(address.strip,native->endpoints[0]),last=topology.projected_id(address.strip,native->endpoints[1]);
    return {{{first,canonical(geometry,first,edge.levels[0])},{last,canonical(geometry,last,edge.levels[0])}}};
}

namespace {

struct CurveAddress {std::size_t curve;int direction;};

class BoundaryBuilder {
public:
    BoundaryBuilder(CoupledFiberGeometry result,const MaterialTopologyLimits& limits,int plane_slope)
        :geometry_(std::move(result)),limits_(limits),plane_slope_(plane_slope){
        const auto& axes=geometry_.topology.proof.axes;
        orientation_=(axes[0]+1)%3==axes[1]?1:-1;
    }
    CoupledFiberGeometry build(){
        for(std::size_t i=0;i<topology().faces.size();++i)collect_edges(i);
        collect_continuations();
        for(const auto& [edge,unused]:face_stars_){
            (void)unused;
            charge_node();
            if(!curve_of_.count(edge))curve(edge);
        }
        for(std::size_t i=0;i<face_edges_.size();++i)cycle(i);
        return std::move(geometry_);
    }

private:
    CoupledFiberGeometry geometry_;
    const MaterialTopologyLimits& limits_;
    int plane_slope_,orientation_;
    std::size_t relations_=0;
    std::vector<std::map<FiberEdge,int>> face_edges_;
    std::map<FiberEdge,std::vector<std::size_t>> face_stars_;
    std::map<FiberVertex,std::array<FiberEdge,2>> continuation_;
    std::map<FiberEdge,CurveAddress> curve_of_;
    std::map<FiberVertex,std::size_t> vertices_;

    const CoupledFiberTopology& topology()const{return geometry_.topology;}
    std::array<FiberVertex,2> ends(const FiberEdge& edge,int direction=1)const{
        auto result=coupled_edge_ends(geometry_,edge);
        if(direction<0)std::swap(result[0],result[1]);
        return result;
    }
    void relation(std::size_t n=1){
        if(n>limits_.maximum_relations-relations_)
            fail("TOPOLOGY_RELATION_BUDGET","coupled fiber boundary relation limit","coupled fiber boundary");
        charge_record(n);relations_+=n;
    }
    void feature(){
        if(geometry_.vertices.size()+geometry_.curves.size()>=limits_.maximum_features)
            fail("TOPOLOGY_FEATURE_BUDGET","coupled fiber boundary feature limit","coupled fiber boundary");
        relation(2);
    }
    void edge(std::map<FiberEdge,int>& walk,FiberEdge where,int direction){
        charge_node();
        const auto found=walk.find(where);
        if(found!=walk.end())found->second+=direction;
        else{relation(2);walk.emplace(where,direction);}
    }
    void lifted(std::map<FiberEdge,int>& walk,std::size_t stratum,FiberLevel level,int direction){
        const auto actual=canonical(geometry_,stratum,level);
        edge(walk,{stratum,{actual,actual}},direction);
    }
    void segment(std::map<FiberEdge,int>& walk,std::size_t at,std::array<FiberLevel,2> levels,int direction){
        for(auto& level:levels)level=canonical(geometry_,at,level);
        if(levels[0]!=levels[1])edge(walk,{at,levels},direction);
    }
    void collect_edges(std::size_t id){
        charge_node();relation();
        auto& boundary=face_edges_.emplace_back();
        const auto& face=topology().faces[id];
        const auto& proof=topology().proof;
        const auto& partition=topology().partition(face.strip);
        const auto physical=[&](auto local){return topology().projected_id(face.strip,local);};
        const auto [root,profile,axial]=proof.axes;
        const bool q=face.source==proof.source;
        const bool projected=q||(face.grid_face&&face.grid_face->axis==root);
        const auto& body=topology().bodies[face.bodies[0]?*face.bodies[0]:*face.bodies[1]];
        if(projected){
            const auto level=q?geometry_.root_level():static_cast<FiberLevel>(face.grid_face->fixed_index-
                topology().grid.original.first_cell[root]);
            const int sign=q&&!geometry_.increasing?-orientation_:orientation_;
            for(auto id:face.strata)if(const auto& raw=partition.supports()[id].face){
                for(const auto& walk:raw->walks)for(const auto& use:walk)
                    lifted(boundary,physical(use.stratum),level,use.direction*sign);
            }
        }else{
            const int grid_sign=face.grid_face&&face.grid_face->axis==profile?-1:1;
            const int sign=orientation_*(face.source?plane_slope_:grid_sign);
            for(auto id:face.strata)if(const auto& raw=partition.supports()[id].arc){
                charge_node();
                const auto span=physical(id);
                const auto levels=coupled_body_interval(geometry_,body,span);
                require(levels[0]!=levels[1],"a ruled face must have a positive physical fiber");
                segment(boundary,physical(raw->endpoints[0]),levels,sign);
                lifted(boundary,span,levels[1],sign);
                segment(boundary,physical(raw->endpoints[1]),levels,-sign);
                lifted(boundary,span,levels[0],-sign);
            }
        }
        for(auto at=boundary.begin();at!=boundary.end();){
            charge_node();
            if(at->second==0){at=boundary.erase(at);continue;}
            require(at->second==1||at->second==-1,"only one oriented occurrence may survive on a physical face boundary");
            relation(2);face_stars_[at->first].push_back(id);
            ++at;
        }
        require(!boundary.empty(),"a bounded physical face must have a boundary");
    }
    std::pair<int,std::int64_t> carrier(const FiberEdge& edge)const{
        const auto& address=topology().mosaic.representatives[edge.stratum];
        const auto& partition=topology().partition(address.strip);
        const auto& row=partition.supports()[address.stratum];
        if(!row.request_edges.empty()){
            const auto side=static_cast<unsigned>(row.request_edges.front());
            const auto axis=topology().proof.axes[1+side/2];
            const auto columns=topology().mosaic.shape[1];
            const auto offset=side<2?address.strip/columns+side%2:
                (columns>1?address.strip%columns+side%2:side%2*topology().grid.cell_shape[axis]);
            return {axis,topology().grid.original.first_cell[axis]+static_cast<std::int64_t>(offset)};
        }
        const auto& signs=partition.strata()[address.stratum].signs;
        if(signs[0].sign==Sign::Zero)return {-1,0};
        const auto knot=geometry_.root_at_stratum[edge.stratum];
        require(knot<geometry_.root_level(),
            "a surviving lifted edge needs a physical wall or actual original zero curve");
        return {-1,static_cast<std::int64_t>(knot)+1};
    }
    bool continuation(const FiberEdge& a,const FiberEdge& b)const{
        if(a.projected()!=b.projected())return false;
        if(!a.projected())return a.stratum==b.stratum;
        return a.levels[0]==b.levels[0]&&carrier(a)==carrier(b);
    }
    void collect_continuations(){
        std::map<FiberVertex,std::vector<FiberEdge>> branches;
        for(const auto& [edge,unused]:face_stars_){
            (void)unused;
            for(const auto& end:ends(edge)){relation(2);branches[end].push_back(edge);}
        }
        for(const auto& [point,edges]:branches){
            charge_node();
            if(edges.size()!=2)continue;
            if(face_stars_.at(edges[0])!=face_stars_.at(edges[1])||!continuation(edges[0],edges[1]))continue;
            relation(3);continuation_.emplace(point,std::array<FiberEdge,2>{edges[0],edges[1]});
        }
    }
    std::optional<FiberEdge> next(const FiberVertex& vertex,const FiberEdge& edge)const{
        charge_node();
        const auto at=continuation_.find(vertex);
        if(at==continuation_.end())return {};
        return at->second[0]==edge?at->second[1]:at->second[0];
    }
    std::size_t vertex(const FiberVertex& point){
        const auto at=vertices_.find(point);
        if(at!=vertices_.end())return at->second;
        feature();relation(2);
        const auto id=geometry_.vertices.size();
        geometry_.vertices.push_back(point);
        vertices_.emplace(point,id);
        return id;
    }
    void curve(const FiberEdge& seed){
        const auto id=geometry_.curves.size();
        feature();relation(3);
        std::deque<DirectedFiberEdge> spans{{seed,1}};
        curve_of_.emplace(seed,CurveAddress{id,1});
        auto [first,last]=ends(seed);
        const auto extend=[&](bool front,FiberVertex& endpoint){
            auto previous=seed;
            while(const auto following=next(endpoint,previous)){
                const auto links=ends(*following);
                const bool at_lower=links[0]==endpoint;
                require(at_lower||links[1]==endpoint,"continuous edges must share the same exact point");
                const int direction=at_lower==front?-1:1;
                relation(4);
                require(curve_of_.emplace(*following,CurveAddress{id,direction}).second,
                    "a coupled fiber curve must have two distinct physical endpoints");
                if(front)spans.push_front({*following,direction});
                else spans.push_back({*following,direction});
                endpoint=links[at_lower?1:0];
                previous=*following;
            }
        };
        extend(true,first);extend(false,last);
        require(!(first==last),"a coupled fiber curve must have distinct end occurrences");
        const auto a=vertex(first),b=vertex(last);
        // Reserve the curve again after its two possibly new endpoints.
        if(geometry_.vertices.size()+geometry_.curves.size()>=limits_.maximum_features)
            fail("TOPOLOGY_FEATURE_BUDGET","coupled fiber boundary feature limit","coupled fiber boundary");
        relation(spans.size());
        geometry_.curves.push_back({{spans.begin(),spans.end()},{a,b}});
    }
    void cycle(std::size_t id){
        const auto& boundary=face_edges_[id];
        std::map<FiberVertex,DirectedFiberEdge> outgoing;
        for(const auto& [edge,direction]:boundary){
            const auto from=ends(edge,direction)[0];
            relation(2);
            require(outgoing.emplace(from,DirectedFiberEdge{edge,direction}).second,
                "each vertex of a nondegenerate physical face cycle needs one outgoing edge");
        }
        const auto start=outgoing.begin()->first;
        auto at=start;
        std::vector<CurveAddress> walk;
        do{
            charge_node();
            const auto use=outgoing.find(at);
            require(use!=outgoing.end(),"the actual directed physical boundary must close");
            auto actual=curve_of_.at(use->second.edge);
            actual.direction*=use->second.direction;
            relation();walk.push_back(actual);
            at=ends(use->second.edge,use->second.direction)[1];
            outgoing.erase(use);
        }while(!(at==start));
        require(outgoing.empty(),"the current coupled fiber face needs a single finite boundary cycle");
        std::size_t start_span=0;
        while(start_span<walk.size()&&walk[start_span].curve==walk[(start_span+walk.size()-1)%walk.size()].curve){
            charge_node();++start_span;
        }
        require(start_span<walk.size(),"a bounded nondegenerate face has a finite cycle with distinct carriers");
        std::rotate(walk.begin(),walk.begin()+start_span,walk.end());
        relation();auto& result=geometry_.cycles.emplace_back();
        for(std::size_t begin=0;begin<walk.size();){
            charge_node();
            const auto use=walk[begin];
            auto end=begin+1;
            while(end<walk.size()&&walk[end].curve==use.curve){
                charge_node();
                require(walk[end].direction==use.direction,"the complete finite curve has one direction in a face cycle");
                ++end;
            }
            require(end-begin==geometry_.curves[use.curve].spans.size(),"a physical boundary occurrence must retain the complete curve");
            relation(2);result.push_back({use.curve,use.direction});
            begin=end;
        }
    }
};

} // namespace

Result<CoupledFiberGeometry> build_coupled_fiber_geometry_with_work(CoupledFiberTopology topology,
    const MaterialTopologyLimits& limits,AnalysisWork& work){
    try{
        AnalysisScope scope(work);
        geometry_internal::Ledger ledger(work);auto& w=ledger.w;
        if(work.failure)fail(work.failure->code,work.failure->message,work.failure->location);
        const auto increasing=w.derived(topology.proof.root_slope)>0;
        const auto plane=w.derived(topology.proof.plane.slope)>0?1:-1;
        CoupledFiberGeometry geometry{std::move(topology),{},{},{},increasing,{}};
        const auto root=geometry.root_level();
        const auto strata=geometry.topology.mosaic.representatives.size();
        std::vector<FiberLevel> restricted_knots;
        for(FiberLevel knot=0;knot<root;++knot){
            charge_node();
            if(geometry.topology.mosaic.root_knots[knot].trace){charge_record();restricted_knots.push_back(knot);}
        }
        charge_record(strata);
        geometry.root_at_stratum.assign(strata,root);
        for(std::size_t stratum=0;stratum<strata;++stratum){
            for(auto knot:restricted_knots){
                charge_comparison();
                if(wall_sign(geometry,stratum,knot)!=Sign::Zero)continue;
                auto& level=geometry.root_at_stratum[stratum];
                require(level==root,"an analytic root cannot coincide with two distinct physical knots");
                level=knot;
            }
        }
        return success(BoundaryBuilder(std::move(geometry),limits,plane).build());
    }catch(const Failure& e){return failure<CoupledFiberGeometry>(e);}
}

} // namespace algoplasma::geometry::implicit::detail

// 2026-12-04 18:18 +08:00 | Kunpeng Zhong | create (Codex-assisted)

// 2026-12-04 18:53 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 19:00 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 19:36 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 20:00 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 20:17 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 21:09 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
