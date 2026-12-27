// SPDX-License-Identifier: GPL-3.0-only
#include "cylindrical_skeleton_detail.hpp"
#include "cylindrical_aligned_detail.hpp"
#include "cylindrical_angular.hpp"
#include "cylindrical_channel_detail.hpp"
#include "cylindrical_height_detail.hpp"
#include "cylindrical_height_meridian.hpp"
#include "cylindrical_quadric.hpp"
#include "cylindrical_height_arithmetic.hpp"
#include "cylindrical_height_profile_detail.hpp"
#include "cylindrical_height_sector_detail.hpp"
#include "cylindrical_numeric_detail.hpp"
#include "planar_affine_detail.hpp"
#include "planar_algebraic_detail.hpp"
#include "algebraic_joint.hpp"
#include <map>
#include <tuple>

namespace algoplasma::geometry::implicit::detail {
namespace {
constexpr const char* location="cylindrical skeleton";
using Relation=CylindricalFeatureRelation;
using EdgeKind=CylindricalFeatureKind;
using Trim=CylindricalHeightTrim;
using Span=CylindricalHeightSpan;
using Kind=CylindricalProjectedCurveKind;
using Slot=std::optional<std::size_t>;
void require(bool state,const char* code,const char* message){
    if(!state)fail(code,message,location);
}
const CylindricalGrid& grid(const CylindricalSkeleton& graph){
    return std::visit([](const auto& owner)->const CylindricalGrid&{return owner->grid;},graph.geometry);
}
std::size_t height_level(const CylindricalGrid& grid){return grid.axial_edges.size();}
bool projected_edge(EdgeKind kind){return kind==EdgeKind::Horizontal||kind==EdgeKind::HeightTrace;}
const CylindricalHeightProof& height_proof(const CylindricalSkeleton& graph){
    return std::get<std::shared_ptr<const CylindricalPureTopology>>(graph.geometry)->height->proof;
}
const CylindricalHeightLaw& height_law(const CylindricalSkeleton& graph){
    return height_proof(graph).law;
}
const CylindricalHeightAngularPartition& height_angular_partition(const CylindricalSkeleton& graph){
    return *height_proof(graph).angular;
}
class Lift {
public:
    explicit Lift(CylindricalSkeleton& graph):graph_(graph){}
    std::size_t point(std::size_t projected,std::size_t level){
        charge_node();
        const auto cap=graph_.projected_points[projected].height_cap;
        if(cap&&level==height_level(grid(graph_)))level=*cap;
        const auto key=std::pair{projected,level};
        const auto existing=points_.find(key);
        if(existing!=points_.end())return existing->second;
        charge_record(6);const auto id=graph_.points.size();
        points_.emplace(key,id);graph_.points.push_back({projected,level,{}});
        return id;
    }
    std::size_t curve(EdgeKind kind,std::size_t projected,std::size_t level){
        charge_node();
        const bool height_source=kind==EdgeKind::HeightTrace;
        if(height_source){
            const auto cap=graph_.projected_curves[projected].height_cap;
            if(cap){kind=EdgeKind::Horizontal;level=*cap;}
        }
        const auto key=std::tuple{kind,projected,level};
        const auto existing=curves_.find(key);
        if(existing!=curves_.end()){
            graph_.curves[existing->second].height_source|=height_source;
            return existing->second;
        }
        CylindricalSkeletonCurve out{kind,projected,level,{},{},{},height_source};
        if(projected_edge(kind)){
            const auto& c=graph_.projected_curves[projected];
            for(std::size_t i=0;i<2;++i)if(c.endpoints[i])out.endpoints[i]=point(*c.endpoints[i],level);
            for(const auto vertex:c.contacts){charge_record();out.contacts.push_back(point(vertex,level));}
        }else{
            const auto root=height_level(grid(graph_));
            out.endpoints={point(projected,kind==EdgeKind::VerticalAboveHeight?root:level),
                point(projected,kind==EdgeKind::VerticalBelowHeight?root:level+1)};
        }
        charge_record(10);const auto id=graph_.curves.size();
        curves_.emplace(key,id);graph_.curves.push_back(std::move(out));
        return id;
    }
    void edge(std::size_t face,EdgeKind kind,std::size_t projected,std::size_t level,int direction){
        const auto e=curve(kind,projected,level);
        if(collected){
            charge_record(2);
            collected->emplace_back(e,direction);
            return;
        }
        use(face,e,direction,false);
    }
    void collect(std::vector<std::pair<std::size_t,int>>* buffer){collected=buffer;}
    void use(std::size_t face,std::size_t e,int direction,bool crease){
        const auto id=graph_.edge_uses.size();
        charge_record(6);
        graph_.edge_uses.push_back({face,e,direction?Relation::Boundary:Relation::Interior,direction,crease});
        graph_.faces[face].edges.push_back(id);graph_.curves[e].uses.push_back(id);
    }
    void close_face(std::size_t face){
        struct Vertex {
            Relation relation=Relation::Interior;
            int balance=0;
            std::vector<CylindricalSkeletonBranch> branches;
        };
        std::map<std::size_t,Vertex> local;
        for(const auto use:graph_.faces[face].edges){
            charge_node();const auto& edge=graph_.edge_uses[use];const auto& c=graph_.curves[edge.curve];
            for(std::size_t end=0;end<2;++end)if(c.endpoints[end]){
                charge_record(3);auto& p=local[*c.endpoints[end]];
                if(edge.relation==Relation::Boundary)p.relation=Relation::Boundary;
                p.balance+=end?edge.direction:-edge.direction;
                p.branches.push_back({use,end,end?-1:1});
            }
            for(const auto contact:c.contacts){
                charge_record();auto& p=local[contact];
                if(edge.relation==Relation::Boundary)p.relation=Relation::Boundary;
                charge_record(4);p.branches.push_back({use,{},-1});p.branches.push_back({use,{},1});
            }
        }
        for(auto& [vertex,p]:local){
            charge_node();
            require(!p.balance,"CYLINDRICAL_FACE_WALK","signed physical edge uses do not close on an actual face point");
            charge_record(6);const auto id=graph_.point_uses.size();
            graph_.point_uses.push_back({face,vertex,p.relation,std::move(p.branches)});
            graph_.faces[face].points.push_back(id);graph_.points[vertex].uses.push_back(id);
        }
    }
private:
    CylindricalSkeleton& graph_;
    std::map<std::pair<std::size_t,std::size_t>,std::size_t> points_;
    std::map<std::tuple<EdgeKind,std::size_t,std::size_t>,std::size_t> curves_;
    std::vector<std::pair<std::size_t,int>>* collected=nullptr;
};
class PureSkeleton {
public:
    explicit PureSkeleton(CylindricalSkeleton& graph):out_(graph),grid_(grid(graph)),angular_(grid_.shape[1]),lift_(graph){
        const auto& owner=*std::get<std::shared_ptr<const CylindricalPureTopology>>(out_.geometry);
        if(owner.height&&owner.height->proof.radial)height_partition_=&*owner.height->proof.radial;
        if(owner.height&&owner.height->proof.angular)angular_partition_=&*owner.height->proof.angular;
        if(owner.height&&owner.height->proof.chord)chord_partition_=&*owner.height->proof.chord;
    }
    void run(){
        const auto& parent=*std::get<std::shared_ptr<const CylindricalPureTopology>>(out_.geometry);
        if(parent.height&&parent.height->polar&&out_.ordinary_face_rows.empty()){
            const auto& mesh=*parent.height->polar;
            charge_record(mesh.faces.size());out_.faces.resize(mesh.faces.size());
            for(std::size_t i=0;i<mesh.points.size();++i){
                charge_record(3);out_.points.push_back({i,0,{}});
            }
            for(std::size_t i=0;i<mesh.curves.size();++i){
                const auto& chain=mesh.curves[i];
                charge_node();charge_record(7);
                const bool source=chain.pieces.front().sign==0;
                out_.curves.push_back({source?EdgeKind::HeightTrace:EdgeKind::Horizontal,
                    i,0,chain.ends,{},{},source});
                for(const auto& [face,direction]:chain.uses)lift_.use(face,i,direction,false);
            }
            for(std::size_t i=0;i<out_.faces.size();++i)lift_.close_face(i);
            return;
        }
        if(parent.height&&parent.height->meridian&&out_.ordinary_face_rows.empty()){
            meridian_faces(*parent.height->meridian);
            return;
        }
        if(chord_partition_)chord_projection();
        else if(angular_partition_)angular_projection();
        else projection();
        const auto& owner=*std::get<std::shared_ptr<const CylindricalPureTopology>>(out_.geometry);
        if(!out_.ordinary_face_rows.empty()){
            charge_record(out_.ordinary_face_rows.size());out_.faces.resize(out_.ordinary_face_rows.size());
            for(std::size_t i=0;i<out_.ordinary_face_rows.size();++i){
                charge_node();native_face(i,grid_.faces.at(out_.ordinary_face_rows[i]));lift_.close_face(i);
            }
            return;
        }
        if(owner.channel){
            channel_faces(*owner.channel);
            return;
        }
        if(owner.height){
            height_faces(*owner.height);
            if(chord_partition_)remove_unused_features();
            return;
        }
        charge_record(grid_.faces.size());out_.faces.resize(grid_.faces.size());
        for(std::size_t i=0;i<grid_.faces.size();++i){
            charge_node();native_face(i,grid_.faces[i]);
            // The native boundary is initially oriented against the
            // grid-positive reference. A reversed original EB flips all
            // its oriented occurrences together, leaving seams interior.
            if((owner.aligned&&owner.aligned->interfaces[i]&&owner.aligned->law.slope<0)||
               (owner.angular&&owner.angular->faces[i].orientation<0))
                for(const auto use:out_.faces[i].edges){charge_node();out_.edge_uses[use].direction*=-1;}
            lift_.close_face(i);
        }
    }
private:
    CylindricalSkeleton& out_;
    const CylindricalGrid& grid_;
    std::size_t angular_;
    Lift lift_;
    const CylindricalHeightRadialPartition* height_partition_=nullptr;
    const CylindricalHeightAngularPartition* angular_partition_=nullptr;
    const CylindricalHeightChordPartition* chord_partition_=nullptr;
    std::vector<std::vector<std::size_t>> vertices_,rays_;
    std::vector<std::vector<Slot>> circles_;
    std::map<std::tuple<std::size_t,std::size_t,std::size_t>,std::size_t> ray_spans_;
    std::map<std::tuple<std::size_t,std::size_t,std::size_t>,std::size_t> circle_spans_;
    void native_face(std::size_t i,const CylindricalFace& f,Trim trim=Trim::Whole){
        switch(static_cast<CylindricalAxis>(f.key.axis)){
        case CylindricalAxis::Radial:radial_face(i,f,trim);break;
        case CylindricalAxis::Angular:angular_face(i,f,trim);break;
        case CylindricalAxis::Axial:cap(i,f.tangential_cells[0],f.tangential_cells[1],f.knot);break;
        }
    }
    // Rotate the retained RZ incidence graph, sharing each physical seam
    // and each axis point. With a full-turn host the seams are contacts
    // inside the support and occur in both directions.
    void meridian_faces(const CylindricalMeridian& m){
        using Key=std::pair<std::size_t,std::size_t>;
        std::map<Key,std::size_t> vertices,walls,rims;
        const auto vertex=[&](std::size_t id,std::size_t j){
            charge_node();const Key key{id,m.knots.at(id).axis()?0:j};
            auto [pos,added]=vertices.emplace(key,out_.points.size());
            if(added){charge_record(6);out_.points.push_back({id,key.second,{}});}
            return pos->second;
        };
        const auto boundary=[&](bool rim,std::size_t row,std::size_t j){
            auto& table=rim?rims:walls;
            // Every sector has the same physical trace at r=0. Both the
            // endpoints and the intervening open axial span are unique.
            if(!rim&&m.curves.at(row).axis)j=0;
            const auto [entry,added]=table.emplace(Key{row,j},out_.curves.size());
            if(!added)return entry->second;
            charge_node();charge_record(10);
            CylindricalSkeletonCurve c{rim?EdgeKind::Horizontal:EdgeKind::Vertical,row,j,{},{},{},false};
            if(rim){
                if(angular_==1)c.contacts.push_back(vertex(row,j));
                else c.endpoints={vertex(row,j),vertex(row,(j+1)%angular_)};
                c.height_source=m.knots[row].source;
            }else{
                const auto& curve=m.curves[row];
                if(curve.endpoints)for(std::size_t end=0;end<2;++end)
                    c.endpoints[end]=vertex((*curve.endpoints)[end],j);
                c.height_source=curve.kind==MeridianKind::Arc||curve.kind==MeridianKind::Wave||curve.kind==MeridianKind::Segment;
            }
            out_.curves.push_back(std::move(c));return entry->second;
        };
        charge_record(m.faces.size());out_.faces.resize(m.faces.size());
        for(std::size_t i=0;i<m.faces.size();++i){
            charge_node();
            const auto& face=m.faces[i];
            const auto j=face.sector,next=(j+1)%angular_;
            if(!face.curve){
                for(const auto& use:m.regions[face.region].boundary)
                    lift_.use(i,boundary(false,use.curve,j),-use.direction,false);
            }else{
                const auto& edge=m.curves[*face.curve];
                const auto orientation=edge.kind==MeridianKind::Vertical?1:
                    edge.kind==MeridianKind::Horizontal?-1:edge.kind==MeridianKind::Wave?-m.orientation:m.orientation;
                lift_.use(i,boundary(false,*face.curve,j),angular_==1?0:-orientation,false);
                lift_.use(i,boundary(false,*face.curve,next),angular_==1?0:orientation,false);
                if(edge.endpoints)for(std::size_t end=0;end<2;++end){
                    const auto v=(*edge.endpoints)[end];
                    if(!m.knots[v].axis())
                        lift_.use(i,boundary(true,v,j),end?-orientation:orientation,false);
                }
            }
            lift_.close_face(i);
        }
    }


