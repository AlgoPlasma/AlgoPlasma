// SPDX-License-Identifier: GPL-3.0-only
#include "cylindrical_height_proof.hpp"
#include "cylindrical_height_diagonal.hpp"
#include "cylindrical_height_profile_detail.hpp"
#include "cylindrical_section_proof.hpp"
#include "cylindrical_height_meridian.hpp"
#include "cylindrical_height_sector_order.hpp"
#include "cylindrical_height_sector_detail.hpp"
#include "cylindrical_numeric_detail.hpp"
#include "implicit_logic_detail.hpp"
#include "planar_affine_detail.hpp"
#include <algorithm>
#include <map>
#include <set>

namespace algoplasma::geometry::implicit::detail {
namespace {
using Range=CylindricalHeightInterval;
using XY=std::array<Range,2>;
constexpr const char* location="cylindrical height section";

[[noreturn]] void relay(const Diagnostic& d){fail(d.code,d.message,d.location);}
template<class T>T take(Result<T> result){
    if(!result)relay(result.diagnostics.front());
    return std::move(*result.value);
}
Range point_range(const Rational& x){
    const auto exact=cylindrical_rational_value(x);
    return {exact,exact};
}
using height_arithmetic::Exact;
using height_arithmetic::quadratic_sign;

Range transverse(const CylindricalHeightLaw& law,const XY& xy,const Rational& r2,const Exact& exact){
    if(law.profile)return height_profile::term(law,xy,exact);
    auto out=point_range(exact.add(law.constant,exact.mul(law.radial_squared,r2)));
    out=exact.sum(out,exact.scale(law.x,xy[0]));
    out=exact.sum(out,exact.scale(law.y,xy[1]));
    if(law.anisotropy!=0){
        const auto xx=exact.multiply(xy[0],xy[0]),yy=exact.multiply(xy[1],xy[1]);
        out=exact.sum(out,exact.scale(law.anisotropy,exact.sum(xx,{-yy[1],-yy[0]})));
    }
    if(law.xy!=0)out=exact.sum(out,exact.scale(law.xy,exact.multiply(xy[0],xy[1])));
    return out;
}
std::array<Range,3> gradient(const CylindricalHeightLaw& law,const XY& xy,const Exact& exact){
    if(law.profile)return height_profile::gradient(law,xy,exact);
    const auto xfactor=exact.mul(2,exact.add(law.radial_squared,law.anisotropy));
    const auto yfactor=exact.mul(2,exact.add(law.radial_squared,-law.anisotropy));
    return {exact.sum(point_range(law.x),exact.sum(exact.scale(xfactor,xy[0]),exact.scale(law.xy,xy[1]))),
        exact.sum(point_range(law.y),exact.sum(exact.scale(yfactor,xy[1]),exact.scale(law.xy,xy[0]))),
        point_range(law.axial)};
}
Sign resolved_sign(const Range& value){
    if(value[0]>0)return Sign::Positive;
    if(value[1]<0)return Sign::Negative;
    if(value[0]==0&&value[1]==0)return Sign::Zero;
    return Sign::Unresolved;
}
Range global_height(const CylindricalHeightLaw& law,const CylindricalGrid& grid,const Exact& exact,bool linear_bound=true){
    const auto& r=grid.radial_edges;
    if(law.radial!=0){
        const auto line=exact.sum(point_range(law.constant),exact.scale(law.radial,{r.front(),r.back()}));
        return exact.scale(exact.div(-1,law.axial),line);
    }
    const auto r0=exact.mul(r.front(),r.front()),r1=exact.mul(r.back(),r.back());
    // The annular radial term has exact extrema. Triangle inequalities supply
    // independent safe bounds for the non-radial terms on the complete turn.
    const auto quadratic=exact.mul(exact.add(abs(law.anisotropy),exact.div(abs(law.xy),2)),r1);
    const auto error=linear_bound?exact.add(quadratic,exact.mul(exact.add(abs(law.x),abs(law.y)),r.back())):quadratic;
    const auto base=exact.sum(point_range(law.constant),exact.scale(law.radial_squared,{r0,r1}));
    return exact.scale(exact.div(-1,law.axial),exact.sum(base,{-error,error}));
}
struct HeightSlab {std::size_t index;Range height;};
Rational linear_amplitude_squared(const CylindricalHeightLaw& law,const CylindricalGrid& grid,const Exact& exact){
    const auto scale=exact.div(grid.radial_edges.back(),abs(law.axial));
    const auto x=exact.mul(scale,law.x),y=exact.mul(scale,law.y);
    return exact.add(exact.mul(x,x),exact.mul(y,y));
}
std::optional<Range> strict_linear_bracket(const Range& base,const Rational& amplitude_squared,
    const Rational& lower,const Rational& upper,const Exact& exact){
    const auto gap=std::min(exact.add(base[0],-lower),exact.add(upper,-base[1]));
    charge_comparison();
    if(gap<=0)return std::nullopt;
    charge_comparison();
    if(exact.mul(gap,gap)<=amplitude_squared)return std::nullopt;
    // (gap + amplitude²/gap)/2 is a rational upper enclosure of the
    // Euclidean amplitude and lies strictly below the proven gap.
    const auto bound=exact.div(exact.add(gap,exact.div(amplitude_squared,gap)),2);
    return Range{exact.add(base[0],-bound),exact.add(base[1],bound)};
}
std::optional<HeightSlab> strict_slab(const CylindricalHeightLaw& law,const CylindricalGrid& grid,const Exact& exact,
                                     bool& interior){
    const auto height=global_height(law,grid,exact);
    const auto& z=grid.axial_edges;
    for(std::size_t slab=0;slab+1<z.size();++slab){
        charge_node();charge_comparison();charge_comparison();
        const bool above=z[slab]<height[0],below=height[1]<z[slab+1];
        if(!slab)interior=above;
        if(slab+2==z.size())interior=interior&&below;
        if(above&&below)return HeightSlab{slab,height};
    }
    if(law.x==0||law.y==0)return std::nullopt;
    const auto base=global_height(law,grid,exact,false);
    const auto amplitude_squared=linear_amplitude_squared(law,grid,exact);
    for(std::size_t slab=0;slab+1<z.size();++slab){
        charge_node();
        if(auto fit=strict_linear_bracket(base,amplitude_squared,z[slab],z[slab+1],exact))
            return HeightSlab{slab,std::move(*fit)};
    }
    return std::nullopt;
}
CylindricalHeightRadialPartition radial_partition(const CylindricalHeightLaw& law,const CylindricalGrid& grid,
    const Exact& exact,const Range& range){
    const auto less=[](const Rational& a,const Rational& b){charge_comparison();return a<b;};
    std::set<Rational,decltype(less)> squares(less);
    for(const auto& radius:grid.radial_edges){
        charge_node();charge_record();
        squares.insert(exact.mul(radius,radius));
    }
    const auto& z=grid.axial_edges;
    for(std::size_t k=0;k<z.size();++k){
        charge_node();charge_comparison();
        if(z[k]<range[0]||z[k]>range[1])continue;
        // Monotonicity makes each active cap a single physical circle.
        // Store squared radii in both cases to share the projected carriers.
        const auto offset=exact.add(exact.mul(law.axial,z[k]),law.constant);
        const auto root=exact.div(-offset,law.radial!=0?law.radial:law.radial_squared);
        const auto square=law.radial!=0?exact.mul(root,root):root;
        charge_record();
        squares.insert(square);
    }
    CylindricalHeightRadialPartition out;
    charge_record(z.size());out.cap_radii.resize(z.size());
    const auto scale=exact.div(-1,law.axial);
    for(const auto& square:squares){
        charge_node();charge_record(3);
        // A conical knot came either from the host radius or from the
        // rational inverse of its meridian. It has an exact positive root.
        auto radial=exact.mul(law.radial_squared,square);
        if(law.radial!=0){
            const auto radius=cylindrical_exact_sqrt(square);
            if(!radius)fail("CYLINDRICAL_HEIGHT_VERTEX","missing rational cone intercept",location);
            radial=exact.mul(law.radial,*radius);
        }
        const auto height=exact.mul(scale,exact.add(law.constant,radial));
        const auto level=std::lower_bound(z.begin(),z.end(),height,[](const auto& a,const auto& b){charge_comparison();return a<b;});
        std::optional<std::size_t> knot;
        if(level!=z.end()&&*level==height){
            knot=static_cast<std::size_t>(level-z.begin());
            out.cap_radii[*knot]=out.knots.size();
        }
        out.knots.push_back({square,height,knot});
    }
    for(const auto& radius:grid.radial_edges){
        charge_node();charge_record();
        const auto square=exact.mul(radius,radius);
        const auto i=std::lower_bound(out.knots.begin(),out.knots.end(),square,[](const auto& a,const auto& b){
            charge_comparison();return a.radius_squared<b;
        });
        out.host_radial_knots.push_back(static_cast<std::size_t>(i-out.knots.begin()));
    }
    return out;
}
using AngularVector=std::array<Rational,2>;
struct AngularCrossing {
    AngularVector ray;
    std::size_t sector;
    bool native,above_after;
};
AngularCrossing angular_crossing(const CylindricalGrid& grid,AngularVector ray,bool above_after,
    const std::string& scope,AnalysisWork& work){
    auto address=cylindrical_locate_point_with_work(grid,{Coordinates::XYZ,{ray[0],ray[1],0}},work);
    if(!address){
        if(work.failure||address.diagnostics.front().code!="CYLINDRICAL_ANGLE_UNRESOLVED")relay(address.diagnostics.front());
        fail("CYLINDRICAL_HEIGHT_ANGULAR_RAY","cannot isolate an original cap diameter ray in the actual angular grid",scope);
    }
    return {std::move(ray),address.value->angular,address.value->angular_knot,above_after};
}
void angular_sectors(CylindricalHeightAngularPartition& out,const CylindricalGrid& grid,
    const CylindricalHeightLaw& law,const std::string& scope,AnalysisWork& work){
    // At (C,-B), the derivative of B*cos(phi)+C*sin(phi) is positive;
    // the physical root height has the opposite sign after division by A.
    std::array<AngularCrossing,2> crossings{
        angular_crossing(grid,{law.y,-law.x},law.axial<0,scope,work),
        angular_crossing(grid,{-law.y,law.x},law.axial>0,scope,work)};
    charge_comparison();
    if(crossings[0].sector==crossings[1].sector)
        fail("CYLINDRICAL_HEIGHT_ANGULAR_RAY","both opposite cap rays cannot occupy the same actual sector",scope);
    bool above=crossings[crossings[0].sector>crossings[1].sector?0:1].above_after;
    for(std::size_t j=0;j<grid.shape[1];++j){
        charge_node();charge_record(7);charge_comparison();charge_comparison();
        const auto found=std::find_if(crossings.begin(),crossings.end(),[j](const auto& ray){return ray.sector==j;});
        const bool native=found!=crossings.end()&&found->native;
        CylindricalHeightAngularSector sector{out.knots.size(),0,{}};
        if(native)above=found->above_after;
        out.knots.push_back({j,native,std::nullopt});
        if(found!=crossings.end()&&!native){
            sector.bands[above]=sector.first;
            above=found->above_after;
            charge_record(5);
            out.knots.push_back({j,true,std::move(found->ray)});
        }
        sector.bands[above]=out.knots.size()-1;
        sector.last=out.knots.size();
        out.sectors.push_back(std::move(sector));
    }
}
bool linear_height(const CylindricalHeightLaw& law){
    return law.axial!=0&&law.axial_squared==0&&law.radial==0&&(law.x!=0||law.y!=0)&&
        law.radial_squared==0&&law.anisotropy==0&&law.xy==0;
}
struct CenteredParabola {
    std::size_t coordinate;
    Rational center,curvature;
};
std::optional<std::size_t> centered_parabola_coordinate(const CylindricalHeightLaw& law){
    if(law.axial==0||law.x!=0||law.y!=0||law.xy!=0||law.radial_squared==0)return {};
    if(law.radial_squared==law.anisotropy)return 0;
    if(law.radial_squared==-law.anisotropy)return 1;
    return {};
}
std::optional<CenteredParabola> centered_parabola(const CylindricalHeightLaw& law,const Exact& exact){
    const auto coordinate=centered_parabola_coordinate(law);
    if(!coordinate)return {};
    return CenteredParabola{*coordinate,exact.div(-law.constant,law.axial),
        exact.div(exact.mul(-2,law.radial_squared),law.axial)};
}
Range parabolic_height(const CenteredParabola& law,const Rational& outer,const Exact& exact){
    const auto at_outer=exact.add(law.center,exact.mul(law.curvature,exact.mul(outer,outer)));
    // Even in an annulus the perpendicular outer ray realizes coordinate 0.
    const auto center=cylindrical_rational_value(law.center);
    return law.curvature>0?Range{center,at_outer}:Range{at_outer,center};
}

std::optional<std::size_t> unsupported_parabolic_end(const std::vector<Rational>& axial_edges,const Range& height){
    const auto& lower=axial_edges.front();
    const auto& upper=axial_edges.back();
    charge_comparison();charge_comparison();
    if(lower==height[0]||lower>=height[1])return 0;
    charge_comparison();charge_comparison();
    if(upper<=height[0]||upper==height[1])return axial_edges.size()-1;
    return {};
}
struct ChordPlane {Range height;Rational offset,norm;};
std::string chord_scope(const CylindricalGrid& grid,std::size_t cap,const SourceId& source){
    const auto index=cap<grid.axial_edges.size()?std::to_string(grid.request.first_cell[2]+static_cast<std::int64_t>(cap)):
        "requested knot "+std::to_string(cap);
    return grid.request.id+"/"+grid.request.version+"/axial/"+index+"/"+source.value;
}
ChordPlane chord_plane(const CylindricalHeightLaw& law,const CylindricalGrid& grid,std::size_t cap,
    const Exact& exact,const std::string& scope){
    const auto& z=grid.axial_edges;
    const auto center=exact.div(-law.constant,law.axial);
    const auto amplitude=linear_amplitude_squared(law,grid,exact);
    auto height=strict_linear_bracket(point_range(center),amplitude,z.front(),z.back(),exact);
    if(!height)
        fail("CYLINDRICAL_HEIGHT_CHORD_END","the original plane is not strictly separated from the physical axial ends",scope);
    return {std::move(*height),exact.add(exact.mul(law.axial,z[cap]),law.constant),
        exact.add(exact.mul(law.x,law.x),exact.mul(law.y,law.y))};
}
Rational chord_discriminant(const ChordPlane& plane,const Rational& square,const Exact& exact){
    return exact.add(exact.mul(square,plane.norm),-exact.mul(plane.offset,plane.offset));
}
using ChordEdge=CylindricalHeightChordEdgeKind;
using ChordUse=CylindricalHeightChordUse;
using ChordLoop=std::vector<ChordUse>;
class ChordSection {
public:
    ChordSection(CylindricalHeightChordPartition& out,const CylindricalHeightLaw& law,const Rational& radius,
        const Rational& offset,const Rational& norm,const Exact& exact,const std::string& scope):
        out(out),radius(radius),offset(offset),axial_sign(law.axial>0),projection{law.x,law.y,-law.x,-law.y},
        exact(exact),scope(scope){
        const auto shift=exact.div(-offset,norm),inverse=exact.div(1,norm);
        foot={exact.mul(law.x,shift),exact.mul(law.y,shift)};
        direction={exact.mul(-law.y,inverse),exact.mul(law.x,inverse)};
    }
    void run(){
        point({},{},0); // One native axis vertex shared by the four sector closures.
        for(std::size_t j=0;j<projection.size();++j)point(on_ray(j,radius),{},exact.mul(radius,radius));
        for(std::size_t j=0;j<projection.size();++j)ray(j);
        circle_crossing(-1);
        circle_crossing(1);
        for(std::size_t j=0;j<projection.size();++j)sector(j);
    }
private:
    CylindricalHeightChordPartition& out;
    const Rational& radius;
    const Rational& offset;
    bool axial_sign;
    std::array<Rational,4> projection;
    const Exact& exact;
    const std::string& scope;
    AngularVector foot,direction;
    std::array<bool,4> outer_above{};
    std::array<std::vector<std::size_t>,4> radial;
    std::array<std::vector<std::size_t>,4> circle;

