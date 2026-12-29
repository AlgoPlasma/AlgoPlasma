// SPDX-License-Identifier: GPL-3.0-only
#include "cylindrical_quadric.hpp"
#include "cylindrical_height_arithmetic.hpp"
#include <algorithm>
#include <map>
#include <numeric>
#include <set>

namespace algoplasma::geometry::implicit::detail::polar {
namespace {
using namespace height_arithmetic;
using Id=std::size_t;
using Maybe=std::optional<Id>;
using Trim=CylindricalHeightTrim;
using Sides=std::array<Maybe,2>;
using Uses=std::vector<std::pair<Id,int>>;
void require(bool ok,const char* why){
    if(!ok)fail("CYLINDRICAL_QUADRIC_PROOF",why,"finite polar partition");
}
Index step(Index index,int axis){++index[axis];return index;}
struct Classes {
    std::vector<Id> parent;
    Id next(){
        charge_record(2);
        const auto i=parent.size();parent.push_back(i);return i;
    }
    Id root(Id i){
        while(parent[i]!=i){charge_node();parent[i]=parent[parent[i]];i=parent[i];}
        return i;
    }
    void join(Id a,Id b){
        a=root(a);b=root(b);if(a!=b)parent[std::max(a,b)]=std::min(a,b);
    }
};
struct Unit {Id host;Sides body;Maybe eb;};
struct Side {Id box;int upper;};
struct Edge {
    Vertex first,last;
    Segment geometry;
    Uses uses;
    bool real;
};
struct Piece {
    Panel panel;
    Id host;
    Sides sides;
};
// A monotone angular projection m and a one-sided axial distance reduce
// F to r²-2rm+D+k(z-c)². On a fixed r section the extreme corners are
// constant. Cutting at both of their radial turning points makes the
// open radial range of either sign and their intersection intervals.
// Strict sign sets retract to those corner lines. The zero set is a
// continuous sweep of one arc per nonempty interior range.
struct Builder {
    CylindricalPureTopology& graph;
    CylindricalHeightSupport& support;
    AnalysisWork& work;
    const CylindricalGrid& grid;
    Exact exact;
    Atlas atlas;
    std::array<std::vector<bool>,3> physical;
    std::array<std::vector<Id>,3> host;
    std::map<Index,Id> cells;
    std::map<std::pair<Index,int>,std::vector<Side>> walls;
    Classes volumes,faces;
    std::vector<Unit> units;
    std::vector<Piece> pieces;
    std::map<std::tuple<Index,int,int>,Id> lines;
    std::vector<Edge> edges;
    Builder(CylindricalPureTopology& g,CylindricalHeightSupport& h,AnalysisWork& w):
        graph(g),support(h),work(w),grid(g.grid),exact(w.budget.line.maximum_coefficient_bits){}
    Rational square(const Rational& x)const{return exact.mul(x,x);}
    Rational dot(Vector a,Vector b)const{return exact.add(exact.mul(a[0],b[0]),exact.mul(a[1],b[1]));}
    bool axis(const Index& p)const{return atlas.radius_squared[p[0]]==0;}
    Index wrap(Index p)const{
        if(p[1]==atlas.rays.size()-1)p[1]=0;
        return p;
    }
    Vertex vertex(Index p,int along=3)const{
        p=wrap(p);
        if(axis(p)&&along>=2)p[1]=0;
        return {p,along};
    }
    bool native(const Vertex& v)const{
        for(int a=0;a<3;++a)if(a!=v.along&&!physical[a][v.knot[a]])return false;
        return true;
    }
    void geometry(){
        const auto& law=support.proof.law;
        const auto d=exact.mul(2,law.radial_squared);
        auto& c=atlas.centre;
        c={exact.div(-law.x,d),exact.div(-law.y,d),exact.div(-law.axial,exact.mul(2,law.axial_squared))};
        atlas.orientation=CORE::sign(law.radial_squared);
        atlas.axial_weight=exact.div(law.axial_squared,law.radial_squared);
        atlas.offset_squared=exact.add(square(c[0]),square(c[1]));
        atlas.square=exact.add(exact.add(atlas.offset_squared,exact.mul(atlas.axial_weight,square(c[2]))),
                               -exact.div(law.constant,law.radial_squared));
        require(atlas.square>0&&atlas.axial_weight>0&&atlas.offset_squared>0,"positive shifted ellipsoid required");
        require(!grid.angular_edges&&8%grid.shape[1]==0,"physical angular edges need exact rational directions");
        charge_record(40);
        const Vector centre{c[0],c[1]};
        const auto top=[](const Vector& p){return p[1]>0||(p[1]==0&&p[0]>0);};
        const auto less=[&](const Vector& a,const Vector& b){
            charge_comparison();
            if(top(a)!=top(b))return top(a);
            return exact.mul(a[0],b[1])>exact.mul(b[0],a[1]);
        };
        std::map<Vector,bool,decltype(less)> directions(less);
        const std::array<Vector,8> directions8{{{1,0},{1,1},{0,1},{-1,1},{-1,0},{-1,-1},{0,-1},{1,-1}}};
        const auto stride=8/grid.shape[1];
        for(Id j=0;j<8;j+=std::min<Id>(stride,2))directions.emplace(directions8[j],j%stride==0);
        directions.emplace(centre,false);
        directions.emplace(Vector{-c[0],-c[1]},false);
        std::map<Rational,bool> radii,heights;
        for(const auto& r:grid.radial_edges){charge_record(2);radii.emplace(square(r),true);}
        for(const auto& z:grid.axial_edges){charge_record(2);heights.emplace(z,true);}
        const auto add_knot=[&](auto& knots,const Rational& at){
            if(at>knots.begin()->first&&at<knots.rbegin()->first){charge_record(2);knots.emplace(at,false);}
        };
        add_knot(heights,c[2]);
        for(const auto& [v,real]:directions){
            charge_record(6);
            const auto h=dot(centre,v);
            auto m2=exact.div(square(h),dot(v,v));
            if(h>0)add_knot(radii,m2);
            atlas.rays.push_back({v,std::move(m2),CORE::sign(h)});
            physical[1].push_back(real);
        }
        atlas.rays.push_back(atlas.rays.front());physical[1].push_back(true);
        for(const auto& [r,s]:radii){atlas.radius_squared.push_back(r);physical[0].push_back(s);}
        for(const auto& [z,s]:heights){atlas.z.push_back(z);physical[2].push_back(s);}
        for(int a=0;a<3;++a){
            charge_record(3*physical[a].size());
            Id index=0;
            for(Id i=0;i+1<physical[a].size();++i){
                if(i&&physical[a][i])++index;
                host[a].push_back(index);
            }
            require(index+1==grid.shape[a],"internal cuts lost a physical cell");
        }
        for(Id i=0;i<grid.cells.size();++i){charge_record(2);cells.emplace(grid.cells[i].offset,i);}
    }
    Rational offset(Id k)const{
        return exact.add(exact.add(atlas.offset_squared,-atlas.square),
                         exact.mul(atlas.axial_weight,square(exact.add(atlas.z[k],-atlas.centre[2]))));
    }
    int sign(Index p)const{
        const auto r=atlas.radius_squared[p[0]];
        const auto& ray=atlas.rays[p[1]];
        const auto s=quadratic_sign(exact.add(r,offset(p[2])),-2*ray.sign,exact.mul(r,ray.projection_squared),exact);
        require(s,"a grid or stationary vertex lies on the quadric");
        return s;
    }
    struct Crossing {
        Bound radius;
        // r² = base + coefficient * sqrt(radicand) with r strictly positive.
        Rational base,coefficient,radicand;
        unsigned bits;
    };
    bool equal(const Crossing& a,const Crossing& b)const{
        const auto x=exact.add(a.base,-b.base);
        // Check the sign first to exclude the extraneous root after squaring.
        if(quadratic_sign(x,a.coefficient,a.radicand,exact)!=
           quadratic_sign(0,b.coefficient,b.radicand,exact))return false;
        const auto d=exact.add(square(x),exact.add(exact.mul(square(a.coefficient),a.radicand),
                                                 -exact.mul(square(b.coefficient),b.radicand)));
        return quadratic_sign(d,exact.mul(2,exact.mul(x,a.coefficient)),a.radicand,exact)==0;
    }
    Crossing crossing(Index p,bool leaving,unsigned bits){
        const auto& ray=atlas.rays[p[1]];
        const auto prec=std::min<std::size_t>(192,work.budget.line.maximum_coefficient_bits/4);
        require(prec>=32,"insufficient precision for the radial cut");
        const auto radical=[&](const Rational& x){
            if(auto y=cylindrical_exact_sqrt(x))return Bound{*y,*y};
            return cylindrical_sqrt_enclosure(x,prec,work);
        };
        // r=m +/- sqrt(m²-D). The high-r branch leaves the solid.
        const Rational delta=exact.add(ray.projection_squared,-offset(p[2]));
        require(delta>0,"crossed edge lacks a simple radial root");
        auto r=exact.sum(exact.scale(ray.sign,radical(ray.projection_squared)),
                         exact.scale(leaving?1:-1,radical(delta)));
        require(r[0]>0&&square(r[0])>atlas.radius_squared[p[0]]&&square(r[1])<atlas.radius_squared[p[0]+1],
                "positive radial root is not separated from its two bounding knots");
        return {std::move(r),exact.add(ray.projection_squared,delta),(leaving?2:-2)*ray.sign,
                exact.mul(ray.projection_squared,delta),bits};
    }
    void partition(Box& box){
        std::vector<Crossing> ordered;
        unsigned mask=0,final_mask=0;
        for(unsigned i=0;i<4;++i){
            const auto bit=1u<<i;
            if(box.inside&(1u<<(2*i)))mask|=bit;
            if(box.inside&(2u<<(2*i)))final_mask|=bit;
            if(!((mask^final_mask)&bit))continue;
            charge_record(9);
            const auto& p=box.lower;
            auto cut=crossing({p[0],p[1]+i%2,p[2]+i/2},!(final_mask&bit),bit);
            auto it=ordered.begin();
            for(;it!=ordered.end();++it){
                charge_comparison();
                if(cut.radius[0]>it->radius[1])continue;
                if(cut.radius[1]<it->radius[0])break;
                require(equal(cut,*it),"different radial events have overlapping certificates");
                it->bits|=bit;
                cut.bits=0;
                break;
            }
            if(cut.bits)ordered.insert(it,std::move(cut));
        }
        for(auto& cut:ordered){
            mask^=cut.bits;
            box.radial_cuts.push_back({std::move(cut.radius),cut.bits,mask});
        }
        require(mask==final_mask,"incomplete radial partition");
    }
    Id piece(Panel panel,Id carrier,Sides owners){
        charge_record(7);
        pieces.push_back({panel,carrier,owners});
        return faces.next();
    }
    void boxes(){
        std::map<Index,int> signs;
        for(Id i=0;i<host[0].size();++i)for(Id j=0;j<host[1].size();++j)for(Id k=0;k<host[2].size();++k){
            charge_node();charge_record(25);
            const Id row=units.size();
            const Index key{i,j,k};
            const Id cell=cells.at({host[0][i],host[1][j],host[2][k]});
            Box b{key,0};
            for(unsigned mask=0;mask<8;++mask){
                const Index p{i+(mask&1),j+((mask>>1)&1),k+(mask>>2)};
                auto [pos,fresh]=signs.try_emplace(p,0);
                if(fresh){charge_record(2);pos->second=sign(p);}
                if(pos->second<0)b.inside|=1u<<mask;
            }
            partition(b);
            Unit part{cell,{},{}};
            if(b.inside)part.body[0]=volumes.next();
            if(b.inside!=255)part.body[1]=volumes.next();
            if(part.body[0]&&part.body[1])part.eb=piece({row,3,0,0},cell,part.body);
            units.push_back(part);
            atlas.boxes.push_back(std::move(b));
            for(int a=0;a<3;++a)for(int side=0;side<2;++side){
                const auto plane=wrap(side?step(key,a):key);
                if(a==0&&axis(plane))continue;
                charge_record(3);walls[{plane,a}].push_back({row,side});
            }
        }
    }
    void line(Vertex start,Vertex end,Index knot,int along,int sign,Id face,int direction){
        if(along==1&&axis(knot))return; // The angular side has zero length.
        knot=vertex(knot,along).knot;
        auto [it,fresh]=lines.try_emplace(std::make_tuple(knot,along,sign),edges.size());
        if(fresh){
            charge_record(10);
            edges.push_back({start,end,{knot,along,sign},{},native({knot,along})});
        }
        auto& edge=edges.at(it->second);
        charge_record(2);edge.uses.emplace_back(face,direction);
    }
    void wall(Index p,int a,const std::vector<Side>& sides){
        charge_node();
        const auto real=physical[a][p[a]];
        const auto u=(a+1)%3,v=(a+2)%3;
        const std::array<Index,4> q{p,step(p,u),step(step(p,u),v),step(p,v)};
        std::array<int,4> labels;
        const auto first=sides.front();
        const auto& box=atlas.boxes[first.box];
        const std::array<unsigned,4> corners{0u,1u<<u,(1u<<u)|(1u<<v),1u<<v};
        for(int j=0;j<4;++j)labels[j]=box.inside&(1u<<(corners[j]+(first.upper<<a)))?-1:1;
        const bool cut=std::any_of(labels.begin(),labels.end(),[&](auto s){return s!=labels[0];});
        // In a full-turn cell the physical seam has two occurrences in
        // the same host. Retain the wall but continue both open chambers.
        if(!real||(a==1&&grid.shape[1]==1)){
            require(sides.size()==2,"an internal cut has only one neighbour");
            const auto& lo=units[sides[0].box];
            const auto& hi=units[sides[1].box];
            require(lo.host==hi.host,"an internal cut crossed a host boundary");
            for(int i=0;i<2;++i)if(cut||i==(labels[0]>0))
                volumes.join(lo.body[i].value(),hi.body[i].value());
            if(cut)faces.join(lo.eb.value(),hi.eb.value());
            if(!real)return;
        }
        Maybe carrier;
        std::array<Sides,2> owners{};
        for(const auto& side:sides){
            const auto& unit=units[side.box];
            const auto key=grid.cells[unit.host].faces[2*a+side.upper];
            require(key&&(!carrier||key==carrier),"inconsistent physical grid wall");
            carrier=key;
            for(int i=0;i<2;++i)if(cut||i==(labels[0]>0)){
                auto& owner=owners[i][1-side.upper];
                require(!owner&&unit.body[i],"incomplete signed wall attachment");
                owner=unit.body[i];
            }
        }
        std::array<Maybe,2> wall_ids;
        for(int i=0;i<2;++i)if(cut||i==(labels[0]>0))
            wall_ids[i]=piece({first.box,a,first.upper,i?1:-1},*carrier,owners[i]);
        // The wall order is counter-clockwise about its coordinate-positive
        // normal. The trace closes the inside patch. The other opening and
        // adjacent solid surfaces inherit opposite boundary directions.
        std::array<std::optional<Vertex>,2> ends;
        for(int j=0;j<4;++j){
            const int next=(j+1)%4,along=j%2?v:u,direction=j<2?1:-1;
            const int low=direction==1?j:next,high=direction==1?next:j;
            const auto knot=q[low];
            const auto start=vertex(knot),finish=vertex(q[high]);
            const auto sign=labels[low];
            const Id id=*wall_ids[sign>0];
            if(sign==labels[high])line(start,finish,knot,along,sign,id,direction);
            else{
                const auto hit=vertex(knot,along);
                line(start,hit,knot,along,sign,id,direction);
                line(hit,finish,knot,along,-sign,*wall_ids[sign<0],direction);
                auto& endpoint=ends[labels[j]>0];
                require(!endpoint,"a monotone physical wall cannot have four crossings");
                endpoint=hit;
            }
        }
        if(cut){
            require(ends[0]&&ends[1],"an open trace is missing its endpoints");
            charge_record(15);
            Edge trace{*ends[0],*ends[1],{p,a,0},{{*wall_ids[0],1},{*wall_ids[1],-1}},true};
            for(const auto& side:sides)
                trace.uses.emplace_back(units[side.box].eb.value(),side.upper?-1:1);
            edges.push_back(std::move(trace));
        }
    }
    void publish(){
        for(const auto& [key,sides]:walls)wall(key.first,key.second,sides);
        for(auto& e:edges)if(!e.real){
            require(e.uses.size()==2&&e.uses[0].second==-e.uses[1].second,
                "interior patch edge lacks its opposite occurrence");
            const auto a=e.uses[0].first,b=e.uses[1].first;
            require(pieces[a].host==pieces[b].host,"artificial edge crossed a physical wall");
            faces.join(a,b);
        }
        if(grid.shape[1]==1)for(const auto& edge:edges){
            if(!edge.real||!edge.geometry.sign||edge.geometry.along==1||edge.geometry.knot[1])continue;
            for(auto [a,da]:edge.uses)for(auto [b,db]:edge.uses){
                if(a>=b)continue;
                const auto& l=pieces[a];
                const auto& r=pieces[b];
                if(l.panel.axis!=1&&l.panel.axis==r.panel.axis&&l.host==r.host&&l.panel.sign==r.panel.sign){
                    require(da==-db,"inconsistent periodic continuation of a wall");
                    faces.join(a,b);
                }
            }
        }
        std::map<Id,Id> body_map,face_map;
        const auto& rules=support.proof.materials;
        for(Id j=0;j<units.size();++j)for(int side=0;side<2;++side)if(auto row=units[j].body[side]){
            charge_node();charge_record();
            const auto root=volumes.root(*row);
            auto [pos,fresh]=body_map.try_emplace(root,graph.fragments.size());
            if(fresh){
                const auto label=atlas.orientation>0?side:1-side;
                const auto& m=rules[label];
                charge_record(13+m.material.value.size()+m.region.value.size());
                graph.fragments.push_back({units[j].host,m.material,m.region,pos->second});
                support.volumes.push_back(label==0?Trim::Below:Trim::Above);
                atlas.bodies.emplace_back();
            }
            atlas.bodies.at(pos->second).push_back(j);
        }
        for(Id j=0;j<pieces.size();++j){
            charge_node();charge_record(2);
            auto& piece=pieces[j];
            for(auto& id:piece.sides)if(id)id=body_map.at(volumes.root(*id));
            const auto trim=piece.panel.axis==3?Trim::Surface:Trim::Whole;
            if(trim==Trim::Surface&&atlas.orientation<0)std::swap(piece.sides[0],piece.sides[1]);
            const auto root=faces.root(j);
            auto [pos,fresh]=face_map.try_emplace(root,support.faces.size());
            if(fresh){
                charge_record(13);
                support.faces.push_back({trim,piece.host,piece.sides});
                atlas.faces.emplace_back();
            }
            const auto& wall=support.faces[pos->second];
            require(wall.trim==trim&&wall.carrier==piece.host&&wall.fragments==piece.sides,
                    "a connected patch changes owner at a partition line");
            atlas.faces[pos->second].push_back(piece.panel);
        }
        for(auto& edge:edges)if(edge.real)for(auto& [face,direction]:edge.uses){
            face=face_map.at(faces.root(face));
            if(support.faces[face].trim==Trim::Surface)direction*=atlas.orientation;
        }
        // A seam in the relative interior is visited twice by the same face.
        if(grid.shape[1]==1)for(auto& edge:edges)if(edge.real)
            for(auto& [a,da]:edge.uses)for(auto& [b,db]:edge.uses)
                if(a==b&&da&&da==-db)da=db=0;
    }
    void skeleton(){
        std::map<Vertex,std::vector<std::pair<Id,int>>> ends;
        std::map<Vertex,Id> original;
        const auto endpoint=[&](const Vertex& v){
            auto [pos,fresh]=original.try_emplace(v,atlas.points.size());
            if(fresh){charge_record(5);atlas.points.push_back(v);}
            return pos->second;
        };
        for(Id i=0;i<edges.size();++i)if(edges[i].real){
            charge_node();charge_record(8);
            const auto& edge=edges[i];
            ends[edge.first].emplace_back(i,1);
            ends[edge.last].emplace_back(i,-1);
        }
        // Compress only internal degree-two events. Actual mesh vertices,
        // intersections and the seam are preserved in the common skeleton.
        charge_record(edges.size());
        std::vector<bool> seen(edges.size());
        for(int loop=0;loop<2;++loop)for(Id row=0;row<edges.size();++row){
            if(!edges[row].real||seen[row])continue;
            const auto& first=edges[row];
            if(!loop&&!native(first.first)&&!native(first.last))continue;
            int direction=loop||native(first.first)?1:-1;
            const auto start=direction>0?first.first:first.last;
            Chain chain;
            if(!loop)chain.ends[0]=endpoint(start);
            Id i=row;
            for(;;){
                charge_node();charge_record(3);
                require(!seen[i],"a finite edge was visited twice");
                seen[i]=true;
                const auto& edge=edges[i];
                chain.pieces.push_back(edge.geometry);
                charge_record(2*edge.uses.size());
                auto uses=edge.uses;
                for(auto& use:uses)use.second*=direction;
                std::sort(uses.begin(),uses.end());
                if(chain.uses.empty())chain.uses=std::move(uses);
                else require(uses==chain.uses,"edge incidence changed at an artificial event");
                const auto end=direction>0?edge.last:edge.first;
                if(native(end)){
                    require(!loop,"a supposedly closed curve reached a native endpoint");
                    chain.ends[1]=endpoint(end);break;
                }
                const auto& at=ends.at(end);
                require(at.size()==2,"a partition vertex has no unique continuation");
                const auto& next=at[at.front().first==i?1:0];
                i=next.first;direction=next.second;
                if(i==row){require(loop,"a native edge closed on an internal vertex");break;}
            }
            charge_record(6);atlas.curves.push_back(std::move(chain));
        }
    }
};
} // namespace

std::shared_ptr<const Atlas> build(CylindricalPureTopology& out,CylindricalHeightSupport& height,AnalysisWork& work){
    Builder b(out,height,work);
    b.geometry();b.boxes();b.publish();b.skeleton();
    return std::make_shared<const Atlas>(std::move(b.atlas));
}
} // namespace algoplasma::geometry::implicit::detail::polar

// 2026-12-26 18:43 +0800 | Kunpeng Zhong | create (Codex-assisted)
