// SPDX-License-Identifier: GPL-3.0-only
#include "planar_affine_detail.hpp"
#include <algoplasma/geometry/exact_adapter.hpp>
#include <CGAL/Arr_segment_traits_2.h>
#include <CGAL/Arrangement_2.h>
#include <algorithm>
#include <map>
#include <set>
#include <sstream>
namespace algoplasma::geometry::implicit::detail {
namespace {
using Point=std::array<Rational,2>;
using Line=std::array<Rational,3>;
using Traits=CGAL::Arr_segment_traits_2<ExactKernel>;
using Arrangement=CGAL::Arrangement_2<Traits>;
using Segment=ExactKernel::Segment_2;
std::string point_key(const Point& p){auto a=text(p[0]),b=text(p[1]);return std::to_string(a.size())+":"+a+b;}
Point read(const Point2& p,std::size_t limit) {
    return {affine_coordinate(exact_string(p.x()),limit),affine_coordinate(exact_string(p.y()),limit)};
}
RationalPoint2 saved(const Point& p){return {{text(p[0]),text(p[1])}};}
Point2 kernel_point(const Point& p) {
    auto x=exact_number(text(p[0])),y=exact_number(text(p[1]));
    if(!x||!y)fail("AFFINE_KERNEL_NUMBER","bounded rational cannot enter existing EPECK adapter","affine");
    return {*x.value,*y.value};
}
Rational determinant(const Point& a,const Point& b,std::size_t bits){return affine_add(affine_mul(a[0],b[1],bits),-affine_mul(a[1],b[0],bits),bits);}
Rational orientation(const Point& a,const Point& b,const Point& c,std::size_t bits) {
    return determinant({affine_add(b[0],-a[0],bits),affine_add(b[1],-a[1],bits)},
                       {affine_add(c[0],-a[0],bits),affine_add(c[1],-a[1],bits)},bits);
}
std::optional<Point> intersection(const Line& a,const Line& b,std::size_t bits) {
    auto denominator=determinant({a[0],a[1]},{b[0],b[1]},bits);if(denominator==0)return std::nullopt;
    return Point{affine_div(determinant({a[1],a[2]},{b[1],b[2]},bits),denominator,bits),
                 affine_div(determinant({a[2],a[0]},{b[2],b[0]},bits),denominator,bits)};
}
bool in_box(const Point& p,const Point& lower,const Point& upper){return p[0]>=lower[0]&&p[0]<=upper[0]&&p[1]>=lower[1]&&p[1]<=upper[1];}
bool on_boundary(const Point& p,const Point& lower,const Point& upper){return p[0]==lower[0]||p[0]==upper[0]||p[1]==lower[1]||p[1]==upper[1];}
std::array<bool,4> boundary_flags(const Point& p,const Point& lower,const Point& upper) {
    return {p[0]==lower[0],p[0]==upper[0],p[1]==lower[1],p[1]==upper[1]};
}
std::string location_key(const std::vector<TraceSign>& signs,const std::array<bool,4>& flags) {
    std::string key;for(const auto& s:signs)key+=s.sign==Sign::Negative?'-':s.sign==Sign::Positive?'+':s.sign==Sign::Zero?'0':'?';
    key+=':';for(auto f:flags)key+=f?'1':'0';return key;
}
std::vector<TraceSign> signs_at(const AffineData& data,const Point& p) {
    std::vector<TraceSign> signs;
    for(const auto& role:data.planes){charge_node();signs.push_back({role.spec.key,affine_sign(data.analyses[role.analysis],p,data.request.maximum_derived_bits)});}
    return signs;
}
std::string identity(const CheckedDefinition& definition,const AffineRequest& r,const PlaneTraceSpec& p) {
    PlanarRequest q;q.source=p.source;q.axes=r.axes;q.fixed=p.fixed;q.lower=r.lower;q.upper=r.upper;validate_planar(definition,q);
    std::ostringstream key;key<<p.source.value.size()<<':'<<p.source.value<<':'<<original_coordinate(p.fixed);return key.str();
}
void canonicalize(std::vector<Point>& polygon,std::size_t bits) {
    bool changed=true;
    while(changed&&polygon.size()>3) {
        changed=false;for(std::size_t i=0;i<polygon.size();++i)if(orientation(polygon[(i+polygon.size()-1)%polygon.size()],polygon[i],polygon[(i+1)%polygon.size()],bits)==0) {
            polygon.erase(polygon.begin()+static_cast<std::ptrdiff_t>(i));changed=true;break;
        }
    }
    auto first=std::min_element(polygon.begin(),polygon.end());std::rotate(polygon.begin(),first,polygon.end());
}
Point centroid(const std::vector<Point>& p,std::size_t bits) {
    Point q{Rational(0),Rational(0)};
    for(const auto& v:p)for(int i=0;i<2;++i)q[i]=affine_add(q[i],v[i],bits);
    for(auto& x:q)x=affine_div(x,Rational(static_cast<unsigned long>(p.size())),bits);
    return q;
}
Rational area2(const std::vector<Point>& polygon,std::size_t bits) {
    Rational area(0);for(std::size_t i=0;i<polygon.size();++i)area=affine_add(area,determinant(polygon[i],polygon[(i+1)%polygon.size()],bits),bits);return area;
}
bool strict_inside(const std::vector<Point>& polygon,const Point& p,std::size_t bits) {
    for(std::size_t i=0;i<polygon.size();++i)if(orientation(polygon[i],polygon[(i+1)%polygon.size()],p,bits)<=0)return false;
    return true;
}
std::size_t publish(AffineData& out,int dimension,std::vector<Point> points,const Point& label,const Point& lower,const Point& upper) {
    charge_record(2);StratifiedCell cell;cell.id=out.strata.size();cell.dimension=dimension;cell.request_interior=!on_boundary(label,lower,upper);cell.signs=signs_at(out,label);
    AffineCellSupport support;support.stratum=cell.id;
    for(const auto& p:points){charge_record();support.vertices.push_back(saved(p));}
    auto key=location_key(cell.signs,boundary_flags(label,lower,upper));
    charge_record();if(!out.locations.emplace(key,cell.id).second)fail("AFFINE_LOCATION_KEY","distinct DCEL cells have the same exact sign/boundary key","affine");
    out.strata.push_back(std::move(cell));out.supports.push_back(std::move(support));return out.strata.back().id;
}
void build(AffineData& out,const std::vector<std::string>& keys,AnalysisWork& work) {
    const auto bits=out.request.maximum_derived_bits;
    Point lower{original_rational(out.request.lower[0],out.request.maximum_input_bits),original_rational(out.request.lower[1],out.request.maximum_input_bits)};
    Point upper{original_rational(out.request.upper[0],out.request.maximum_input_bits),original_rational(out.request.upper[1],out.request.maximum_input_bits)};
    std::map<std::string,std::size_t> cache;
    for(std::size_t i=0;i<out.request.planes.size();++i) {
        const auto& role=out.request.planes[i];auto found=cache.find(keys[i]);std::size_t analysis;
        if(found==cache.end()) {
            charge_record();++out.used.plane_analyses;auto proof=prove_affine(out.definition,out.request,role);
            analysis=out.analyses.size();out.analyses.push_back(std::move(proof));charge_record();cache.emplace(keys[i],analysis);
        } else {analysis=found->second;++out.used.plane_cache_hits;record_cache_hit(work);}
        charge_record();out.planes.push_back({role,analysis});
        const auto& c=out.analyses[analysis].coefficients;
        if(Rational(c[0])==0&&Rational(c[1])==0&&Rational(c[2])==0){charge_record();out.zero.push_back({role.key,2});}
    }
    charge_record(4);
    std::vector<Line> boundary{{Rational(1),Rational(0),-lower[0]},{Rational(1),Rational(0),-upper[0]},
                               {Rational(0),Rational(1),-lower[1]},{Rational(0),Rational(1),-upper[1]}};
    std::map<std::string,Line> unique;
    for(const auto& analysis:out.analyses) {
        Line line{Rational(analysis.coefficients[0]),Rational(analysis.coefficients[1]),Rational(analysis.coefficients[2])};
        if(line[0]==0&&line[1]==0)continue;
        auto pivot=line[0]!=0?line[0]:line[1];std::string key;
        for(auto& x:line){x=affine_div(x,pivot,bits);auto t=text(x);key+=std::to_string(t.size())+":"+t;}
        if(!unique.count(key)){charge_record();unique.emplace(key,std::move(line));}
    }
    std::vector<std::array<Point,2>> segments;
    charge_record(4);std::array<Point,4> corners{{{lower[0],lower[1]},{upper[0],lower[1]},{upper[0],upper[1]},{lower[0],upper[1]}}};
    for(std::size_t i=0;i<4;++i){charge_record();segments.push_back({corners[i],corners[(i+1)%4]});}
    charge_record(4);std::vector<Line> lines=boundary;
    for(const auto& entry:unique) {
        std::vector<Point> hits;
        for(const auto& b:boundary) {
            auto point=intersection(entry.second,b,bits);
            if(point&&in_box(*point,lower,upper)&&std::find(hits.begin(),hits.end(),*point)==hits.end()){charge_record();hits.push_back(*point);}
        }
        if(hits.empty())continue;
        ++out.used.zero_lines;charge_record();lines.push_back(entry.second);
        if(hits.size()>1) {
            auto extrema=std::minmax_element(hits.begin(),hits.end());charge_record();segments.push_back({*extrema.first,*extrema.second});
        }
        // A singleton hit is an existing rectangle corner. Its zero roles are
        // retained by exact original-coefficient signs on that point stratum.
    }
    // Role bound is checked before these multiplications; n <= 8 proves that
    // every product/addition below fits size_t even on a 32-bit host.
    auto n=out.used.zero_lines;if(n>8)fail("AFFINE_LINE_LIMIT","more than eight distinct intersecting zero lines","affine");
    auto pairs=n?n*(n-1):0;
    out.used.vertex_bound=4+2*n+pairs/2;
    out.used.edge_bound=4+3*n+pairs;
    out.used.bounded_face_bound=1+n+pairs/2;
    out.used.scratch_entity_bound=out.used.vertex_bound+2*out.used.edge_bound+out.used.bounded_face_bound+1;
    if(out.used.scratch_entity_bound>out.request.maximum_scratch_entities)
        fail("AFFINE_SCRATCH_BUDGET","pre-insertion V+2E+bounded_faces+unbounded_face exceeds scratch entity bound","affine");
    // Precompute every possible in-domain line intersection under checked
    // rational arithmetic before entering CGAL. This also bounds output bits.
    std::map<std::string,Point> possible;
    for(std::size_t i=0;i<lines.size();++i)for(std::size_t j=0;j<i;++j) {
        auto p=intersection(lines[i],lines[j],bits);
        if(p&&in_box(*p,lower,upper)&&!possible.count(point_key(*p))){charge_record();possible.emplace(point_key(*p),*p);}
    }
    std::size_t coordinate_bits=1;
    for(const auto& p:possible)for(const auto& x:p.second)coordinate_bits=std::max(coordinate_bits,affine_bits(x));
    out.used.maximum_coordinate_bits=coordinate_bits;
    // Endpoint-derived line/intersection and orientation primitives have fixed
    // rational degree. 64B+256 bounds their cross-product arithmetic before any
    // lazy EPECK object is created. Project centroids/areas remain checked below.
    if(bits<256||coordinate_bits>(bits-256)/64)
        fail("AFFINE_KERNEL_BIT_GATE","64*coordinate_bits+256 exceeds derived arithmetic limit before EPECK insertion","affine");
    std::vector<Segment> kernel_segments;
    for(const auto& s:segments){charge_record();kernel_segments.emplace_back(kernel_point(s[0]),kernel_point(s[1]));}
    Arrangement arrangement;CGAL::insert(arrangement,kernel_segments.begin(),kernel_segments.end());
    out.used.vertices=arrangement.number_of_vertices();out.used.edges=arrangement.number_of_edges();out.used.bounded_faces=arrangement.number_of_faces()-1;
    if(out.used.vertices>out.used.vertex_bound||out.used.edges>out.used.edge_bound||out.used.bounded_faces>out.used.bounded_face_bound)
        fail("AFFINE_DCEL_BOUND","arrangement exceeded its prechecked conservative entity bounds","affine");
    std::map<std::string,std::size_t> vertex_ids;
    for(auto vertex=arrangement.vertices_begin();vertex!=arrangement.vertices_end();++vertex) {
        auto point=read(vertex->point(),bits);if(!possible.count(point_key(point)))fail("AFFINE_DCEL_VERTEX","unaccounted exact arrangement vertex","affine");
        charge_record();auto id=publish(out,0,{point},point,lower,upper);charge_record();vertex_ids.emplace(point_key(point),id);
    }
    auto link=[&](std::size_t coface,std::size_t face){charge_record(2);out.strata[coface].boundary.push_back(face);out.strata[face].cofaces.push_back(coface);};
    std::map<const void*,std::size_t> edge_ids;
    for(auto edge=arrangement.edges_begin();edge!=arrangement.edges_end();++edge) {
        auto a=read(edge->source()->point(),bits),b=read(edge->target()->point(),bits);if(a==b)fail("AFFINE_ZERO_EDGE","zero-length DCEL edge","affine");
        if(b<a)std::swap(a,b);
        Point label{affine_div(affine_add(a[0],b[0],bits),Rational(2),bits),affine_div(affine_add(a[1],b[1],bits),Rational(2),bits)};
        charge_record(2);auto id=publish(out,1,{a,b},label,lower,upper);link(id,vertex_ids.at(point_key(a)));link(id,vertex_ids.at(point_key(b)));
        charge_record(2);edge_ids.emplace(&*edge,id);edge_ids.emplace(&*edge->twin(),id);
    }
    Rational total_area(0);
    for(auto face=arrangement.faces_begin();face!=arrangement.faces_end();++face)if(!face->is_unbounded()) {
        if(face->number_of_inner_ccbs()!=0||!face->has_outer_ccb())fail("AFFINE_FACE_TOPOLOGY","bounded face must be a hole-free convex polygon","affine");
        std::vector<Point> polygon;std::vector<std::size_t> edges;auto start=face->outer_ccb(),edge=start;
        do {charge_record(2);polygon.push_back(read(edge->source()->point(),bits));edges.push_back(edge_ids.at(&*edge));++edge;}while(edge!=start);
        if(polygon.size()<3)fail("AFFINE_FACE_TOPOLOGY","bounded face has fewer than three vertices","affine");
        auto area=area2(polygon,bits);if(area<0){std::reverse(polygon.begin(),polygon.end());area=-area;}
        if(area==0)fail("AFFINE_ZERO_FACE","zero-area bounded face","affine");
        canonicalize(polygon,bits);auto label=centroid(polygon,bits);
        if(!strict_inside(polygon,label,bits)||!in_box(label,lower,upper)||on_boundary(label,lower,upper))
            fail("AFFINE_FACE_LABEL","rational face label is not certified strict interior","affine");
        auto id=publish(out,2,std::move(polygon),label,lower,upper);for(auto e:edges)link(id,e);
        total_area=affine_add(total_area,area,bits);
    }
    auto width=affine_add(upper[0],-lower[0],bits),height=affine_add(upper[1],-lower[1],bits);
    if(total_area!=affine_mul(Rational(2),affine_mul(width,height,bits),bits))fail("AFFINE_COVERAGE","exact sum of face areas does not cover request rectangle","affine");
    if(out.strata.size()!=out.used.vertices+out.used.edges+out.used.bounded_faces||out.locations.size()!=out.strata.size())
        fail("AFFINE_STRATIFICATION","incomplete DCEL export or location-key coverage","affine");
    // The complete line arrangement defines each cell by affine sign halfspaces
    // and rectangle sides. Such a relative-open intersection is convex, so its
    // nonempty key identifies one cell, not disconnected sample-labelled pieces.
    out.completeness=LineCompleteness::Complete;
}
}
Rational affine_coordinate(const std::string& token,std::size_t limit) {
    auto slash=token.find('/');if(slash==std::string::npos)return original_rational(token,std::min<std::size_t>(limit,4096));
    if(token.size()>8192||slash==0||slash+1==token.size()||token.find('/',slash+1)!=std::string::npos)
        fail("AFFINE_QUERY_NUMBER","requires bounded decimal or integer/integer","affine query");
    auto integer=[&](std::string s) {
        bool negative=false;if(!s.empty()&&(s[0]=='+'||s[0]=='-')){negative=s[0]=='-';s.erase(0,1);}
        if(s.empty()||!std::all_of(s.begin(),s.end(),[](char c){return c>='0'&&c<='9';}))fail("AFFINE_QUERY_NUMBER","invalid exact integer digit","affine query");
        auto first=s.find_first_not_of('0');s=first==std::string::npos?"0":s.substr(first);
        if(s.size()>limit/4+1)fail("AFFINE_BIT_BUDGET","rational query operand exceeds bit bound before parsing","affine query");
        Integer q;if(mpz_set_str(q.get_mp(),s.c_str(),10)!=0)fail("AFFINE_QUERY_NUMBER","integer parsing failed","affine query");if(negative)q=-q;return q;
    };
    auto n=integer(token.substr(0,slash)),d=integer(token.substr(slash+1));if(d==0)fail("AFFINE_QUERY_NUMBER","zero rational denominator","affine query");
    Rational q(n,d);if(affine_bits(q)>limit)fail("AFFINE_BIT_BUDGET","exact rational exceeds bit bound","affine query");return q;
}
AffinePointQuery affine_query(const AffineData& data,const std::array<std::string,2>& tokens,AnalysisWork& work) {
    AffinePointQuery out;auto before=work.used;
    try {
        Point p{affine_coordinate(tokens[0],data.request.maximum_derived_bits),affine_coordinate(tokens[1],data.request.maximum_derived_bits)};
        Point lower{original_rational(data.request.lower[0],data.request.maximum_input_bits),original_rational(data.request.lower[1],data.request.maximum_input_bits)};
        Point upper{original_rational(data.request.upper[0],data.request.maximum_input_bits),original_rational(data.request.upper[1],data.request.maximum_input_bits)};
        if(!in_box(p,lower,upper))out.state=AffinePointState::Outside;
        else {
            if(data.completeness!=LineCompleteness::Complete)fail("AFFINE_QUERY_PARTIAL","base partition is incomplete","affine query");
            auto signs=signs_at(data,p);charge_node();auto found=data.locations.find(location_key(signs,boundary_flags(p,lower,upper)));
            if(found==data.locations.end())fail("AFFINE_QUERY_LOCATION","no certified stratum matches the exact point key","affine query");
            const auto& cell=data.strata.at(found->second);out.state=on_boundary(p,lower,upper)?AffinePointState::RequestBoundary:AffinePointState::InteriorStratum;
            out.stratum=cell.id;out.dimension=cell.dimension;out.signs=std::move(signs);for(const auto& layer:data.zero)out.zero_layers.push_back(layer.trace);
        }
    }catch(const Failure& e){out.diagnostics.push_back(e.diagnostic);}
    out.consumption=difference(work.used,before);return out;
}
Result<AffinePartition> affine_with_work(const CheckedDefinition& definition,AffineRequest request,AnalysisWork& work) {
    try {
        if(request.planes.empty()||request.planes.size()>8||request.planes.size()>request.maximum_planes)fail("AFFINE_PLANE_COUNT","requires 1..8 plane roles within requested bound","affine");
        if(request.maximum_input_bits==0||request.maximum_input_bits>4096||request.maximum_coefficient_bits==0||request.maximum_coefficient_bits>4096||request.maximum_derived_bits==0||request.maximum_derived_bits>8192)
            fail("AFFINE_LIMITS","supported input/coefficient bits are 1..4096 and derived bits 1..8192","affine");
        std::set<TraceKey> unique;std::vector<std::string> keys;
        for(const auto& p:request.planes) {
            if(p.key.value.empty()||!unique.insert(p.key).second)fail("AFFINE_TRACE_KEY","plane keys must be nonempty and unique","affine");
            keys.push_back(identity(definition,request,p));
        }
        auto out=std::make_shared<AffineData>(AffineData{definition,std::move(request),LineCompleteness::Partial,{},{},{},{},{},{},{},{}});
        auto before=work.used;AnalysisScope scope(work);
        try{build(*out,keys,work);}catch(const Failure& e){out->diagnostics.push_back(e.diagnostic);out->completeness=LineCompleteness::Partial;}
        if(work.failure){out->diagnostics.push_back(*work.failure);out->completeness=LineCompleteness::Partial;}
        out->used.work=difference(work.used,before);return success(AffineAccess::affine(std::move(out)));
    }catch(const Failure& e){return failure<AffinePartition>(e);}
}
} // namespace algoplasma::geometry::implicit::detail
namespace algoplasma::geometry::implicit {
LineCompleteness AffinePartition::completeness()const noexcept{return data_->completeness;}
const AffineRequest& AffinePartition::request()const noexcept{return data_->request;}
const std::vector<AffinePlaneEntry>& AffinePartition::planes()const noexcept{return data_->planes;}
const std::vector<AffineCoefficients>& AffinePartition::analyses()const noexcept{return data_->analyses;}
const std::vector<StratifiedCell>& AffinePartition::strata()const noexcept{return data_->strata;}
const std::vector<AffineCellSupport>& AffinePartition::supports()const noexcept{return data_->supports;}
const std::vector<AffineZeroLayer>& AffinePartition::zero_layers()const noexcept{return data_->zero;}
const AffineConsumption& AffinePartition::consumption()const noexcept{return data_->used;}
const std::vector<Diagnostic>& AffinePartition::diagnostics()const noexcept{return data_->diagnostics;}
Result<AffinePointQuery> AffinePartition::query(const std::array<std::string,2>& point,const AnalysisBudget& budget)const {
    try {
        for(const auto& token:point)detail::affine_coordinate(token,data_->request.maximum_derived_bits);
        detail::AnalysisWork work{budget,{}};detail::AnalysisScope scope(work);return detail::success(detail::affine_query(*data_,point,work));
    }catch(const detail::Failure& e){return detail::failure<AffinePointQuery>(e);}
}
Result<AffinePartition> partition_affine(const CheckedDefinition& d,AffineRequest r){detail::AnalysisWork work{r.budget,{}};return detail::affine_with_work(d,std::move(r),work);}
} // namespace algoplasma::geometry::implicit

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