    AngularVector on_ray(std::size_t j,const Rational& r)const{
        AngularVector p{};
        p[j%2]=j<2?r:-r;
        return p;
    }
    std::size_t point(AngularVector base,AngularVector radical,Rational radius_squared){
        const auto row=out.points.size();
        charge_record(5);out.points.push_back({std::move(base),std::move(radical),std::move(radius_squared)});
        return row;
    }
    std::size_t edge(ChordEdge kind,std::size_t carrier,std::array<std::size_t,2> ends,bool above=false){
        const auto row=out.edges.size();
        charge_record(5);out.edges.push_back({kind,carrier,ends,above});
        return row;
    }
    bool above(const Rational& value)const{return (value>0)!=axial_sign;}
    void ray(std::size_t j){
        charge_node();
        const auto end=exact.add(offset,exact.mul(radius,projection[j]));
        charge_comparison();
        if(end==0)fail("CYLINDRICAL_HEIGHT_CHORD_CORNER","the offset chord meets an actual outer angular corner",scope);
        const auto axis_above=above(offset);
        outer_above[j]=above(end);
        std::size_t first=0;
        if(axis_above!=outer_above[j]){
            const auto root=exact.div(-offset,projection[j]);
            first=point(on_ray(j,root),{},exact.mul(root,root));
            charge_record();radial[j].push_back(edge(ChordEdge::Ray,j,{0,first},axis_above));
        }
        charge_record();radial[j].push_back(edge(ChordEdge::Ray,j,{first,j+1},outer_above[j]));
    }
    void circle_crossing(int branch){
        charge_node();
        AngularVector v{exact.mul(branch,direction[0]),exact.mul(branch,direction[1])};
        const auto sx=quadratic_sign(foot[0],v[0],out.discriminant,exact);
        const auto sy=quadratic_sign(foot[1],v[1],out.discriminant,exact);
        if(!sx||!sy)fail("CYLINDRICAL_HEIGHT_CHORD_CORNER","the offset chord meets an actual outer angular corner",scope);
        const std::size_t j=sy>0?(sx>0?0:1):(sx>0?3:2);
        const auto row=point(foot,std::move(v),exact.mul(radius,radius));
        charge_record();circle[j].push_back(row);
    }
    std::size_t endpoint(ChordUse use,bool end)const{
        return out.edges[use.edge].endpoints[end==use.forward];
    }
    std::size_t gap(const ChordLoop& loop)const{
        auto result=loop.size();
        for(std::size_t i=0;i<loop.size();++i){
            charge_node();
            if(endpoint(loop[i],true)==endpoint(loop[(i+1)%loop.size()],false))continue;
            if(result!=loop.size())fail("CYLINDRICAL_HEIGHT_CHORD_BOUNDARY","a clipped sector has more than one chord gap",scope);
            result=i;
        }
        return result;
    }
    void sector(std::size_t j){
        charge_node();
        const auto next=(j+1)%projection.size();
        auto& loops=out.sectors[j];
        const auto use=[&](std::size_t e,bool forward){charge_record(2);loops[out.edges[e].above].push_back({e,forward});};
        for(const auto ray:radial[j])use(ray,true);
        auto& events=circle[j];
        if(events.size()==2){
            const auto& a=out.points[events[0]];
            const auto& b=out.points[events[1]];
            // Within a quadrant, the circle's x coordinate is strictly monotone.
            const auto dx=quadratic_sign(exact.add(a.base[0],-b.base[0]),exact.add(a.radical[0],-b.radical[0]),out.discriminant,exact);
            if(!dx)fail("CYLINDRICAL_HEIGHT_CHORD_BOUNDARY","two outer chord points have the same physical direction",scope);
            if((dx>0)!=(j<2))std::swap(events[0],events[1]);
        }
        auto first=j+1;
        auto side=outer_above[j];
        for(const auto event:events){
            use(edge(ChordEdge::Circle,j,{first,event},side),true);
            first=event;side=!side;
        }
        if(side!=outer_above[next])fail("CYLINDRICAL_HEIGHT_CHORD_BOUNDARY","outer arc signs do not close on the adjacent native ray",scope);
        use(edge(ChordEdge::Circle,j,{first,next+1},side),true);
        for(auto ray=radial[next].rbegin();ray!=radial[next].rend();++ray)use(*ray,false);
        const std::array<std::size_t,2> gaps{gap(loops[0]),gap(loops[1])};
        if(loops[0].empty()||loops[1].empty()){
            if(gaps[0]!=loops[0].size()||gaps[1]!=loops[1].size())
                fail("CYLINDRICAL_HEIGHT_CHORD_BOUNDARY","the uncut physical sector does not form a closed loop",scope);
            return;
        }
        if(gaps[0]==loops[0].size()||gaps[1]==loops[1].size())
            fail("CYLINDRICAL_HEIGHT_CHORD_BOUNDARY","two clipped sectors must meet on a finite chord",scope);
        const auto ends=[&](std::size_t s){
            const auto& loop=loops[s];
            return std::array{endpoint(loop[gaps[s]],true),endpoint(loop[(gaps[s]+1)%loop.size()],false)};
        };
        const auto a=ends(0),b=ends(1);
        if(a[0]!=b[1]||a[1]!=b[0])
            fail("CYLINDRICAL_HEIGHT_CHORD_BOUNDARY","the two material openings disagree on the original finite chord",scope);
        const auto chord=edge(ChordEdge::Chord,j,a);
        for(std::size_t s=0;s<loops.size();++s){
            charge_record(2);
            loops[s].insert(loops[s].begin()+static_cast<std::ptrdiff_t>(gaps[s]+1),{chord,s==0});
        }
    }
};

struct ChordParameter {
    Rational value; ///< A rational parameter or the square of a nonzero radical parameter.
    int radical=0; ///< A nonzero value represents the sign of the square root.
};
int compare(const ChordParameter& a,const ChordParameter& b,const Exact& exact){
    if(a.radical==b.radical){
        charge_comparison();
        const auto comparison=a.value<b.value?-1:a.value>b.value?1:0;
        return a.radical<0?-comparison:comparison;
    }
    if(a.radical&&b.radical){charge_comparison();return a.radical;}
    if(a.radical)return quadratic_sign(-b.value,a.radical,a.value,exact);
    return -quadratic_sign(-a.value,b.radical,b.value,exact);
}

struct ChordEvent {
    ChordParameter parameter;
    CylindricalHeightChordContact contact;
    int radial_direction; ///< -1 crosses inwards, +1 crosses outwards, 0 merely touches.
};
void merge_chord_event(ChordEvent& a,ChordEvent b,const std::string& scope){
    if(a.contact.radial_knot==b.contact.radial_knot||a.contact.angular_knot==b.contact.angular_knot||
        a.contact.point.radius_squared!=b.contact.point.radius_squared)
        fail("CYLINDRICAL_HEIGHT_CHORD_BOUNDARY","distinct physical chord supports disagree at a common point",scope);
    if(b.contact.angular_knot){
        // The ray and circle certified the same physical point.
        a.contact.point=std::move(b.contact.point);
        a.contact.angular_knot=std::move(b.contact.angular_knot);
        a.contact.discriminant=0;
    }else{
        a.contact.radial_knot=b.contact.radial_knot;
        a.radial_direction=b.radial_direction;
    }
}
template<class Sector>
CylindricalHeightChordTrace finish_chord_trace(CylindricalHeightChordTrace result,std::vector<ChordEvent> events,
    const CylindricalGrid& grid,const Exact& exact,const std::string& scope,Sector sector_after){
    std::sort(events.begin(),events.end(),[&](const auto& a,const auto& b){
        return compare(a.parameter,b.parameter,exact)<0;
    });
    std::vector<ChordEvent> ordered;
    for(auto& event:events){
        charge_node();
        if(!ordered.empty()&&compare(ordered.back().parameter,event.parameter,exact)==0)
            merge_chord_event(ordered.back(),std::move(event),scope);
        else{charge_record();ordered.push_back(std::move(event));}
    }
    std::optional<std::size_t> radial;
    for(std::size_t i=0;i<ordered.size();++i){
        const auto& event=ordered[i];
        charge_node();
        if(event.radial_direction){
            const auto next=static_cast<std::int64_t>(*event.contact.radial_knot)-(event.radial_direction<0);
            if(next<0||static_cast<std::size_t>(next)>=grid.shape[0])radial.reset();
            else radial=static_cast<std::size_t>(next);
        }
        if(radial&&i+1<ordered.size()){
            charge_record(4);result.segments.push_back({{i,i+1},{*radial,sector_after(event.parameter)}});
        }
    }
    // An outer tangency publishes the contact vertex alone. There is no
    // positive-length segment to split its native projected sector.
    if(radial||(result.segments.empty()&&ordered.size()!=1))
        fail("CYLINDRICAL_HEIGHT_CHORD_BOUNDARY","the finite chord did not close on its physical radial carriers",scope);
    charge_record(ordered.size());
    for(auto& event:ordered)result.contacts.push_back(std::move(event.contact));
    return result;
}

class ChordTraceBuilder {
public:
    ChordTraceBuilder(const AngularVector& normal,ChordPlane plane,const CylindricalGrid& grid,std::size_t cap,
        const Exact& exact,const std::string& scope):plane_(std::move(plane)),grid_(grid),exact_(exact),scope_(scope),
        result_{plane_.height,cap,{},{},{}},projection_{normal[0],normal[1],-normal[0],-normal[1]}{
        const auto shift=exact_.div(-plane_.offset,plane_.norm),inverse=exact_.div(1,plane_.norm);
        foot_={exact_.mul(normal[0],shift),exact_.mul(normal[1],shift)};
        direction_={exact_.mul(-normal[1],inverse),exact_.mul(normal[0],inverse)};
        tangent_={-normal[1],normal[0]};
        for(std::size_t a=0;a<2;++a)if(direction_[a]!=0)zero_[a]=exact_.div(-foot_[a],direction_[a]);
    }
    CylindricalHeightChordTrace build(){
        for(std::size_t knot=0;knot<grid_.radial_edges.size();++knot)circle(knot);
        for(std::size_t knot=0;knot<projection_.size();++knot)ray(knot);
        return finish_chord_trace(std::move(result_),std::move(events_),grid_,exact_,scope_,
            [&](const auto& parameter){return sector_after(parameter);});
    }
private:
    ChordPlane plane_;
    const CylindricalGrid& grid_;
    const Exact& exact_;
    const std::string& scope_;
    CylindricalHeightChordTrace result_;
    std::array<Rational,4> projection_;
    AngularVector foot_,direction_,tangent_;
    std::array<std::optional<Rational>,2> zero_;
    std::vector<ChordEvent> events_;