    void height_faces(const CylindricalHeightSupport& support){
        charge_record(support.faces.size());out_.faces.resize(support.faces.size());
        const int orientation=support.proof.law.axial>0?1:-1;
        for(std::size_t i=0;i<support.faces.size();++i){
            charge_node();
            const auto& face=support.faces[i];
            if(chord_partition_)chord_height_face(i,support,face,orientation);
            else if(angular_partition_)angular_height_face(i,face,orientation);
            else if(face.trim==Trim::Surface){
                const auto& cell=grid_.cells[face.carrier].offset;
                cap(i,face.span.value_or(Span{cell[0],cell[0]+1}),cell[1],height_level(grid_),orientation);
            }else{
                const auto& native=grid_.faces[face.carrier];
                if(!face.span)native_face(i,native,face.trim);
                else if(native.key.axis==static_cast<int>(CylindricalAxis::Axial))
                    cap(i,*face.span,native.tangential_cells[1],native.knot);
                else angular_opening(i,native,face);
            }
            if(!chord_partition_)lift_.close_face(i);
        }
        if(chord_partition_){
            join_horizontal_chord_intervals();
            for(std::size_t i=0;i<support.faces.size();++i)lift_.close_face(i);
        }
    }
    void join_horizontal_chord_intervals(){
        struct AtPoint {
            std::array<std::size_t,2> curves{};
            std::size_t ends=0;
            bool contact=false;
        };
        charge_record(4*out_.points.size());
        std::vector<AtPoint> incident(out_.points.size());
        for(std::size_t i=0;i<out_.curves.size();++i){
            charge_node();const auto& curve=out_.curves[i];
            if(curve.uses.empty())continue;
            for(const auto end:curve.endpoints)if(end){
                auto& at=incident[*end];
                if(at.ends<at.curves.size())at.curves[at.ends]=i;
                ++at.ends;
            }
            for(auto contact:curve.contacts){charge_node();incident[contact].contact=true;}
        }
        const auto carrier=[&](const CylindricalSkeletonCurve& curve)->const CylindricalHeightChordEdge*{
            if(curve.kind!=EdgeKind::Horizontal||curve.height_source||!curve.contacts.empty())return nullptr;
            const auto& p=out_.projected_curves[curve.projected];
            if(!p.chord_edge||p.kind==Kind::Chord)return nullptr;
            return &chord_partition_->edges[*p.chord_edge];
        };
        const auto same_uses=[&](const auto& a,const auto& b){
            return std::equal(a.uses.begin(),a.uses.end(),b.uses.begin(),b.uses.end(),[&](auto first,auto second){
                charge_comparison();
                const auto& x=out_.edge_uses[first];const auto& y=out_.edge_uses[second];
                return std::tie(x.face,x.relation,x.direction,x.crease)==std::tie(y.face,y.relation,y.direction,y.crease);
            });
        };
        charge_record(3*out_.curves.size());
        std::vector<std::optional<std::size_t>> next(out_.curves.size()),previous(out_.curves.size());
        std::vector<bool> joined(out_.curves.size(),false);
        for(std::size_t v=0;v<incident.size();++v){
            charge_node();const auto& at=incident[v];
            if(at.ends!=2||at.contact||at.curves[0]==at.curves[1])continue;
            auto [head,tail]=at.curves;
            if(out_.curves[head].endpoints[0]==v)std::swap(head,tail);
            const auto& a=out_.curves[head];const auto& b=out_.curves[tail];
            const auto* ca=carrier(a);const auto* cb=carrier(b);
            if(!ca||!cb||a.endpoints[1]!=v||b.endpoints[0]!=v||a.level!=b.level||
                ca->kind!=cb->kind||ca->radial!=cb->radial||ca->carrier!=cb->carrier)continue;
            const auto& point=out_.projected_points[out_.points[v].projected];
            // An original chord at this physical height supplies a true vertex.
            if(!point.height_cap||point.height_cap==a.level||!same_uses(a,b))continue;
            next[head]=tail;previous[tail]=head;
        }
        bool changed=false;
        for(std::size_t i=0;i<out_.curves.size();++i){
            charge_node();
            if(previous[i]||!next[i])continue;
            auto last=i;
            while(const auto following=next[last]){
                charge_node();last=*following;joined[last]=true;
            }
            auto& head=out_.curves[i];const auto& tail=out_.curves[last];
            const auto a=out_.points[*head.endpoints[0]].projected,b=out_.points[*tail.endpoints[1]].projected;
            const auto& first=out_.projected_points[a];const auto& final=out_.projected_points[b];
            require(first.chord&&final.chord,"CYLINDRICAL_FACE_WALK","merged intervals require both actual finite chord-chart limits");
            auto full=out_.projected_curves[head.projected];
            full.endpoints={a,b};full.chord_limits=std::array{first.chord->vertex,final.chord->vertex};
            head.projected=projected(std::move(full));head.endpoints[1]=tail.endpoints[1];
            changed=true;
        }
        if(!changed)return;
        out_.joined_horizontal_intervals=true;
        // Rebuild uses before deriving endpoint relations and checking signed face closure.
        for(auto& curve:out_.curves){charge_node();curve.uses.clear();}
        for(auto& face:out_.faces){charge_node();face.edges.clear();}
        std::size_t count=0;
        for(std::size_t i=0;i<out_.edge_uses.size();++i){
            charge_node();const auto use=out_.edge_uses[i];
            if(joined[use.curve])continue;
            charge_record(2);
            out_.edge_uses[count]=use;
            out_.curves[use.curve].uses.push_back(count);
            out_.faces[use.face].edges.push_back(count++);
        }
        out_.edge_uses.resize(count);
    }
    void remove_unused_features(){
        charge_record(out_.curves.size()+out_.points.size());
        std::vector<std::size_t> curves(out_.curves.size()),points(out_.points.size());
        std::size_t next=0;
        for(std::size_t i=0;i<out_.curves.size();++i){
            charge_node();
            auto& c=out_.curves[i];
            if(c.uses.empty())continue;
            curves[i]=next;
            if(i!=next)out_.curves[next]=std::move(c);
            ++next;
        }
        out_.curves.resize(next);
        next=0;
        for(std::size_t i=0;i<out_.points.size();++i){
            charge_node();
            auto& p=out_.points[i];
            if(p.uses.empty())continue;
            points[i]=next;
            if(i!=next)out_.points[next]=std::move(p);
            ++next;
        }
        out_.points.resize(next);
        for(auto& c:out_.curves){
            charge_node();
            for(auto& endpoint:c.endpoints)if(endpoint)endpoint=points[*endpoint];
            for(auto& contact:c.contacts){charge_node();contact=points[contact];}
        }
        for(auto& e:out_.edge_uses){charge_node();e.curve=curves[e.curve];}
        for(auto& p:out_.point_uses){charge_node();p.point=points[p.point];}
    }
    void channel_faces(const CylindricalChannelSupport& support){
        struct CurveUse {
            std::size_t count=0;
            int first_axis=0,direction=0;
            bool crease=false;
        };
        charge_record(support.faces.size());out_.faces.resize(support.faces.size());
        std::vector<std::pair<std::size_t,int>> uses;
        lift_.collect(&uses);
        for(std::size_t i=0;i<support.faces.size();++i){
            charge_node();
            std::map<std::size_t,CurveUse> curves;
            for(const auto& piece:support.faces[i].pieces){
                charge_node();
                const auto& face=grid_.faces[piece.grid_face];
                uses.clear();
                native_face(i,face);
                for(const auto& [curve,direction]:uses){
                    charge_node();
                    auto [found,inserted]=curves.try_emplace(curve);
                    if(inserted)charge_record(5);
                    auto& use=found->second;
                    if(!use.count)use.first_axis=face.key.axis;
                    else use.crease|=use.first_axis!=face.key.axis;
                    ++use.count;
                    use.direction+=direction*piece.orientation;
                }
            }
            for(const auto& [curve,use]:curves){
                charge_node();
                require(use.count==1||(use.count==2&&use.direction==0),
                    "CYLINDRICAL_CHANNEL_FEATURE","finite face pieces have incompatible oriented occurrences on a common physical curve");
                if(use.count==1||use.crease)lift_.use(i,curve,use.direction,use.crease);
            }
            lift_.close_face(i);
        }
        lift_.collect(nullptr);
        remove_unused_features();
    }
    std::size_t node(std::size_t r,std::size_t j)const{return vertices_[r][j];}
    std::size_t ray(std::size_t r,std::size_t j)const{return rays_[r][j];}
    std::size_t ray(Span r,std::size_t j){
        if(r.upper==r.lower+1)return ray(r.lower,j);
        charge_node();
        const auto key=std::tuple{r.lower,r.upper,j};
        const auto prior=ray_spans_.find(key);
        if(prior!=ray_spans_.end())return prior->second;
        const auto id=projected({Kind::Ray,j,{node(r.lower,j),node(r.upper,j)},{},{},{},{}});
        charge_record(4);
        ray_spans_.emplace(key,id);
        return id;
    }
    std::size_t projected(CylindricalProjectedCurve curve){
        charge_record(9+curve.contacts.size());const auto id=out_.projected_curves.size();
        out_.projected_curves.push_back(std::move(curve));return id;
    }
    void chord_projection(){
        using Projected=CylindricalHeightChordEdgeKind;
        const auto& chord=*chord_partition_;
        const auto& owner=*std::get<std::shared_ptr<const CylindricalPureTopology>>(out_.geometry);
        const auto& law=owner.height->proof.law;
        charge_record(chord.points.size());
        std::vector<bool> on_chord(chord.points.size(),false);
        for(const auto& edge:chord.edges){
            charge_node();
            if(edge.kind==Projected::Chord)for(const auto v:edge.endpoints)on_chord[v]=true;
        }
        for(std::size_t i=0;i<chord.points.size();++i){
            charge_node();charge_record(2);
            CylindricalProjectedPoint vertex;
            if(law.axial==0){
                if(on_chord[i]){charge_record();vertex.source_zero=law.source;}
            }else if(!chord.point_caps.empty())vertex.height_cap=chord.point_caps[i];
            else if(on_chord[i])vertex.height_cap=chord.cap;
            const auto& square=chord.points[i].radius_squared;
            vertex.chord=CylindricalChordProjection{i,square?std::optional<Rational>{cylindrical_rational_value(*square)}:std::nullopt};
            out_.projected_points.push_back(std::move(vertex));
        }
        for(std::size_t i=0;i<chord.edges.size();++i){
            charge_node();
            const auto& edge=chord.edges[i];
            const auto kind=edge.kind==Projected::Ray?Kind::Ray:edge.kind==Projected::Circle?Kind::Circle:Kind::Chord;
            CylindricalProjectedCurve curve{kind,edge.carrier,{edge.endpoints[0],edge.endpoints[1]},{},{},{},{}};
            if(law.axial==0){
                if(edge.kind==Projected::Chord){charge_record();curve.source_zero=law.source;}
            }else if(edge.cap||edge.kind==Projected::Chord)curve.height_cap=edge.cap.value_or(chord.cap);
            curve.chord_edge=i;
            projected(std::move(curve));
        }
    }
    void chord_cap(std::size_t face,std::size_t radial,std::size_t sector,std::size_t level,int orientation,
        std::optional<std::size_t> height_side,std::optional<std::size_t> region){
        const auto& chord=*chord_partition_;
        if(!chord.rings.empty()){
            const auto& window=chord.rings[radial][sector];
            const auto first=region.value_or(0),last=region?first+1:window.size();
            for(auto r=first;r<last;++r)for(const auto& use:window[r].boundary){
                charge_node();
                if(!region&&chord.edges[use.edge].kind==CylindricalHeightChordEdgeKind::Chord)continue;
                trace(face,use.edge,level,use.forward?orientation:-orientation);
            }
            return;
        }
        for(std::size_t side=0;side<chord.sectors[sector].size();++side){
            if(height_side&&*height_side!=side)continue;
            for(const auto& use:chord.sectors[sector][side]){
                charge_node();
                if(!height_side&&chord.edges[use.edge].kind==CylindricalHeightChordEdgeKind::Chord)continue;
                trace(face,use.edge,level,use.forward?orientation:-orientation);
            }
        }
    }
    void chord_lateral(std::size_t face,const CylindricalFace& native,const CylindricalHeightFace& support){
        const auto& chord=*chord_partition_;
        const auto slab=native.tangential_cells[1];
        const int orientation=native.key.axis==static_cast<int>(CylindricalAxis::Radial)?1:-1;
        const auto root=height_level(grid_);
        std::vector<std::pair<std::size_t,int>> uses;
        lift_.collect(&uses);
        const auto lift=[&](std::size_t j){
            charge_node();
            const auto& edge=chord.edges[j];
            if(!cylindrical_chord_lateral_edge(edge,native))return;
            const auto band=chord.caps.empty()?static_cast<std::size_t>(edge.above):edge.band;
            const auto trim=band==chord.slab_band(slab)?support.trim:Trim::Whole;
            const auto levels=end_levels(slab,trim);
            trace(face,j,levels[0],orientation);
            trace(face,j,levels[1],-orientation);
            for(std::size_t end=0;end<edge.endpoints.size();++end){
                charge_node();
                const auto p=edge.endpoints[end];
                auto kind=vertical_kind(trim);
                if(const auto cap=out_.projected_points[p].height_cap){
                    const auto lo=levels[0]==root?*cap:levels[0],hi=levels[1]==root?*cap:levels[1];
                    if(lo==hi)continue;
                    kind=EdgeKind::Vertical;
                }
                lift_.edge(face,kind,p,slab,end?orientation:-orientation);
            }
        };
        if(support.chord_edge)lift(*support.chord_edge);
        else if(!support.chord_edges.empty())for(auto edge:support.chord_edges)lift(edge);
        else for(std::size_t j=0;j<chord.edges.size();++j)lift(j);
        lift_.collect(nullptr);
        std::map<std::size_t,int> boundary;
        for(const auto& [edge,direction]:uses){charge_node();charge_record(2);boundary[edge]+=direction;}
        for(const auto& [edge,direction]:boundary){
            charge_node();
            require(abs(direction)<=1,"CYLINDRICAL_FACE_WALK","a finite lateral chord patch repeats an oriented native boundary");
            if(direction)lift_.use(face,edge,direction,false);
        }
    }
    void chord_height_face(std::size_t i,const CylindricalHeightSupport& support,const CylindricalHeightFace& face,int orientation){
        if(support.proof.law.axial==0){
            if(face.trim!=Trim::Surface&&grid_.faces[face.carrier].key.axis==static_cast<int>(CylindricalAxis::Axial)){
                const auto& cap=grid_.faces[face.carrier];
                chord_cap(i,cap.tangential_cells[0],cap.tangential_cells[1],cap.knot,1,{},face.chord_region);
                return;
            }
            const auto id=*face.chord_edge;
            const auto& edge=chord_partition_->edges[id];
            std::size_t slab;
            if(face.trim==Trim::Surface){
                const auto& cell=grid_.cells[face.carrier].offset;
                slab=cell[2];
                // The negative region is on the left of its CCW boundary.
                // Sweeping this oriented edge upward gives the EB normal.
                orientation=0;
                for(const auto& area:chord_partition_->rings[cell[0]][cell[1]])if(area.band==0)
                    for(const auto& use:area.boundary){
                        charge_node();
                        if(use.edge==id)orientation=use.forward?1:-1;
                    }
                require(orientation!=0,"CYLINDRICAL_FACE_WALK","missing vertical plane orientation");
            }else{
                const auto& side=grid_.faces[face.carrier];
                slab=side.tangential_cells[1];
                orientation=side.key.axis==static_cast<int>(CylindricalAxis::Radial)?1:-1;
            }
            trace(i,id,slab,orientation);
            trace(i,id,slab+1,-orientation);
            lift_.edge(i,EdgeKind::Vertical,edge.endpoints[0],slab,-orientation);
            lift_.edge(i,EdgeKind::Vertical,edge.endpoints[1],slab,orientation);
            return;
        }
        if(face.trim==Trim::Surface){
            const auto& cell=grid_.cells[face.carrier].offset;
            chord_cap(i,cell[0],cell[1],height_level(grid_),orientation,cell[2],face.chord_region);
            return;
        }
        const auto& native=grid_.faces[face.carrier];
        if(native.key.axis!=static_cast<int>(CylindricalAxis::Axial)){chord_lateral(i,native,face);return;}
        if(face.chord_component){
            for(const auto& use:support.chord_components[*face.chord_component].boundary){
                charge_node();trace(i,use.edge,native.knot,use.forward?1:-1);
            }
            return;
        }
        std::optional<std::size_t> side;
        if(face.trim!=Trim::Whole)side=face.trim==Trim::Below;
        chord_cap(i,native.tangential_cells[0],native.tangential_cells[1],native.knot,1,side,face.chord_region);
    }
    void projection(){
        const auto nr=height_partition_?height_partition_->knots.size()-1:grid_.shape[0];
        charge_record(3*(nr+1));
        vertices_.resize(nr+1);rays_.resize(nr);circles_.resize(nr+1);
        for(std::size_t r=0;r<=nr;++r){
            const auto radius=height_partition_?Rational(0):cylindrical_rational_value(grid_.radial_edges[r]);
            const auto square=height_partition_?cylindrical_rational_value(height_partition_->knots[r].radius_squared):radius*radius;
            charge_record(angular_);auto& vertex=vertices_[r];vertex.resize(angular_);
            for(std::size_t j=0;j<angular_;++j){
                charge_node();
                if(j&&square==0){vertex[j]=vertex[0];continue;}
                charge_record(5);vertex[j]=out_.projected_points.size();
                const auto turn=grid_.turn(j);
                if(height_partition_)
                    out_.projected_points.push_back({{},{},{},height_partition_->knots[r].axial_level,
                        CylindricalSquaredProjection{square,turn}});
                else out_.projected_points.push_back({CylindricalPoint{radius,turn,0},{}});
            }
            if(square==0)continue;
            charge_record(angular_);auto& row=circles_[r];row.resize(angular_);
            for(std::size_t j=0;j<angular_;++j){
                charge_node();const auto first=node(r,j),last=node(r,(j+1)%angular_);
                CylindricalProjectedCurve circle{Kind::Circle,j,{},{},{},square,{}};
                circle.height_cap=out_.projected_points[first].height_cap;
                if(angular_==1)circle.contacts.push_back(first);
                else circle.endpoints={first,last};
                row[j]=projected(std::move(circle));
            }
        }
        for(std::size_t r=0;r<nr;++r){
            charge_record(angular_);rays_[r].resize(angular_);
            for(std::size_t j=0;j<angular_;++j){
                charge_node();rays_[r][j]=projected({Kind::Ray,j,{node(r,j),node(r+1,j)},{},{},{},{}});
            }
        }
    }
    void angular_projection(){
        const auto nr=grid_.shape[0],nk=angular_partition_->knots.size();
        charge_record(2*nr+1);
        vertices_.resize(nr+1);rays_.resize(nr);
        for(std::size_t r=0;r<=nr;++r){
            const auto radius=cylindrical_rational_value(grid_.radial_edges[r]);
            charge_record(nk);auto& row=vertices_[r];row.resize(nk);
            for(std::size_t j=0;j<nk;++j){
                charge_node();
                if(j&&radius==0){row[j]=row[0];continue;}
                const auto& knot=angular_partition_->knots[j];
                CylindricalProjectedPoint point;
                if(knot.inserted_ray)point.angular=CylindricalAngularProjection{radius,j};
                else point.polar=CylindricalPoint{radius,CylindricalTurn(knot.sector,angular_),0};
                if(knot.on_interface||radius==0)point.height_cap=1;
                charge_record(6);row[j]=out_.projected_points.size();
                out_.projected_points.push_back(std::move(point));
            }
        }
        for(std::size_t r=0;r<nr;++r){
            charge_record(nk);rays_[r].resize(nk);
            for(std::size_t j=0;j<nk;++j){
                charge_node();
                const auto& knot=angular_partition_->knots[j];
                CylindricalProjectedCurve curve{Kind::Ray,knot.sector,{node(r,j),node(r+1,j)},{},{},{},{}};
                if(knot.on_interface)curve.height_cap=1;
                rays_[r][j]=projected(std::move(curve));
            }
        }
    }
    Span angular_span(std::size_t sector)const{
        const auto& band=angular_partition_->sectors[sector];
        return {band.first,band.last};
    }
    std::size_t angular_arc(std::size_t r,Span span){
        charge_node();
        const auto key=std::tuple{r,span.lower,span.upper};
        if(const auto found=circle_spans_.find(key);found!=circle_spans_.end())return found->second;
        const auto sector=angular_partition_->knots[span.lower].sector;
        const auto& native=angular_partition_->sectors[sector];
        const auto& radius=grid_.radial_edges[r];
        const auto last=span.upper%angular_partition_->knots.size();
        CylindricalProjectedCurve curve{Kind::Circle,sector,{node(r,span.lower),node(r,last)},{},{},radius*radius,{}};
        if(span.lower!=native.first||span.upper!=native.last)curve.angular_above=native.bands[1]==span.lower;
        const auto index=projected(std::move(curve));
        charge_record(4);circle_spans_.emplace(key,index);
        return index;
    }
    void angular_cap(std::size_t face,std::size_t r,Span span,std::size_t level,int orientation){
        trace(face,angular_arc(r+1,span),level,orientation);
        if(grid_.radial_edges[r]!=0)trace(face,angular_arc(r,span),level,-orientation);
        trace(face,ray(r,span.lower),level,orientation);
        trace(face,ray(r,span.upper%angular_partition_->knots.size()),level,-orientation);
    }
    void angular_radial_face(std::size_t face,const CylindricalFace& native,const CylindricalHeightFace& support){
        const auto r=native.knot,k=native.tangential_cells[1];
        const auto span=support.span.value_or(angular_span(native.tangential_cells[0]));
        const bool below=support.trim!=Trim::Above;
        const auto flat=below?k:k+1,other=below?k+1:k;
        const int sign=below?1:-1;
        trace(face,angular_arc(r,span),flat,sign);
        if(support.trace){
            const auto cut=*support.trace;
            trace(face,angular_arc(r,cut),height_level(grid_),-sign);
            for(const auto rest:{Span{span.lower,cut.lower},Span{cut.upper,span.upper}})
                if(rest)trace(face,angular_arc(r,rest),other,-sign);
        }else trace(face,angular_arc(r,span),other,-sign);
        for(const auto end:{span.lower,span.upper}){
            const auto j=end%angular_partition_->knots.size();
            const bool at_cut=angular_partition_->knots[j].on_interface;
            if(at_cut&&support.trace&&below==(k==1))continue;
            const bool trimmed=!at_cut&&support.trace&&support.trace->lower<=end&&end<=support.trace->upper;
            lift_.edge(face,trimmed?vertical_kind(support.trim):EdgeKind::Vertical,node(r,j),k,end==span.lower?-1:1);
        }
    }
    void angular_meridian(std::size_t face,const CylindricalFace& native,Trim trim){
        const auto r=native.tangential_cells[0],k=native.tangential_cells[1];
        const auto j=angular_partition_->sectors[native.knot].first;
        const auto ends=end_levels(k,trim);
        trace(face,ray(r,j),ends[0],-1);
        trace(face,ray(r,j),ends[1],1);
        const bool on_axis=grid_.radial_edges[r]==0;
        const bool weak=trim!=Trim::Whole&&(trim==Trim::Below)==(k==1);
        if(!on_axis||!weak)
            lift_.edge(face,on_axis?EdgeKind::Vertical:vertical_kind(trim),node(r,j),k,1);
        lift_.edge(face,vertical_kind(trim),node(r+1,j),k,-1);
    }
    void angular_height_face(std::size_t i,const CylindricalHeightFace& face,int orientation){
        if(face.trim==Trim::Surface){
            const auto& cell=grid_.cells[face.carrier].offset;
            angular_cap(i,cell[0],*face.span,height_level(grid_),orientation);
            return;
        }
        const auto& native=grid_.faces[face.carrier];
        switch(static_cast<CylindricalAxis>(native.key.axis)){
        case CylindricalAxis::Radial:angular_radial_face(i,native,face);break;
        case CylindricalAxis::Angular:angular_meridian(i,native,face.trim);break;
        case CylindricalAxis::Axial:
            angular_cap(i,native.tangential_cells[0],face.span.value_or(angular_span(native.tangential_cells[1])),native.knot,1);
            break;
        }
    }
    std::array<std::size_t,2> end_levels(std::size_t slab,Trim trim)const{
        const auto root=height_level(grid_);
        return {trim==Trim::Above?root:slab,trim==Trim::Below?root:slab+1};
    }
    EdgeKind vertical_kind(Trim trim)const{
        if(trim==Trim::Above)return EdgeKind::VerticalAboveHeight;
        if(trim==Trim::Below)return EdgeKind::VerticalBelowHeight;
        return EdgeKind::Vertical;
    }
    void trace(std::size_t face,std::size_t projected,std::size_t at,int orientation){
        const auto kind=at==height_level(grid_)?EdgeKind::HeightTrace:EdgeKind::Horizontal;
        lift_.edge(face,kind,projected,at,orientation);
    }
    void radial_face(std::size_t face,const CylindricalFace& f,Trim trim){
        const auto r=height_partition_?height_partition_->host_radial_knots[f.knot]:f.knot;
        const auto j=f.tangential_cells[0],k=f.tangential_cells[1];
        const auto c=*circles_[r][j];
        const auto ends=end_levels(k,trim);
        trace(face,c,ends[0],1);
        trace(face,c,ends[1],-1);
        // In a full-turn wall the periodic generator belongs to the surface
        // interior. An actual sector has two oriented boundary generators.
        lift_.edge(face,vertical_kind(trim),node(r,j),k,angular_==1?0:-1);
        if(angular_>1)lift_.edge(face,vertical_kind(trim),node(r,(j+1)%angular_),k,1);
    }
    void angular_face(std::size_t face,const CylindricalFace& f,Trim trim){
        const auto r=f.tangential_cells[0],j=f.knot,k=f.tangential_cells[1];
        const auto ends=end_levels(k,trim);
        trace(face,ray(r,j),ends[0],-1);
        trace(face,ray(r,j),ends[1],1);
        lift_.edge(face,vertical_kind(trim),node(r,j),k,1);
        lift_.edge(face,vertical_kind(trim),node(r+1,j),k,-1);
    }
    void angular_opening(std::size_t face,const CylindricalFace& native,const CylindricalHeightFace& support){
        const auto span=*support.span;
        const auto j=native.knot,k=native.tangential_cells[1];
        const bool below=support.trim==Trim::Below;
        const auto flat=below?k:k+1,other=below?k+1:k;
        const int sign=below?1:-1;
        trace(face,ray(span,j),flat,-sign);
        const auto remaining=[&](Span r){
            if(r)trace(face,ray(r,j),other,sign);
        };
        if(support.trace){
            const auto r=*support.trace;
            trace(face,ray(r,j),height_level(grid_),sign);
            remaining({span.lower,r.lower});
            remaining({r.upper,span.upper});
        }else remaining(span);
        for(const auto r:{span.lower,span.upper}){
            const auto& h=height_partition_->knots[r].height;
            const auto& z=grid_.axial_edges;
            charge_comparison();
            if(below?h<=z[k]:h>=z[k+1])continue;
            charge_comparison();
            const auto trim=(below?h>=z[k+1]:h<=z[k])?Trim::Whole:support.trim;
            lift_.edge(face,vertical_kind(trim),node(r,j),k,r==span.lower?1:-1);
        }
    }
    void cap(std::size_t face,std::size_t r,std::size_t j,std::size_t k,int orientation=1){
        cap(face,Span{r,r+1},j,k,orientation);
    }
    void cap(std::size_t face,Span r,std::size_t j,std::size_t k,int orientation=1){
        trace(face,*circles_[r.upper][j],k,orientation);
        if(!circles_[r.lower].empty())trace(face,*circles_[r.lower][j],k,-orientation);
        trace(face,ray(r,j),k,angular_==1?0:orientation);
        if(angular_>1)trace(face,ray(r,(j+1)%angular_),k,-orientation);
    }
};
template<class Reply>auto take(Reply input){
    if(!input){
        const auto& reason=input.diagnostics.front();fail(reason.code,reason.message,reason.location);
    }
    return std::move(*input.value);
}
class CutSkeleton {
public:
    explicit CutSkeleton(CylindricalSkeleton& graph,AnalysisWork& work):
        out_(graph),topo_(*std::get<std::shared_ptr<const CylindricalCutTopology>>(graph.geometry)),work_(work),lift_(graph){}
    void run(){
        charge_record(2*topo_.faces.size());
        projected_face_.resize(topo_.faces.size());out_.faces.resize(topo_.faces.size());
        // Exact common rays supply their original point identities on both
        // atlases before any non-ray support is assembled.
        for(const auto kind:{FaceKind::Angular,FaceKind::Radial,FaceKind::Embedded})
            for(std::size_t i=0;i<topo_.faces.size();++i){
                charge_node();if(topo_.faces[i].kind==kind)project(i);
            }
        for(std::size_t i=0;i<topo_.faces.size();++i){
            charge_node();const auto& face=topo_.faces[i];
            if(face.kind==FaceKind::Axial)cap(i,face);
            else {
                const auto id=*projected_face_[i];const auto& curve=out_.projected_curves[id];
                const auto k=face.level;const int direction=face.kind==FaceKind::Angular?-1:1;
                lift_.edge(i,EdgeKind::Horizontal,id,k,direction);
                lift_.edge(i,EdgeKind::Horizontal,id,k+1,-direction);
                lift_.edge(i,EdgeKind::Vertical,*curve.endpoints[0],k,-direction);
                lift_.edge(i,EdgeKind::Vertical,*curve.endpoints[1],k,direction);
            }
            lift_.close_face(i);
        }
    }
private:
    using FaceKind=CylindricalCutFaceKind;
    using Native=std::pair<std::size_t,std::size_t>;
    struct ArcBinding {std::size_t feature;int direction;};
    CylindricalSkeleton& out_;
    const CylindricalCutTopology& topo_;
    AnalysisWork& work_;
    Lift lift_;
    std::vector<Slot> projected_face_;
    std::map<Native,std::size_t> native_points_;
    std::map<std::pair<Rational,std::size_t>,std::size_t> polar_;
    std::map<Native,ArcBinding> arc_owners_;
    const AlgebraicPartition& atlas(std::size_t sector)const{return topo_.footprints[sector].partition;}
    std::size_t polar(const Rational& r,std::size_t ray){
        const auto key=std::pair{r,r==0?0:ray};
        if(const auto p=polar_.find(key);p!=polar_.end())return p->second;
        const auto id=out_.projected_points.size();charge_record(7);
        polar_.emplace(key,id);out_.projected_points.push_back({CylindricalPoint{r,CylindricalTurn(ray,4),0},{}});
        return id;
    }
    void bind_point(std::size_t sector,std::size_t point,std::size_t id){
        charge_record(3);const auto [p,inserted]=native_points_.emplace(Native{sector,point},id);
        require(inserted||p->second==id,"CYLINDRICAL_POINT_IDENTITY","one atlas point cannot have two physical identities");
        auto& geometric=out_.projected_points[id];
        const bool zero=atlas(sector).strata()[point].signs[1].sign==Sign::Zero;
        if(geometric.native)require(zero==geometric.source_zero.has_value(),"CYLINDRICAL_POINT_IDENTITY",
            "exact common point views must have the same original zero evidence");
        else{
            geometric.native=CylindricalNativeVertex{sector,point};
            if(zero){charge_record();geometric.source_zero=topo_.plane.source;}
        }
    }
    std::size_t native_point(std::size_t sector,std::size_t native){
        const auto found=native_points_.find({sector,native});
        if(found!=native_points_.end())return found->second;
        charge_record(4);const auto id=out_.projected_points.size();
        out_.projected_points.emplace_back();
        bind_point(sector,native,id);return id;
    }
    void bind_arc(std::size_t sector,std::size_t stratum,ArcBinding binding){
        charge_record(4);const auto [a,inserted]=arc_owners_.emplace(Native{sector,stratum},binding);
        require(inserted||(a->second.feature==binding.feature&&a->second.direction==binding.direction),"CYLINDRICAL_FEATURE_IDENTITY",
            "one actual native arc has two physical boundary owners");
    }
    void bind_ray_ends(std::size_t sector,const std::vector<std::size_t>& arcs,const std::array<Slot,2>& ends,int direction){
        const auto& supports=atlas(sector).supports();
        const auto start=direction>0?0:1,finish=1-start;
        bind_point(sector,supports[arcs.front()].arc->endpoints[start],*ends[0]);
        bind_point(sector,supports[arcs.back()].arc->endpoints[finish],*ends[1]);
    }
    std::array<Slot,2> native_ends(std::size_t sector,const std::vector<std::size_t>& arcs,int axis,int direction){
        const auto& base=atlas(sector);const auto& supports=base.supports();
        std::map<std::size_t,std::size_t> degrees;
        for(const auto a:arcs)for(const auto e:supports[a].arc->endpoints){
            charge_node();charge_record();++degrees[e];
        }
        std::vector<std::size_t> ends;
        for(const auto& [p,degree]:degrees){
            charge_node();
            if(degree==1){charge_record();ends.push_back(p);}
            else require(degree==2,"CYLINDRICAL_FEATURE_CHAIN","a clipped native boundary cannot have an unreported branch");
        }
        require(ends.size()==2,"CYLINDRICAL_FEATURE_CHAIN","a bounded cut curve needs its two actual extremities");
        AlgebraicJointWorkspace kernel(work_,base.request());
        const auto relation=take(kernel.compare_coordinates(*supports[ends[0]].point,axis,*supports[ends[1]].point,axis));
        require(relation!=0,"CYLINDRICAL_FEATURE_CHAIN","actual clipping endpoints must have distinct parameters");
        if((relation<0)!=(direction>0))std::swap(ends[0],ends[1]);
        return {native_point(sector,ends[0]),native_point(sector,ends[1])};
    }
    void project(std::size_t face_id){
        const auto& face=topo_.faces[face_id];const auto j=face.sector;const auto first=face.arcs.front();
        if(const auto found=arc_owners_.find({j,first});found!=arc_owners_.end()){
            const auto id=found->second.feature;
            out_.projected_curves[id].cut_faces[face.level]=face_id;projected_face_[face_id]=id;
            return;
        }
        const auto nz=topo_.grid.shape[2];
        charge_record(10+nz+face.arcs.size());
        CylindricalProjectedCurve curve{Kind::Ray,j,{},{},face.arcs,{},std::vector<std::size_t>(nz)};
        const auto id=out_.projected_curves.size();
        int direction=1;
        if(face.kind==FaceKind::Angular){
            const auto& r=*face.radius;
            curve.endpoints={polar(r[0],j),polar(r[1],j)};direction=j<2?1:-1;
            const auto prior=(j+3)%4;
            bind_ray_ends(j,face.arcs,curve.endpoints,direction);
            bind_ray_ends(prior,face.other_arcs,curve.endpoints,direction);
            for(const auto a:face.other_arcs)bind_arc(prior,a,{id,direction});
        }else {
            int axis=0;
            if(face.kind==FaceKind::Radial){
                curve.kind=Kind::Circle;
                const auto& radius=topo_.grid.radial_edges.back();
                curve.radius_squared=radius*radius;direction=j<2?-1:1;
            }else {
                curve.kind=Kind::Chord;
                charge_record();curve.source_zero=topo_.plane.source;
                const auto& a=topo_.plane.coefficients;
                axis=a[1]==0?1:0;direction=(axis?a[0]>0:a[1]<0)?1:-1;
            }
            curve.endpoints=native_ends(j,face.arcs,axis,direction);
        }
        for(const auto a:face.arcs)bind_arc(j,a,{id,direction});
        curve.cut_faces[face.level]=face_id;out_.projected_curves.push_back(std::move(curve));projected_face_[face_id]=id;
    }
    void cap(std::size_t face_id,const CylindricalCutFace& face){
        const auto j=face.sector;const auto& footprint=topo_.footprints[j];
        const auto& area=*footprint.areas[face.area];
        std::map<std::size_t,int> arcs;
        for(const auto& s:footprint.partition.supports()){
            charge_node();
            if(!s.face||area.membership[s.stratum]!=CylindricalLocation::Interior)continue;
            for(const auto& walk:s.face->walks)for(const auto& use:walk){
                charge_node();charge_record();arcs[use.stratum]+=use.direction;
            }
        }
        std::map<std::size_t,int> curves;
        for(const auto& [arc,orientation]:arcs)if(orientation){
            charge_node();
            const auto i=arc_owners_.find({j,arc});
            require(i!=arc_owners_.end()&&(orientation==1||orientation==-1),"CYLINDRICAL_FACE_WALK",
                "an actual cap boundary arc needs one native finite owner and a directed use");
            const auto direction=orientation*i->second.direction;
            charge_record(2);const auto [prior,inserted]=curves.emplace(i->second.feature,direction);
            require(inserted||prior->second==direction,"CYLINDRICAL_FACE_WALK",
                "native subarcs must have consistent original cap orientation");
        }
        require(!curves.empty(),"CYLINDRICAL_FACE_WALK","a retained cap has no actual finite boundary");
        for(const auto& [curve,direction]:curves)lift_.edge(face_id,EdgeKind::Horizontal,curve,face.level,direction);
    }
};
}
Result<CylindricalSkeleton> assemble_cylindrical_skeleton_with_work(
    CylindricalSkeletonOwner owner,AnalysisWork& work){
    try{
        AnalysisScope scope(work);
        if(work.failure)fail(work.failure->code,work.failure->message,work.failure->location);
        (void)remaining_resource(work,AnalysisResource::Nodes);
        require(std::visit([](const auto& p){return static_cast<bool>(p);},owner),
            "CYLINDRICAL_ADDRESS","skeleton requires an owning cylindrical topology");
        CylindricalMpfrEnvironment mpfr(location);
        CylindricalSkeleton graph{std::move(owner),{},{},{},{},{},{},{}};
        if(std::holds_alternative<std::shared_ptr<const CylindricalPureTopology>>(graph.geometry))
            PureSkeleton(graph).run();
        else CutSkeleton(graph,work).run();
        return success(std::move(graph));
    }catch(const Failure& e){return failure<CylindricalSkeleton>(e);}
}
Result<std::shared_ptr<const CylindricalSkeleton>> build_cylindrical_skeleton_with_work(
    CylindricalSkeletonOwner owner,AnalysisWork& work){
    auto graph=assemble_cylindrical_skeleton_with_work(std::move(owner),work);
    if(!graph)return {std::nullopt,std::move(graph.diagnostics)};
    return success(std::make_shared<const CylindricalSkeleton>(std::move(*graph.value)));
}
Result<std::shared_ptr<const CylindricalSkeleton>> build_cylindrical_ordinary_face_view_with_work(
    std::shared_ptr<const CylindricalPureTopology> owner,std::vector<std::size_t> native_faces,CylindricalAxis axis,AnalysisWork& work){
    try{
        AnalysisScope scope(work);
        if(work.failure)fail(work.failure->code,work.failure->message,work.failure->location);
        require(owner&&owner->channel&&!native_faces.empty()&&
            (axis==CylindricalAxis::Radial||axis==CylindricalAxis::Axial),"CYLINDRICAL_ML_SUPPORT",
            "an ordinary face view needs a nonempty radial or axial selection from the real channel proof");
        for(const auto row:native_faces){
            charge_node();
            require(row<owner->grid.faces.size()&&owner->grid.faces[row].key.axis==static_cast<int>(axis),
                "CYLINDRICAL_ML_SUPPORT","selected native proof piece has a different physical grid axis");
        }
        CylindricalMpfrEnvironment mpfr(location);
        CylindricalSkeleton graph{std::move(owner),{},{},{},{},{},{},{},std::move(native_faces)};
        PureSkeleton(graph).run();
        return success(std::make_shared<const CylindricalSkeleton>(std::move(graph)));
    }catch(const Failure& e){return failure<std::shared_ptr<const CylindricalSkeleton>>(e);}
}
namespace {
using Location=CylindricalLocation;
template<class T>const auto& at(const std::vector<T>& rows,std::size_t index){
    require(index<rows.size(),"CYLINDRICAL_ADDRESS","feature belongs to a different skeleton");
    return rows[index];
}
template<class F>Result<CylindricalPointLocation> locate(const CylindricalSkeleton& skeleton,
    const CylindricalPointAddress& point,AnalysisWork& work,F check){
    try{
        AnalysisScope scope(work);
        if(work.failure)fail(work.failure->code,work.failure->message,work.failure->location);
        (void)remaining_resource(work,AnalysisResource::Nodes);
        CylindricalMpfrEnvironment mpfr(location);charge_location();
        require(point.belongs(grid(skeleton)),"CYLINDRICAL_ADDRESS","physical point uses a different angular address");
        const auto found=check();
        return success(CylindricalPointLocation{found,found!=Location::Outside&&point.axis(),
            found!=Location::Outside&&point.seam()});
    }catch(const Failure& e){return failure<CylindricalPointLocation>(e);}
}
bool ray(const CylindricalSkeleton& graph,const CylindricalPointAddress& point,CylindricalTurn required){
    return point.angular_knot&&grid(graph).turn(point.angular)==required.periodic();
}
Sign angular_cap_sign(const CylindricalSkeleton& graph,const CylindricalPointAddress& point,AnalysisWork& work){
    auto cap_point=point;
    cap_point.original.values[2]=cylindrical_rational_value(grid(graph).axial_edges[1]);
    return cylindrical_height_sign(height_law(graph),cap_point,work);
}
bool angular_ray(const CylindricalSkeleton& graph,const CylindricalAngularProjection& projection,
    const CylindricalPointAddress& point,AnalysisWork& work){
    return point.axis()||(!point.angular_knot&&point.angular==height_angular_partition(graph).knots[projection.knot].sector&&
        angular_cap_sign(graph,point,work)==Sign::Zero);
}
Rational projection_square(const CylindricalProjectedPoint& vertex){
    if(vertex.squared)return cylindrical_rational_value(vertex.squared->radius_squared);
    if(vertex.angular)return vertex.angular->radius*vertex.angular->radius;
    if(vertex.chord){
        require(vertex.chord->radius_squared.has_value(),"CYLINDRICAL_HEIGHT_CHORD_POINT_UNRESOLVED",
            "a native ray root needs its original physical axial level");
        return cylindrical_rational_value(*vertex.chord->radius_squared);
    }
    return vertex.polar->radius*vertex.polar->radius;
}
Result<CylindricalExactPosition> angular_position(const CylindricalSkeleton& graph,const CylindricalAngularProjection& projection,
    const Rational& z,const Rational& width,AnalysisWork& work){
    const auto& direction=*height_angular_partition(graph).knots[projection.knot].inserted_ray;
    const auto bits=work.budget.line.maximum_coefficient_bits;
    const std::array<Rational,2> square{affine_mul(direction[0],direction[0],bits),affine_mul(direction[1],direction[1],bits)};
    const auto denominator=affine_add(square[0],square[1],bits);
    const auto r=cylindrical_rational_value(projection.radius),axial=cylindrical_rational_value(z);
    const auto radial_square=affine_mul(r,r,bits);
    CylindricalExactPosition out{{-r,-r,axial},{r,r,axial},true,{}};
    for(std::size_t i=0;i<2;++i){
        const auto component=affine_mul(radial_square,affine_div(square[i],denominator,bits),bits);
        const auto turn=direction[i]<0?CylindricalTurn(1,2):CylindricalTurn();
        auto located=cylindrical_exact_squared_position_with_work(component,turn,axial,width,work);
        if(!located)return located;
        auto& value=*located.value;
        out.lower[i]=std::max(-r,value.lower[0]);out.upper[i]=std::min(r,value.upper[0]);
        out.target_reached&=value.target_reached;
        for(auto& diagnostic:value.diagnostics)out.diagnostics.push_back(std::move(diagnostic));
        if(work.failure)return success(std::move(out));
    }
    return success(std::move(out));
}
Result<CylindricalExactPosition> chord_squared_position(const CylindricalChordSquaredXY& xy,const Rational& radius_squared,
    const Rational& z,const Rational& width,AnalysisWork& work){
    const auto extent=radius_squared>1?cylindrical_rational_value(radius_squared):Rational(1);
    const auto axial=cylindrical_rational_value(z);
    CylindricalExactPosition out{{-extent,-extent,axial},{extent,extent,axial},true,{}};
    for(std::size_t axis=0;axis<2;++axis){
        if(xy.sign[axis]==0){out.lower[axis]=out.upper[axis]=0;continue;}
        const auto turn=xy.sign[axis]<0?CylindricalTurn(1,2):CylindricalTurn();
        auto component=cylindrical_exact_squared_position_with_work(xy.square[axis],turn,axial,width,work);
        if(!component)return component;
        auto& bounds=*component.value;
        out.lower[axis]=std::max(-extent,bounds.lower[0]);
        out.upper[axis]=std::min(extent,bounds.upper[0]);
        out.target_reached&=bounds.target_reached;
        for(auto& diagnostic:bounds.diagnostics)out.diagnostics.push_back(std::move(diagnostic));
        if(work.failure)return success(std::move(out));
    }
    return success(std::move(out));
}
Result<CylindricalExactPosition> chord_position(const CylindricalSkeleton& graph,std::size_t vertex,
    const Rational& z,const Rational& width,AnalysisWork& work){
    const auto& chord=*height_proof(graph).chord;
    const auto& v=chord.points[vertex];
    if(v.contact)return success(height_profile::position(*v.contact,z,width,work));
    if(v.ray){
        if(v.radius_squared)return cylindrical_exact_squared_position_with_work(*v.radius_squared,v.ray->turn,z,width,work);
        const auto& g=grid(graph);
        const auto& law=height_law(graph);
        const auto& cached=*v.ray->xy;
        charge_record(7);charge_comparison();charge_comparison();
        if(cached[0][1]-cached[0][0]<=width&&cached[1][1]-cached[1][0]<=width){
            const auto copy=[](const Rational& value){return cylindrical_rational_value(value);};
            return success(CylindricalExactPosition{{copy(cached[0][0]),copy(cached[1][0]),copy(z)},
                {copy(cached[0][1]),copy(cached[1][1]),copy(z)},true,{}});
        }
        const auto bits=work.budget.line.maximum_coefficient_bits;
        const auto offset=affine_add(affine_mul(law.axial,g.axial_edges.at(*chord.point_caps.at(vertex)),bits),law.constant,bits);
        const auto r=*v.ray->radial_interval;
        const std::array<Rational,2> bounds{cylindrical_rational_value(g.radial_edges[r]),cylindrical_rational_value(g.radial_edges[r+1])};
        auto position=[&]{
            if(const auto k=chord.parabolic_coordinate){
                const auto signed_term=*k?-law.anisotropy:cylindrical_rational_value(law.anisotropy);
                const auto coefficient=affine_add(law.radial_squared,signed_term,bits);
                const auto square=affine_div(-offset,coefficient,bits);
                return cylindrical_native_parabolic_position(v.ray->turn,*k,v.ray->quadratic_branch,square,bounds,z,width,work);
            }
            return cylindrical_native_chord_position(v.ray->turn,law.x,law.y,offset,bounds,z,width,work);
        }();
        if(!position.target_reached)for(std::size_t axis=0;axis<2;++axis){
            if(position.lower[axis]<cached[axis][0])position.lower[axis]=cylindrical_rational_value(cached[axis][0]);
            if(position.upper[axis]>cached[axis][1])position.upper[axis]=cylindrical_rational_value(cached[axis][1]);
        }
        return success(std::move(position));
    }
    if(v.squared_xy)return chord_squared_position(*v.squared_xy,*v.radius_squared,z,width,work);
    const std::array<Rational,3> base{cylindrical_rational_value(v.base[0]),cylindrical_rational_value(v.base[1]),
        cylindrical_rational_value(z)};
    if(v.radical[0]==0&&v.radical[1]==0)return success(CylindricalExactPosition{base,base,true,{}});
    const auto bits=work.budget.line.maximum_coefficient_bits;
    const auto scale=std::max({Rational(1),abs(v.radical[0]),abs(v.radical[1])});
    auto root=cylindrical_exact_squared_position_with_work(chord.discriminant_at(vertex),CylindricalTurn(),0,
        affine_div(width,scale,bits),work);
    if(!root)return root;
    auto& r=*root.value;
    const std::array<Rational,2> interval{r.lower[0],r.upper[0]};
    for(std::size_t i=0;i<v.base.size();++i){
        const auto lo=v.radical[i]<0?1:0;
        r.lower[i]=affine_add(v.base[i],affine_mul(v.radical[i],interval[lo],bits),bits);
        r.upper[i]=affine_add(v.base[i],affine_mul(v.radical[i],interval[1-lo],bits),bits);
    }
    r.lower[2]=r.upper[2]=base[2];
    return root;
}
Result<CylindricalExactPosition> position(const CylindricalSkeleton& graph,const CylindricalProjectedPoint& vertex,const Rational& z,
    const Rational& width,AnalysisWork& work){
    if(vertex.squared)
        return cylindrical_exact_squared_position_with_work(vertex.squared->radius_squared,vertex.squared->turn,z,width,work);
    if(vertex.angular)return angular_position(graph,*vertex.angular,z,width,work);
    if(vertex.chord)return chord_position(graph,vertex.chord->vertex,z,width,work);
    const CylindricalPoint p{cylindrical_rational_value(vertex.polar->radius),vertex.polar->turn,cylindrical_rational_value(z)};
    return cylindrical_exact_position_with_work(p,width,work);
}
const CylindricalCutTopology& cut(const CylindricalSkeleton& graph){
    return *std::get<std::shared_ptr<const CylindricalCutTopology>>(graph.geometry);
}
const AlgebraicPartition& native_atlas(const CylindricalSkeleton& graph,const CylindricalNativeVertex& vertex){
    return cut(graph).footprints[vertex.sector].partition;
}
AlgebraicPosition point_bounds(const CylindricalSkeleton& graph,const CylindricalNativeVertex& vertex,
    const std::string& width,AnalysisWork& work){
    const auto& atlas=native_atlas(graph,vertex);
    auto position=algebraic_locate(*AlgebraicAccess::owned(atlas),vertex.stratum,std::nullopt,width,work);
    if(work.failure)fail(work.failure->code,work.failure->message,work.failure->location);
    if(position.lower[0].empty()&&!position.diagnostics.empty()){
        const auto& diagnostic=position.diagnostics.front();fail(diagnostic.code,diagnostic.message,diagnostic.location);
    }
    return position;
}
bool same_point(const CylindricalSkeleton& skeleton,std::size_t id,const CylindricalPointAddress& point,AnalysisWork& work){
    const auto& vertex=at(skeleton.projected_points,id);
    if(vertex.chord){
        const auto& proof=height_proof(skeleton);
        const auto& partition=*proof.chord;
        const auto& physical=partition.points[vertex.chord->vertex];
        if(physical.ray&&!ray(skeleton,point,physical.ray->turn))return false;
        if(cylindrical_chord_radius_order(proof,grid(skeleton),vertex.chord->vertex,point,work)!=0)return false;
        if(physical.ray)return true;
        if(physical.contact&&physical.contact->circle){
            // Radius, a projected coordinate and the sign of the other
            // coordinate uniquely identify this finite circle contact.
            const auto k=physical.contact->law->coordinate;
            return cylindrical_compare_chord_coordinate_with_work(physical,0,k,point,work)==0&&
                cylindrical_transverse_sign(k?1:0,k?0:1,point,work)==physical.contact->transverse_sign;
        }
        for(std::size_t axis=0;axis<physical.base.size();++axis)
            if(cylindrical_compare_chord_coordinate_with_work(physical,partition.discriminant_at(vertex.chord->vertex),axis,point,work)!=0)return false;
        return true;
    }
    if(vertex.angular){
        charge_comparison();
        return point.radius_squared==projection_square(vertex)&&angular_ray(skeleton,*vertex.angular,point,work);
    }
    if(vertex.polar||vertex.squared){
        const auto turn=vertex.squared?vertex.squared->turn:vertex.polar->turn;
        charge_comparison();
        return point.radius_squared==projection_square(vertex)&&(point.axis()||ray(skeleton,point,turn));
    }
    const auto& native=*vertex.native;
    const auto& atlas=native_atlas(skeleton,native);
    if(point.original.coordinates==Coordinates::XYZ||point.axis()||point.seam()){
        const std::array<std::string,2> coordinates{point.axis()?"0":text(point.original.values[0]),
            point.original.coordinates==Coordinates::XYZ?text(point.original.values[1]):"0"};
        const auto located=algebraic_query(*AlgebraicAccess::owned(atlas),coordinates,work);
        if(located.state==StratifiedPointState::Unresolved){
            if(!located.diagnostics.empty()){
                const auto& reason=located.diagnostics.front();fail(reason.code,reason.message,reason.location);
            }
            fail("CYLINDRICAL_FEATURE_UNRESOLVED","native projection could not locate this actual feature point",location);
        }
        return located.stratum==native.stratum;
    }
    const auto bounds=point_bounds(skeleton,native,"1e-18",work);
    const auto xyz=take(cylindrical_source_point_box_with_work(point,Coordinates::XYZ,work));
    require(!bounds.lower[0].empty(),"CYLINDRICAL_FEATURE_UNRESOLVED","native point bounds are unavailable");
    for(int a=0;a<2;++a){
        charge_comparison();
        if(binary(xyz[a].upper)<Rational(bounds.lower[a])||binary(xyz[a].lower)>Rational(bounds.upper[a]))return false;
    }
    fail("CYLINDRICAL_FEATURE_UNRESOLVED","finite interval enclosures cannot prove equality with this native point",location);
}
Location projected_curve(const CylindricalSkeleton& skeleton,const CylindricalProjectedCurve& curve,
    std::size_t level,const CylindricalPointAddress& point,AnalysisWork& work){
    if(curve.chord_edge)return cylindrical_chord_edge_location(height_proof(skeleton),grid(skeleton),*curve.chord_edge,point,work,
        curve.chord_limits?&*curve.chord_limits:nullptr);
    if(!curve.cut_faces.empty()){
        const auto slab=std::min(level,curve.cut_faces.size()-1);
        const auto member=take(cylindrical_cut_face_location_with_work(cut(skeleton),curve.cut_faces[slab],point,work));
        if(member.location==Location::Outside)return Location::Outside;
        for(const auto end:curve.endpoints)if(end&&same_point(skeleton,*end,point,work))return Location::Boundary;
        return Location::Interior;
    }
    charge_comparison();const auto count=point.sectors,j=curve.sector;
    if(curve.kind==Kind::Circle){
        if(point.radius_squared!=*curve.radius_squared)return Location::Outside;
        if(curve.angular_above){
            if(point.angular_knot){
                for(const auto end:curve.endpoints)if(end&&same_point(skeleton,*end,point,work))return Location::Boundary;
                return Location::Outside;
            }
            if(point.angular!=j)return Location::Outside;
            const auto sign=angular_cap_sign(skeleton,point,work);
            if(sign==Sign::Zero)return Location::Boundary;
            const bool higher=(sign==Sign::Negative)==(height_law(skeleton).axial>0);
            return higher==*curve.angular_above?Location::Interior:Location::Outside;
        }
        if(count==1)return Location::Interior;
        if(point.angular_knot)return point.angular==j||point.angular==(j+1)%count?Location::Boundary:Location::Outside;
        return point.angular==j?Location::Interior:Location::Outside;
    }
    if(curve.kind==Kind::Ray){
        const auto& lower=skeleton.projected_points[*curve.endpoints[0]];
        const auto& upper=skeleton.projected_points[*curve.endpoints[1]];
        if(!point.axis()&&!(upper.angular?angular_ray(skeleton,*upper.angular,point,work):ray(skeleton,point,grid(skeleton).turn(j))))
            return Location::Outside;
        const auto lo=projection_square(lower);
        const auto hi=projection_square(upper);
        if(point.radius_squared<lo||point.radius_squared>hi)return Location::Outside;
        return point.radius_squared==lo||point.radius_squared==hi?Location::Boundary:Location::Interior;
    }
    fail("CYLINDRICAL_SKELETON_SCOPE","query needs the actual native curve projection",location);
}
}
namespace {
const CylindricalHeightSupport* polar_cover(const CylindricalSkeleton& graph){
    const auto* owner=std::get_if<std::shared_ptr<const CylindricalPureTopology>>(&graph.geometry);
    if(!owner||!(*owner)->height||!(*owner)->height->polar||!graph.ordinary_face_rows.empty())return nullptr;
    return (*owner)->height.get();
}
const CylindricalMeridian* swept_meridian(const CylindricalSkeleton& graph){
    const auto* owner=std::get_if<std::shared_ptr<const CylindricalPureTopology>>(&graph.geometry);
    if(!owner||!(*owner)->height||!graph.ordinary_face_rows.empty())return nullptr;
    return (*owner)->height->meridian.get();
}
bool meridian_match(const MeridianKnot& knot,const CylindricalPointAddress& p,AnalysisWork& work){
    return !meridian_radius_order(p.radius_squared,knot.r,work)&&!meridian_height_order(p.height(),knot.z,work);
}
}
Result<CylindricalPointLocation> cylindrical_skeleton_point_location_with_work(const CylindricalSkeleton& skeleton,
    std::size_t id,const CylindricalPointAddress& point,AnalysisWork& work){
    return locate(skeleton,point,work,[&]{
        const auto& vertex=at(skeleton.points,id);
        if(const auto* h=polar_cover(skeleton))return polar::at_vertex(*h,id,point,work);
        if(const auto* m=swept_meridian(skeleton)){
            const auto& knot=m->knots.at(vertex.projected);
            const bool same=meridian_match(knot,point,work)&&(point.axis()||ray(skeleton,point,grid(skeleton).turn(vertex.level)));
            return same?Location::Interior:Location::Outside;
        }
        charge_comparison();
        if(vertex.level==height_level(grid(skeleton))){
            if(!same_point(skeleton,vertex.projected,point,work))return Location::Outside;
            return cylindrical_height_sign(height_law(skeleton),point,work)==Sign::Zero?Location::Interior:Location::Outside;
        }
        if(point.height()!=grid(skeleton).axial_edges[vertex.level])return Location::Outside;
        return same_point(skeleton,vertex.projected,point,work)?Location::Interior:Location::Outside;
    });
}
Result<CylindricalPointLocation> cylindrical_skeleton_curve_location_with_work(const CylindricalSkeleton& skeleton,
    std::size_t id,const CylindricalPointAddress& point,AnalysisWork& work){
    return locate(skeleton,point,work,[&]{
        const auto& curve=at(skeleton.curves,id);
        if(const auto* h=polar_cover(skeleton))return polar::on_curve(*h,id,point,work);
        if(const auto* m=swept_meridian(skeleton)){
            const auto j=curve.level;
            const auto n=grid(skeleton).shape[1];
            if(curve.kind!=EdgeKind::Horizontal){
                if(!point.axis()&&(!point.angular_knot||point.angular!=j))return Location::Outside;
                return meridian_curve_location(*m,curve.projected,point,work);
            }
            if(!meridian_match(m->knots.at(curve.projected),point,work))return Location::Outside;
            if(n==1)return Location::Interior;
            if(point.angular_knot)return point.angular==j||point.angular==(j+1)%n?Location::Boundary:Location::Outside;
            return point.angular==j?Location::Interior:Location::Outside;
        }
        const auto& z=grid(skeleton).axial_edges;charge_comparison();
        if(curve.kind==EdgeKind::Horizontal){
            if(point.height()!=z[curve.level])return Location::Outside;
            return projected_curve(skeleton,at(skeleton.projected_curves,curve.projected),curve.level,point,work);
        }
        if(curve.kind==EdgeKind::HeightTrace){
            const auto projected=projected_curve(skeleton,at(skeleton.projected_curves,curve.projected),curve.level,point,work);
            if(projected==Location::Outside)return projected;
            return cylindrical_height_sign(height_law(skeleton),point,work)==Sign::Zero?projected:Location::Outside;
        }
        const auto& lower=z[curve.level];const auto& upper=z[curve.level+1];
        if(point.height()<lower||point.height()>upper||!same_point(skeleton,curve.projected,point,work))return Location::Outside;
        if(curve.kind!=EdgeKind::Vertical){
            const auto& law=height_law(skeleton);
            const auto sign=cylindrical_height_sign(law,point,work);
            const auto trim=curve.kind==EdgeKind::VerticalBelowHeight?Trim::Below:Trim::Above;
            if(!cylindrical_height_contains(law,trim,sign))return Location::Outside;
            if(sign==Sign::Zero)return Location::Boundary;
        }
        return point.height()==lower||point.height()==upper?Location::Boundary:Location::Interior;
    });
}

const SourceId* cylindrical_skeleton_curve_source(const CylindricalSkeleton& skeleton,std::size_t id) noexcept{
    if(id>=skeleton.curves.size())return nullptr;
    const auto& curve=skeleton.curves[id];
    if(curve.height_source)return &height_law(skeleton).source;
    if(swept_meridian(skeleton)||polar_cover(skeleton))return nullptr;
    const auto& source=!projected_edge(curve.kind)?skeleton.projected_points[curve.projected].source_zero:
        skeleton.projected_curves[curve.projected].source_zero;
    return source?&*source:nullptr;
}
Result<CylindricalFeaturePosition> cylindrical_skeleton_point_position_with_work(const CylindricalSkeleton& graph,
    std::size_t id,const std::string& maximum_width,AnalysisWork& work){
    try{
        AnalysisScope scope(work);
        if(work.failure)fail(work.failure->code,work.failure->message,work.failure->location);
        (void)remaining_resource(work,AnalysisResource::Nodes);
        CylindricalMpfrEnvironment mpfr(location);charge_location();
        const auto width=original_rational(maximum_width,4096);
        require(width>0,"CYLINDRICAL_FEATURE_WIDTH","point location width must be a positive original decimal");
        const auto& point=at(graph.points,id);
        if(const auto* h=polar_cover(graph))return success(polar::position(*h->polar,id,width,work));
        if(const auto* m=swept_meridian(graph)){
            const auto& knot=m->knots.at(point.projected);
            const auto bits=work.budget.line.maximum_coefficient_bits;
            const auto maximum=std::max<std::size_t>(16,std::min<std::size_t>(1024,bits/4));
            auto precision=std::min<std::size_t>(128,maximum);
            const auto count=refinement_limit(work.budget.line.maximum_refinement_steps);
            for(std::size_t step=0;;++step){
                charge_node();charge_record(12);
                const auto bound=[&](const MeridianLevel& event){
                    if(event.event)return meridian_wave_bounds(*event.event,precision,work);
                    const auto base=cylindrical_rational_value(event.base);
                    std::array<Rational,2> out{base,base};
                    if(event.branch){
                        const auto root=cylindrical_sqrt_enclosure(event.radicand,precision,work);
                        for(int k=0;k<2;++k)out[k]=affine_add(event.base,event.branch>0?root[k]:-root[1-k],bits);
                    }
                    return out;
                };
                const auto r=bound(knot.r),z=bound(knot.z);
                const auto direction=cylindrical_turn_enclosure(grid(graph).turn(point.level),precision,work);
                CylindricalFeaturePosition result{true,{},{},{}};
                for(std::size_t i=0;i<3;++i){
                    auto range=z;
                    if(i<2)range=height_arithmetic::Exact(bits).multiply(r,direction[i]);
                    charge_comparison();
                    result.target_reached&=range[1]-range[0]<=width;
                    result.lower[i]=text(range[0]);result.upper[i]=text(range[1]);
                }
                if(result.target_reached||step==count||precision==maximum){
                    if(!result.target_reached)result.diagnostics.push_back({"CYLINDRICAL_FEATURE_PRECISION",
                        "circular vertex enclosure exceeds the original width request",location});
                    return success(std::move(result));
                }
                charge_refinement();precision=std::min(maximum,2*precision);
            }
        }
        const auto& projected=at(graph.projected_points,point.projected);
        if(point.level==height_level(grid(graph))){
            const Rational square=projection_square(projected);
            auto horizontal_width=width;
            const auto limit=refinement_limit(work.budget.line.maximum_refinement_steps);
            for(std::size_t step=0;;++step){
                auto located=take(position(graph,projected,Rational(0),horizontal_width,work));
                const std::array<CylindricalHeightInterval,2> xy{{
                    {located.lower[0],located.upper[0]},{located.lower[1],located.upper[1]}}};
                const auto height=take(cylindrical_height_root_with_work(height_law(graph),xy,square,work));
                const bool reached=located.target_reached&&height[1]-height[0]<=width;
                if(reached||!located.target_reached||step==limit){
                    charge_record(7);
                    if(!reached&&located.diagnostics.empty())located.diagnostics.push_back({"CYLINDRICAL_HEIGHT_FEATURE_PRECISION",
                        "lifted vertex height does not meet the requested width",location});
                    return success(CylindricalFeaturePosition{reached,{text(xy[0][0]),text(xy[1][0]),text(height[0])},
                        {text(xy[0][1]),text(xy[1][1]),text(height[1])},std::move(located.diagnostics)});
                }
                charge_refinement();
                horizontal_width/=2;
            }
        }
        const auto& z=grid(graph).axial_edges[point.level];charge_record(7);
        CylindricalFeaturePosition out;out.lower[2]=out.upper[2]=text(z);
        if(projected.native){
            auto located=point_bounds(graph,*projected.native,maximum_width,work);
            for(std::size_t a=0;a<2;++a){out.lower[a]=std::move(located.lower[a]);out.upper[a]=std::move(located.upper[a]);}
            out.target_reached=located.target_reached;
            out.diagnostics=std::move(located.diagnostics);
        }else {
            auto located=take(position(graph,projected,z,width,work));
            for(std::size_t a=0;a<2;++a){
                out.lower[a]=text(located.lower[a]);out.upper[a]=text(located.upper[a]);
            }
            out.target_reached=located.target_reached;
            out.diagnostics=std::move(located.diagnostics);
        }
        return success(std::move(out));
    }catch(const Failure& e){return failure<CylindricalFeaturePosition>(e);}
}

}

// 2026-12-27 14:24 +0800 | Kunpeng Zhong | edit (Codex-assisted)
