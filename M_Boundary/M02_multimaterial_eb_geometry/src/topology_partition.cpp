// SPDX-License-Identifier: GPL-3.0-only
#include "topology_detail.hpp"
#include <CGAL/Arrangement_2.h>
#include <CGAL/Arr_segment_traits_2.h>
#include <CGAL/Arr_extended_dcel.h>
#include <CGAL/Polygon_2.h>
#include <CGAL/intersections.h>
#include <boost/graph/adjacency_list.hpp>
#include <boost/graph/connected_components.hpp>
#include <boost/variant/get.hpp>
#include <algorithm>
#include <numeric>
#include <limits>
#include <set>
#include <sstream>

namespace algoplasma::geometry::topology_detail {
using Segment = ExactKernel::Segment_2;
using Traits = CGAL::Arr_segment_traits_2<ExactKernel>;
using Dcel = CGAL::Arr_face_extended_dcel<Traits,std::size_t>;
using Arrangement = CGAL::Arrangement_2<Traits,Dcel>;
std::string packed(const std::string& s){return std::to_string(s.size())+":"+s;}
std::string point_key(const Point2& p){return packed(exact_string(p.x()))+packed(exact_string(p.y()));}
std::string polygon_key(const std::vector<Point2>& p){std::string s;for(const auto& v:p)s+=packed(point_key(v));return s;}
namespace {
bool inside(const std::vector<Point2>& polygon,const Point2& p,bool strict) {
    for(std::size_t i=0;i<polygon.size();++i) {
        auto side=CGAL::orientation(polygon[i],polygon[(i+1)%polygon.size()],p);
        if(side==CGAL::RIGHT_TURN||(strict&&side==CGAL::COLLINEAR))return false;
    }
    return true;
}
void canonicalize(std::vector<Point2>& p) {
    if(CGAL::Polygon_2<ExactKernel>(p.begin(),p.end()).orientation()==CGAL::CLOCKWISE)std::reverse(p.begin(),p.end());
    // Collinear arrangement vertices remain in the edge evidence; the convex closure needs only corners.
    bool changed=true;
    while(changed&&p.size()>3) {
        changed=false;
        for(std::size_t i=0;i<p.size();++i)if(CGAL::collinear(p[(i+p.size()-1)%p.size()],p[i],p[(i+1)%p.size()])) {
            p.erase(p.begin()+static_cast<std::ptrdiff_t>(i));changed=true;break;
        }
    }
    auto first=std::min_element(p.begin(),p.end(),[](const auto& a,const auto& b){return CGAL::compare_xy(a,b)==CGAL::SMALLER;});
    std::rotate(p.begin(),first,p.end());
}
void clipped_insert(std::vector<Segment>& segments,const Segment& segment,const Box2& b) {
    auto hit=CGAL::intersection(segment,ExactKernel::Iso_rectangle_2(b.x0,b.y0,b.x1,b.y1));
    if(!hit)return;
    if(const auto* s=boost::get<Segment>(&*hit))if(s->source()!=s->target())segments.push_back(*s);
}
}
CellWork partition_cell(const PreparedGeometry& g,const Box2& box,const TopologyBudget& budget,
                        const std::vector<Piece>* parent,const std::vector<FaceSupport2>* constraints) {
    if(!(box.x0<box.x1&&box.y0<box.y1))fail("INVALID_BOX","cell must have positive exact extents","cell");
    CellWork out;out.box=box;
    std::vector<Point2> corners{{box.x0,box.y0},{box.x1,box.y0},{box.x1,box.y1},{box.x0,box.y1}};
    std::vector<Segment> segments;
    for(unsigned i=0;i<4;++i)segments.emplace_back(corners[i],corners[(i+1)%4]);
    if(parent) {
        for(const auto& p:*parent)for(std::size_t i=0;i<p.support.vertices.size();++i)
            clipped_insert(segments,Segment(p.support.vertices[i],p.support.vertices[(i+1)%p.support.vertices.size()]),box);
    } else {
        // Every affine primitive participates. Range filtering is exact, not a sampling heuristic.
        for(const auto& a:ExactAccess::affine_supports(g)) {
            if(a.coefficients[0]==0&&a.coefficients[1]==0)continue;
            const auto range=take(ExactAccess::affine_range(g,a.source,{box.x0,box.y0},{box.x1,box.y1}));
            if(range.lower>0||range.upper<0)continue;
            const auto hit=take(ExactAccess::intersect_line_box(g,a.source,box));
            if(hit.kind==LineBoxIntersection::Kind::Segment)segments.emplace_back(hit.points[0],hit.points[1]);
        }
    }
    if(constraints)for(const auto& f:*constraints)clipped_insert(segments,Segment(f.first,f.second),box);
    if(segments.size()>budget.max_edges_per_cell)fail("BUDGET_EXHAUSTED","input edge budget exceeded","cell");
    Arrangement arrangement;CGAL::insert(arrangement,segments.begin(),segments.end());
    if(!arrangement.is_valid())fail("BACKEND_RESULT","CGAL arrangement is invalid","cell");
    if(arrangement.number_of_edges()>budget.max_edges_per_cell)fail("BUDGET_EXHAUSTED","arrangement edge budget exceeded","cell");
    Exact double_area=0;
    const auto invalid=std::numeric_limits<std::size_t>::max();
    for(auto face=arrangement.faces_begin();face!=arrangement.faces_end();++face) {
        face->set_data(invalid);if(face->is_unbounded())continue;
        if(face->number_of_holes()!=0)fail("BACKEND_RESULT","complete affine partition must have convex, hole-free cells","cell");
        std::vector<Point2> vertices;auto e=face->outer_ccb(),begin=e;
        do{vertices.push_back(e->source()->point());++e;}while(e!=begin);
        canonicalize(vertices);
        if(vertices.size()<3)fail("BACKEND_RESULT","bounded region has no 2D interior","cell");
        Exact x=0,y=0;for(const auto& v:vertices){x+=v.x();y+=v.y();}
        Point2 interior(x/Exact(static_cast<long>(vertices.size())),y/Exact(static_cast<long>(vertices.size())));
        // A full affine arrangement cell is convex. Verify that fact and every strict inequality.
        // Equal positive weights on all vertices then prove the mean is strictly interior.
        for(std::size_t i=0;i<vertices.size();++i)for(const auto& v:vertices)
            if(CGAL::orientation(vertices[i],vertices[(i+1)%vertices.size()],v)==CGAL::RIGHT_TURN)
                fail("BACKEND_RESULT","nonconvex affine work piece","cell");
        if(!inside(vertices,interior,true))fail("BACKEND_RESULT","vertex mean lacks strict interior proof","cell");
        auto area=CGAL::Polygon_2<ExactKernel>(vertices.begin(),vertices.end()).area()*2;
        if(area<=0)fail("BACKEND_RESULT","bounded region is not positive dimensional","cell");
        double_area+=area;
        Piece piece{{std::move(vertices),interior,{}},std::nullopt};
        if(parent) {
            const Piece* source=nullptr;
            for(const auto& p:*parent)if(inside(p.support.vertices,interior,true)) {
                if(source)fail("PARENT_CONFLICT","parent interiors overlap","cell");
                source=&p;
            }
            if(!source)fail("NEED_SOURCE_DATA","child piece has no complete parent support","cell");
            for(const auto& v:piece.support.vertices)if(!inside(source->support.vertices,v,false))
                fail("PARENT_CONFLICT","child convex closure is not contained in its source","cell");
            piece.support.region=source->support.region;piece.parent=source->parent;
        } else {
            auto c=take(ExactAccess::classify(g,interior));
            if(c.state!=Classification::State::Interior||c.candidates.size()!=1||!c.material)
                fail("POSITIVE_VOLUME_ZERO_SET","a work-piece interior has no unique region","cell");
            piece.support.region=c.candidates[0];
        }
        face->set_data(out.pieces.size());out.pieces.push_back(std::move(piece));
        if(out.pieces.size()>budget.max_pieces_per_cell)fail("BUDGET_EXHAUSTED","convex-piece budget exceeded","cell");
    }
    if(double_area!=2*(box.x1-box.x0)*(box.y1-box.y0))fail("COVERAGE_CONFLICT","exact arrangement does not cover the requested box","cell");
    for(auto e=arrangement.edges_begin();e!=arrangement.edges_end();++e) {
        auto first=e->face()->data(),second=e->twin()->face()->data();
        if(first==invalid)std::swap(first,second);
        if(first==invalid)fail("BACKEND_RESULT","edge has no interior side","cell");
        auto a=e->source()->point(),b=e->target()->point();if(CGAL::compare_xy(a,b)==CGAL::LARGER)std::swap(a,b);
        if(a==b)fail("BACKEND_RESULT","zero-length arrangement edge","cell");
        out.edges.push_back({a,b,first,second==invalid?std::nullopt:std::optional<std::size_t>{second}});
    }
    std::vector<std::size_t> order(out.pieces.size()),inverse(order.size());std::iota(order.begin(),order.end(),0);
    std::sort(order.begin(),order.end(),[&](auto a,auto b){return polygon_key(out.pieces[a].support.vertices)<polygon_key(out.pieces[b].support.vertices);});
    std::vector<Piece> sorted;for(auto i:order){inverse[i]=sorted.size();sorted.push_back(std::move(out.pieces[i]));}out.pieces=std::move(sorted);
    for(auto& e:out.edges){e.first=inverse[e.first];if(e.second)e.second=inverse[*e.second];}
    std::sort(out.edges.begin(),out.edges.end(),[](const auto& a,const auto& b){return std::make_pair(point_key(a.a),point_key(a.b))<std::make_pair(point_key(b.a),point_key(b.b));});
    connect_fragments(out);return out;
}
void connect_fragments(CellWork& work) {
    using Graph=boost::adjacency_list<boost::vecS,boost::vecS,boost::undirectedS>;
    Graph graph(work.pieces.size());
    for(const auto& e:work.edges)if(e.second) {
        if(e.first>=work.pieces.size()||*e.second>=work.pieces.size()||e.a==e.b)fail("SUPPORT_CONFLICT","invalid candidate channel","cell");
        auto a=CGAL::orientation(e.a,e.b,work.pieces[e.first].support.interior);
        auto b=CGAL::orientation(e.a,e.b,work.pieces[*e.second].support.interior);
        if(a==CGAL::COLLINEAR||b==CGAL::COLLINEAR||a==b)fail("SIDE_CONFLICT","common edge lacks opposite open neighborhoods","cell");
        if(work.pieces[e.first].support.region.material==work.pieces[*e.second].support.region.material)
            boost::add_edge(e.first,*e.second,graph);
    }
    work.component.resize(work.pieces.size());
    auto count=boost::connected_components(graph,work.component.data());
    // Parent IDs never filter the legal edges above. A proved component crossing them is an error.
    std::vector<std::optional<FragmentParent>> parents(static_cast<std::size_t>(count));
    for(std::size_t i=0;i<work.pieces.size();++i)if(work.pieces[i].parent) {
        auto& p=parents[work.component[i]];const auto& q=*work.pieces[i].parent;
        if(p&&(p->parent!=q.parent||p->root!=q.root))fail("PARENT_CONFLICT","proved child channel joins distinct parent/root fragments","cell");
        p=q;
    }
}
} // namespace algoplasma::geometry::topology_detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