    void add(ChordParameter parameter,CylindricalHeightChordContact contact,int radial_direction){
        charge_record(10);events_.push_back({std::move(parameter),std::move(contact),radial_direction});
    }
    void circle(std::size_t knot){
        charge_node();
        const auto& radius=grid_.radial_edges[knot];
        const auto square=exact_.mul(radius,radius);
        const auto discriminant=chord_discriminant(plane_,square,exact_);
        charge_record();result_.circle_discriminants.push_back(discriminant);
        charge_comparison();
        if(discriminant<0)return;
        if(discriminant==0){add({0,0},{{foot_,{},square},0,knot,{}},0);return;}
        for(int branch:{-1,1}){
            AngularVector radical{exact_.mul(branch,direction_[0]),exact_.mul(branch,direction_[1])};
            add({discriminant,branch},{{foot_,std::move(radical),square},discriminant,knot,{}},branch);
        }
    }
    void ray(std::size_t knot){
        charge_node();
        if(projection_[knot]==0)return;
        const auto radius=exact_.div(-plane_.offset,projection_[knot]);
        charge_comparison();charge_comparison();
        if(radius<grid_.radial_edges.front()||radius>grid_.radial_edges.back())return;
        AngularVector point{};
        const auto axis=knot%2;
        point[axis]=knot<2?radius:-radius;
        const auto parameter=exact_.mul(tangent_[axis],point[axis]);
        add({parameter,0},{{point,{},exact_.mul(radius,radius)},0,{},knot},0);
    }
    std::size_t sector_after(const ChordParameter& parameter)const{
        const auto sign=[&](std::size_t axis){
            const auto slope=CORE::sign(direction_[axis]);
            if(!zero_[axis])return CORE::sign(foot_[axis]);
            return compare(parameter,{*zero_[axis],0},exact_)>=0?slope:-slope;
        };
        const auto x=sign(0),y=sign(1);
        if(!x||!y)fail("CYLINDRICAL_HEIGHT_CHORD_BOUNDARY","an offset chord interval must have an open physical sector",scope_);
        return y>0?(x>0?0u:1u):(x>0?3u:2u);
    }
};

class NativeChordTrace {
public:
    NativeChordTrace(AngularVector normal,const ChordPlane& plane,const CylindricalGrid& grid,
        std::size_t cap,const Exact& exact,AnalysisWork& work,const std::string& scope,
        int quadratic_branch=0,std::optional<Rational> quadratic_square={})
        :normal_(std::move(normal)),plane_(plane),grid_(grid),exact_(exact),work_(work),scope_(scope),
        quadratic_branch_(quadratic_branch),quadratic_square_(std::move(quadratic_square)),out_{plane.height,cap,{},{},{}}{}

    CylindricalHeightChordTrace build(){
        for(std::size_t r=0;r<grid_.radial_edges.size();++r){
            charge_node();charge_record();
            const auto radius=grid_.radial_edges[r];
            const auto squared=exact_.mul(radius,radius);
            const auto delta=quadratic_square_?exact_.add(squared,-*quadratic_square_):chord_discriminant(plane_,squared,exact_);
            out_.circle_discriminants.push_back(delta);
            charge_comparison();
            if(delta<0)continue;
            if(delta==0)add({r,{},0});
            else {add({r,{},-1});add({r,{},1});}
        }
        const int offset=offset_sign();
        for(std::size_t j=0;j<grid_.shape[1];++j){
            charge_node();
            if(ray_sign(j,normal_[0],normal_[1],0)!=-offset)continue;
            add({{},j,ray_sign(j,-normal_[1],normal_[0],0)});
        }
        std::sort(events_.begin(),events_.end(),[&](const auto& a,const auto& b){return compare(a,b)<0;});
        std::vector<Event> ordered;
        for(const auto& e:events_){
            charge_node();
            if(ordered.empty()||compare(ordered.back(),e)!=0){
                charge_record(3);ordered.push_back(e);
            }else{
                auto& previous=ordered.back();
                if(previous.circle==e.circle||previous.ray==e.ray)
                    fail("CYLINDRICAL_HEIGHT_CHORD_BOUNDARY","one physical ray or circle event was repeated",scope_);
                if(e.circle)previous.circle=e.circle;
                if(e.ray)previous.ray=e.ray;
            }
        }
        const auto start=std::find_if(ordered.begin(),ordered.end(),[](const auto& e){charge_node();return e.ray.has_value();});
        if(start==ordered.end())fail("CYLINDRICAL_HEIGHT_CHORD_BOUNDARY","the infinite secant has no crossing of a true host ray",scope_);
        auto sector=offset<0?previous_sector(*start->ray):*start->ray;
        std::optional<std::size_t> radial,previous;
        for(const auto& event:ordered){
            charge_node();
            if(!event.circle&&!radial) {
                if(event.ray)sector=offset<0?*event.ray:previous_sector(*event.ray);
                continue;
            }
            const auto row=out_.contacts.size();
            if(radial&&previous){charge_record(4);out_.segments.push_back({{*previous,row},{*radial,sector}});}
            charge_record(11);
            out_.contacts.push_back(contact(event,radial,sector));
            if(event.circle&&event.tangent){
                const auto r=*event.circle;
                if(event.tangent<0&&r)radial=r-1;
                else if(event.tangent>0&&r<grid_.shape[0])radial=r;
                else radial.reset();
            }
            if(event.ray)sector=offset<0?*event.ray:previous_sector(*event.ray);
            previous=row;
        }
        if(radial||(out_.segments.empty()&&out_.contacts.size()!=1))
            fail("CYLINDRICAL_HEIGHT_CHORD_BOUNDARY","the physical secant did not close on its radial carriers",scope_);
        return std::move(out_);
    }
private:
    struct Event {
        std::optional<std::size_t> circle,ray;
        int tangent; ///< Sign of (-y,x)·(X,Y) on the physical chord.
    };
    AngularVector normal_;
    const ChordPlane& plane_;
    const CylindricalGrid& grid_;
    const Exact& exact_;
    AnalysisWork& work_;
    const std::string& scope_;
    int quadratic_branch_;
    std::optional<Rational> quadratic_square_;
    CylindricalHeightChordTrace out_;
    std::vector<Event> events_;

    void add(Event event){charge_record(3);events_.push_back(event);}
    std::size_t previous_sector(std::size_t j)const{return j?j-1:grid_.shape[1]-1;}
    std::size_t fixed_coordinate()const{return normal_[0]!=0?0:1;}
    int offset_sign()const{return quadratic_square_?-quadratic_branch_:CORE::sign(plane_.offset);}
    CylindricalTurn turn(std::size_t j)const{return CylindricalTurn(j,grid_.shape[1]);}
    int ray_sign(std::size_t j,const Rational& a,const Rational& b,const Rational& c)const{
        return cylindrical_ray_affine_sign(turn(j),a,b,c,work_,scope_);
    }
    int circle_sign(std::size_t ray,const Rational& radius)const{
        if(!quadratic_square_)return ray_sign(ray,exact_.mul(radius,normal_[0]),exact_.mul(radius,normal_[1]),plane_.offset);
        const auto square=exact_.mul(radius,radius);
        const auto c=exact_.add(square,-exact_.mul(2,*quadratic_square_));
        const auto x=fixed_coordinate()==0?square:-square;
        // The positive ray already owns the chosen signed branch. Comparing
        // its squared coordinate avoids approximating the true secant.
        return quadratic_branch_*cylindrical_ray_affine_sign(cylindrical_double_turn(turn(ray)),x,0,c,work_,scope_);
    }
    int compare(const Event& a,const Event& b)const{
        charge_comparison();
        if(a.tangent!=b.tangent)return a.tangent<b.tangent?-1:1;
        if(!a.tangent)return 0;
        if(a.circle&&b.circle)
            return *a.circle<*b.circle?-a.tangent:*a.circle>*b.circle?a.tangent:0;
        if(a.circle)return -compare(b,a);
        if(b.circle){
            const auto r=grid_.radial_edges[*b.circle];
            // Both events are on the same half of the chord. Its squared
            // distance from the axis increases strictly with |tangent|.
            return circle_sign(*a.ray,r)*offset_sign()*a.tangent;
        }
        if(a.ray==b.ray)return 0;
        const auto n=grid_.shape[1],j=*a.ray,k=*b.ray;
        const auto delta=k>=j?k-j:n-(j-k);
        const int orient=delta<n-delta?1:-1;
        return orient*offset_sign();
    }
    CylindricalHeightChordContact contact(const Event& event,std::optional<std::size_t> radial,std::size_t sector)const{
        if(event.ray){
            const auto phase=turn(*event.ray);
            std::optional<Rational> square;
            CylindricalChordNativeRay ray{phase,event.circle?std::nullopt:radial,{},quadratic_branch_};
            if(event.circle){const auto& r=grid_.radial_edges[*event.circle];square=exact_.mul(r,r);}
            else{
                const auto r=*radial;
                const std::array<Rational,2> bounds{cylindrical_rational_value(grid_.radial_edges[r]),
                    cylindrical_rational_value(grid_.radial_edges[r+1])};
                const Rational width(Integer(1),Integer(1)<<40);
                auto enclosed=quadratic_square_?cylindrical_native_parabolic_position(phase,fixed_coordinate(),quadratic_branch_,
                    *quadratic_square_,bounds,0,width,work_):
                    cylindrical_native_chord_position(phase,normal_[0],normal_[1],plane_.offset,bounds,0,width,work_);
                if(work_.failure)relay(*work_.failure);
                charge_record(4);
                ray.xy=std::array<CylindricalHeightInterval,2>{{{std::move(enclosed.lower[0]),std::move(enclosed.upper[0])},
                    {std::move(enclosed.lower[1]),std::move(enclosed.upper[1])}}};
            }
            return {{{},{},std::move(square),{},std::move(ray)},
                0,event.circle,event.ray,{}};
        }
        const auto r=*event.circle;
        const auto radius_squared=exact_.mul(grid_.radial_edges[r],grid_.radial_edges[r]);
        if(quadratic_square_){
            const auto axis=fixed_coordinate();
            CylindricalChordSquaredXY xy{};
            xy.square[axis]=*quadratic_square_;xy.square[1-axis]=out_.circle_discriminants[r];
            xy.sign[axis]=quadratic_branch_;xy.sign[1-axis]=axis==0?event.tangent:-event.tangent;
            return {{{},{},radius_squared,std::move(xy)},0,r,{},sector};
        }
        const auto scale=exact_.div(-plane_.offset,plane_.norm);
        const auto branch=exact_.div(event.tangent,plane_.norm);
        const AngularVector base{exact_.mul(normal_[0],scale),exact_.mul(normal_[1],scale)};
        const AngularVector radical{exact_.mul(-normal_[1],branch),exact_.mul(normal_[0],branch)};
        return {{base,radical,radius_squared},
            out_.circle_discriminants[r],r,{},sector};
    }
};

CylindricalHeightChordTrace parabolic_radical_chord(const CylindricalGrid& grid,std::size_t cap,const Range& height,
    std::size_t coordinate,const Rational& square,int fixed_sign,const Exact& exact,const std::string& scope){
    CylindricalHeightChordTrace result{height,cap,{},{},{}};
    std::vector<ChordEvent> events;
    const int tangent=coordinate==0?1:-1;
    const auto add=[&](const Rational& radial_square,const Rational& remainder,int parameter_sign,
        std::optional<std::size_t> radial_knot,std::optional<std::size_t> angular_knot){
        CylindricalChordSquaredXY xy{};
        xy.square[coordinate]=square;
        xy.sign[coordinate]=fixed_sign;
        xy.square[1-coordinate]=remainder;
        xy.sign[1-coordinate]=parameter_sign*tangent;
        charge_record(12);
        events.push_back({{remainder,parameter_sign},
            {{{},{},radial_square,std::move(xy)},remainder,radial_knot,angular_knot},parameter_sign});
    };
    for(std::size_t knot=0;knot<grid.radial_edges.size();++knot){
        charge_node();
        const auto& radius=grid.radial_edges[knot];
        const auto radial_square=exact.mul(radius,radius);
        const auto remainder=exact.add(radial_square,-square);
        charge_comparison();charge_record();
        result.circle_discriminants.push_back(remainder);
        if(remainder>0)for(int sign:{-1,1})add(radial_square,remainder,sign,knot,{});
        if(remainder==0)add(radial_square,0,0,knot,{});
    }
    charge_node();
    const auto& first=grid.radial_edges.front();
    charge_comparison();
    if(exact.mul(first,first)<=square)add(square,0,0,{},coordinate+(fixed_sign<0?2u:0u));
    const auto sector_after=[&](const ChordParameter& parameter){
        const auto free_sign=(parameter.radical<0?-1:1)*tangent;
        const auto x=coordinate==0?fixed_sign:free_sign,y=coordinate==0?free_sign:fixed_sign;
        return y>0?(x>0?0u:1u):(x>0?3u:2u);
    };
    return finish_chord_trace(std::move(result),std::move(events),grid,exact,scope,sector_after);
}

int compare_signed_roots(const Rational& a,int a_sign,const Rational& b,int b_sign){
    charge_comparison();
    if(a_sign!=b_sign)return a_sign>b_sign?1:-1;
    return !a_sign||a==b?0:a>b?a_sign:-a_sign;
}

int compare_chord_rays(const CylindricalHeightChordPartition& first,std::size_t a,
    const CylindricalHeightChordPartition& second,std::size_t b,const Exact& exact){
    charge_comparison();if(&first==&second&&a==b)return 0;
    const auto& u=first.points.at(a);const auto& v=second.points.at(b);
    if(u.contact||v.contact){
        if(u.ray&&v.ray)
            return cylindrical_native_chord_order(u,first.discriminant_at(a),v,second.discriminant_at(b),exact);
        if(u.ray||v.ray){
            // A contact in an open circle carrier lies strictly between
            // the two native directions. The native carrier binds the seam.
            const auto& graph=u.ray?second:first;
            const auto row=u.ray?b:a;
            const auto& native=u.ray?*u.ray:*v.ray;
            const auto n=graph.rings.front().size();
            for(const auto& e:graph.edges){
                charge_node();
                if(e.kind!=ChordEdge::Circle||(e.endpoints[0]!=row&&e.endpoints[1]!=row))continue;
                if(native.turn.periodic()==CylindricalTurn((e.carrier+1)%n,n))return u.ray?-1:1;
                if(native.turn.periodic()==CylindricalTurn(e.carrier,n))return u.ray?1:-1;
            }
            fail("CYLINDRICAL_HEIGHT_PROFILE_RAY","native ray is outside the certified circle carrier",location);
        }
        const auto& x=u.contact->xy;
        const auto& y=v.contact->xy;
        const auto right=exact.multiply(x[1],y[0]);
        const auto d=exact.sum(exact.multiply(x[0],y[1]),{-right[1],-right[0]});
        if(d[0]>0)return 1;
        if(d[1]<0)return -1;
        fail("CYLINDRICAL_HEIGHT_PROFILE_RAY","cannot order finite projected trims in one sector",location);
    }
    if(u.ray||v.ray)return cylindrical_native_chord_order(u,first.discriminant_at(a),v,second.discriminant_at(b),exact);
    if(u.squared_xy&&v.squared_xy){
        const auto& x=*u.squared_xy;
        const auto& y=*v.squared_xy;
        return compare_signed_roots(exact.mul(x.square[0],y.square[1]),x.sign[0]*y.sign[1],
            exact.mul(x.square[1],y.square[0]),x.sign[1]*y.sign[0]);
    }
    const auto& d=first.discriminant_at(a);const auto& e=second.discriminant_at(b);
    const auto cross=[&](const auto& x,const auto& y){return exact.add(exact.mul(x[0],y[1]),-exact.mul(x[1],y[0]));};
    const auto aa=cross(u.base,v.base),ab=cross(u.radical,v.base);
    const auto lo=quadratic_sign(aa,ab,d,exact);
    if(e==0)return lo;
    const auto ba=cross(u.base,v.radical),bb=cross(u.radical,v.radical);
    const auto hi=quadratic_sign(ba,bb,d,exact);
    if(lo==0)return hi;
    if(hi==0||lo==hi)return lo;
    // The two radicals have opposing terms. Compare their squared magnitudes
    // in the smaller one-radical field to decide the exact orientation.
    const auto square=[&](const auto& x,const auto& y){return exact.add(exact.mul(x,x),exact.mul(d,exact.mul(y,y)));};
    const auto base=exact.add(square(aa,ab),-exact.mul(e,square(ba,bb)));
    const auto radical=exact.mul(2,exact.add(exact.mul(aa,ab),-exact.mul(e,exact.mul(ba,bb))));
    const auto sign=quadratic_sign(base,radical,d,exact);
    return sign>0?lo:sign<0?hi:0;
}
int compare_chord_rays(const CylindricalHeightChordPartition& partition,std::size_t a,std::size_t b,const Exact& exact){
    return compare_chord_rays(partition,a,partition,b,exact);
}
int compare_sector_rays(const CylindricalHeightChordPartition& partition,std::size_t sector,
    std::size_t a,std::size_t b,const Exact& exact){
    const auto& left=partition.points[a].ray;const auto& right=partition.points[b].ray;
    if(!left&&!right)return compare_chord_rays(partition,a,b,exact);
    charge_comparison();
    const CylindricalTurn first(sector,partition.rings.front().size());
    if(left){
        if(right&&left->turn==right->turn)return 0;
        return left->turn==first?1:-1;
    }
    return right->turn==first?-1:1;
}

class ChordRegionBuilder {
public:
    ChordRegionBuilder(const CylindricalHeightLaw& law,const CylindricalGrid& grid,const std::vector<CylindricalHeightChordTrace>& traces,
        const Exact& exact,AnalysisWork& work,const std::string& scope,const CenteredParabola* parabola=nullptr,
        bool physical_ends=false,bool all_axial_bands=false):
        grid_(grid),traces_(traces),exact_(exact),work_(work),scope_(scope),projection_{law.x,law.y,-law.x,-law.y},axial_positive_(law.axial>0),
        parabola_(parabola),result_{traces.front().height,traces.front().cap,0,{},{},{}}{
        if(parabola_)result_.parabolic_coordinate=parabola_->coordinate;
        if(parabola_||all_axial_bands){
            const auto boundary=physical_ends?0u:1u;
            for(std::size_t cap=boundary;cap+boundary<grid_.axial_edges.size();++cap){
                charge_node();charge_record();result_.caps.push_back(cap);
            }
        }else for(const auto& trace:traces_){
            charge_record();
            result_.caps.push_back(trace.cap);
        }
        if(!parabola_)for(const auto cap:result_.caps){
            charge_record();
            offsets_.push_back(exact_.add(exact_.mul(law.axial,grid_.axial_edges[cap]),law.constant));
        }
    }

