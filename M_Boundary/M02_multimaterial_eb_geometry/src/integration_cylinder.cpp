// SPDX-License-Identifier: GPL-3.0-only
#include "integration_support.hpp"
#include "moments_detail.hpp"
#include "integration_chord.hpp"
#include "boundary_preparation_detail.hpp"
#include "cylindrical_aligned_detail.hpp"
#include "cylindrical_angular.hpp"
#include "cylindrical_channel_detail.hpp"
#include "cylindrical_height_detail.hpp"
#include "cylindrical_height_meridian.hpp"
#include "cylindrical_quadric.hpp"
#include "cylindrical_height_profile_detail.hpp"
#include "cylindrical_skeleton_detail.hpp"
#include <algorithm>
#include <cmath>
#include <limits>

namespace algoplasma::geometry::implicit::detail::integration {
void polar_surface(Surface&,const polar::Atlas&,std::size_t);
namespace {
using Axis=CylindricalAxis;
using Trim=CylindricalHeightTrim;
using Span=CylindricalHeightSpan;
const Real turn=2*std::acos(-1.L);

Real value(const Rational& q){return number(q.get_str());}
Real angle(const CylindricalGrid& grid,std::size_t i){
    const auto ray=grid.turn(i);
    return turn*ray.numerator()/ray.denominator();
}

struct Interval {
    Real low,high;
    Real width()const{return high-low;}
    Real at(Real t)const{return low+width()*t;}
};

Interval sector(const CylindricalGrid& grid,std::size_t j){
    return {angle(grid,j),angle(grid,j+1)};
}
Interval interval(const std::vector<Rational>& edges,std::size_t i){
    return {value(edges.at(i)),value(edges.at(i+1))};
}

struct AxialSpan {
    Real origin,low,high;
    AxialSpan(const CylindricalGrid& grid,std::size_t lower,bool cap=false){
        const auto& a=grid.axial_edges.at(lower);
        const auto& b=grid.axial_edges.at(lower+!cap);
        origin=double(value(a));
        if(!std::isfinite(origin))throw MissingSupport("axial expansion point is outside the output range");
        const Rational base{double(origin)};
        low=value(a-base);
        high=cap?low:value(b-base);
        if(!cap&&!(high>low))throw MissingSupport("unresolved translated axial interval");
    }
};

// Along a ray the certified quadratic graph has this exact quadratic form.
// The same meridional polynomial supplies both a rotated EB and its side trace.
struct Profile {
    Real first,last,bend=0;
    Real at(Real t)const{return first+(last-first)*t+bend*t*(1-t);}
};

void meridian(Surface& out,Real phi,Interval r,Profile bottom,Profile top,int sign){
    const Real c=std::cos(phi),s=std::sin(phi);
    out.charts.push_back({[=](Real u,Real v){
        const auto radius=r.at(u),z=bottom.at(u),height=top.at(u)-z;
        const auto area=sign*r.width()*height;
        return Metric{{radius*c,radius*s,z+v*height},{-s*area,c*area,0}};
    },bottom.bend==0&&top.bend==0});
}

void grid_patch(Surface& out,const CylindricalGrid& grid,std::size_t row,int orientation=1){
    const auto& face=grid.faces.at(row);
    const auto t=face.tangential_cells;
    switch(static_cast<Axis>(face.key.axis)){
    case Axis::Radial:{
        const Real r=value(grid.radial_edges.at(face.knot));
        const auto phi=sector(grid,t[0]);
        const AxialSpan z(grid,t[1]);
        out.rotated.push_back({r,z.low,r,z.high,phi.low,phi.high,-orientation,0,z.origin});
        break;
    }
    case Axis::Axial:{
        const AxialSpan z(grid,face.knot,true);
        const auto r=interval(grid.radial_edges,t[0]),phi=sector(grid,t[1]);
        out.rotated.push_back({r.low,z.low,r.high,z.low,phi.low,phi.high,orientation,0,z.origin});
        break;
    }
    case Axis::Angular:{
        const auto r=interval(grid.radial_edges,t[0]);
        const AxialSpan z(grid,t[1]);
        meridian(out,angle(grid,face.knot),r,{z.low,z.low},{z.high,z.high},orientation);
        out.charts.back().origin[2]=z.origin;
        break;
    }
    }
}

struct Height {
    Real constant,x,y,square,difference,xy,radial;
    int sign;
    int active=-1;
    Real amplitude=0,shift=0,frequency=0,phase=0;
    explicit Height(const CylindricalHeightLaw& law){
        const Real scale=law.axial==0?0:-1/value(law.axial);
        constant=scale*value(law.constant);
        x=scale*value(law.x);
        y=scale*value(law.y);
        square=scale*value(law.radial_squared);
        difference=scale*value(law.anisotropy);
        xy=scale*value(law.xy);
        radial=scale*value(law.radial);
        sign=law.axial>0?1:-1;
        if(const auto& p=law.profile){
            active=static_cast<int>(p->coordinate);
            constant=value(p->bias);
            amplitude=value(p->amplitude);
            shift=value(p->shift);
            frequency=value(p->rate);
            phase=value(p->phase);
        }
    }
    Real z(Real a,Real b)const{
        if(radial!=0)return constant+radial*std::hypot(a,b);
        if(active>=0){
            const auto u=active?b:a;
            const auto d=u-shift;
            return constant+amplitude*(frequency?std::cos(turn/2*(frequency*u+phase)):d*d*d);
        }
        return constant+x*a+y*b+square*(a*a+b*b)+difference*(a*a-b*b)+xy*a*b;
    }
    Profile ray(Interval r,Real phi)const{
        if(radial!=0)return {constant+radial*r.low,constant+radial*r.high};
        const Real c=std::cos(phi),s=std::sin(phi);
        const Real curvature=square+difference*(c*c-s*s)+xy*c*s;
        return {z(r.low*c,r.low*s),z(r.high*c,r.high*s),-curvature*r.width()*r.width()};
    }
};

Interval projection(const CylindricalHeightProof& proof,Span span){
    if(proof.radial){
        const auto& knots=proof.radial->knots;
        return {std::sqrt(value(knots.at(span.lower).radius_squared)),
                std::sqrt(value(knots.at(span.upper).radius_squared))};
    }
    if(proof.angular){
        const auto& knots=proof.angular->knots;
        const auto phi=[&](std::size_t index){
            if(index==knots.size())return turn;
            const auto& knot=knots.at(index);
            if(!knot.inserted_ray)return turn*knot.sector/proof.angular->sectors.size();
            const auto& ray=*knot.inserted_ray;
            const auto a=std::atan2(value(ray[1]),value(ray[0]));
            return a<0?a+turn:a;
        };
        return {phi(span.lower),phi(span.upper)};
    }
    throw MissingSupport("unknown cylindrical height projection");
}

Metric lifted(Height h,Real x,Real y,Real area){
    if(h.active>=0){
        const auto u=h.active?y:x;
        const auto slope=h.frequency?-h.amplitude*h.frequency*turn/2*std::sin(turn/2*(h.frequency*u+h.phase)):
            h.amplitude*3*(u-h.shift)*(u-h.shift);
        Metric m{{x,y,h.z(x,y)},{0,0,area}};
        m.normal[h.active]=-slope*area;
        return m;
    }
    const auto dx=h.x+2*(h.square+h.difference)*x+h.xy*y;
    const auto dy=h.y+2*(h.square-h.difference)*y+h.xy*x;
    return {{x,y,h.z(x,y)},{-dx*area,-dy*area,area}};
}

void height_graph(Surface& out,Height h,Interval r,Interval phi){
    if(out.rz){
        const auto z=h.ray(r,0);
        out.rotated.push_back({r.low,z.first,r.high,z.last,phi.low,phi.high,h.sign,z.bend});
        return;
    }
    out.charts.push_back({[=](Real u,Real v){
        const auto a=phi.at(v),radius=r.at(u),x=radius*std::cos(a),y=radius*std::sin(a);
        const auto area=h.sign*radius*r.width()*phi.width();
        return lifted(h,x,y,area);
    }});
    out.charts.back().quadratic_height=true;
}

// G.T has already split the part following the height graph from the full
// opening. Keep those very limits, including the cap knots with irrational r.
void height_strip(Surface& out,const CylindricalGrid& grid,const CylindricalFace& carrier,
                  Height h,Trim trim,Interval range,bool lifted){
    const auto z=interval(grid.axial_edges,carrier.tangential_cells[1]);
    const bool below=trim==Trim::Below;
    if(carrier.key.axis==static_cast<int>(Axis::Radial)){
        const auto r=value(grid.radial_edges.at(carrier.knot));
        if(!lifted||out.rz){
            const auto cap=h.z(r,0);
            out.rotated.push_back({r,lifted&&!below?cap:z.low,r,lifted&&below?cap:z.high,
                                   range.low,range.high,-1});
            return;
        }
        out.charts.push_back({[=](Real u,Real v){
            const auto phi=range.at(u),c=std::cos(phi),s=std::sin(phi);
            const auto cap=h.z(r*c,r*s);
            const Interval window=below?Interval{z.low,cap}:Interval{cap,z.high};
            const auto area=r*range.width()*window.width();
            return Metric{{r*c,r*s,window.at(v)},{area*c,area*s,0}};
        }});
    }else{
        const auto phi=angle(grid,carrier.knot);
        if(h.active>=0&&lifted){
            const auto c=std::cos(phi),s=std::sin(phi);
            out.charts.push_back({[=](Real u,Real v){
                const auto rho=range.at(u),cap=h.z(rho*c,rho*s);
                const Interval window=below?Interval{z.low,cap}:Interval{cap,z.high};
                const auto area=range.width()*window.width();
                return Metric{{rho*c,rho*s,window.at(v)},{-area*s,area*c,0}};
            },false,1,{},false,Chart::Rule::LinearFiber});
            return;
        }
        Profile low{z.low,z.low},high{z.high,z.high};
        if(lifted)(below?high:low)=h.ray(range,phi);
        meridian(out,phi,range,low,high,1);
    }
}

void height_side(Surface& out,const CylindricalGrid& grid,const CylindricalHeightProof& proof,
                 const CylindricalHeightFace& face,const CylindricalFace& carrier,Height h){
    const auto t=carrier.tangential_cells;
    const bool radial=carrier.key.axis==static_cast<int>(Axis::Radial);
    const auto full=radial?sector(grid,t[0]):interval(grid.radial_edges,t[0]);
    const auto patch=[&](Interval range,bool lifted){
        height_strip(out,grid,carrier,h,face.trim,range,lifted);
    };
    if(!face.span){patch(full,true);return;}
    const auto span=projection(proof,*face.span);
    if(!face.trace){patch(span,false);return;}
    const auto trace=projection(proof,*face.trace);
    if(face.span->lower<face.trace->lower)patch({span.low,trace.low},false);
    patch(trace,true);
    if(face.trace->upper<face.span->upper)patch({trace.high,span.high},false);
}

using Partition=CylindricalHeightChordPartition;
using Edge=CylindricalHeightChordEdge;
using Kind=CylindricalHeightChordEdgeKind;

// Original vertices have either a radical representation, a known radius
// on an exact ray, or an immutable G.T enclosure on a native ray.
struct Point {
    Real x,y;
    Real ray_angle=-1;
    Real radius()const{return std::hypot(x,y);}
    Real phi()const{
        // All radii on one published ray must use the same knot. Reversing
        // rounded sin/cos with atan2 can create a spurious open sector.
        if(ray_angle>=0)return ray_angle;
        const auto a=std::atan2(y,x);
        return a<0?a+turn:a;
    }
};
Point position(const Partition& p,std::size_t row){
    const auto& v=p.points.at(row);
    if(v.contact){
        const auto read=[](const auto& bounds){
            const auto a=value(bounds[0]),b=value(bounds[1]);
            if(b-a>32*std::numeric_limits<Real>::epsilon()*std::max(std::abs(a),std::abs(b)))
                throw MissingSupport("profile contact exceeds the published precision");
            return a;
        };
        Point result{read(v.contact->xy[0]),read(v.contact->xy[1])};
        if(v.ray)result.ray_angle=turn*v.ray->turn.numerator()/v.ray->turn.denominator();
        return result;
    }
    if(v.ray){
        const auto a=turn*v.ray->turn.numerator()/v.ray->turn.denominator();
        if(v.radius_squared){
            const auto r=std::sqrt(value(*v.radius_squared));
            return {r*std::cos(a),r*std::sin(a),a};
        }
        if(!v.ray->xy)throw MissingSupport("missing cylindrical chord ray endpoint");
        const auto coordinate=[](const auto& bounds){
            const Real lo=value(bounds[0]),hi=value(bounds[1]);
            if(hi-lo>64*std::numeric_limits<Real>::epsilon()*std::max(std::abs(lo),std::abs(hi)))
                throw MissingSupport("cylindrical chord ray endpoint needs a tighter original enclosure");
            return (lo+hi)/2;
        };
        return {coordinate((*v.ray->xy)[0]),coordinate((*v.ray->xy)[1]),a};
    }
    if(v.squared_xy){
        const auto& q=*v.squared_xy;
        return {q.sign[0]*std::sqrt(value(q.square[0])),q.sign[1]*std::sqrt(value(q.square[1]))};
    }
    const auto root=std::sqrt(value(p.discriminant_at(row)));
    return {value(v.base[0])+value(v.radical[0])*root,value(v.base[1])+value(v.radical[1])*root};
}

struct Arc {
    Point a,b;
    bool circle;
    Real xx=0,yy=0; // A x² + B y² = A a.x² + B a.y² on a diagonal trim
    Real radius(Real phi)const{
        if(circle)return a.radius();
        if(xx||yy){
            // The retained cap is a single radial graph on this finite
            // angular interval. Its physical level is fixed by the trim.
            const Real c=std::cos(phi),s=std::sin(phi);
            const Real square=(xx*a.x*a.x+yy*a.y*a.y)/(xx*c*c+yy*s*s);
            if(!(square>0))throw MissingSupport("ill-conditioned diagonal arc");
            return std::sqrt(square);
        }
        // Intersect a parameter ray with the published finite straight segment.
        const auto denominator=(b.y-a.y)*std::cos(phi)-(b.x-a.x)*std::sin(phi);
        return (a.x*b.y-a.y*b.x)/denominator;
    }
    Interval angles()const{
        const auto start=a.phi(),end=b.phi();
        return {start,end<start?end+turn:end};
    }
};

const Real narrow=std::sqrt(std::sqrt(std::numeric_limits<Real>::epsilon()));
bool steep(const Height& h){return narrow*std::max(std::abs(h.x),std::abs(h.y))>1;}

// Integrate an oriented planar walk as its straight-sided polygon plus
// the signed circular segments between the polygon and the real arcs.
// All triangles are polynomial after lifting. A segment is the fan from
// its first endpoint A to its circle C(theta); det(C-A,C') =
// 2 R² sin²((theta-theta0)/2). No ray/chord division near a diameter.
void planar_walk(MomentWork& work,Surface& out,const Partition& p,
                 const std::vector<CylindricalHeightChordUse>& loop,
                 Height h,const Rational* cap,const CylindricalHeightLaw& law){
    const auto start=out.charts.size();
    const auto level=cap?std::optional<Real>(value(*cap)):std::nullopt;
    const auto project=[=](Real x,Real y,Real area){
        if(level)return Metric{{x,y,*level},{0,0,area}};
        return lifted(h,x,y,h.sign*area);
    };
    const auto first=loop.front();
    const auto anchor=p.edges.at(first.edge).endpoints[!first.forward];
    const auto origin=position(p,anchor);
    for(const auto& use:loop){
        const auto& edge=p.edges.at(use.edge);
        const auto i=edge.endpoints[!use.forward],j=edge.endpoints[use.forward];
        const auto a=position(p,i),b=position(p,j);
        // A short edge at a tangency can bound a cap whose thickness
        // is quadratic in the edge length. Lift the entire walk in one
        // precision, including any triangles already visited.
        if(std::hypot(a.x-b.x,a.y-b.y)<=narrow*std::max(a.radius(),b.radius())){
            out.charts.resize(start);
            chord::plane_walk(work,out,p,loop,law,cap);
            return;
        }
        if(i!=anchor&&j!=anchor){
            const Real ax=a.x-origin.x,ay=a.y-origin.y,bx=b.x-origin.x,by=b.y-origin.y;
            const Real det=ax*by-ay*bx;
            if(det!=0)out.charts.push_back({[=](Real u,Real v){
                return project(origin.x+v*(ax+u*(bx-ax)),origin.y+v*(ay+u*(by-ay)),std::abs(det)*v);
            },true,det>0?1:-1});
        }
        if(edge.kind!=Kind::Circle)continue;
        const auto arc=use.forward?Arc{a,b,true}:Arc{b,a,true};
        const auto phi=arc.angles();
        const auto r=arc.a.radius();
        out.charts.push_back({[=](Real u,Real v){
            const Real half=phi.width()*u/2,s=std::sin(half),mid=phi.low+half;
            const Real x=arc.a.x-2*r*v*s*std::sin(mid),y=arc.a.y+2*r*v*s*std::cos(mid);
            return project(x,y,2*r*r*v*s*s*phi.width());
        },false,use.forward?1:-1,{},false,Chart::Rule::AffineFiber});
    }
}

// Split only at the already certified projected vertices. In a CCW boundary
// the increasing-angle arc supplies the outer radius. Its opposite supplies
// the inner radius, with the axis as the degenerate inner boundary.
void chord_region(MomentWork& w,Surface& out,const Partition& p,const std::vector<CylindricalHeightChordUse>& loop,
                  Height h,const Rational* cap,const CylindricalHeightLaw& law){
    const bool diagonal=law.anisotropy!=0&&!p.parabolic_coordinate;
    if(p.physical_end_bands()&&!p.parabolic_coordinate&&!diagonal&&!law.profile){
        if(steep(h)){
            chord::plane_walk(w,out,p,loop,law,cap);
            return;
        }
        planar_walk(w,out,p,loop,h,cap,law);
        return;
    }
    const auto level=cap?std::optional<Real>(value(*cap)):std::nullopt;
    struct Boundary {Arc arc;Interval phi;bool outer;const Edge* edge;};
    std::vector<Boundary> arcs;
    std::vector<std::pair<Real,std::size_t>> knots;
    for(const auto& use:loop){
        const auto& edge=p.edges.at(use.edge);
        if(edge.kind==Kind::Ray)continue;
        Arc arc{position(p,edge.endpoints[0]),position(p,edge.endpoints[1]),edge.kind==Kind::Circle};
        if(diagonal){arc.xx=h.square+h.difference;arc.yy=h.square-h.difference;}
        if(!use.forward)std::swap(arc.a,arc.b);
        const bool outer=arc.circle?use.forward:arc.a.x*arc.b.y>arc.a.y*arc.b.x;
        if(!outer)std::swap(arc.a,arc.b);
        auto phi=arc.angles();
        if(phi.width()<=0||phi.width()>turn/2)throw MissingSupport("unresolved cylindrical chord arc span");
        const auto first=use.forward==outer?0:1;
        knots.emplace_back(phi.low,edge.endpoints[first]);
        knots.emplace_back(phi.high,edge.endpoints[1-first]);
        arcs.push_back({arc,phi,outer,&edge});
    }
    std::sort(knots.begin(),knots.end());
    for(std::size_t i=1;i<knots.size();++i){
        const Interval phi{knots[i-1].first,knots[i].first};
        if(phi.width()==0)continue;
        std::optional<Arc> outer,inner;
        const Edge *outer_edge=nullptr,*inner_edge=nullptr;
        for(const auto& boundary:arcs){
            if(boundary.phi.low>phi.low||boundary.phi.high<phi.high)continue;
            auto& slot=boundary.outer?outer:inner;
            if(slot)throw MissingSupport("multiple cylindrical chord intervals at one angle");
            slot=boundary.arc;
            (boundary.outer?outer_edge:inner_edge)=boundary.edge;
        }
        if(!outer)throw MissingSupport("incomplete cylindrical chord boundary");
        // For a tangent the physical thickness can be quadratic in the
        // angular span. Use a wider local frame before cancellation.
        const Real mid=phi.at(.5L),r=outer->radius(mid);
        if(!diagonal&&!law.profile&&(phi.width()<narrow||(inner&&r-inner->radius(mid)<narrow*r))){
            chord::region(w,out,p,law,outer_edge,inner_edge,knots[i-1].second,knots[i].second,cap);
            continue;
        }
        out.charts.push_back({[=](Real u,Real v){
            const auto a=phi.at(v);
            const Interval r{inner?inner->radius(a):0,outer->radius(a)};
            if(!(r.width()>0))throw MissingSupport("unresolved cylindrical chord thickness");
            const auto radius=r.at(u),x=radius*std::cos(a),y=radius*std::sin(a);
            const auto area=radius*r.width()*phi.width();
            if(level)return Metric{{x,y,*level},{0,0,area}};
            return lifted(h,x,y,h.sign*area);
        }});
        out.charts.back().quadratic_height=!level&&!law.profile;
    }
}

void chord_patch(MomentWork& w,Surface& out,const CylindricalGrid& grid,const CylindricalHeightSupport& support,
                 const CylindricalHeightFace& face,Height h){
    const auto& proof=*support.proof.chord;
    const bool graph=face.trim==Trim::Surface;
    if(graph&&support.proof.law.axial==0){
        const auto& edge=proof.edges.at(*face.chord_edge);
        const auto a=position(proof,edge.endpoints[0]),b=position(proof,edge.endpoints[1]);
        const auto z=interval(grid.axial_edges,grid.cells.at(face.carrier).offset[2]);
        const Real dx=b.x-a.x,dy=b.y-a.y,length=std::hypot(dx,dy);
        const Real nx=value(support.proof.law.x),ny=value(support.proof.law.y);
        const Real scale=length*z.width()/std::hypot(nx,ny);
        if(!(scale>0&&std::isfinite(scale)))throw MissingSupport("unresolved vertical plane segment");
        out.charts.push_back({[=](Real u,Real v){
            return Metric{{u*dx,u*dy,v*z.width()},{nx*scale,ny*scale,0}};
        },true,1,{a.x,a.y,z.low}});
        return;
    }
    const auto* carrier=graph?nullptr:&grid.faces.at(face.carrier);
    if(graph||carrier->key.axis==static_cast<int>(Axis::Axial)){
        const auto t=graph?grid.cells.at(face.carrier).offset[1]:carrier->tangential_cells[1];
        const auto* z=graph?nullptr:&grid.axial_edges.at(carrier->knot);
        if(face.chord_component){
            for(const auto region:support.chord_components.at(*face.chord_component).regions)
                chord_region(w,out,proof,proof.rings.at(carrier->tangential_cells[0]).at(t).at(region).boundary,h,z,support.proof.law);
        }else if(face.chord_region){
            const auto radial=graph?grid.cells.at(face.carrier).offset[0]:carrier->tangential_cells[0];
            chord_region(w,out,proof,proof.rings.at(radial).at(t).at(*face.chord_region).boundary,h,z,support.proof.law);
        }else{
            // A graph uses the band of its slab. A cap below the graph
            // projects to the upper band, and conversely.
            const auto side=graph?grid.cells.at(face.carrier).offset[2]:std::size_t(face.trim==Trim::Below);
            chord_region(w,out,proof,proof.sectors.at(t).at(side),h,z,support.proof.law);
        }
    }else{
        const auto slab=carrier->tangential_cells[1];
        const auto add=[&](const Edge& edge){
            const auto band=proof.caps.empty()?std::size_t(edge.above):edge.band;
            const auto a=position(proof,edge.endpoints[0]),b=position(proof,edge.endpoints[1]);
            const auto span=edge.kind==Kind::Circle?Arc{a,b,true}.angles():Interval{a.radius(),b.radius()};
            const bool partial=support.proof.law.axial!=0&&!edge.cap&&band==proof.slab_band(slab);
            const auto scale=edge.kind==Kind::Circle?Real(1):span.high;
            const bool conic=h.difference!=0&&!proof.parabolic_coordinate;
            if(!conic&&!support.proof.law.profile&&(span.width()<narrow*scale||(partial&&steep(h)))){
                chord::lateral(w,out,proof,support.proof.law,edge,grid.axial_edges[slab],
                               grid.axial_edges[slab+1],partial,face.trim==Trim::Below);
            }else height_strip(out,grid,*carrier,h,face.trim,span,partial);
        };
        if(face.chord_edge)add(proof.edges.at(*face.chord_edge));
        else if(!face.chord_edges.empty()){
            for(const auto i:face.chord_edges)add(proof.edges.at(i));
        }else{
            for(const auto& edge:proof.edges)if(cylindrical_chord_lateral_edge(edge,*carrier))add(edge);
        }
    }
    if(out.charts.empty()&&out.rotated.empty())throw MissingSupport("empty projected chord support");
}

Point extremity(const CylindricalSkeleton& owner,const CylindricalCutTopology& cut,
                std::optional<std::size_t> id){
    if(!id)throw MissingSupport("absent endpoint on a bounded section");
    const auto& q=owner.projected_points.at(*id);
    if(q.polar){
        const auto& ray=q.polar->turn;
        const Real r=value(q.polar->radius);
        // G.T's four quarter-disk atlas binds every common ray exactly.
        if(4*ray.numerator()%ray.denominator())throw MissingSupport("non-cardinal section ray");
        const std::array<Point,4> rays{{{r,0},{0,r},{-r,0},{0,-r}}};
        return rays.at(4*ray.numerator()/ray.denominator()%4);
    }
    if(!q.native)throw MissingSupport("missing native section vertex");
    const auto& native=*q.native;
    const auto& atlas=cut.footprints.at(native.sector).partition;
    const auto& point=atlas.supports().at(native.stratum).point;
    if(!point||atlas.strata().at(native.stratum).signs.at(0).sign!=Sign::Zero)
        throw MissingSupport("section vertex lacks a certified circle or common ray");
    const Real x=abscissa(point->x),radius=value(cut.grid.radial_edges.back());
    const Real yy=(radius-x)*(radius+x);
    if(!(yy>0))throw MissingSupport("unresolved circular endpoint precision");
    return {x,native.sector<2?std::sqrt(yy):-std::sqrt(yy)};
}

// The skeleton owns the oriented outer/inner walks. A horizontal cap is
// the signed fan to the axis: a circle contributes a sector, a chord a
// triangle, and a radial line zero. Side faces use their own finite curve.
Surface extruded(const CylindricalSkeleton& owner,const CylindricalCutTopology& cut,std::size_t row){
    using Kind=CylindricalCutFaceKind;
    using Curve=CylindricalProjectedCurveKind;
    const auto& f=cut.faces.at(row);
    const auto& grid=cut.grid;
    Surface out;
    if(f.kind==Kind::Angular){
        if(!f.radius)throw MissingSupport("angular cut lacks its radial limits");
        const auto z=interval(grid.axial_edges,f.level);
        meridian(out,angle(grid,f.sector),{value((*f.radius)[0]),value((*f.radius)[1])},
                 {z.low,z.low},{z.high,z.high},1);
        return out;
    }
    const bool cap=f.kind==Kind::Axial;
    const Real bottom=value(grid.axial_edges.at(f.level));
    const Real top=cap?bottom:value(grid.axial_edges.at(f.level+1));
    for(auto edge:owner.faces.at(row).edges){
        const auto& use=owner.edge_uses.at(edge);
        const auto& lift=owner.curves.at(use.curve);
        if(lift.kind!=CylindricalFeatureKind::Horizontal||lift.level!=f.level)continue;
        const auto& curve=owner.projected_curves.at(lift.projected);
        if(curve.kind==Curve::Ray)continue;
        const auto a=extremity(owner,cut,curve.endpoints[0]),b=extremity(owner,cut,curve.endpoints[1]);
        if(curve.kind==Curve::Circle){
            const auto phi=Arc{a,b,true}.angles();
            if(!(phi.width()>0&&phi.width()<=turn/2)||use.direction!=1)
                throw MissingSupport("invalid oriented section circle");
            const Real r=value(grid.radial_edges.back());
            out.rotated.push_back({cap?0:r,bottom,r,top,phi.low,phi.high,cap?1:-1});
        }else if(cap){
            const auto det=a.x*b.y-a.y*b.x;
            if(det)polygon(out,{{0,0,bottom},{a.x,a.y,bottom},{b.x,b.y,bottom}},
                           {0,0,1},det>0?use.direction:-use.direction);
        }else{
            const Real dx=b.x-a.x,dy=b.y-a.y;
            out.charts.push_back({[=](Real s,Real t){
                return Metric{{s*dx,s*dy,t*(top-bottom)},{dy*(top-bottom),-dx*(top-bottom),0}};
            },true,1,{a.x,a.y,bottom}});
        }
    }
    return out;
}

// The chart endpoints, CCW finite span and sign come from the retained
// RZ arrangement. Quadrature evaluates the published rotation only.
struct CircleWalk {
    struct Vertex {Real r,z;};
    MomentWork& work;
    const CylindricalMeridian& m;
    Real rc,zc,radius;
    CircleWalk(MomentWork& w,const CylindricalMeridian& m):work(w),m(m),rc(value(m.radius_center)),zc(value(m.height_center)),
        radius(std::sqrt(value(m.square))){}
    static Real coordinate_base(const Rational& x){
        const double origin=double(value(x));
        if(!std::isfinite(origin))throw MissingSupport("nodal RZ origin outside binary64");
        return origin;
    }
    void segment(Surface& out,const MeridianCurve& edge,Interval phi,int sign)const{
        const auto& a=m.knots.at(edge.endpoints->front());
        const auto& b=m.knots.at(edge.endpoints->back());
        const auto origin=coordinate_base(a.z.base);
        const Rational z{double(origin)};
        const auto radial=coordinate_base(a.r.base);
        const Rational base{double(radial)};
        const auto r0=value(a.r.base-base),r1=value(b.r.base-base);
        const auto z0=value(a.z.base-z),z1=value(b.z.base-z);
        const auto dr=value(b.r.base-a.r.base),dz=value(b.z.base-a.z.base);
        const auto length=std::hypot(dr,dz);
        if(!(length>0)||std::hypot((r1-r0)-dr,(z1-z0)-dz)>work.request.tolerance*length)
            reject("MOMENT_RANGE","unresolved nodal segment in revolved chart",work.location);
        // XYZ recovery also combines fluxes of opposing cylindrical
        // walls at absolute radii. Do not publish an unresolved shell.
        if(work.request.xyz&&std::abs((value(b.r.base)-value(a.r.base))-dr)>work.request.tolerance*length)
            reject("MOMENT_RANGE","thin shell needs a resolved Cartesian radial span",work.location);
        out.rotated.push_back({r0,z0,r1,z1,phi.low,phi.high,sign,0,origin,radial});
    }
    // Translate both coordinates in exact RZ. The ray projection uses
    // the radial origin directly, so keep its low part in the mapped
    // displacement shared by XYZ and RZ, even below the absolute ulp.
    void polygon(Surface& out,const MeridianRegion& region,Real c,Real s)const{
        const auto& first=m.curves.at(region.boundary.front().curve);
        const auto& ref=m.knots.at(first.endpoints->front());
        const Real r=coordinate_base(ref.r.base),z=coordinate_base(ref.z.base);
        const Real offset=value(ref.r.base-Rational(double(r)));
        const Vec origin{r*c,r*s,z};
        const Vec residual{0,0,value(ref.z.base-Rational(double(z)))};
        for(const auto& use:region.boundary){
            const auto& edge=m.curves.at(use.curve);
            const auto& a=m.knots.at(edge.endpoints->front());
            const auto& b=m.knots.at(edge.endpoints->back());
            const Rational x=a.r.base-ref.r.base,y=a.z.base-ref.z.base;
            const Rational u=b.r.base-ref.r.base,v=b.z.base-ref.z.base;
            const Rational det=x*v-y*u;
            if(det==0)continue;
            const auto dr=value(x),dz=value(y),dx=value(u),dy=value(v),jac=std::abs(value(det));
            out.charts.push_back({[=](Real t,Real w){
                const auto radial=offset+w*(dr+t*(dx-dr)),height=w*(dz+t*(dy-dz)),area=jac*w;
                return Metric{{radial*c,radial*s,height},{-s*area,c*area,0}};
            },true,det>0?use.direction:-use.direction,origin,false,Chart::Rule::General,residual,
              Chart::Ray{r,c,s}});
        }
    }
    Vertex point(std::size_t id)const{
        const auto& knot=m.knots.at(id);
        const auto coordinate=[](const MeridianLevel& q){
            if(q.event)return (value(q.event->low)+value(q.event->high))/2;
            return value(q.base)+q.branch*std::sqrt(value(q.radicand));
        };
        return {coordinate(knot.r),coordinate(knot.z)};
    }
    Interval parameter(const MeridianCurve& curve)const{
        if(!curve.endpoints)return {0,turn};
        const auto at=[&](std::size_t end){
            const auto q=point((*curve.endpoints)[end]);
            return std::atan2(q.z-zc,q.r-rc);
        };
        const auto a=at(0),b=at(1);
        if(a==b&&curve.endpoints->front()!=curve.endpoints->back())
            throw MissingSupport("circular meridian endpoints cannot be resolved at chart precision");
        return {a,b>a?b:b+turn};
    }
    // A long uncut radial span can contain many extrema between two
    // consecutive true wall events. Keep the phase range of a single
    // quadrature chart below one half-turn to avoid frequency aliasing.
    template<class Emit>void oscillatory(Surface& out,Interval r,Real frequency,Emit emit)const{
        const auto turns=std::ceil(frequency*r.width());
        if(!(turns>=1))throw MissingSupport("unresolved radial profile chart span");
        // Even the cheapest linear-fibre rule visits at least 6+12 nodes.
        // Bound allocation before constructing closures for the entire span.
        const auto limit=(work.request.maximum_points-work.report.mapping_points)/
                         (Chart::coarse_order+Chart::fine_order);
        if(turns>limit||out.charts.size()>limit-std::size_t(turns))
            reject("MOMENT_BUDGET","insufficient mapping points for radial profile",work.location);
        const auto n=out.charts.size()+std::size_t(turns);
        constexpr auto per_chart=sizeof(Chart)+sizeof(Emit)+8*sizeof(Real);
        if(n>(work.request.maximum_bytes-work.report.storage_bytes)/per_chart)
            reject("MOMENT_BUDGET","insufficient workspace for radial profile",work.location);
        work.chart_workspace=n*per_chart;
        work.workspace(0);
        out.charts.reserve(n);
        for(std::size_t i=0;i<std::size_t(turns);++i)emit(r.at(i/turns),r.width()/turns);
    }
    void sweep(Surface& out,const MeridianCurve& edge,Interval phi)const{
        if(edge.kind==MeridianKind::Wave){
            // Integrate a complete turn by octants. The high harmonics
            // in translated XYZ fluxes otherwise dominate the defect
            // estimate in thin chambers adjoining a stationary cap.
            if(phi.width()>turn/2){
                for(unsigned i=0;i<8;++i)sweep(out,edge,{phi.at(i/8.L),phi.at((i+1)/8.L)});
                return;
            }
            const auto& profile=*m.profile;
            const auto a=point(edge.endpoints->front()),b=point(edge.endpoints->back());
            const Real z0=value(profile.datum),A=value(profile.amplitude),k=turn*value(profile.frequency)/2;
            oscillatory(out,{a.r,b.r},value(profile.frequency),[&](Real low,Real span){
                const Real factor=span*phi.width()*m.orientation;
                out.charts.push_back({[=](Real u,Real v){
                    const auto r=low+span*u,phase=k*r,height=z0+A*std::cos(phase);
                    const auto area=r*factor,radial=A*k*std::sin(phase)*area;
                    const auto c=std::cos(phi.at(v)),s=std::sin(phi.at(v));
                    return Metric{{r*c,r*s,height},{radial*c,radial*s,area}};
                }});
            });
            return;
        }
        if(edge.kind!=MeridianKind::Arc){
            // A directed nodal segment follows the CCW negative-region boundary.
            const int sign=edge.kind==MeridianKind::Horizontal?1:-1;
            if(m.nodal){segment(out,edge,phi,sign);return;}
            const auto a=point((*edge.endpoints)[0]),b=point((*edge.endpoints)[1]);
            out.rotated.push_back({a.r,a.z,b.r,b.z,phi.low,phi.high,sign});
            return;
        }
        const auto range=parameter(edge);
        const Real x0=rc,z0=zc,R=radius,scale=R*range.width()*phi.width()*m.orientation;
        out.charts.push_back({[=](Real u,Real v){
            const auto t=range.at(u),a=phi.at(v);
            const Real x=std::cos(t),y=std::sin(t),c=std::cos(a),s=std::sin(a);
            const Real r=x0+R*x,area=r*scale;
            if(!(r>0))throw MissingSupport("invalid positive circle sweep radius");
            return Metric{{r*c,r*s,z0+R*y},{area*x*c,area*x*s,area*y}};
        }});
    }
    void opening(Surface& out,const MeridianRegion& region,Real phi)const{
        const Real c=std::cos(phi),s=std::sin(phi);
        if(m.nodal){polygon(out,region,c,s);return;}
        if(m.profile){
            const auto& profile=*m.profile;
            const bool below=region.inside;
            const Real datum=value(profile.datum),A=value(profile.amplitude),k=turn*value(profile.frequency)/2;
            for(const auto& piece:region.slices){
                const Interval r{value(piece.low.base),value(piece.high.base)};
                const Real bottom=value(piece.bottom),top=value(piece.top);
                const bool partial=piece.follows_profile;
                if(!partial){meridian(out,phi,r,{bottom,bottom},{top,top},1);continue;}
                oscillatory(out,r,value(profile.frequency),[&](Real low,Real span){
                    out.charts.push_back({[=](Real u,Real v){
                        const Real x=low+span*u,level=datum+A*std::cos(k*x);
                        const Real lo=below?bottom:level,hi=below?level:top;
                        if(!(hi>lo))throw MissingSupport("unresolved meridional opening thickness");
                        const Real measure=span*(hi-lo);
                        return Metric{{x*c,x*s,lo+v*(hi-lo)},{-s*measure,c*measure,0}};
                    },false,1,{},false,Chart::Rule::LinearFiber});
                });
            }
            return;
        }
        // A directed planar ring is its signed linear polygon plus the
        // oriented circular segments. A continuous interior disk loop
        // supplies an actual hole to the surrounding component.
        std::optional<Vertex> origin;
        for(const auto& use:region.boundary){
            const auto& edge=m.curves.at(use.curve);
            if(edge.endpoints){
                const auto a=point((*edge.endpoints)[0]),b=point((*edge.endpoints)[1]);
                if(!origin)origin=a;
                const Real x=origin->r,z=origin->z;
                const auto dr=a.r-x,dz=a.z-z,dx=b.r-x,dy=b.z-z;
                const Real det=dr*dy-dz*dx;
                if(det!=0)out.charts.push_back({[=](Real u,Real v){
                    const auto r=x+v*(dr+u*(dx-dr)),height=z+v*(dz+u*(dy-dz));
                    const auto area=std::abs(det)*v;
                    return Metric{{r*c,r*s,height},{-s*area,c*area,0}};
                },true,det>0?use.direction:-use.direction});
            }
            if(edge.kind!=MeridianKind::Arc)continue;
            const auto range=parameter(edge);
            const Real R=radius,r0=rc+R*std::cos(range.low),z0=zc+R*std::sin(range.low);
            out.charts.push_back({[=](Real u,Real v){
                const Real half=range.width()*u/2,middle=range.low+half,t=std::sin(half);
                const Real r=r0-2*R*t*v*std::sin(middle),z=z0+2*R*t*v*std::cos(middle);
                const Real area=2*R*R*v*t*t*range.width();
                return Metric{{r*c,r*s,z},{-s*area,c*area,0}};
            },false,use.direction,{},false,Chart::Rule::AffineFiber});
        }
    }
};

void height_patch(MomentWork& w,Surface& out,const CylindricalGrid& grid,const CylindricalHeightSupport& support,
                  std::size_t row){
    const auto& face=support.faces.at(row);
    const auto& proof=support.proof;
    if(support.polar){
        polar_surface(out,*support.polar,row);
        return;
    }
    if(support.meridian){
        const auto& m=*support.meridian;
        const auto& piece=m.faces.at(row);
        CircleWalk profile(w,m);
        if(piece.curve)profile.sweep(out,m.curves.at(*piece.curve),sector(grid,piece.sector));
        else profile.opening(out,m.regions.at(piece.region),angle(grid,piece.sector));
        return;
    }
    if(face.trim==Trim::Whole&&!face.chord_component){grid_patch(out,grid,face.carrier);return;}
    const Height h(proof.law);
    out.rz=!proof.law.profile&&proof.law.x==0&&proof.law.y==0&&proof.law.anisotropy==0&&proof.law.xy==0;
    if(proof.chord){chord_patch(w,out,grid,support,face,h);return;}
    if(face.trim==Trim::Surface){
        const auto& cell=grid.cells.at(face.carrier).offset;
        auto r=interval(grid.radial_edges,cell[0]),phi=sector(grid,cell[1]);
        if(face.span)(proof.radial?r:phi)=projection(proof,*face.span);
        height_graph(out,h,r,phi);
        return;
    }
    const auto& carrier=grid.faces.at(face.carrier);
    if(carrier.key.axis==static_cast<int>(Axis::Axial)){
        auto r=interval(grid.radial_edges,carrier.tangential_cells[0]);
        auto phi=sector(grid,carrier.tangential_cells[1]);
        if(!face.span)throw MissingSupport("missing finite cylindrical height cap span");
        (proof.radial?r:phi)=projection(proof,*face.span);
        const auto z=value(grid.axial_edges.at(carrier.knot));
        out.rotated.push_back({r.low,z,r.high,z,phi.low,phi.high,1});
    }else height_side(out,grid,proof,face,carrier,h);
}
// Rotated grid patches translate axial endpoints exactly. General curved
// charts still need absolute physical coordinates. Guard their resolution
// once per immutable donor grid before any cancellation in a local map.
void precision(MomentWork& w,const CylindricalGrid& grid,bool absolute_z){
    if(w.checked_cylindrical_grid==&grid)return;
    const auto check=[&](const std::vector<Rational>& axis){
        Real a=value(axis.front());
        for(std::size_t i=1;i<axis.size();++i){
            const auto b=value(axis[i]);
            const auto scale=std::max(std::abs(a),std::abs(b));
            if(!(b>a)||16*std::numeric_limits<Real>::epsilon()*scale>w.request.tolerance*(b-a))
                reject("MOMENT_RANGE","absolute cylindrical coordinates lack local resolution",w.location);
            a=b;
        }
    };
    check(grid.radial_edges);
    if(absolute_z)check(grid.axial_edges);
    w.checked_cylindrical_grid=&grid;
}
} // namespace

std::optional<Surface> cylindrical_surface(MomentWork& w,const GeometricFaceRef& geometry){
    const auto* ref=cylindrical_face(geometry);
    if(!ref)return std::nullopt;
    const auto& skeleton=*ref->owner;
    const auto* pure=std::get_if<std::shared_ptr<const CylindricalPureTopology>>(&skeleton.geometry);
    if(!pure){
        const auto& cut=*std::get<std::shared_ptr<const CylindricalCutTopology>>(skeleton.geometry);
        precision(w,cut.grid,true);
        return extruded(skeleton,cut,ref->face);
    }
    const auto& topology=**pure;
    const auto& grid=topology.grid;
    const bool translated=topology.height&&topology.height->meridian&&topology.height->meridian->nodal;
    precision(w,grid,topology.height&&!translated);
    const auto row=ref->face;
    Surface out;
    out.rz=true;
    if(!skeleton.ordinary_face_rows.empty()){
        grid_patch(out,grid,skeleton.ordinary_face_rows.at(row));
    }else if(topology.channel){
        // orientation maps the increasing grid axis to the published face.
        // source_to_face acts on the original source only.
        for(const auto& piece:topology.channel->faces.at(row).pieces)
            grid_patch(out,grid,piece.grid_face,piece.orientation);
    }else if(topology.height){
        height_patch(w,out,grid,*topology.height,row);
    }else{
        const auto native=topology.faces.at(row).grid_face;
        int orientation=1;
        if(topology.angular)orientation=topology.angular->faces.at(native).orientation;
        if(topology.aligned&&topology.aligned->interfaces.at(native)&&topology.aligned->law.slope<0)
            orientation=-1;
        grid_patch(out,grid,native,orientation);
    }
    return out;
}
} // namespace algoplasma::geometry::implicit::detail::integration

// 2026-12-27 14:05 +0800 | Kunpeng Zhong | create (Codex-assisted)
