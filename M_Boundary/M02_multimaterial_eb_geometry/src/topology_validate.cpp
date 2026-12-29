// SPDX-License-Identifier: GPL-3.0-only
#include "topology_detail.hpp"
#include <CGAL/Polygon_2.h>
#include <algorithm>
#include <set>
#include <tuple>
namespace algoplasma::geometry::topology_detail {
namespace {
void require(bool b,const std::string& message,const std::string& location) {if(!b)fail("TOPOLOGY_INVARIANT",message,location);}
bool boundary_contains(const ConvexSupport2& p,const Point2& a,const Point2& b) {
    for(std::size_t i=0;i<p.vertices.size();++i) {
        ExactKernel::Segment_2 edge(p.vertices[i],p.vertices[(i+1)%p.vertices.size()]);
        if(edge.has_on(a)&&edge.has_on(b))return true;
    }
    return false;
}
}
void validate_storage(const TopologyStorage& s) {
    require(!s.version.empty()&&!s.grid_version.empty(),"version identities are empty","snapshot");
    require(!s.cells.empty()&&s.cells.size()==s.boxes.size(),"cell support range is incomplete","snapshot");
    require(s.layer.ml==0&&s.layer.mg==0,"unsupported layer identity","snapshot");
    require((s.purpose==TopologyPurpose::IntegrationSubdivision)==bool(s.parent),"formal/local source identity mismatch","snapshot");
    if(s.parent) {
        require(s.parent_cell<s.parent->cells.size(),"parent cell is unavailable","snapshot");
        require(!s.path.empty()&&!s.root_cell.value.empty(),"integration root/path identity is incomplete","snapshot");
        require(s.grid_version==s.parent->grid_version&&s.kind==s.parent->kind,"parent grid/coordinate identity changed","snapshot");
        const auto& root_cell=s.parent->purpose==TopologyPurpose::FormalLayer?s.parent->cells[s.parent_cell].id:s.parent->root_cell;
        require(s.root_cell==root_cell,"root cell identity does not compose","snapshot");
        require(s.fragment_parents.size()==s.fragments.size(),"fragment parent map incomplete","snapshot");
        require(s.face_parents.size()==s.face_supports.size(),"face support parent map incomplete","snapshot");
    }
    std::set<std::string> cell_ids,fragment_ids,face_ids;std::vector<unsigned> listed(s.fragments.size(),0),volumes(s.volume_supports.size(),0),supports(s.face_supports.size(),0),incidences(s.incidences.size(),0);
    for(std::size_t c=0;c<s.cells.size();++c) {
        require(cell_ids.insert(s.cells[c].id.value).second,"duplicate cell identity",s.cells[c].id.value);
        require(!s.cells[c].fragments.empty(),"resolved cell has no fragments",s.cells[c].id.value);
        Exact twice_area=0;
        for(auto f:s.cells[c].fragments) {
            require(f<s.fragments.size(),"invalid cell fragment index",s.cells[c].id.value);++listed[f];
            require(s.fragments[f].cell==c,"fragment belongs to another cell",s.fragments[f].id.value);
            for(auto p:s.fragments[f].supports) {
                require(p<s.volume_supports.size(),"invalid convex support",s.fragments[f].id.value);++volumes[p];
                const auto& shape=s.volume_supports[p];require(shape.vertices.size()>=3,"convex support lacks dimension",s.fragments[f].id.value);
                require(shape.region.material==s.fragments[f].material,"support material mismatch",s.fragments[f].id.value);
                require(std::find(s.fragments[f].regions.begin(),s.fragments[f].regions.end(),shape.region.region)!=s.fragments[f].regions.end(),"region provenance was lost",s.fragments[f].id.value);
                const auto& box=s.boxes[c];
                for(const auto& v:shape.vertices)require(v.x()>=box.x0&&v.x()<=box.x1&&v.y()>=box.y0&&v.y()<=box.y1,"support escapes its cell",s.fragments[f].id.value);
                for(std::size_t i=0;i<shape.vertices.size();++i)
                    require(CGAL::orientation(shape.vertices[i],shape.vertices[(i+1)%shape.vertices.size()],shape.interior)==CGAL::LEFT_TURN,"strict interior witness lost",s.fragments[f].id.value);
                auto area=CGAL::Polygon_2<ExactKernel>(shape.vertices.begin(),shape.vertices.end()).area()*2;
                require(area>0,"zero dimensional volume was published",s.fragments[f].id.value);twice_area+=area;
            }
        }
        const auto& b=s.boxes[c];require(twice_area==2*(b.x1-b.x0)*(b.y1-b.y0),"exact cell coverage failed",s.cells[c].id.value);
    }
    for(auto n:listed)require(n==1,"fragment is not listed exactly once","cells");
    for(auto n:volumes)require(n==1,"convex support is not owned exactly once","supports");
    for(std::size_t f=0;f<s.fragments.size();++f) {
        const auto& r=s.fragments[f];require(fragment_ids.insert(r.id.value).second,"duplicate fragment identity",r.id.value);
        require(!r.supports.empty()&&!r.regions.empty()&&!r.incidences.empty(),"fragment has incomplete support/incidence",r.id.value);
        for(auto i:r.incidences) {
            require(i<s.incidences.size(),"invalid incidence index",r.id.value);++incidences[i];
            require(s.incidences[i].fragment==f,"derived incidence belongs to another fragment",r.id.value);
        }
        if(s.parent) {
            const auto& p=s.fragment_parents[f];bool found=false;
            for(auto source:s.parent->cells[s.parent_cell].fragments)if(s.parent->fragments[source].id==p.parent) {
                require(s.parent->fragments[source].material==r.material,"parent material mismatch",r.id.value);
                const auto& root=s.parent->purpose==TopologyPurpose::FormalLayer?s.parent->fragments[source].id:s.parent->fragment_parents[source].root;
                require(root==p.root,"parent/root chain does not compose",r.id.value);found=true;
            }
            require(found,"parent fragment is unavailable",r.id.value);
        }
    }
    std::set<std::string> physical_segments;
    std::map<std::size_t,std::vector<std::pair<Exact,Exact>>> parent_intervals;
    std::set<std::tuple<std::size_t,std::size_t,unsigned,int>> authoritative,derived;
    for(std::size_t i=0;i<s.faces.size();++i) {
        const auto& f=s.faces[i];require(face_ids.insert(f.id.value).second,"duplicate face identity",f.id.value);
        require(!f.supports.empty(),"logical face has no exact support",f.id.value);
        unsigned exterior=0;
        for(unsigned side=0;side<2;++side) {
            const auto& a=f.sides[side];
            if(a.kind==SideKind::Exterior) {++exterior;require(a.sigma==0,"exterior has a fragment incidence sign",f.id.value);}
            else {
                require(a.sigma==(side==0?1:-1),"side order and sigma disagree",f.id.value);
                if(a.kind==SideKind::Fragment) {
                    require(a.index<s.fragments.size(),"face fragment is unavailable",f.id.value);
                    require(a.entity==s.fragments[a.index].id.value&&a.material==s.fragments[a.index].material,"face side identity/material mismatch",f.id.value);
                    authoritative.emplace(a.index,i,side,a.sigma);
                } else require(bool(s.parent)&&!a.entity.empty(),"ExistingEntity is invalid for a formal graph",f.id.value);
            }
        }
        if(f.role==FaceRole::PhysicalExterior)require(exterior==1,"physical exterior must have exactly one exterior side",f.id.value);
        else {
            require(exterior==0,"internal face has an exterior side",f.id.value);
            require((f.sides[0].material==f.sides[1].material)==(f.role==FaceRole::OrdinaryChannel),"face role disagrees with side materials",f.id.value);
        }
        for(auto p:f.supports) {
            require(p<s.face_supports.size(),"face support unavailable",f.id.value);++supports[p];const auto& a=s.face_supports[p];
            require(CGAL::compare_xy(a.first,a.second)==CGAL::SMALLER,"face support is not a positive canonical segment",f.id.value);
            require(physical_segments.insert(packed(point_key(a.first))+packed(point_key(a.second))).second,"a physical segment was published twice",f.id.value);
            require(!(s.kind==GeometryKind::FullRevolutionRZ&&a.first.x()==0&&a.second.x()==0),"axis was published as a finite face",f.id.value);
            if(f.role==FaceRole::MaterialInterface)require(!a.positive_grid_axis&&!a.interface_uses.empty(),"interface lacks effective direction",f.id.value);
            else require(bool(a.positive_grid_axis)&&a.interface_uses.empty(),"ordinary face lacks grid direction",f.id.value);
            for(unsigned side=0;side<2;++side)if(f.sides[side].kind==SideKind::Fragment) {
                require(bool(a.adjacent_volumes[side]),"face lacks convex-side evidence",f.id.value);auto v=*a.adjacent_volumes[side];
                const auto& body=s.fragments[f.sides[side].index];require(std::find(body.supports.begin(),body.supports.end(),v)!=body.supports.end(),"convex witness is not owned by face side",f.id.value);
                const auto& shape=s.volume_supports[v];require(boundary_contains(shape,a.first,a.second),"face is not in its convex side closure",f.id.value);
                if(a.positive_grid_axis) {
                    auto axis=*a.positive_grid_axis;bool vertical=axis==FaceAxis::X||axis==FaceAxis::R;
                    bool low=vertical?shape.interior.x()<a.first.x():shape.interior.y()<a.first.y();
                    require(low==(side==0),"grid-positive direction is inconsistent",f.id.value);
                }
                for(const auto& use:a.interface_uses) {
                    require(use.first_is_negative&&use.negative.material==f.sides[0].material&&use.positive.material==f.sides[1].material,"effective interface order is inconsistent",f.id.value);
                    auto sign=take(ExactAccess::evaluate(s.geometry,use.expression,{shape.interior.x(),shape.interior.y()})).sign;
                    require(sign==(side==0?Sign::Negative:Sign::Positive),"effective direction is not outward/inward on its convex side",f.id.value);
                }
            }
            if(s.parent) {
                const auto& m=s.face_parents[p];
                if(m.origin==FaceOrigin::ArtificialSeam) {
                    require(f.role==FaceRole::OrdinaryChannel&&!m.parent&&!m.root&&!m.parent_support&&!m.root_support,"artificial seam has physical parent identity",f.id.value);
                    require(f.sides[0].kind==SideKind::Fragment&&f.sides[1].kind==SideKind::Fragment,"new artificial seam lacks both child sides",f.id.value);
                    require(s.fragment_parents[f.sides[0].index].parent==s.fragment_parents[f.sides[1].index].parent,"artificial seam joins distinct parent fragments",f.id.value);
                } else {
                    require(bool(m.parent)&&bool(m.parent_support)&&*m.parent_support<s.parent->face_supports.size(),"inherited face lacks parent support",f.id.value);
                    const auto& ps=s.parent->face_supports[*m.parent_support];ExactKernel::Segment_2 segment(ps.first,ps.second);
                    require(segment.has_on(a.first)&&segment.has_on(a.second),"child face escapes parent support",f.id.value);
                    auto parent_face=std::find_if(s.parent->faces.begin(),s.parent->faces.end(),[&](const auto& face){return face.id==*m.parent;});
                    require(parent_face!=s.parent->faces.end()&&std::find(parent_face->supports.begin(),parent_face->supports.end(),*m.parent_support)!=parent_face->supports.end(),"parent face/support identities disagree",f.id.value);
                    require(parent_face->role==f.role&&parent_face->surfaces==f.surfaces,"parent physical role or labels changed",f.id.value);
                    require(std::abs(m.parent_direction)==1&&std::abs(m.root_direction)==1,"invalid parent direction conversion",f.id.value);
                    require((m.origin==FaceOrigin::FormalFaceRestriction)==bool(m.root),"physical/artificial origin mismatch",f.id.value);
                    require(bool(m.root)==bool(m.root_support),"root face support identity is incomplete",f.id.value);
                    auto parameter=[&](const Point2& p) {
                        return ps.second.x()!=ps.first.x()?(p.x()-ps.first.x())/(ps.second.x()-ps.first.x()):(p.y()-ps.first.y())/(ps.second.y()-ps.first.y());
                    };
                    parent_intervals[*m.parent_support].push_back({parameter(a.first),parameter(a.second)});
                    if(m.root) {
                        const TopologyStorage* root=s.parent.get();while(root->parent)root=root->parent.get();
                        require(*m.root_support<root->face_supports.size(),"formal root support is unavailable",f.id.value);
                        auto root_face=std::find_if(root->faces.begin(),root->faces.end(),[&](const auto& face){return face.id==*m.root;});
                        require(root_face!=root->faces.end()&&std::find(root_face->supports.begin(),root_face->supports.end(),*m.root_support)!=root_face->supports.end(),"formal root face/support identities disagree",f.id.value);
                        const auto& rs=root->face_supports[*m.root_support];ExactKernel::Segment_2 root_segment(rs.first,rs.second);
                        require(root_segment.has_on(a.first)&&root_segment.has_on(a.second),"child face escapes formal root support",f.id.value);
                    }
                    auto inherited_root_sign=s.parent->purpose==TopologyPurpose::FormalLayer?1:s.parent->face_parents[*m.parent_support].root_direction;
                    require(m.root_direction==m.parent_direction*inherited_root_sign,"face direction chain does not compose",f.id.value);
                }
            }
        }
    }
    for(auto n:supports)require(n==1,"face support is not owned exactly once","supports");
    if(s.parent) {
        std::set<std::size_t> parent_faces;
        for(auto f:s.parent->cells[s.parent_cell].fragments)for(auto i:s.parent->fragments[f].incidences)parent_faces.insert(s.parent->incidences[i].face);
        for(auto f:parent_faces)for(auto support:s.parent->faces[f].supports) {
            auto intervals=parent_intervals[support];std::sort(intervals.begin(),intervals.end());Exact next=0;
            for(const auto& interval:intervals) {
                require(interval.first==next&&interval.second>interval.first,"parent support restriction has a gap or overlap",s.parent->faces[f].id.value);
                next=interval.second;
            }
            require(next==1,"child faces do not completely cover a parent support",s.parent->faces[f].id.value);
        }
    }
    for(std::size_t i=0;i<s.incidences.size();++i) {
        const auto& a=s.incidences[i];require(incidences[i]==1,"incidence is not derived exactly once","incidence");
        require(a.fragment<s.fragments.size()&&a.face<s.faces.size()&&a.side<2,"incidence index unavailable","incidence");
        require(derived.emplace(a.fragment,a.face,a.side,a.sigma).second,"duplicate face-side incidence","incidence");
    }
    require(authoritative==derived,"derived incidence disagrees with face authority","incidence");
    for(const auto& f:s.features) {
        require(f.support<s.feature_supports.size(),"feature support unavailable",f.id.value);const auto& p=s.feature_supports[f.support].points;
        if(f.kind==FeatureKind::Axis)require(s.kind==GeometryKind::FullRevolutionRZ&&p.size()==2&&p[0].x()==0&&p[1].x()==0&&p[0]!=p[1],"axis feature is invalid",f.id.value);
        else require(p.size()==1,"vertex feature must have one point",f.id.value);
        for(auto i:f.fragments)require(i<s.fragments.size(),"feature fragment unavailable",f.id.value);
        for(auto i:f.faces)require(i<s.faces.size(),"feature face unavailable",f.id.value);
    }
}
} // namespace algoplasma::geometry::topology_detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