    CylindricalHeightChordPartition build(){
        const auto n=grid_.shape[1];
        charge_record((2+5*n)*grid_.radial_edges.size());
        for(std::size_t r=0;r<grid_.radial_edges.size();++r)walls_.emplace_back(n);
        charge_record((1+2*n)*grid_.shape[0]);chords_.resize(grid_.shape[0]);result_.rings.resize(grid_.shape[0]);
        for(std::size_t r=0;r<grid_.shape[0];++r){chords_[r].resize(n);result_.rings[r].resize(n);}
        for(const auto& r:grid_.radial_edges){charge_record();squares_.push_back(exact_.mul(r,r));}
        std::vector<std::size_t> starts;
        for(std::size_t cap=0;cap<traces_.size();++cap){
            charge_record();starts.push_back(result_.points.size());
            for(const auto& contact:traces_[cap].contacts)contact_point(contact,cap);
        }
        for(std::size_t r=0;r<walls_.size();++r)corners(r);
        for(std::size_t r=0;r<walls_.size();++r)for(std::size_t j=0;j<n;++j){
            if(squares_[r]!=0)circle(r,j);
            if(r<grid_.shape[0])ray(r,j);
        }
        for(std::size_t cap=0;cap<traces_.size();++cap)for(const auto& segment:traces_[cap].segments){
            const auto [r,j]=segment.cell;
            const auto start=starts[cap];
            const std::array<std::size_t,2> ends{start+segment.endpoints[0],start+segment.endpoints[1]};
            charge_record();chords_[r][j].push_back(edge(ChordEdge::Chord,r,j,ends,cap,traces_[cap].cap));
        }
        for(std::size_t r=0;r<grid_.shape[0];++r)for(std::size_t j=0;j<n;++j)sector(r,j);
        return std::move(result_);
    }
private:
    struct Wall {
        explicit Wall(std::size_t n):corners(n),circle_crossings(n),ray_crossings(n),circle_arcs(n),ray_segments(n){}
        std::vector<std::optional<std::size_t>> corners;
        std::vector<std::vector<std::size_t>> circle_crossings,ray_crossings,circle_arcs,ray_segments;
    };
    const CylindricalGrid& grid_;
    const std::vector<CylindricalHeightChordTrace>& traces_;
    const Exact& exact_;
    AnalysisWork& work_;
    const std::string& scope_;
    std::array<Rational,4> projection_;
    std::vector<Rational> offsets_;
    bool axial_positive_;
    const CenteredParabola* parabola_;
    CylindricalHeightChordPartition result_;
    std::vector<Wall> walls_;
    std::vector<Rational> squares_;
    std::vector<std::optional<std::size_t>> contact_roles_;
    std::vector<std::vector<std::vector<std::size_t>>> chords_;

    bool native()const{return grid_.shape[1]!=4;}
    CylindricalTurn turn(std::size_t j)const{return CylindricalTurn(j,grid_.shape[1]);}
    int ray_sign(std::size_t j,const Rational& x,const Rational& y,const Rational& constant)const{
        return cylindrical_ray_affine_sign(turn(j),x,y,constant,work_,scope_);
    }

