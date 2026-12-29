// SPDX-License-Identifier: GPL-3.0-only
#include "topology_detail.hpp"
#include <boost/graph/adjacency_list.hpp>
#include <boost/graph/connected_components.hpp>
#include <algorithm>
#include <numeric>
#include <set>

namespace algoplasma::geometry::topology_detail {
namespace {
using Graph=boost::adjacency_list<boost::vecS,boost::vecS,boost::undirectedS>;
struct Contact { std::size_t cell,piece,fragment,volume; Point2 interior; RegionSide region; };
struct Boundary { Point2 a,b; std::string grid; std::vector<Contact> contacts; };
struct Atom { FaceRecord face; FaceSupport2 support; FaceParent parent; };
std::string segment_key(const Point2& a,const Point2& b){return packed(point_key(a))+packed(point_key(b));}
std::string side_key(const FaceSide& s){return std::to_string(static_cast<int>(s.kind))+packed(s.entity)+packed(s.material.value)+std::to_string(s.sigma);}
std::string atom_group(const Atom& a) {
    std::string s=std::to_string(static_cast<int>(a.face.role))+packed(a.face.grid_support);
    for(const auto& side:a.face.sides)s+=packed(side_key(side));
    for(const auto& tag:a.face.surfaces)s+=packed(tag.value);
    return s;
}
std::pair<std::string,FaceAxis> grid_key(const Box2& b,const Point2& a,const Point2& c,GeometryKind kind) {
    if(a.x()==c.x()&&(a.x()==b.x0||a.x()==b.x1))
        return {"V"+packed(exact_string(a.x()))+packed(exact_string(b.y0))+packed(exact_string(b.y1)),kind==GeometryKind::Cartesian2?FaceAxis::X:FaceAxis::R};
    if(a.y()==c.y()&&(a.y()==b.y0||a.y()==b.y1))
        return {"H"+packed(exact_string(a.y()))+packed(exact_string(b.x0))+packed(exact_string(b.x1)),kind==GeometryKind::Cartesian2?FaceAxis::Y:FaceAxis::Z};
    fail("SUPPORT_CONFLICT","unmatched boundary edge is not on its cell shell","cell");
}
FaceSide local_side(const Contact& c,const TopologyStorage& s,int sigma) {
    return {SideKind::Fragment,c.fragment,s.fragments[c.fragment].id.value,c.region.material,sigma};
}
std::vector<SourceId> supporting_sources(const PreparedGeometry& g,const Point2& a,const Point2& b) {
    std::vector<SourceId> sources;
    for(const auto& p:ExactAccess::affine_supports(g))if(p.coefficients[0]!=0||p.coefficients[1]!=0) {
        auto eval=[&](const Point2& v){return p.coefficients[0]*v.x()+p.coefficients[1]*v.y()+p.offset;};
        if(eval(a)==0&&eval(b)==0)sources.push_back(p.source);
    }
    std::sort(sources.begin(),sources.end());return sources;
}
Atom physical_atom(TopologyStorage& s,const Point2& a,const Point2& b,const Contact& first,
                   const std::optional<Contact>& second,const std::string& grid,
                   std::optional<FaceAxis> axis) {
    Atom out;out.support.first=a;out.support.second=b;out.face.grid_support=grid;
    if(second) {
        auto one=CGAL::orientation(a,b,first.interior),two=CGAL::orientation(a,b,second->interior);
        if(one==CGAL::COLLINEAR||two==CGAL::COLLINEAR||one==two)
            fail("SIDE_CONFLICT","face lacks opposite open convex neighborhoods",point_key(a));
    }
    if(second&&first.region.material!=second->region.material) {
        out.face.role=FaceRole::MaterialInterface;
        Point2 mid((a.x()+b.x())/2,(a.y()+b.y())/2);
        auto resolution=take(ExactAccess::resolve_interface(s.geometry,mid,supporting_sources(s.geometry,a,b),
                InterfaceSideEvidence{first.region,first.interior},InterfaceSideEvidence{second->region,second->interior}));
        if(resolution.state!=InterfaceResolution::State::Resolved||resolution.uses.empty())
            fail("UNRESOLVED_INTERFACE","proved unlike-material neighbors lack a scoped interface explanation",point_key(mid));
        bool negative=resolution.uses[0].first_is_negative;
        for(auto& use:resolution.uses) {
            if(use.first_is_negative!=negative)fail("DIRECTION_CONFLICT","effective uses disagree on canonical side order",point_key(mid));
            use.first_is_negative=true; // Stored first side is now the canonical negative slot.
            out.face.surfaces.insert(out.face.surfaces.end(),use.surfaces.begin(),use.surfaces.end());
        }
        out.face.sides={local_side(negative?first:*second,s,1),local_side(negative?*second:first,s,-1)};
        out.support.adjacent_volumes={negative?first.volume:second->volume,negative?second->volume:first.volume};
        out.support.interface_uses=std::move(resolution.uses);
        std::sort(out.face.surfaces.begin(),out.face.surfaces.end());
        out.face.surfaces.erase(std::unique(out.face.surfaces.begin(),out.face.surfaces.end()),out.face.surfaces.end());
    } else {
        if(!axis)fail("SUPPORT_CONFLICT","ordinary/exterior face must have a grid direction",point_key(a));
        out.support.positive_grid_axis=axis;
        out.face.role=second?FaceRole::OrdinaryChannel:FaceRole::PhysicalExterior;
        bool vertical=*axis==FaceAxis::X||*axis==FaceAxis::R;
        bool first_low=vertical?first.interior.x()<a.x():first.interior.y()<a.y();
        unsigned slot=first_low?0:1;
        out.face.sides[slot]=local_side(first,s,slot==0?1:-1);out.support.adjacent_volumes[slot]=first.volume;
        if(second) {
            bool second_low=vertical?second->interior.x()<a.x():second->interior.y()<a.y();
            if(first_low==second_low)fail("SIDE_CONFLICT","grid edge lacks opposite-side neighborhoods",point_key(a));
            out.face.sides[1-slot]=local_side(*second,s,slot==0?-1:1);
            out.support.adjacent_volumes[1-slot]=second->volume;
        } else out.face.sides[1-slot]={SideKind::Exterior,0,"physical-exterior",{},0};
    }
    return out;
}
struct ParentHit { std::size_t face,support; };
std::optional<ParentHit> parent_hit(const TopologyStorage& p,const std::set<std::size_t>& candidates,
                                   const Point2& a,const Point2& b) {
    std::optional<ParentHit> hit;
    for(auto f:candidates)for(auto v:p.faces[f].supports) {
        const auto& s=p.face_supports[v];ExactKernel::Segment_2 line(s.first,s.second);
        if(line.has_on(a)&&line.has_on(b)) {
            if(hit)fail("PARENT_CONFLICT","child face overlaps multiple parent support interiors",point_key(a));
            hit=ParentHit{f,v};
        }
    }
    return hit;
}
FaceParent provenance(const TopologyStorage& parent,ParentHit hit) {
    FaceParent result;result.parent=parent.faces[hit.face].id;result.parent_support=hit.support;
    if(parent.purpose==TopologyPurpose::FormalLayer) {
        result.origin=FaceOrigin::FormalFaceRestriction;result.root=result.parent;result.root_support=hit.support;
    } else {
        const auto& old=parent.face_parents[hit.support];result.root=old.root;result.root_support=old.root_support;
        result.root_direction=old.root_direction;
        result.origin=result.root?FaceOrigin::FormalFaceRestriction:FaceOrigin::InheritedArtificialSeam;
    }
    return result;
}
bool face_continuation(const Atom& a,const std::set<MaterialId>& neighborhood,std::size_t degree) {
    if(degree!=2)return false;
    std::set<MaterialId> allowed;
    for(const auto& side:a.face.sides)if(side.kind!=SideKind::Exterior)allowed.insert(side.material);
    return std::all_of(neighborhood.begin(),neighborhood.end(),[&](const auto& m){return allowed.count(m)!=0;});
}
void check_parent_aggregation(const TopologyStorage& s) {
    Graph graph(s.fragments.size());
    for(const auto& f:s.faces)if(f.role==FaceRole::OrdinaryChannel&&f.sides[0].kind==SideKind::Fragment&&f.sides[1].kind==SideKind::Fragment)
        boost::add_edge(f.sides[0].index,f.sides[1].index,graph);
    std::vector<std::size_t> c(s.fragments.size());boost::connected_components(graph,c.data());
    std::map<std::size_t,FragmentId> component_parent;std::map<FragmentId,std::set<std::size_t>> parent_components;
    for(std::size_t i=0;i<c.size();++i) {
        const auto& parent=s.fragment_parents[i].parent;auto it=component_parent.find(c[i]);
        if(it!=component_parent.end()&&it->second!=parent)fail("PARENT_CONFLICT","legal artificial channels join distinct parent fragments",s.fragments[i].id.value);
        component_parent[c[i]]=parent;parent_components[parent].insert(c[i]);
    }
    for(auto f:s.parent->cells[s.parent_cell].fragments) {
        auto it=parent_components.find(s.parent->fragments[f].id);
        if(it==parent_components.end()||it->second.size()!=1)fail("PARENT_CONFLICT","child reaggregation does not recover a parent fragment",s.parent->fragments[f].id.value);
    }
}
}
std::shared_ptr<TopologyStorage> assemble(PreparedGeometry geometry,std::vector<CellWork> work,
    const std::vector<CellId>& ids,std::string version,std::string grid_version,LayerKey layer,TopologyPurpose purpose,
    std::shared_ptr<const TopologyStorage> parent,std::size_t parent_cell) {
    auto result=std::make_shared<TopologyStorage>(std::move(geometry));auto& s=*result;
    s.kind=s.geometry.definition().input().coordinates.kind==Coordinates::Cartesian2?GeometryKind::Cartesian2:GeometryKind::FullRevolutionRZ;
    s.version=std::move(version);s.grid_version=std::move(grid_version);s.layer=layer;s.purpose=purpose;
    s.parent=std::move(parent);s.parent_cell=parent_cell;
    std::vector<std::vector<std::size_t>> fragment(work.size()),volume(work.size());
    std::map<std::string,std::set<MaterialId>> endpoint_materials;
    std::map<std::string,std::set<std::size_t>> endpoint_fragments;
    std::map<std::string,Point2> endpoint_points;
    for(std::size_t k=0;k<work.size();++k) {
        s.cells.push_back({ids[k],{}});s.boxes.push_back(work[k].box);
        s.stats.convex_pieces+=work[k].pieces.size();s.stats.arrangement_edges+=work[k].edges.size();
        std::map<std::size_t,std::vector<std::size_t>> components;
        for(std::size_t i=0;i<work[k].pieces.size();++i)components[work[k].component[i]].push_back(i);
        std::vector<std::vector<std::size_t>> sorted;for(auto& c:components)sorted.push_back(std::move(c.second));
        std::sort(sorted.begin(),sorted.end(),[&](const auto& a,const auto& b) {
            const auto& x=work[k].pieces[a[0]].support;const auto& y=work[k].pieces[b[0]].support;
            return std::make_pair(x.region.material.value,polygon_key(x.vertices))<std::make_pair(y.region.material.value,polygon_key(y.vertices));
        });
        fragment[k].resize(work[k].pieces.size());volume[k].resize(work[k].pieces.size());
        for(std::size_t ordinal=0;ordinal<sorted.size();++ordinal) {
            FragmentRecord f;f.id={packed(s.version)+packed(ids[k].value)+"F"+std::to_string(ordinal)};f.cell=k;
            f.material=work[k].pieces[sorted[ordinal][0]].support.region.material;
            auto f_index=s.fragments.size();
            for(auto p:sorted[ordinal]) {
                fragment[k][p]=f_index;volume[k][p]=s.volume_supports.size();f.supports.push_back(volume[k][p]);
                f.regions.push_back(work[k].pieces[p].support.region.region);s.volume_supports.push_back(work[k].pieces[p].support);
            }
            std::sort(f.regions.begin(),f.regions.end());f.regions.erase(std::unique(f.regions.begin(),f.regions.end()),f.regions.end());
            if(s.parent) {
                auto p=work[k].pieces[sorted[ordinal][0]].parent;
                if(!p)fail("NEED_SOURCE_DATA","local fragment lacks inherited parent evidence",ids[k].value);
                s.fragment_parents.push_back(*p);
            }
            s.cells.back().fragments.push_back(f_index);s.fragments.push_back(std::move(f));
        }
        for(const auto& e:work[k].edges)for(const auto& point:{e.a,e.b}) {
            auto key=point_key(point);endpoint_points.emplace(key,point);
            for(auto i:{std::optional<std::size_t>{e.first},e.second})if(i) {
                endpoint_materials[key].insert(work[k].pieces[*i].support.region.material);
                endpoint_fragments[key].insert(fragment[k][*i]);
            }
        }
    }
    auto contact=[&](std::size_t cell,std::size_t p){return Contact{cell,p,fragment[cell][p],volume[cell][p],work[cell].pieces[p].support.interior,work[cell].pieces[p].support.region};};
    std::set<std::size_t> parent_candidates;
    if(s.parent)for(auto f:s.parent->cells[parent_cell].fragments)for(auto i:s.parent->fragments[f].incidences)parent_candidates.insert(s.parent->incidences[i].face);
    std::vector<Atom> atoms;std::map<std::string,Boundary> boundaries;
    auto add_atom=[&](Atom a) {
        if(s.parent) {
            auto hit=parent_hit(*s.parent,parent_candidates,a.support.first,a.support.second);
            if(hit) {
                a.parent=provenance(*s.parent,*hit);
                // A local canonical direction may be reversed relative to the parent explanation.
                const auto& pf=s.parent->faces[hit->face];
                for(unsigned side=0;side<2;++side)if(a.face.sides[side].kind==SideKind::Fragment) {
                    const auto& parent_id=s.fragment_parents[a.face.sides[side].index].parent;
                    bool found=false;
                    for(const auto& ps:pf.sides)if(ps.kind==SideKind::Fragment&&s.parent->fragments[ps.index].id==parent_id) {
                        a.parent.parent_direction=a.face.sides[side].sigma*ps.sigma;
                        a.parent.root_direction*=a.parent.parent_direction;found=true;break;
                    }
                    if(!found)fail("PARENT_CONFLICT","face side does not restrict its parent side",a.face.sides[side].entity);
                    break;
                }
            } else if(a.face.role!=FaceRole::OrdinaryChannel)fail("PARENT_CONFLICT","physical child face has no parent support",point_key(a.support.first));
        }
        atoms.push_back(std::move(a));
    };
    for(std::size_t k=0;k<work.size();++k)for(const auto& e:work[k].edges) {
        if(e.second) {
            if(fragment[k][e.first]!=fragment[k][*e.second])add_atom(physical_atom(s,e.a,e.b,contact(k,e.first),contact(k,*e.second),{},std::nullopt));
        } else {
            auto grid=grid_key(work[k].box,e.a,e.b,s.kind);auto key=segment_key(e.a,e.b);
            auto [it,inserted]=boundaries.emplace(key,Boundary{e.a,e.b,grid.first,{}});
            if(!inserted&&it->second.grid!=grid.first)fail("SHARED_SUPPORT_CONFLICT","two cells disagree on canonical grid support",key);
            it->second.contacts.push_back(contact(k,e.first));
        }
    }
    std::vector<std::pair<FeatureSupport2,std::vector<std::size_t>>> axes;
    Box2 domain=s.boxes[0];
    for(const auto& box:s.boxes) {
        domain.x0=std::min(domain.x0,box.x0);domain.x1=std::max(domain.x1,box.x1);
        domain.y0=std::min(domain.y0,box.y0);domain.y1=std::max(domain.y1,box.y1);
    }
    for(auto& item:boundaries) {
        auto& b=item.second;if(b.contacts.size()>2)fail("SHARED_SIDE_CONFLICT","grid support has more than two cells",item.first);
        const auto& c=b.contacts[0];auto axis=grid_key(work[c.cell].box,b.a,b.b,s.kind).second;
        if(s.kind==GeometryKind::FullRevolutionRZ&&b.a.x()==0&&b.b.x()==0) {
            if(b.contacts.size()!=1)fail("AXIS_CONFLICT","axis cannot be an ordinary channel",item.first);
            axes.push_back({{{b.a,b.b}},{c.fragment}});continue;
        }
        if(b.contacts.size()==2) {
            auto a=physical_atom(s,b.a,b.b,c,b.contacts[1],b.grid,axis);
            add_atom(std::move(a));
        } else if(s.parent) {
            auto hit=parent_hit(*s.parent,parent_candidates,b.a,b.b);
            if(!hit)fail("NEED_SOURCE_DATA","local shell lacks an existing parent face",item.first);
            const auto& pf=s.parent->faces[hit->face];auto a=Atom{pf,s.parent->face_supports[hit->support],{}};
            a.face.id={};a.face.supports.clear();a.face.grid_support=b.grid;a.support.first=b.a;a.support.second=b.b;
            a.support.adjacent_volumes={std::nullopt,std::nullopt};
            const auto& pid=s.fragment_parents[c.fragment].parent;bool found=false;
            for(unsigned side=0;side<2;++side) {
                auto& ps=a.face.sides[side];
                if(ps.kind==SideKind::Fragment&&s.parent->fragments[ps.index].id==pid) {
                    ps=local_side(c,s,ps.sigma);a.support.adjacent_volumes[side]=c.volume;found=true;
                } else if(ps.kind==SideKind::Fragment) {
                    ps.entity=s.parent->fragments[ps.index].id.value;ps.kind=SideKind::ExistingEntity;ps.index=0;
                }
            }
            if(!found)fail("PARENT_CONFLICT","local shell is unrelated to parent fragment",pid.value);
            add_atom(std::move(a));
        } else {
            if(!((b.a.x()==b.b.x()&&(b.a.x()==domain.x0||b.a.x()==domain.x1))||(b.a.y()==b.b.y()&&(b.a.y()==domain.y0||b.a.y()==domain.y1))))
                fail("NEED_SOURCE_DATA","unmatched interior grid segment cannot become physical exterior",item.first);
            add_atom(physical_atom(s,b.a,b.b,c,std::nullopt,b.grid,axis));
        }
    }
    std::sort(atoms.begin(),atoms.end(),[](const auto& a,const auto& b){return std::make_pair(atom_group(a),segment_key(a.support.first,a.support.second))<std::make_pair(atom_group(b),segment_key(b.support.first,b.support.second));});
    std::map<std::string,std::vector<std::size_t>> groups;
    for(std::size_t i=0;i<atoms.size();++i)groups[atom_group(atoms[i])].push_back(i);
    std::map<std::string,std::set<std::size_t>> endpoint_faces;
    for(const auto& group:groups) {
        Graph graph(group.second.size());std::map<std::string,std::vector<std::size_t>> points;
        for(std::size_t i=0;i<group.second.size();++i)for(const auto& p:{atoms[group.second[i]].support.first,atoms[group.second[i]].support.second})points[point_key(p)].push_back(i);
        for(const auto& p:points)if(p.second.size()==2) {
            // In a complete affine arrangement, two compatible rays with no third material
            // form a regular local continuation. Branch contacts (degree != 2) stay features.
            const auto& a=atoms[group.second[p.second[0]]];
            if(face_continuation(a,endpoint_materials[p.first],p.second.size()))boost::add_edge(p.second[0],p.second[1],graph);
        }
        std::vector<std::size_t> labels(group.second.size());boost::connected_components(graph,labels.data());
        std::map<std::size_t,std::vector<std::size_t>> components;
        for(std::size_t i=0;i<labels.size();++i)components[labels[i]].push_back(group.second[i]);
        for(const auto& component:components) {
            auto f=atoms[component.second[0]].face;auto face_index=s.faces.size();f.id={packed(s.version)+"Face"+std::to_string(face_index)};
            for(auto a:component.second) {
                auto index=s.face_supports.size();f.supports.push_back(index);
                for(const auto& p:{atoms[a].support.first,atoms[a].support.second})endpoint_faces[point_key(p)].insert(face_index);
                s.face_supports.push_back(std::move(atoms[a].support));if(s.parent)s.face_parents.push_back(std::move(atoms[a].parent));
            }
            s.faces.push_back(std::move(f));
        }
    }
    for(std::size_t f=0;f<s.faces.size();++f)for(unsigned side=0;side<2;++side) {
        const auto& x=s.faces[f].sides[side];if(x.kind!=SideKind::Fragment)continue;
        auto index=s.incidences.size();s.incidences.push_back({x.index,f,side,x.sigma});s.fragments[x.index].incidences.push_back(index);
    }
    for(const auto& point:endpoint_points) {
        auto support=s.feature_supports.size();s.feature_supports.push_back({{point.second}});
        const auto& fs=endpoint_fragments[point.first];const auto& faces=endpoint_faces[point.first];
        s.features.push_back({{packed(s.version)+"Vertex"+std::to_string(s.features.size())},FeatureKind::Vertex,{fs.begin(),fs.end()},{faces.begin(),faces.end()},support});
    }
    for(auto& axis:axes) {
        auto support=s.feature_supports.size();s.feature_supports.push_back(std::move(axis.first));
        s.features.push_back({{packed(s.version)+"Axis"+std::to_string(s.features.size())},FeatureKind::Axis,std::move(axis.second),{},support});
    }
    if(s.parent)check_parent_aggregation(s);
    return result;
}
} // namespace algoplasma::geometry::topology_detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