    void require(bool ok,const char* message)const{
        if(!ok)fail("CYLINDRICAL_HEIGHT_CHORD_BOUNDARY",message,scope_);
    }
    std::size_t point(CylindricalHeightChordPoint p,const Rational& discriminant,std::optional<std::size_t> role={}){
        const auto id=result_.points.size();
        if(parabola_&&!p.squared_xy&&!p.ray){
            // The rational cap path uses one pure term per coordinate, as
            // do the true cardinal endpoints. Normalize once for comparison
            // with the independent radicals of another cap in the same host.
            CylindricalChordSquaredXY xy{};
            for(std::size_t axis=0;axis<2;++axis){
                require(p.base[axis]==0||p.radical[axis]==0,"a parabolic contact needs pure signed square coordinates");
                if(p.base[axis]!=0){
                    xy.square[axis]=exact_.mul(p.base[axis],p.base[axis]);
                    xy.sign[axis]=CORE::sign(p.base[axis]);
                }else{
                    xy.square[axis]=exact_.mul(exact_.mul(p.radical[axis],p.radical[axis]),discriminant);
                    xy.sign[axis]=xy.square[axis]==0?0:CORE::sign(p.radical[axis]);
                }
            }
            p.squared_xy=std::move(xy);
        }
        charge_record(8+(p.squared_xy?4:0)+(p.ray?3:0));
        result_.points.push_back(std::move(p));result_.point_discriminants.push_back(discriminant);
        result_.point_caps.push_back(role?std::optional<std::size_t>{traces_[*role].cap}:std::nullopt);
        contact_roles_.push_back(role);return id;
    }
    std::size_t edge(ChordEdge kind,std::size_t r,std::size_t j,std::array<std::size_t,2> ends,std::size_t band,
        std::optional<std::size_t> cap={}){
        require(ends[0]!=ends[1],"a finite projected edge needs distinct physical endpoints");
        const auto id=result_.edges.size();
        charge_record(7+cap.has_value());result_.edges.push_back({kind,j,ends,band!=0,r,band,cap});return id;
    }
    void contact_point(const CylindricalHeightChordContact& c,std::size_t role){
        charge_node();
        const auto id=point(c.point,c.discriminant,role);
        if(c.angular_knot){
            const auto j=*c.angular_knot;
            if(c.radial_knot){
                auto& corner=walls_[*c.radial_knot].corners[j];
                require(!corner,"different physical cap levels cannot share the same projected corner");
                corner=id;return;
            }
            if(c.point.ray){
                require(c.point.ray->radial_interval.has_value(),"a native radial root needs its certified actual radial interval");
                charge_record();walls_[*c.point.ray->radial_interval].ray_crossings[j].push_back(id);return;
            }
            const auto hi=std::upper_bound(squares_.begin(),squares_.end(),*c.point.radius_squared,
                [](const auto& a,const auto& b){charge_comparison();return a<b;});
            require(hi!=squares_.begin()&&hi!=squares_.end(),"a true angular crossing must lie in a radial interval");
            auto& row=walls_[static_cast<std::size_t>(hi-squares_.begin()-1)].ray_crossings[j];
            charge_record();row.push_back(id);return;
        }
        if(c.angular_sector){
            require(c.radial_knot.has_value(),"an interior circle crossing must retain its native circular carrier");
            charge_record();walls_[*c.radial_knot].circle_crossings[*c.angular_sector].push_back(id);return;
        }
        const auto& xy=result_.points[id].squared_xy;
        const auto x=xy?xy->sign[0]:quadratic_sign(c.point.base[0],c.point.radical[0],c.discriminant,exact_);
        const auto y=xy?xy->sign[1]:quadratic_sign(c.point.base[1],c.point.radical[1],c.discriminant,exact_);
        require(x&&y&&c.radial_knot,"a noncardinal contact must have its true circular carrier");
        const auto j=y>0?(x>0?0u:1u):(x>0?3u:2u);
        charge_record();walls_[*c.radial_knot].circle_crossings[j].push_back(id);
    }
    void corners(std::size_t r){
        auto& rows=walls_[r].corners;
        for(std::size_t j=0;j<rows.size();++j){
            charge_node();
            if(rows[j])continue;
            if(r==0&&j&&squares_[r]==0){rows[j]=rows[0];continue;}
            if(native()){
                if(squares_[r]==0)rows[j]=point({{},{},squares_[r]},0);
                else rows[j]=point({{},{},squares_[r],{},CylindricalChordNativeRay{turn(j),{}}},0);
                continue;
            }
            AngularVector xy{};xy[j%2]=j<2?grid_.radial_edges[r]:-grid_.radial_edges[r];
            rows[j]=point({std::move(xy),{},squares_[r]},0);
        }
    }
    bool above(int sign)const{return (sign>0)!=axial_positive_;}
    std::size_t boundary_band(std::size_t r,std::size_t j,int contact_sign)const{
        std::size_t band=0;
        if(parabola_){
            if(native()){
                const auto scale=exact_.mul(parabola_->curvature,squares_[r]);
                const auto amplitude=parabola_->coordinate==0?scale:-scale;
                const auto doubled=cylindrical_double_turn(turn(j));
                for(const auto cap:result_.caps){
                    charge_node();
                    const auto base=exact_.add(scale,exact_.mul(2,exact_.add(parabola_->center,-grid_.axial_edges[cap])));
                    const auto sign=cylindrical_ray_affine_sign(doubled,amplitude,0,base,work_,scope_);
                    if(sign<0||(sign==0&&contact_sign<0))break;
                    ++band;
                }
                return band;
            }
            const auto height=j%2==parabola_->coordinate?
                exact_.add(parabola_->center,exact_.mul(parabola_->curvature,squares_[r])):
                cylindrical_rational_value(parabola_->center);
            for(const auto cap:result_.caps){
                charge_comparison();
                const auto& z=grid_.axial_edges[cap];
                if(height<z||(height==z&&contact_sign<0))break;
                ++band;
            }
            return band;
        }
        const auto& radius=grid_.radial_edges[r];
        for(const auto& offset:offsets_){
            charge_comparison();
            const auto sign=native()?ray_sign(j,exact_.mul(radius,projection_[0]),exact_.mul(radius,projection_[1]),offset):
                CORE::sign(exact_.add(offset,exact_.mul(radius,projection_[j])));
            if(!above(sign?sign:contact_sign))break;
            ++band;
        }
        return band;
    }
    int circle_side(std::size_t j,bool after)const{
        // A parabolic chord can meet a native ray only at the nonzero
        // coordinate. On the circle, both directions decrease its square.
        if(parabola_){
            if(native()){
                const auto tangent=cylindrical_ray_affine_sign(cylindrical_double_turn(turn(j)),0,
                    parabola_->coordinate==0?-parabola_->curvature:parabola_->curvature,0,work_,scope_);
                if(tangent)return after?tangent:-tangent;
            }
            return -CORE::sign(parabola_->curvature);
        }
        const auto tangent=native()?ray_sign(j,projection_[1],-projection_[0],0):
            CORE::sign(projection_[(j+1)%projection_.size()]);
        if(tangent)return after?tangent:-tangent;
        return native()?-ray_sign(j,projection_[0],projection_[1],0):-CORE::sign(projection_[j]);
    }
    std::size_t cross_band(std::size_t band,std::size_t contact,bool transverse)const{
        const auto trace=*contact_roles_[contact];
        const auto role=traces_[trace].cap-result_.caps.front();
        require(band==role||band==role+1,"a physical host edge may change height band only at its matching original cap");
        return transverse?(band==role?role+1:role):band;
    }
    void circle(std::size_t r,std::size_t j){
        charge_node();
        auto& wall=walls_[r];
        auto& events=wall.circle_crossings[j];
        std::sort(events.begin(),events.end(),[&](auto a,auto b){return compare_chord_rays(result_,a,b,exact_)>0;});
        auto first=*wall.corners[j];
        auto band=boundary_band(r,j,circle_side(j,true));
        const auto append=[&](std::size_t last){
            charge_record();wall.circle_arcs[j].push_back(edge(ChordEdge::Circle,r,j,{first,last},band));
            first=last;
        };
        for(auto event:events){
            charge_node();append(event);
            band=cross_band(band,event,traces_[*contact_roles_[event]].circle_discriminants[r]>0);
        }
        const auto next=(j+1)%grid_.shape[1];
        require(band==boundary_band(r,next,circle_side(next,false)),
            "the exact circular arc bands do not agree at the next native ray");
        append(*wall.corners[next]);
    }
    void ray(std::size_t r,std::size_t j){
        charge_node();
        auto& wall=walls_[r];
        auto first=*wall.corners[j];
        const auto direction=parabola_?CORE::sign(parabola_->curvature):native()?ray_sign(j,projection_[0],projection_[1],0):
            CORE::sign(projection_[j]);
        auto band=boundary_band(r,j,direction);
        const auto last=*walls_[r+1].corners[j];
        const auto level=result_.point_caps[first];
        if(!parabola_&&direction==0&&level&&level==result_.point_caps[last]){
            // The complete radial carrier lies on a cap diameter. Keep
            // one shared physical ray. Each neighboring sector takes its
            // own strict band from its circular boundary.
            charge_record();
            wall.ray_segments[j].push_back(edge(ChordEdge::Ray,r,j,{first,last},*level-result_.caps.front(),level));
            return;
        }
        const auto append=[&](std::size_t last){
            charge_record();wall.ray_segments[j].push_back(edge(ChordEdge::Ray,r,j,{first,last},band));
            first=last;
        };
        auto& events=wall.ray_crossings[j];
        std::sort(events.begin(),events.end(),[&](auto a,auto b){
            charge_comparison();
            if(native()){
                // Within this ray all roots share the same nonzero radial
                // derivative. Their physical cap order determines radial order.
                if(parabola_?direction<0:(direction>0)==axial_positive_)std::swap(a,b);
                return result_.point_caps[a]<result_.point_caps[b];
            }
            return result_.points[a].radius_squared<result_.points[b].radius_squared;
        });
        for(auto event:events){charge_node();append(event);band=cross_band(band,event,true);}
        require(band==boundary_band(r+1,j,-direction),"the exact radial intervals must retain the upper end's height band");
        append(*walls_[r+1].corners[j]);
    }
    std::size_t endpoint(ChordUse use,bool last=false)const{return result_.edges[use.edge].endpoints[last==use.forward];}
    void append(ChordLoop& loop,const std::vector<std::size_t>& edges,bool forward){
        charge_record(2*edges.size());
        if(forward)for(auto id:edges)loop.push_back({id,true});
        else for(auto i=edges.rbegin();i!=edges.rend();++i)loop.push_back({*i,false});
    }
    ChordLoop chain(const ChordLoop& loop,std::size_t first,std::size_t last,ChordUse close){
        ChordLoop out;
        for(auto i=first;i!=last;i=(i+1)%loop.size()){
            charge_node();charge_record(2);out.push_back(loop[i]);
        }
        charge_record(2);out.push_back(close);return out;
    }
    void split(std::vector<ChordLoop>& loops,std::size_t chord){
        const auto ends=result_.edges[chord].endpoints;
        const auto initial=loops.size();
        for(std::size_t region=0;region<initial;++region){
            const auto& loop=loops[region];
            const auto first=std::find_if(loop.begin(),loop.end(),[&](auto use){charge_node();return endpoint(use)==ends[0];});
            if(first==loop.end())continue;
            const auto last=std::find_if(loop.begin(),loop.end(),[&](auto use){charge_node();return endpoint(use)==ends[1];});
            if(last==loop.end())continue;
            const auto i=static_cast<std::size_t>(first-loop.begin()),j=static_cast<std::size_t>(last-loop.begin());
            auto next=chain(loop,j,i,{chord,true});
            loops[region]=chain(loop,i,j,{chord,false});
            charge_record();loops.push_back(std::move(next));return;
        }
        require(false,"a finite chord must split one actual closed host region at two original boundary points");
    }
    void sector(std::size_t r,std::size_t j){
        charge_node();charge_record();std::vector<ChordLoop> loops(1);
        const auto next=(j+1)%grid_.shape[1];
        append(loops[0],walls_[r].ray_segments[j],true);
        append(loops[0],walls_[r+1].circle_arcs[j],true);
        append(loops[0],walls_[r].ray_segments[next],false);
        append(loops[0],walls_[r].circle_arcs[j],false);
        for(auto chord:chords_[r][j])split(loops,chord);
        for(auto& loop:loops){
            std::optional<std::size_t> band;
            std::optional<std::array<std::size_t,2>> limits;
            for(std::size_t i=0;i<loop.size();++i){
                charge_node();
                const auto first=endpoint(loop[i]);
                require(endpoint(loop[i],true)==endpoint(loop[(i+1)%loop.size()]),
                    "an oriented physical chord region needs one complete closed boundary");
                const auto& e=result_.edges[loop[i].edge];
                if(!e.cap){
                    require(!band||*band==e.band,"one open projected region cannot cross a certified axial height");
                    band=e.band;
                }
                if(result_.points[first].axis())continue;
                if(!limits)limits=std::array<std::size_t,2>{first,first};
                if(compare_sector_rays(result_,j,first,(*limits)[0],exact_)>0)(*limits)[0]=first;
                if(compare_sector_rays(result_,j,(*limits)[1],first,exact_)>0)(*limits)[1]=first;
            }
            require(band&&limits&&compare_sector_rays(result_,j,(*limits)[0],(*limits)[1],exact_)>0,
                "a physical chord region must contain a nonempty angular and radial interior");
            charge_record(4);result_.rings[r][j].push_back({*band,std::move(loop),*limits});
        }
    }
};
std::array<CylindricalHeightMaterial,2> prove_materials(const CheckedDefinition& definition,const SourceId& source,AnalysisWork& work){
    const auto rules=[&](Sign sign){
        auto result=take(interpret_with_work(definition,{{source,sign,Domain::Valid,{}}},work));
        if(!result.complete)relay(result.query.diagnostics.front());
        return std::move(result.query);
    };
    auto negative=rules(Sign::Negative),positive=rules(Sign::Positive),zero=rules(Sign::Zero);
    if(negative.state!=MaterialState::Interior||positive.state!=MaterialState::Interior||!negative.material||!positive.material||
        negative.material==positive.material||negative.confirmed_regions.size()!=1||positive.confirmed_regions.size()!=1||
        zero.state!=MaterialState::BoundaryCandidate)
        fail("CYLINDRICAL_HEIGHT_RULE","strict original signs require two different identified materials at the single-valued interface",source.value);
    return {CylindricalHeightMaterial{*negative.material,negative.confirmed_regions.front()},
        CylindricalHeightMaterial{*positive.material,positive.confirmed_regions.front()}};
}

class Number {
public:
    explicit Number(std::size_t bits){mpfr_init2(value,static_cast<mpfr_prec_t>(bits));}
    ~Number(){mpfr_clear(value);}
    Number(const Number&)=delete;
    Number& operator=(const Number&)=delete;
    mpfr_t value;
};
Rational exact_mpfr(mpfr_srcptr x){
    if(!mpfr_number_p(x))fail("CYLINDRICAL_HEIGHT_RANGE","point enclosure is not finite",location);
    if(mpfr_zero_p(x))return 0;
    const auto exponent=mpfr_get_exp(x);
    if(exponent>16384||exponent< -16384)
        fail("LINE_COEFFICIENT_BUDGET","height point enclosure exceeds exact magnitude capacity",location);
    charge_record(2+(mpfr_get_prec(x)+static_cast<std::size_t>(exponent<0?-exponent:exponent))/64);
    Rational out;
    mpfr_get_q(out.get_mp(),x);
    return out;
}
XY physical_xy(const CylindricalPointAddress& point,std::size_t precision,const Exact& exact){
    const auto& original=point.original.values;
    if(point.original.coordinates==Coordinates::XYZ)return {point_range(original[0]),point_range(original[1])};
    if(point.axis()||point.seam())return {point_range(original[0]),Range{}};
    Number angle(precision),lo(precision),hi(precision);
    mpfr_set_q(angle.value,original[1].get_mp(),MPFR_RNDN);
    const Rational delta=abs(exact.add(original[1],-exact_mpfr(angle.value)));
    const auto trig=[&](auto evaluate){
        charge_evaluation();
        evaluate(lo.value,angle.value,MPFR_RNDD);
        evaluate(hi.value,angle.value,MPFR_RNDU);
        return exact.scale(original[0],{std::max(Rational(-1),exact.add(exact_mpfr(lo.value),-delta)),
            std::min(Rational(1),exact.add(exact_mpfr(hi.value),delta))});
    };
    return {trig(mpfr_cos),trig(mpfr_sin)};
}
}

Result<CylindricalHeightAngularPartition> cylindrical_angular_height_partition_with_work(
    const CylindricalHeightLaw& law,const CylindricalGrid& grid,AnalysisWork& work){
    try{
        AnalysisScope analysis(work);
        if(work.failure)relay(*work.failure);
        const auto scope=grid.request.id+"/"+grid.request.version+"/axial/"+law.source.value;
        if(!linear_height(law))
            fail("CYLINDRICAL_HEIGHT_ANGULAR_LAW","a cap diameter requires a single physical plane with a nonzero axial slope",scope);
        if(grid.radial_edges.size()<2||grid.axial_edges.size()!=3||grid.shape[1]<2)
            fail("CYLINDRICAL_HEIGHT_ANGULAR_GRID","a cap diameter requires two actual axial slabs and at least two angular sectors",scope);
        const auto& z=grid.axial_edges;
        const Exact exact(work.budget.line.maximum_coefficient_bits);
        const auto center=exact.add(exact.mul(law.axial,z[1]),law.constant);
        charge_comparison();
        if(center!=0)
            fail("CYLINDRICAL_HEIGHT_ANGULAR_CAP","the original plane does not pass through the axis of the actual middle cap",scope);
        const auto amplitude=linear_amplitude_squared(law,grid,exact);
        auto height=strict_linear_bracket(point_range(z[1]),amplitude,z.front(),z.back(),exact);
        if(!height)
            fail("CYLINDRICAL_HEIGHT_ANGULAR_CAP","the original plane is not strictly separated from the physical axial ends",scope);
        charge_record(4);
        CylindricalHeightAngularPartition out{std::move(*height),{}, {}};
        angular_sectors(out,grid,law,scope,work);
        return success(std::move(out));
    }catch(const Failure& e){return failure<CylindricalHeightAngularPartition>(e);}
}

Result<CylindricalHeightChordPartition> cylindrical_height_chord_partition_with_work(
    const CylindricalHeightLaw& law,const CylindricalGrid& grid,std::size_t cap,AnalysisWork& work){
    try{
        AnalysisScope analysis(work);
        if(work.failure)relay(*work.failure);
        const auto scope=chord_scope(grid,cap,law.source);
        if(!linear_height(law))
            fail("CYLINDRICAL_HEIGHT_CHORD_LAW","an offset cap chord requires one physical plane with a nonzero axial slope",scope);
        if(grid.radial_edges.size()!=2||grid.radial_edges.front()!=0||grid.shape[1]!=4||
            grid.axial_edges.size()<3||!cap||cap>=grid.axial_edges.size()-1)
            fail("CYLINDRICAL_HEIGHT_CHORD_GRID","an offset chord requires an actual interior axial knot, four sectors and one solid radial cell",scope);
        const Exact exact(work.budget.line.maximum_coefficient_bits);
        auto plane=chord_plane(law,grid,cap,exact,scope);
        const auto& r=grid.radial_edges.back();
        const auto discriminant=chord_discriminant(plane,exact.mul(r,r),exact);
        charge_comparison();charge_comparison();
        if(plane.offset==0||discriminant<=0)
            fail("CYLINDRICAL_HEIGHT_CHORD_CAP","the selected cap does not admit a strictly offset finite secant",scope);
        charge_record(4);
        CylindricalHeightChordPartition out{std::move(plane.height),cap,discriminant,{},{},{}};
        ChordSection(out,law,r,plane.offset,plane.norm,exact,scope).run();
        return success(std::move(out));
    }catch(const Failure& e){return failure<CylindricalHeightChordPartition>(e);}
}

Result<CylindricalHeightChordTrace> cylindrical_height_chord_trace_with_work(
    const CylindricalHeightLaw& law,const CylindricalGrid& grid,std::size_t cap,AnalysisWork& work){
    try{
        AnalysisScope analysis(work);
        if(work.failure)relay(*work.failure);
        const auto scope=chord_scope(grid,cap,law.source);
        if(!linear_height(law))
            fail("CYLINDRICAL_HEIGHT_CHORD_LAW","an offset cap chord requires one physical plane with a nonzero axial slope",scope);
        if(grid.radial_edges.size()<2||grid.shape[1]<3||grid.axial_edges.size()<3||!cap||cap>=grid.axial_edges.size()-1)
            fail("CYLINDRICAL_HEIGHT_CHORD_GRID","an offset chord needs an actual interior axial knot and at least three physical sectors",scope);
        const Exact exact(work.budget.line.maximum_coefficient_bits);
        auto plane=chord_plane(law,grid,cap,exact,scope);
        const auto& outer=grid.radial_edges.back();
        charge_comparison();charge_comparison();
        if(plane.offset==0||chord_discriminant(plane,exact.mul(outer,outer),exact)<=0)
            fail("CYLINDRICAL_HEIGHT_CHORD_CAP","the selected cap does not admit a strictly offset finite secant",scope);
        charge_record(8);
        if(grid.shape[1]==4)return success(ChordTraceBuilder({law.x,law.y},std::move(plane),grid,cap,exact,scope).build());
        return success(NativeChordTrace({law.x,law.y},plane,grid,cap,exact,work,scope).build());
    }catch(const Failure& e){return failure<CylindricalHeightChordTrace>(e);}
}

Result<CylindricalParabolicHeightCap> cylindrical_parabolic_height_cap_with_work(
    const CylindricalHeightLaw& law,const CylindricalGrid& grid,std::size_t cap,AnalysisWork& work){
    try{
        AnalysisScope analysis(work);
        if(work.failure)relay(*work.failure);
        const auto scope=chord_scope(grid,cap,law.source);
        const Exact exact(work.budget.line.maximum_coefficient_bits);
        const auto parabola=centered_parabola(law,exact);
        if(!parabola)
            fail("CYLINDRICAL_HEIGHT_PARABOLIC_LAW","a pair of cap chords requires a centered quadratic in one Cartesian coordinate",scope);
        if(grid.radial_edges.size()<2||grid.shape[1]<3||grid.axial_edges.size()<2||cap>=grid.axial_edges.size())
            fail("CYLINDRICAL_HEIGHT_PARABOLIC_GRID","two chords require at least three physical sectors and an actual axial grid edge",scope);
        const auto& outer=grid.radial_edges.back();
        const auto height=parabolic_height(*parabola,outer,exact);
        const auto& z=grid.axial_edges;
        if(unsupported_parabolic_end(z,height))
            fail("CYLINDRICAL_HEIGHT_PARABOLIC_END","the parabolic surface touches a physical axial end at a height extremum or has no positive overlap",scope);
        const auto square=exact.div(exact.add(z[cap],-parabola->center),parabola->curvature);
        charge_comparison();charge_comparison();
        if(square<=0||square>=exact.mul(outer,outer))
            fail("CYLINDRICAL_HEIGHT_PARABOLIC_CAP","the cap does not contain two distinct secants of the physical outer circle",scope);
        const auto radius=cylindrical_exact_sqrt(square);
        AngularVector normal{};
        normal[parabola->coordinate]=1;
        // These are the two projected lines. The original quadratic law
        // remains the only source for heights, signs and physical gradients.
        const auto trace=[&](int sign){
            charge_record(8);
            if(grid.shape[1]!=4){
                const ChordPlane line{height,0,1};
                return NativeChordTrace(normal,line,grid,cap,exact,work,scope,sign,square).build();
            }
            if(radius)return ChordTraceBuilder(normal,{height,exact.mul(-sign,*radius),1},grid,cap,exact,scope).build();
            return parabolic_radical_chord(grid,cap,height,parabola->coordinate,square,sign,exact,scope);
        };
        const auto quadrants=parabola->coordinate==0?std::array<std::size_t,4>{1,0,0,1}:std::array<std::size_t,4>{1,1,0,0};
        charge_record(11);
        return success(CylindricalParabolicHeightCap{height,parabola->coordinate,cap,parabola->curvature>0,square,radius,
            quadrants,{trace(-1),trace(1)}});
    }catch(const Failure& e){return failure<CylindricalParabolicHeightCap>(e);}
}

Result<CylindricalHeightChordPartition> cylindrical_height_chord_regions_with_work(
    const CylindricalHeightLaw& law,const CylindricalGrid& grid,std::size_t cap,AnalysisWork& work){
    try{
        AnalysisScope analysis(work);
        std::vector<CylindricalHeightChordTrace> traces;
        charge_record();traces.push_back(take(cylindrical_height_chord_trace_with_work(law,grid,cap,work)));
        const Exact exact(work.budget.line.maximum_coefficient_bits);
        const auto scope=chord_scope(grid,cap,law.source);
        return success(ChordRegionBuilder(law,grid,traces,exact,work,scope).build());
    }catch(const Failure& e){return failure<CylindricalHeightChordPartition>(e);}
}

namespace {
// A cap diameter consists of two radial half-lines, which may coincide
// with original angular faces. The axis is one shared physical vertex.
CylindricalHeightChordTrace diameter_trace(const CylindricalHeightLaw& law,const CylindricalGrid& grid,
    std::size_t cap,const ChordPlane& plane,const Exact& exact,AnalysisWork& work,const std::string& scope){
    CylindricalHeightChordTrace trace{plane.height,cap,{},{},{}};
    for(const auto& r:grid.radial_edges){
        charge_node();charge_record();
        trace.circle_discriminants.push_back(exact.mul(plane.norm,exact.mul(r,r)));
    }
    const bool solid=grid.radial_edges.front()==0;
    if(solid){
        charge_record(10);
        trace.contacts.push_back({{{},{},Rational(0)},0,0,0});
    }
    for(int sign:{-1,1}){
        AngularVector direction{exact.mul(-sign,law.y),exact.mul(sign,law.x)};
        const auto crossing=angular_crossing(grid,direction,false,scope,work);
        for(std::size_t r=solid;r<grid.radial_edges.size();++r){
            charge_node();charge_record(10);
            const auto index=trace.contacts.size();
            const auto& radius=grid.radial_edges[r];
            const auto square=exact.mul(radius,radius);
            const auto sector=crossing.sector;
            if(crossing.native&&grid.shape[1]==4){
                AngularVector base{};
                base[sector%2]=sector<2?radius:-radius;
                trace.contacts.push_back({{base,{},square},0,r,sector});
            }else if(crossing.native){
                const CylindricalTurn turn(sector,grid.shape[1]);
                trace.contacts.push_back({{{},{},square,{},CylindricalChordNativeRay{turn,{}}},0,r,sector});
            }else{
                AngularVector radical{exact.div(direction[0],plane.norm),exact.div(direction[1],plane.norm)};
                trace.contacts.push_back({{{},std::move(radical),square},trace.circle_discriminants[r],r,{},sector});
                if(r){
                    charge_record(4);
                    const auto inner=solid&&r==1?0:index-1;
                    trace.segments.push_back({{inner,index},{r-1,sector}});
                }
            }
        }
    }
    return trace;
}

// For F = a*x + b*y + w*z + d, the sign of
// R²(a²+b²) - (w*z+d)² distinguishes a secant from a point or no contact.
// Include both physical caps in the band numbering even if only one cuts.
std::optional<CylindricalHeightChordPartition> clipped_plane(
    const CylindricalHeightLaw& law,const CylindricalGrid& grid,const Exact& exact,AnalysisWork& work){
    const auto& z=grid.axial_edges;
    const auto& outer=grid.radial_edges.back();
    const auto norm=exact.add(exact.mul(law.x,law.x),exact.mul(law.y,law.y));
    const auto limit=exact.mul(exact.mul(outer,outer),norm);
    const auto offset=[&](std::size_t cap){return exact.add(exact.mul(law.axial,z[cap]),law.constant);};
    const auto distance=[&](std::size_t cap){
        const auto v=offset(cap);
        return exact.add(exact.mul(v,v),-limit);
    };
    const auto lower=distance(0),upper=distance(z.size()-1);
    charge_comparison();charge_comparison();
    if(lower>0&&upper>0){
        // Keep the existing separated single-slab and diameter proofs.
        // A diameter or an isolated outer contact among several knots
        // needs the complete arrangement, including the empty bands.
        if(z.size()<=3)return {};
        const auto special_contact=[&](const Rational& level){
            charge_node();charge_comparison();
            const auto v=exact.add(exact.mul(law.axial,level),law.constant);
            charge_comparison();
            return v==0||exact.mul(v,v)==limit;
        };
        if(std::none_of(z.begin()+1,z.end()-1,special_contact))return {};
    }
    // Reject an isolated exterior kiss with no positive-area interface.
    if((lower==0&&(offset(0)>0)==(law.axial>0))||
       (upper==0&&(offset(z.size()-1)>0)!=(law.axial>0)))
        fail("CYLINDRICAL_HEIGHT_CHORD_END","the plane has no positive area inside the actual physical ends",grid.request.id);
    const auto height=global_height(law,grid,exact);
    std::vector<CylindricalHeightChordTrace> traces;
    for(std::size_t cap=0;cap<z.size();++cap){
        charge_node();charge_comparison();
        const auto delta=distance(cap);
        if(delta>0)continue;
        const auto scope=chord_scope(grid,cap,law.source);
        const auto v=offset(cap);
        charge_comparison();
        charge_record(9);
        ChordPlane plane{height,v,norm};
        if(v==0)
            traces.push_back(diameter_trace(law,grid,cap,plane,exact,work,scope));
        else if(grid.shape[1]==4)
            traces.push_back(ChordTraceBuilder({law.x,law.y},std::move(plane),grid,cap,exact,scope).build());
        else
            traces.push_back(NativeChordTrace({law.x,law.y},plane,grid,cap,exact,work,scope).build());
    }
    const auto scope=chord_scope(grid,traces.front().cap,law.source);
    return ChordRegionBuilder(law,grid,traces,exact,work,scope,nullptr,true,true).build();
}
}

Result<CylindricalHeightChordPartition> cylindrical_height_multiple_chords_with_work(
    const CylindricalHeightLaw& law,const CylindricalGrid& grid,AnalysisWork& work){
    try{
        AnalysisScope analysis(work);
        if(work.failure)relay(*work.failure);
        if(grid.axial_edges.size()<4)
            fail("CYLINDRICAL_HEIGHT_CHORD_GRID","the partition requires at least two actual interior axial grid edges",grid.request.id);
        const Exact exact(work.budget.line.maximum_coefficient_bits);
        const auto scope=grid.request.id+"/"+grid.request.version+"/axial/"+law.source.value;
        std::vector<CylindricalHeightChordTrace> traces;
        const auto& outer=grid.radial_edges.back();
        const auto limit=exact.mul(exact.mul(outer,outer),exact.add(exact.mul(law.x,law.x),exact.mul(law.y,law.y)));
        for(std::size_t cap=1;cap+1<grid.axial_edges.size();++cap){
            charge_node();
            const auto offset=exact.add(exact.mul(law.axial,grid.axial_edges[cap]),law.constant);
            charge_comparison();
            if(exact.mul(offset,offset)>limit)continue;
            charge_record();
            traces.push_back(take(cylindrical_height_chord_trace_with_work(law,grid,cap,work)));
        }
        if(traces.empty())fail("CYLINDRICAL_HEIGHT_CHORD_CAP","no interior axial grid face has a strict original finite secant",scope);
        return success(ChordRegionBuilder(law,grid,traces,exact,work,scope,nullptr,false,true).build());
    }catch(const Failure& e){return failure<CylindricalHeightChordPartition>(e);}
}

Result<std::vector<CylindricalHeightChordComponent>> cylindrical_height_chord_components_with_work(
    const CylindricalHeightChordPartition& partition,std::size_t radial,std::size_t azimuth,
    std::size_t first_band,std::size_t last_band,AnalysisWork& work){
    try{
        AnalysisScope analysis(work);
        if(work.failure)relay(*work.failure);
        if(radial>=partition.rings.size()||azimuth>=partition.rings[radial].size()||
            first_band>last_band||last_band>partition.caps.size())
            fail("CYLINDRICAL_HEIGHT_CHORD_GRID","the connected projection requires an actual radial/axial window",location);
        const auto& areas=partition.rings[radial][azimuth];
        const Exact exact(work.budget.line.maximum_coefficient_bits);
        charge_record(2*areas.size());
        std::vector<std::vector<std::size_t>> adjacent(areas.size());
        std::vector<bool> pending(areas.size(),false);
        std::map<std::size_t,std::size_t> unmatched;
        for(std::size_t i=0;i<areas.size();++i){
            const auto& area=areas[i];
            charge_node();
            if(area.band<first_band||area.band>last_band)continue;
            pending[i]=true;
            for(const auto& use:area.boundary){
                charge_node();
                if(partition.edges[use.edge].kind!=ChordEdge::Chord)continue;
                const auto found=unmatched.find(use.edge);
                charge_record(2);
                if(found==unmatched.end())unmatched.emplace(use.edge,i);
                else{
                    adjacent[i].push_back(found->second);adjacent[found->second].push_back(i);
                    unmatched.erase(found);
                }
            }
        }
        std::vector<CylindricalHeightChordComponent> result;
        for(std::size_t seed=0;seed<areas.size();++seed){
            charge_node();
            if(!pending[seed])continue;
            charge_record(4);result.push_back({{seed},{},areas[seed].angular_limits});
            auto& component=result.back();
            pending[seed]=false;
            std::map<std::size_t,int> contour;
            for(std::size_t next=0;next<component.regions.size();++next){
                charge_node();const auto i=component.regions[next];
                for(auto neighbor:adjacent[i]){
                    charge_node();
                    if(pending[neighbor]){charge_record();component.regions.push_back(neighbor);pending[neighbor]=false;}
                }
                const auto& area=areas[i];
                auto& angle=component.angular_limits;
                if(compare_sector_rays(partition,azimuth,area.angular_limits[0],angle[0],exact)>0)angle[0]=area.angular_limits[0];
                if(compare_sector_rays(partition,azimuth,angle[1],area.angular_limits[1],exact)>0)angle[1]=area.angular_limits[1];
                for(const auto& use:area.boundary){
                    charge_node();charge_record(2);contour[use.edge]+=use.forward?1:-1;
                }
            }
            for(const auto& [edge,direction]:contour){
                charge_node();
                if(direction==0)continue;
                if(direction!=1&&direction!=-1)
                    fail("CYLINDRICAL_HEIGHT_CHORD_BOUNDARY","a retained projected contour repeats a physical occurrence",location);
                charge_record(2);component.boundary.push_back({edge,direction>0});
            }
            if(component.boundary.empty())
                fail("CYLINDRICAL_HEIGHT_CHORD_BOUNDARY","a finite connected projected component requires a physical contour",location);
        }
        return success(std::move(result));
    }catch(const Failure& e){return failure<std::vector<CylindricalHeightChordComponent>>(e);}
}

namespace {
CylindricalHeightChordPartition parabolic_regions(const CylindricalHeightLaw& law,const CenteredParabola& model,
    const Range& height,const CylindricalGrid& grid,const Exact& exact,AnalysisWork& work){
    const auto& ends=grid.axial_edges;
    if(const auto invalid=unsupported_parabolic_end(ends,height))
        fail("CYLINDRICAL_HEIGHT_PARABOLIC_END","the parabolic surface touches a physical axial end at a height extremum or has no positive overlap",
            chord_scope(grid,*invalid,law.source));
    charge_comparison();charge_comparison();
    const bool physical_ends=ends.front()>height[0]||ends.back()<height[1];
    const auto boundary=physical_ends?0u:1u;
    std::vector<CylindricalHeightChordTrace> traces;
    for(std::size_t cap=boundary;cap+boundary<ends.size();++cap){
        charge_node();
        const auto& z=grid.axial_edges[cap];
        charge_comparison();charge_comparison();
        if(z<height[0]||z>height[1])continue;
        auto section=take(cylindrical_parabolic_height_cap_with_work(law,grid,cap,work));
        charge_record(2);
        for(auto& trace:section.traces)traces.push_back(std::move(trace));
    }
    if(traces.empty())
        fail("CYLINDRICAL_HEIGHT_PARABOLIC_END","the parabolic height must lie strictly inside the physical axial range",grid.request.id);
    const auto scope=chord_scope(grid,traces.front().cap,law.source);
    return ChordRegionBuilder(law,grid,traces,exact,work,scope,&model,physical_ends).build();
}
}

Result<CylindricalHeightProof> prove_cylindrical_height_with_work(
    const CheckedDefinition& definition,const CylindricalGrid& grid,AnalysisWork& work){
    try{
        AnalysisScope scope(work);
        if(work.failure)relay(*work.failure);
        if(grid.radial_edges.size()<2||grid.axial_edges.size()<2||!grid.shape[1])
            fail("CYLINDRICAL_HEIGHT_GRID","height proof requires an actual complete cylindrical grid",location);
        auto rules=take(rule_sources_with_work(definition,work));
        if(!rules.complete)relay(rules.diagnostics.front());
        if(rules.sources.size()!=1)
            fail("CYLINDRICAL_HEIGHT_RULE","height proof requires one actual material rule source",grid.request.id);
        auto lowered=cylindrical_height_law_with_work(definition,rules.sources.front(),grid.radial_edges.front()==0,work);
        if(!lowered&&!work.failure&&lowered.diagnostics.front().code=="CYLINDRICAL_HEIGHT_EXPRESSION"){
            if(auto graph=height_profile::extract(definition,rules.sources.front(),work)){
                auto labels=prove_materials(definition,graph->source,work);
                auto atlas=height_profile::partition(*graph,grid,work);
                auto range=atlas.height;
                charge_record(9);
                return success(CylindricalHeightProof{definition,std::move(*graph),std::move(labels),grid.shape[2],
                    std::move(range),{},{},std::move(atlas)});
            }
            const auto plane=cylindrical_section_plane_with_work(definition,rules.sources.front(),work);
            if(work.failure)relay(*work.failure);
            if(plane&&plane.value->coefficients[2]!=0&&grid.shape[1]>=4){
                const auto& [x,y,d]=plane.value->coefficients;
                const Exact exact(work.budget.line.maximum_coefficient_bits);
                const auto norm=exact.add(exact.mul(x,x),exact.mul(y,y));
                const auto r=grid.radial_edges.back();
                if(exact.mul(d,d)<exact.mul(norm,exact.mul(r,r))){
                    // The XY cut is stationary along z. Build its one exact
                    // planar trace at the lower end and extrude it over every
                    // slab. There is no z(x,y) or artificial axial derivative.
                    const auto& source=rules.sources.front();
                    CylindricalHeightLaw law{source,0,d,x,y,0,0,0};
                    const Range extent{grid.axial_edges.front(),grid.axial_edges.back()};
                    const ChordPlane line{extent,d,norm};
                    const auto scope=chord_scope(grid,0,source);
                    std::vector<CylindricalHeightChordTrace> traces;
                    charge_record(10);
                    if(grid.shape[1]==4)
                        traces.push_back(ChordTraceBuilder({x,y},line,grid,0,exact,scope).build());
                    else
                        traces.push_back(NativeChordTrace({x,y},line,grid,0,exact,work,scope).build());
                    auto partition=ChordRegionBuilder(law,grid,traces,exact,work,scope).build();
                    return success(CylindricalHeightProof{definition,std::move(law),prove_materials(definition,source,work),
                        grid.shape[2],extent,{},{},std::move(partition)});
                }
            }
        }
        auto law=take(std::move(lowered));
        auto materials=prove_materials(definition,law.source,work);
        const Exact exact(work.budget.line.maximum_coefficient_bits);
        if(law.axial_squared!=0||law.harmonic!=0){
            charge_record(10);
            return success(CylindricalHeightProof{definition,std::move(law),std::move(materials),grid.shape[2],
                {grid.axial_edges.front(),grid.axial_edges.back()}});
        }
        bool interior=false;
        if(auto certified=strict_slab(law,grid,exact,interior)){
            charge_record(7);
            return success(CylindricalHeightProof{definition,std::move(law),std::move(materials),certified->index,
                std::move(certified->height)});
        }
        if((law.radial_squared!=0||law.radial!=0)&&law.x==0&&law.y==0&&law.anisotropy==0&&law.xy==0){
            const auto range=global_height(law,grid,exact);
            const auto& z=grid.axial_edges;
            // Positive overlap gives a two-dimensional height surface in the
            // domain. A physical end may split it at an interior radius. An
            // end that exactly touches a global radial extremum stays outside
            // this certificate.
            charge_comparison();charge_comparison();charge_comparison();charge_comparison();
            if(z.front()<range[1]&&range[0]<z.back()&&
                (law.radial!=0||(z.front()!=range[0]&&z.back()!=range[1]))){
                auto partition=radial_partition(law,grid,exact,range);
                charge_record(8);
                return success(CylindricalHeightProof{definition,std::move(law),std::move(materials),grid.shape[2],range,
                    std::move(partition)});
            }
        }
        // The annular level set of a centred diagonal form has a rational
        // polygon atlas in signed squared coordinates. Retain all physical
        // end bands so contacts at either end share the actual axial key.
        const auto n=grid.shape[1];
        if(law.x==0&&law.y==0&&law.xy==0&&law.anisotropy!=0&&
           law.radial_squared!=law.anisotropy&&law.radial_squared!=-law.anisotropy&&
           (n==4||n==8||n==12)){
            const auto interval=global_height(law,grid,exact);
            auto proof=height_diagonal::Atlas(grid,law,exact,interval).build();
            charge_record(9);
            return success(CylindricalHeightProof{definition,std::move(law),std::move(materials),grid.shape[2],
                interval,{},{},std::move(proof)});
        }
        if(const auto parabola=centered_parabola(law,exact)){
            const auto height=parabolic_height(*parabola,grid.radial_edges.back(),exact);
            const auto& z=grid.axial_edges;
            for(std::size_t slab=0;slab+1<z.size();++slab){
                charge_node();charge_comparison();charge_comparison();
                if(z[slab]<height[0]&&height[1]<z[slab+1]){
                    charge_record(7);
                    return success(CylindricalHeightProof{definition,std::move(law),std::move(materials),slab,height});
                }
            }
            charge_comparison();charge_comparison();charge_comparison();charge_comparison();
            const bool crossed_end=(height[0]<z.front()&&z.front()<height[1])||
                (height[0]<z.back()&&z.back()<height[1]);
            if(z.size()>2||crossed_end){
                auto partition=parabolic_regions(law,*parabola,height,grid,exact,work);
                charge_record(9);
                return success(CylindricalHeightProof{definition,std::move(law),std::move(materials),grid.shape[2],
                    height,{},{},std::move(partition)});
            }
        }
        // The slab scan has already excluded both end caps for an
        // interior law. With at most one inner knot the native diameter
        // or chord proof is complete, including a through-axis cut.
        if(grid.shape[1]>=3&&linear_height(law)&&(!interior||grid.axial_edges.size()>3)){
            if(auto partition=clipped_plane(law,grid,exact,work)){
                charge_record(9);
                return success(CylindricalHeightProof{definition,std::move(law),std::move(materials),grid.shape[2],
                    partition->height,{},{},std::move(partition)});
            }
        }
        if(grid.axial_edges.size()>2&&linear_height(law)){
            if(grid.axial_edges.size()==3&&exact.add(exact.mul(law.axial,grid.axial_edges[1]),law.constant)!=0){
                const bool disk=grid.shape[0]==1&&grid.radial_edges.front()==0&&grid.shape[1]==4;
                auto partition=take(disk?cylindrical_height_chord_partition_with_work(law,grid,1,work):
                    cylindrical_height_chord_regions_with_work(law,grid,1,work));
                charge_record(9);
                return success(CylindricalHeightProof{definition,std::move(law),std::move(materials),grid.shape[2],
                    partition.height,{},{},std::move(partition)});
            }
            if(grid.axial_edges.size()>3&&grid.shape[1]>=3){
                const auto& r=grid.radial_edges.back();
                const auto squared_limit=exact.mul(exact.mul(r,r),exact.add(exact.mul(law.x,law.x),exact.mul(law.y,law.y)));
                const auto offset=[&](const auto& z){
                    const auto v=exact.add(exact.mul(law.axial,z),law.constant);
                    charge_comparison();charge_comparison();
                    return v!=0&&exact.mul(v,v)!=squared_limit;
                };
                if(std::all_of(grid.axial_edges.begin()+1,grid.axial_edges.end()-1,offset)){
                    auto partition=take(cylindrical_height_multiple_chords_with_work(law,grid,work));
                    charge_record(9);
                    return success(CylindricalHeightProof{definition,std::move(law),std::move(materials),grid.shape[2],
                        partition.height,{},{},std::move(partition)});
                }
            }
            auto partition=take(cylindrical_angular_height_partition_with_work(law,grid,work));
            charge_record(9);
            return success(CylindricalHeightProof{definition,std::move(law),std::move(materials),grid.shape[2],
                partition.height,{},{std::move(partition)}});
        }
        fail("CYLINDRICAL_HEIGHT_CAPS","the strict original-height bracket does not fit between any pair of actual axial grid edges",
            grid.request.id+"/"+grid.request.version+"/axial/"+law.source.value);
    }catch(const Failure& e){return failure<CylindricalHeightProof>(e);}
}

Result<CylindricalHeightEvaluation> cylindrical_height_at_with_work(
    const CylindricalHeightLaw& law,const CylindricalPointAddress& point,AnalysisWork& work){
    try{
        AnalysisScope scope(work);
        if(work.failure)relay(*work.failure);
        CylindricalMpfrEnvironment environment(location);
        const auto bits=work.budget.line.maximum_coefficient_bits;
        const Exact exact(bits);
        const Rational scale=law.axial!=0&&law.axial_squared==0?exact.div(-1,law.axial):Rational(0);
        const auto dz=exact.mul(law.axial_squared,point.height());
        const Rational vertical=exact.mul(exact.add(law.axial,dz),point.height());
        const auto refinement=refinement_limit(work.budget.line.maximum_refinement_steps);
        const auto maximum=std::max<std::size_t>(MPFR_PREC_MIN,std::min<std::size_t>(1024,bits/4));
        auto precision=std::min<std::size_t>(160,maximum);
        CylindricalHeightEvaluation out;
        for(std::size_t i=0;;++i){
            charge_node();charge_record(12);
            const auto xy=physical_xy(point,precision,exact);
            auto base=transverse(law,xy,point.radius_squared,exact);
            out.gradient=gradient(law,xy,exact);
            if(law.harmonic!=0){
                const auto rational=cylindrical_exact_sqrt(point.radius_squared);
                const auto radius=rational?point_range(*rational):cylindrical_sqrt_enclosure(point.radius_squared,precision,work);
                const auto phase=exact.scale(law.frequency,radius);
                const auto trig=[&](bool cosine){
                    auto q=meridian_trigonometric(phase[0],cosine,precision,work);
                    if(phase[0]!=phase[1]){
                        // |sin'|, |cos'| <= pi < 4 on this normalized coordinate.
                        const auto margin=exact.mul(4,exact.add(phase[1],-phase[0]));
                        q={exact.add(q[0],-margin),exact.add(q[1],margin)};
                    }
                    return q;
                };
                base=exact.sum(base,exact.scale(law.harmonic,trig(true)));
                if(!point.axis()&&radius[0]>0){
                    const auto dr=exact.scale(-exact.mul(law.harmonic,law.frequency),
                        exact.multiply(trig(false),meridian_pi_bounds(precision,work)));
                    const auto weight=exact.multiply(dr,{exact.div(1,radius[1]),exact.div(1,radius[0])});
                    for(unsigned k=0;k<2;++k)out.gradient[k]=exact.multiply(xy[k],weight);
                }
            }
            if(law.radial!=0){
                const auto root=cylindrical_exact_sqrt(point.radius_squared);
                const auto radius=root?point_range(*root):cylindrical_sqrt_enclosure(point.radius_squared,precision,work);
                base=exact.sum(base,exact.scale(law.radial,radius));
                if(!point.axis()&&radius[0]>0){
                    const auto inverse=exact.scale(law.radial,{exact.div(1,radius[1]),exact.div(1,radius[0])});
                    for(unsigned k=0;k<2;++k)out.gradient[k]=exact.sum(out.gradient[k],exact.multiply(xy[k],inverse));
                }else out.gradient={Range{-abs(law.radial),abs(law.radial)},
                                    Range{-abs(law.radial),abs(law.radial)},point_range(law.axial)};
            }
            if(law.axial_squared!=0)out.gradient[2]=point_range(exact.add(law.axial,exact.mul(2,dz)));
            out.value=exact.sum(base,point_range(vertical));
            if(law.axial!=0&&law.axial_squared==0)out.height=exact.scale(scale,base);
            out.sign=resolved_sign(out.value);
            if(law.radial!=0&&out.sign==Sign::Unresolved){
                const auto sign=quadratic_sign(exact.add(exact.add(law.constant,vertical),exact.mul(law.radial_squared,point.radius_squared)),
                    law.radial,point.radius_squared,exact);
                out.sign=sign<0?Sign::Negative:sign>0?Sign::Positive:Sign::Zero;
            }
            if(out.sign!=Sign::Unresolved)break;
            if(i==refinement||precision==maximum){
                charge_record();
                out.diagnostics.push_back({"CYLINDRICAL_HEIGHT_POINT_UNRESOLVED",
                    "original sign overlaps zero at the available angular precision",law.source.value});
                break;
            }
            charge_refinement();
            precision=std::min(maximum,2*precision);
        }
        return success(std::move(out));
    }catch(const Failure& e){return failure<CylindricalHeightEvaluation>(e);}
}

int cylindrical_compare_chord_coordinate_with_work(const CylindricalHeightChordPoint& vertex,const Rational& discriminant,
    std::size_t axis,const CylindricalPointAddress& point,AnalysisWork& work){
    AnalysisScope scope(work);
    if(work.failure)relay(*work.failure);
    CylindricalMpfrEnvironment environment(location);
    const auto bits=work.budget.line.maximum_coefficient_bits;
    const Exact exact(bits);
    const auto limit=refinement_limit(work.budget.line.maximum_refinement_steps);
    const auto maximum=std::max<std::size_t>(MPFR_PREC_MIN,std::min<std::size_t>(1024,bits/4));
    auto precision=std::min<std::size_t>(160,maximum);
    const auto compare=[&](const Rational& x){
        if(vertex.squared_xy)return compare_signed_roots(exact.mul(x,x),CORE::sign(x),
            vertex.squared_xy->square[axis],vertex.squared_xy->sign[axis]);
        return quadratic_sign(exact.add(x,-vertex.base[axis]),-vertex.radical[axis],discriminant,exact);
    };
    for(std::size_t step=0;;++step){
        charge_node();
        const auto range=physical_xy(point,precision,exact)[axis];
        if(vertex.contact){
            if(vertex.contact->law->coordinate==axis)return height_profile::order(*vertex.contact,range,exact);
            const auto& retained=vertex.contact->xy[axis];
            if(range[0]>retained[1])return 1;
            if(range[1]<retained[0])return -1;
            if(retained[0]==retained[1]&&range[0]==range[1]&&range[0]==retained[0])return 0;
            fail("CYLINDRICAL_HEIGHT_PROFILE_RAY_UNRESOLVED","cannot separate the complementary Cartesian ordinate",location);
        }
        const auto lo=compare(range[0]);
        if(range[0]==range[1]||lo>0)return lo;
        const auto hi=compare(range[1]);
        if(hi<0)return hi;
        if(step==limit||precision==maximum)break;
        charge_refinement();precision=std::min(maximum,2*precision);
    }
    fail("CYLINDRICAL_HEIGHT_CHORD_POINT_UNRESOLVED","point enclosure cannot separate a coordinate from the finite chord endpoint",location);
}

int cylindrical_compare_chord_ray_with_work(const CylindricalHeightChordPoint& vertex,const Rational& discriminant,
    const CylindricalPointAddress& point,AnalysisWork& work){
    AnalysisScope scope(work);
    if(work.failure)relay(*work.failure);
    CylindricalMpfrEnvironment environment(location);
    const auto bits=work.budget.line.maximum_coefficient_bits;
    const Exact exact(bits);
    const auto limit=refinement_limit(work.budget.line.maximum_refinement_steps);
    const auto maximum=std::max<std::size_t>(MPFR_PREC_MIN,std::min<std::size_t>(1024,bits/4));
    auto precision=std::min<std::size_t>(160,maximum);
    const auto orient=[&](const Rational& x,const Rational& y){
        if(vertex.ray)return cylindrical_ray_affine_sign(vertex.ray->turn,y,-x,0,work,location);
        if(vertex.contact){
            const auto& c=*vertex.contact;
            const auto active=c.law->coordinate;
            const auto cross=exact.sum(exact.scale(y,c.xy[0]),exact.scale(-x,c.xy[1]));
            if(cross[0]>0)return 1;
            if(cross[1]<0)return -1;
            const auto radius=exact.add(exact.mul(x,x),exact.mul(y,y));
            if(c.circle&&*c.circle==radius){
                const int cw=active?c.transverse_sign:-c.transverse_sign;
                return cw*height_profile::order(c,point_range(active?y:x),exact);
            }
            fail("CYLINDRICAL_HEIGHT_PROFILE_RAY_UNRESOLVED","coordinate enclosure overlaps an original profile ray",location);
        }
        if(const auto& xy=vertex.squared_xy)
            return compare_signed_roots(exact.mul(xy->square[0],exact.mul(y,y)),xy->sign[0]*CORE::sign(y),
                exact.mul(xy->square[1],exact.mul(x,x)),xy->sign[1]*CORE::sign(x));
        const auto det=[&](const AngularVector& ray){return exact.add(exact.mul(ray[0],y),-exact.mul(ray[1],x));};
        return quadratic_sign(det(vertex.base),det(vertex.radical),discriminant,exact);
    };
    for(std::size_t step=0;;++step){
        charge_node();
        const auto xy=physical_xy(point,precision,exact);
        if(xy[0][0]==xy[0][1]&&xy[1][0]==xy[1][1])return orient(xy[0][0],xy[1][0]);
        const std::array<int,4> signs{orient(xy[0][0],xy[1][0]),orient(xy[0][1],xy[1][0]),
            orient(xy[0][0],xy[1][1]),orient(xy[0][1],xy[1][1])};
        const auto ends=std::minmax_element(signs.begin(),signs.end());
        charge_comparison();charge_comparison();
        if(*ends.first>0)return 1;
        if(*ends.second<0)return -1;
        if(*ends.first==0&&*ends.second==0)return 0;
        if(step==limit||precision==maximum)break;
        charge_refinement();precision=std::min(maximum,2*precision);
    }
    fail("CYLINDRICAL_HEIGHT_CHORD_RAY_UNRESOLVED","point enclosure cannot distinguish the actual angular limit of the finite region",location);
}
int cylindrical_compare_chord_rays_with_work(const CylindricalHeightChordPartition& first,std::size_t a,
    const CylindricalHeightChordPartition& second,std::size_t b,AnalysisWork& work){
    AnalysisScope scope(work);
    if(work.failure)relay(*work.failure);
    if(first.parabolic_coordinate!=second.parabolic_coordinate)
        fail("CYLINDRICAL_HEIGHT_CHORD_RAY_SCOPE","the two original rays need the same certified chord construction",location);
    return compare_chord_rays(first,a,second,b,Exact(work.budget.line.maximum_coefficient_bits));
}
int cylindrical_transverse_sign(const Rational& x,const Rational& y,
    const CylindricalPointAddress& point,AnalysisWork& work){
    AnalysisScope scope(work);
    CylindricalMpfrEnvironment environment(location);
    const auto bits=work.budget.line.maximum_coefficient_bits;
    const Exact exact(bits);
    const auto maximum=std::max<std::size_t>(MPFR_PREC_MIN,std::min<std::size_t>(1024,bits/4));
    const auto limit=refinement_limit(work.budget.line.maximum_refinement_steps);
    auto precision=std::min<std::size_t>(160,maximum);
    for(std::size_t i=0;;++i){
        charge_node();charge_record(6);
        const auto p=physical_xy(point,precision,exact);
        const auto range=exact.sum(exact.scale(x,p[0]),exact.scale(y,p[1]));
        if(range[0]>0)return 1;
        if(range[1]<0)return -1;
        if(range[0]==0&&range[1]==0)return 0;
        if(i==limit||precision==maximum)
            fail("CYLINDRICAL_HEIGHT_POINT_UNRESOLVED","point cannot be ordered against a certified radial edge",location);
        charge_refinement();precision=std::min(maximum,2*precision);
    }
}

bool cylindrical_height_chord_has_radial_intervals(const CylindricalHeightProof& proof){
    if(!proof.chord)return false;
    const auto coordinate=proof.chord->parabolic_coordinate;
    return coordinate?centered_parabola_coordinate(proof.law)==coordinate:linear_height(proof.law);
}

Result<CylindricalHeightInterval> cylindrical_height_root_with_work(const CylindricalHeightLaw& law,
    const XY& xy,const Rational& radius_squared,AnalysisWork& work){
    try{
        AnalysisScope scope(work);
        if(work.failure)relay(*work.failure);
        charge_node();charge_record(2);
        const Exact exact(work.budget.line.maximum_coefficient_bits);
        auto base=transverse(law,xy,radius_squared,exact);
        if(law.radial!=0){
            const auto radius=cylindrical_exact_sqrt(radius_squared);
            if(!radius)fail("CYLINDRICAL_HEIGHT_VERTEX","a conical knot needs its proved exact radius",location);
            base=exact.sum(base,point_range(exact.mul(law.radial,*radius)));
        }
        return success(exact.scale(exact.div(-1,law.axial),base));
    }catch(const Failure& e){return failure<CylindricalHeightInterval>(e);}
}
}

// 2026-12-26 19:28 +0800 | Kunpeng Zhong | edit (Codex-assisted)
