// SPDX-License-Identifier: GPL-3.0-only
#include "integration_support.hpp"
#include "nodal_complex.hpp"
#include "integration_envelope.hpp"
#include "integration_section_fiber.hpp"
#include "integration_section_height.hpp"
#include "quadratic_domain.hpp"
#include "quadratic_storage.hpp"
#include "convex_connectivity.hpp"
#include "rectilinear_geometry.hpp"
#include <algorithm>
#include <cmath>

namespace algoplasma::geometry::implicit::detail::integration {

namespace {
using Rational = mpq_class;
Real value(const Rational& q) { return number(q.get_str()); }

Surface knot_rectangle(const std::array<std::vector<std::string>,3>& knots,
                       LocalIndex anchor,int axis,int sign=1) {
    Vec width{},origin{},residual{};
    for (int a=0; a<3; ++a) {
        const Rational lo(knots[a][anchor[a]]);
        origin[a]=double(value(lo));
        residual[a]=value(lo-Rational(double(origin[a])));
        if(a!=axis)width[a]=value(Rational(knots[a][anchor[a]+1])-lo);
    }
    auto surface=rectangle({},width,axis,sign);
    surface.charts.front().origin=origin;
    surface.charts.front().residual=residual;
    return surface;
}

Surface whole_wall(const ExactGridDescriptor& grid,LocalIndex anchor,int axis,int sign=1) {
    return knot_rectangle(grid.exact_edges,anchor,axis,sign);
}

// Within a certified monotone atom use each coordinate's contribution to
// the retained form as its own parameter. The affine level in these
// coordinates is bounded by a box, including for indefinite quadrics.
struct Branch {
    Real origin, slope, curvature;
    int direction;
    bool high=false;
    Real position(Real u, Real speed) const {
        // Rationalized increment from a well-conditioned endpoint.
        if (!u) return origin;
        return origin + direction*2*u/(slope+speed);
    }
};
struct Interval {
    Rational minimum, width;
    Branch branch;
    Real residual;
    Rational opposite,opposite_slope;
};

Interval interval(const quad::Quadratic& form, int axis, Rational x, Rational y) {
    const Rational a(form.square[axis].mpq()), b(form.linear[axis].mpq());
    const Rational delta=(y-x)*(a*(x+y)+b);
    const int direction=delta>0 ? 1 : -1;
    if (direction<0) std::swap(x,y);
    const Rational origin=a<0 ? y : x;
    const Rational opposite=a<0 ? x : y;
    const double center=double(value(origin));
    return {x*(a*x+b),abs(delta),{center,value(abs(2*a*origin+b)),value(a),direction,a<0},
            value(origin-Rational(center)),opposite,abs(2*a*opposite+b)};
}

// Each projected trapezoid has two first-parameter endpoints. At each
// endpoint retain the lower and upper tuples, including both distances to
// the interval ends. Interpolating distances avoids subtracting almost
// equal numbers at the edge where the chart meets a stationary plane.
struct Corner { Vec below, above; };
struct Strip {
    std::array<std::array<Corner,2>,2> corners;
    Real length;
    std::array<Real,2> span,first_speed;
    std::array<Branch,3> branches;
    int wall,projection,first;
    bool physical;
    unsigned u_trim=0,v_trim=0;

    // Interpolate the second physical coordinate directly between its
    // two trims. On an EB solve the strongest coordinate from its already
    // bounded branch. No inverse derivative of the second trim is needed.
    Metric projected(const std::array<Real,2>& s, Real t, Real du) const {
        const int r=projection,p=first,q=3-r-p;
        // The first parameter is also physical. Interpolate its two
        // derivative magnitudes to obtain the exact form-space weights.
        // This removes even a nonzero, arbitrarily narrow endpoint layer.
        const auto [lo,hi]=first_speed;
        if(!(lo+hi))throw MissingSupport("degenerate compact first coordinate");
        const Real dx=s[0]*lo+s[1]*hi;
        const Real w[2]={s[0]*(hi+dx)/(lo+hi),s[1]*(lo+dx)/(lo+hi)};
        const auto endpoint=[&](int a,int j) {
            const auto& b=branches[a];
            const auto offset=[&](const Corner& c){return b.high ? -c.above[a] : c.below[a];};
            const Real d=w[0]*offset(corners[0][j])+w[1]*offset(corners[1][j]);
            const Real speed=std::sqrt(b.slope*b.slope+4*b.curvature*d);
            return std::pair{b.position(d,speed),speed};
        };
        const Real x=endpoint(p,0).first;
        const auto [y,dy]=endpoint(q,0);
        const auto [end,dend]=endpoint(q,1);
        const Real span_y=w[0]*span[0]+w[1]*span[1];
        Metric m{};
        m.x[p]=x;
        m.x[q]=(1-t)*y+t*end;
        if(!(dy+dend))throw MissingSupport("degenerate compact projection");
        const Real area=(2*du/(lo+hi))*(2*span_y/(dy+dend));
        if(wall<3){
            m.normal[r]=area;
            return m;
        }
        // The derivative of a quadratic varies linearly between endpoints.
        // Integrating that derivative gives the exact relative coordinate
        // in form space. Compute both distances without subtracting from 1.
        const Real dq=(1-t)*dy+t*dend;
        const Real v[2]={(1-t)*(dend+dq)/(dy+dend),t*(dy+dq)/(dy+dend)};
        const auto& z=branches[r];
        Real delta=0;
        for(int i=0;i<2;++i)for(int j=0;j<2;++j){
            const auto& c=corners[i][j];
            delta+=w[i]*v[j]*(z.high?-c.above[r]:c.below[r]);
        }
        const Real dz=std::sqrt(z.slope*z.slope+4*z.curvature*delta);
        if(!(dz>0))throw MissingSupport("singular projected quadratic coordinate");
        m.x[r]=z.position(delta,dz);
        m.normal[r]=z.direction*area;
        m.normal[p]=branches[p].direction*area*dx/dz;
        m.normal[q]=branches[q].direction*area*dq/dz;
        return m;
    }

    Metric operator()(Real s, Real t) const {
        // Reparametrize only the ends near stationary planes. Quadratic
        // grading removes an inverse square-root without stretching the
        // regular end. With two singular ends use the cubic smoothstep.
        auto weights=[](Real u,unsigned trim,Real& derivative){
            const Real v=1-u;
            if(trim==1){derivative=2*u;return std::array<Real,2>{v*(1+u),u*u};}
            if(trim==2){derivative=2*v;return std::array<Real,2>{v*v,u*(1+v)};}
            if(trim==3){derivative=6*u*v;return std::array<Real,2>{v*v*(1+2*u),u*u*(1+2*v)};}
            derivative=1;return std::array<Real,2>{v,u};
        };
        Real du,dv;
        const auto w=weights(s,u_trim,du);
        du*=length;
        if(physical)return projected(w,t,du);
        const auto v=weights(t,v_trim,dv);
        const Real jac=du*dv*(w[0]*span[0]+w[1]*span[1]);
        Metric metric{};
        Vec inverse{};
        for (int a=0; a<3; ++a) {
            const auto& branch=branches[a];
            Real distance=0;
            for (int i=0; i<2; ++i) for (int j=0; j<2; ++j) {
                const auto& c=corners[i][j];
                distance+=w[i]*v[j]*(branch.high ? -c.above[a] : c.below[a]);
            }
            const Real speed=std::sqrt(branch.slope*branch.slope+4*branch.curvature*distance);
            metric.x[a]=branch.position(distance,speed);
            if (speed==0 && jac!=0) throw MissingSupport("degenerate compact quadratic parameter");
            inverse[a]=speed==0 ? 0 : 1/speed;
        }
        for (int a=0; a<3; ++a)
            metric.normal[a]=branches[a].direction*jac*inverse[(a+1)%3]*inverse[(a+2)%3];
        return metric;
    }
};

using Bounds=std::array<Rational,3>;
void append_strips(Surface& result, const std::array<Interval,3>& axes, const Rational& level,
                   int wall, bool positive, int r, bool physical, const Bounds& widths,
                   const Bounds* offset=nullptr) {
    int p=(r+1)%3,q=(r+2)%3;
    // A near-stationary nonzero slope is resolved exactly by the first
    // physical coordinate. Prefer it over a stationary, gradable endpoint.
    if(offset&&axes[q].branch.slope>0&&axes[p].branch.slope==0)std::swap(p,q);
    const auto& x=widths[p];
    const auto& y=widths[q];
    const auto& z=widths[r];
    // EB: 0 <= level-u-v <= z. On a wall only one inequality is
    // active, as dictated by the published incident volume ordinal.
    const Rational low=wall==3 ? Rational(level-z) : positive ? level : Rational(0);
    const Rational high=wall==3 || !positive ? level : Rational(x+y);
    const Rational start=std::max(Rational(0),Rational(low-y));
    const Rational end=std::min(x,high);
    if (start>=end) return;
    std::vector<Rational> cuts{start,end};
    for (const Rational& cut : std::array<Rational,2>{low,high-y})
        if (start<cut && cut<end) cuts.push_back(cut);
    std::sort(cuts.begin(),cuts.end());
    for (std::size_t k=1; k<cuts.size(); ++k) {
        if (cuts[k-1]==cuts[k]) continue;
        Strip strip{};
        strip.wall=wall;
        strip.projection=r;
        strip.first=p;
        strip.length=value(cuts[k]-cuts[k-1]);
        for (int a=0; a<3; ++a) strip.branches[a]=axes[a].branch;
        for (int i=0; i<2; ++i) {
            const auto& u=cuts[k-1+i];
            const Rational lower=std::max(Rational(0),Rational(low-u));
            const Rational upper=std::min(y,Rational(high-u));
            strip.span[i]=value(upper-lower);
            for (int j=0; j<2; ++j) {
                std::array<Rational,3> position{};
                position[p]=u;
                position[q]=j ? upper : lower;
                if (wall==3) position[r]=level-u-position[q];
                auto& c=strip.corners[i][j];
                for (int a=0; a<3; ++a) {
                    if(offset)position[a]+=(*offset)[a];
                    c.below[a]=value(position[a]);
                    c.above[a]=value(axes[a].width-position[a]);
                }
            }
        }
        Vec origin{},residual{};
        // A cut may pass within a tiny fraction of a cell of the far
        // corner. If the entire strip lies in that half of form space,
        // measure from there. Speeds retain at least half their squared
        // endpoint value, and positions use the stored opposite distances.
        for(int a=0;a<3;++a){
            auto& b=strip.branches[a];
            bool opposite=a!=wall;
            for(const auto& edge:strip.corners)for(const auto& c:edge)
                if(b.high?c.above[a]<=c.below[a]:c.below[a]<=c.above[a])opposite=false;
            if(opposite){
                b.high=!b.high;
                b.origin=double(value(axes[a].opposite));
                b.slope=value(axes[a].opposite_slope);
                residual[a]=value(axes[a].opposite-Rational(double(b.origin)));
            }else residual[a]=axes[a].residual;
        }
        strip.physical=physical||strip.branches[r].slope>0;
        strip.first_speed.fill(strip.branches[p].slope);
        bool affine=true;
        for(int a=0;a<3;++a){
            auto& b=strip.branches[a];
            origin[a]=b.origin;
            b.origin=0;
            if(a==wall||!b.curvature)continue;
            affine=false;
            auto rate=[&](int i,int j){
                const auto& c=strip.corners[i][j];
                const Real d=b.high?-c.above[a]:c.below[a];
                return b.slope*b.slope+4*b.curvature*d;
            };
            for(int i=0;i<2;++i)for(int j=0;j<2;++j){
                const Real near=rate(i,j)*8;
                if(a==p)strip.first_speed[i]=std::sqrt(rate(i,j));
                if((!strip.physical||a!=p)&&near<rate(1-i,j))strip.u_trim|=1u<<i;
                if(near<rate(i,1-j))strip.v_trim|=1u<<j;
            }
        }
        result.charts.push_back({strip,affine,1,origin,false,
            wall<3?Chart::Rule::LinearFiber:Chart::Rule::SmoothStrip});
        result.charts.back().residual=residual;
    }
}

void append_atom(Surface& result, const std::array<Interval,3>& axes, const Rational& level,
                 int wall, bool positive) {
    Bounds widths{axes[0].width,axes[1].width,axes[2].width};
    if(wall<3){
        append_strips(result,axes,level,wall,positive,wall,true,widths);
        return;
    }
    // Prefer the axis whose derivative is best separated from zero
    // relative to its variation on this certified monotone atom.
    int r=0;
    Real best=-1;
    for(int i=0;i<3;++i){
        const auto& b=axes[i].branch;
        const auto a=b.slope*b.slope;
        const Real score=a/(a+4*std::abs(b.curvature)*value(widths[i]));
        if(score>best){best=score;r=i;}
    }
    if(!best){
        // The actual level patch may avoid a stationary plane.
        for(int i=0;i<3;++i){
            const Rational gap=axes[i].branch.high?Rational(widths[i]-level):
                Rational(level-widths[(i+1)%3]-widths[(i+2)%3]);
            if(gap<=0)continue;
            const Real score=value(gap/widths[i]);
            if(score>best){best=score;r=i;}
        }
    }
    // Use a speed ratio of eight only to select between equivalent maps.
    // Keep the graded chart for balanced stationary atoms. A narrow axis
    // instead creates a thin end layer even when all slopes vanish.
    constexpr int squared_ratio=8*8;
    const bool high=axes[0].branch.high;
    if(best>=1.L/squared_ratio||axes[1].branch.high!=high||axes[2].branch.high!=high){
        append_strips(result,axes,level,wall,positive,r,best>0,widths);
        return;
    }
    const Rational distance=high?Rational(widths[0]+widths[1]+widths[2]-level):level;
    if(!best&&squared_ratio*(*std::min_element(widths.begin(),widths.end()))>=distance){
        append_strips(result,axes,level,wall,positive,r,false,widths);
        return;
    }
    // Distances d_i in form space from the three slow ends sum to D on
    // this level. Assign each point to the first axis with d_i >= D/3.
    // Each cut is rational and the residual box has only a zero-area
    // intersection after three cuts. On the assigned patch speed_i^2 =
    // slope_i^2 + 4 |curvature_i| d_i varies by at most a factor of three.
    const Rational cut=distance/3;
    Bounds offset{};
    Rational remaining=level;
    for(int i=0;i<3;++i){
        if(widths[i]<=cut)continue;
        const Rational rest=widths[i]-cut;
        widths[i]=rest;
        if(!high)offset[i]=cut;
        append_strips(result,axes,high?remaining:Rational(remaining-cut),wall,positive,i,true,widths,&offset);
        widths[i]=cut;
        offset[i]=high?rest:Rational(0);
        if(high)remaining-=rest;
    }
}

Surface quadratic_surface(const ConnectivityData& data, LocalIndex anchor, int axis, std::size_t local) {
    const auto& mesh=*data.quadratic;
    auto owner=anchor;
    const quad::Event* event=nullptr;
    const quad::Group* group=nullptr;
    bool upper=false;
    if (axis==3) {
        event=mesh.cell(owner).event;
        if (event) group=&event->interface;
    } else {
        // Same precedence and mask indexing as walk_quadratic, including
        // the case where a wall belongs to the right cell's event.
        if (anchor[axis]) {
            --owner[axis];
            event=mesh.cell(owner).event;
            upper=event!=nullptr;
        }
        if (!event && anchor[axis]<data.grid.cell_shape[axis]) {
            owner=anchor;
            event=mesh.cell(owner).event;
        }
        if (event) group=&event->walls[2*axis+upper];
        if (!group || group->count==1) return whole_wall(data.grid,anchor,axis);
    }
    if (!group || local>=group->count) throw MissingSupport("missing compact quadratic partition");
    const auto& part=group->parts[local];
    const bool positive=axis<3 && (upper ? part.low : part.high)>=event->negative_count;
    const auto* active=mesh.forms.size()==1 ? &mesh.forms.front() : nullptr;
    if (mesh.envelope) {
        const quad::EnvelopeSupport support(data,owner,*event);
        if (support.diagonal!=quad::EnvelopeCut::monotone)
            return envelope_surface(support,axis,upper,part,positive);
        active=support.branch(255);
    }
    if (!active) throw MissingSupport("missing certified compact quadratic branch");
    const auto& form=*active;
    // A monotone envelope owns one unsplit box. Its mask addresses physical
    // corners, unlike the atom indices of an ordinary separable quadratic.
    const unsigned atoms=mesh.envelope ? 1 : part.mask;
    Surface result;
    for (unsigned atom=0; atom<8; ++atom) if (atoms&(1u<<atom)) {
        Rational level=-Rational(form.constant.mpq());
        std::array<Interval,3> axes{};
        for (int a=0; a<3; ++a) {
            const auto& edges=data.grid.exact_edges[a];
            if (a==axis) {
                const Rational knot(edges[anchor[a]]);
                const double fixed=double(value(knot));
                axes[a].branch.origin=fixed;
                axes[a].residual=value(knot-Rational(fixed));
                level-=knot*(Rational(form.square[a].mpq())*knot+Rational(form.linear[a].mpq()));
                continue;
            }
            Rational low(edges[owner[a]]), high(edges[owner[a]+1]);
            if (!mesh.envelope && (event->split&(1u<<a))) {
                const Rational turn(mesh.stationary[a].value());
                if (atom&(1u<<a)) low=turn;
                else high=turn;
            }
            axes[a]=interval(form,a,low,high);
            level-=axes[a].minimum;
        }
        append_atom(result,axes,level,axis,positive);
    }
    if (result.charts.empty()) throw MissingSupport("empty compact quadratic support");
    return result;
}
// Native arcs are parameterized by increasing u, or increasing v for a
// vertical segment. Preserve explicit graphs in either coordinate.
struct Graph {
    std::vector<Real> coefficients;
    Real denominator,denominator_slope;
    std::pair<Real,Real> height(Real x) const {
        Real y=0,dy=0;
        for (auto k=coefficients.rbegin(); k!=coefficients.rend(); ++k) {
            dy=dy*x+y;
            y=y*x+*k;
        }
        const auto scale=denominator+denominator_slope*x;
        if (!scale) throw MissingSupport("compact section graph has a pole");
        y/=scale;
        return {y,(dy-denominator_slope*y)/scale};
    }
};
std::optional<Graph> graph_of(const AlgebraicPolynomial& carrier, int parameter,
                              const Rational& x0=0,const Rational& y0=0) {
    Rational scale=0,slope=0;
    std::vector<Rational> polynomial;
    for (const auto& term : carrier.terms) {
        const auto u=parameter==0 ? term.u : term.v;
        const auto v=parameter==0 ? term.v : term.u;
        if (v) {
            if (u>1 || v!=1) return {};
            (u ? slope : scale)=Rational(term.coefficient);
        } else {
            if (polynomial.size()<=u) polynomial.resize(u+1);
            polynomial[u]=Rational(term.coefficient);
        }
    }
    // A bilinear conic has one ordered root on every nonvertical
    // open fiber. Its linear denominator cannot vanish inside the trim.
    if ((!scale && !slope) || (slope && polynomial.size()>3)) return {};
    // Translate the retained graph over the rationals before converting
    // coefficients. Even the constant term can be tiny after a large shift.
    if(x0){
        for(std::size_t i=1;i<polynomial.size();++i)
            for(auto j=polynomial.size()-1;j>=i;--j)polynomial[j-1]+=x0*polynomial[j];
        scale+=x0*slope;
    }
    if(y0){
        if(polynomial.empty())polynomial.resize(1);
        polynomial[0]+=y0*scale;
        if(slope){
            if(polynomial.size()<2)polynomial.resize(2);
            polynomial[1]+=y0*slope;
        }
    }
    const Rational divisor=slope ? slope : scale;
    Graph result{{},value(scale/divisor),value(slope/divisor)};
    for (const auto& c : polynomial) result.coefficients.push_back(value(-c/divisor));
    return result;
}

const AlgebraicCellSupport& support(const SectionGrid& grid, const ProjectedAddress& address) {
    return grid.atlases.at(address.footprint).partition.supports().at(address.stratum);
}

// Reuse a proved grid-knot incidence or a certified endpoint coordinate.
// In particular, the two ends of an isolating interval are never trims.
using Frame=std::array<Rational,3>;
Real endpoint(const ConnectivityData& data, std::size_t point, int parameter,const Frame& origin) {
    const auto& grid=data.geometry->atlas;
    const auto& at=grid.points.at(point).native;
    const auto& stratum=support(grid,at);
    for (auto edge : stratum.request_edges) {
        const int side=static_cast<int>(edge);
        if (side/2==parameter) {
            const auto i=parameter ? at.footprint%grid.shape[1] : at.footprint/grid.shape[1];
            const auto a=grid.axes[parameter];
            return value(Rational(data.grid.exact_edges[a][i+side%2])-origin[a]);
        }
    }
    const auto& p=stratum.point.value();
    const auto& x0=origin[grid.axes[0]];
    const auto& y0=origin[grid.axes[1]];
    if(p.x.polynomial.size()==4&&p.x.lower!=p.x.upper){
        const Real u=section::cubic_coordinate(p.x,x0);
        if(parameter==0)return u;
        if(auto graph=graph_of(p.carrier,0,x0,y0))return graph->height(u).first;
        throw MissingSupport("section cubic trim needs an explicit graph");
    }
    const section::Trim trim(p.x);
    const Real u=trim.at(0,1,-x0).approximate();
    if (parameter==0) return u;
    if (auto graph=graph_of(p.carrier,0,x0,y0)) return graph->height(u).first;
    section::Fiber fiber(p.carrier);
    fiber.center-=y0;
    return fiber.ordinate(trim,p.fiber_ordinal);
}

struct Trace {
    Real x,y,dx,dy;
};

struct Edge {
    std::function<Trace(Real)> trace;
    bool linear;
    int direction;
    int parallel,normal;
};

int arc_parameter(const AlgebraicArcSupport& arc) {
    if (arc.vertical) return 1;
    return !graph_of(arc.carrier,0) && graph_of(arc.carrier,1) ? 1 : 0;
}

Edge edge_for(const ConnectivityData& data, const ProjectedArc& arc, int parameter,const Frame& origin) {
    const auto& grid=data.geometry->atlas;
    const auto& address=support(grid,arc.native).arc.value();
    const Real from=endpoint(data,arc.ends[0],parameter,origin);
    const Real to=endpoint(data,arc.ends[1],parameter,origin);
    if (from==to) throw MissingSupport("compact section has a collapsed arc parameter");
    const int parallel=grid.axes[parameter],normal=grid.axes[1-parameter];
    const Real low=std::min(from,to),width=std::abs(to-from);
    if (parameter && address.vertical) {
        const Real fixed=endpoint(data,arc.ends[0],0,origin);
        return {[=](Real s) { return Trace{from+s*width,fixed,width,0}; },true,1,parallel,normal};
    }
    if (auto graph=graph_of(address.carrier,parameter,origin[parallel],origin[normal])) {
        return {[=](Real s) {
            const Real u=low+s*width;
            const auto [v,slope]=graph->height(u);
            return Trace{u,v,width,width*slope};
        },!graph->denominator_slope && graph->coefficients.size()<=2,from<to ? 1 : -1,parallel,normal};
    }
    if (parameter || address.vertical || address.interior_branch<0 || from>=to)
        throw MissingSupport("compact section needs a native increasing-u arc");
    const section::Fiber fiber(address.carrier);
    const auto trim=[&](int end) {
        return section::Trim(support(grid,grid.points.at(arc.ends[end]).native).point->x);
    };
    const auto left=trim(0),right=trim(1);
    const auto& a=fiber.a;
    const auto& b=fiber.b;
    const auto branch=fiber.arc(left,right,address.interior_branch);
    const Real q0=branch.left,q1=branch.right;
    const int sign=branch.sign;
    const Real center=left.at(0,fiber.slope,fiber.center-origin[normal]).approximate();
    const Real slope=value(fiber.slope);
    // For an ellipse, scale u by sqrt(-a). The centered coordinate
    // and the unsigned root lie on a circle, with chord projection
    // H=sqrt(-a)*width. The open arc spans twice atan2(H,r0+r1).
    // Rotate from the first trim, including its exact vertical tangent.
    if (a<0) {
        const Real scale=std::sqrt(value(-a));
        const Real x0=-left.at(0,2*a,b).approximate()/(2*scale), r0=std::sqrt(q0);
        const Real angle=2*std::atan2(width*scale,r0+std::sqrt(q1));
        return {[=](Real s) {
            const Real sn=std::sin(angle*s/2), cs=std::cos(angle*s/2);
            const Real delta=2*sn*(r0*cs-x0*sn);
            const Real root=r0*(cs*cs-sn*sn)-2*x0*cs*sn;
            const Real du=angle*root/scale;
            return Trace{from+delta/scale,center+slope*delta/scale+sign*root,
                         du,slope*du-sign*angle*(x0+delta)};
        },false,1,parallel,normal};
    }
    const Real r0=std::sqrt(q0),r1=std::sqrt(q1);
    if(a==0){
        // Interpolate the root, not the radicand. This remains regular
        // even if the first trim is infinitesimally close to a tangent.
        const Real change=value(b)*width/(r0+r1);
        return {[=](Real s) {
            const Real root=(1-s)*r0+s*r1;
            const Real delta=width*s*(r0+root)/(r0+r1),du=2*width*root/(r0+r1);
            return Trace{from+delta,center+slope*delta+sign*root,du,slope*du+sign*change};
        },false,1,parallel,normal};
    }
    // A hyperbola Y^2-X^2=D, X=q'/(2 sqrt(a)), Y=sqrt(q).
    // Its hyperbolic angle has dX/dtheta=Y, dY/dtheta=X, so an endpoint
    // with tiny Y never contributes an unresolved inverse square root.
    const Rational invariant=branch.level-b*b/(4*a);
    const Real scale=std::sqrt(value(a));
    const Real x0=left.at(0,2*a,b).approximate()/(2*scale);
    const Real x1=right.at(0,2*a,b).approximate()/(2*scale);
    if(!invariant){
        if(x0<0&&x1>0)throw MissingSupport("unsplit conic double root");
        const Real change=(x0<0?-1:1)*width*scale;
        return {[=](Real s){
            return Trace{from+s*width,center+slope*s*width+sign*((1-s)*r0+s*r1),
                         width,width*slope+sign*change};
        },true,1,parallel,normal};
    }
    const Real ratio=width*scale/(r0+r1);
    Real angle;
    if(ratio<.75L)angle=2*std::atanh(ratio);
    else if(x0>=0)angle=std::log((x1+r1)/(x0+r0));
    else if(x1<=0)angle=std::log((r0-x0)/(r1-x1));
    else angle=std::log(x1+r1)+std::log(r0-x0)-std::log(value(invariant));
    if(!(angle>0&&std::isfinite(angle)))throw MissingSupport("invalid conic angle");
    return {[=](Real s) {
        const auto weight=[&](Real t){
            return std::exp((t-1)*angle)*std::expm1(-2*t*angle)/std::expm1(-2*angle);
        };
        const Real l=weight(1-s),h=weight(s);
        const Real root=l*r0+h*r1,du=angle*root/scale;
        const Real delta=std::tanh(s*angle/2)*(r0+root)/scale;
        return Trace{from+delta,center+slope*delta+sign*root,
                     du,slope*du+sign*angle*(l*x0+h*x1)};
    },false,1,parallel,normal};
}

void side(Surface& out, const ConnectivityData& data, const SweepPatch& patch,
          const ProjectedArc& arc, Real low, Real high, int sign,const Frame& origin) {
    const auto& grid=data.geometry->atlas;
    const int axis=data.runs.axis;
    const int u=grid.axes[0],v=grid.axes[1];
    if (arc.wall) {
        const auto& line=*arc.wall;
        const int normal=grid.axes[line.normal], tangent=grid.axes[1-line.normal];
        Vec x{},y{};
        x[axis]=low;
        y[axis]=high;
        x[normal]=y[normal]=value(Rational(data.grid.exact_edges[normal][line.knot])-origin[normal]);
        x[tangent]=endpoint(data,arc.ends[0],1-line.normal,origin);
        y[tangent]=endpoint(data,arc.ends[1],1-line.normal,origin);
        out.charts.push_back(rectangle(x,y,normal,sign).charts.front());
        return;
    }
    if (!patch.branch || !arc.area[0] || !arc.area[1])
        throw MissingSupport("compact section side has no certified orientation");
    const auto& native=support(grid,arc.native).arc.value();
    const int parameter=arc_parameter(native);
    const auto edge=edge_for(data,arc,parameter,origin);
    const auto oriented=grid.areas[*arc.area[0]].sign==Sign::Negative ? edge.direction : -edge.direction;
    const auto depth=high-low;
    out.charts.push_back({[=](Real s,Real t) {
        Metric m{};
        m.x[axis]=low+t*depth;
        const auto p=edge.trace(s);
        m.x[edge.parallel]=p.x;
        m.x[edge.normal]=p.y;
        // In the projected atlas, the native right normal is (dv,-du).
        m.normal[u]=oriented*depth*(parameter ? p.dx : p.dy);
        m.normal[v]=-oriented*depth*(parameter ? p.dy : p.dx);
        return m;
    },edge.linear,1,{},false,Chart::Rule::LinearFiber});
}

void cap(Surface& out, const ConnectivityData& data, const SectionArea& area, Real level, int sign,const Frame& origin) {
    const auto& grid=data.geometry->atlas;
    int parameter=0;
    for (const auto& use : area.boundary) {
        const auto& arc=grid.arcs.at(use.stratum);
        if (arc.wall) continue;
        const auto& native=support(grid,arc.native).arc.value();
        if (!native.vertical && arc_parameter(native)==1) parameter=1;
    }
    // Integrate each strip from a common baseline along v (or u).
    // Green's theorem gives -(v-v0) du or +(u-u0) dv for unit density.
    // Directed uses retain holes and cancel shared seams for every moment.
    const int axis=data.runs.axis;
    const auto normal=grid.axes[1-parameter];
    const auto knot=parameter ? area.footprint/grid.shape[1] : area.footprint%grid.shape[1];
    const auto baseline=value(Rational(data.grid.exact_edges[normal][knot])-origin[normal]);
    for (const auto& use : area.boundary) {
        const auto& arc=grid.arcs.at(use.stratum);
        const auto& native=support(grid,arc.native).arc.value();
        if ((!parameter && native.vertical) || (arc.wall && arc.wall->normal==parameter)) continue;
        const auto edge=edge_for(data,arc,parameter,origin);
        if (arc.wall && arc.wall->knot==knot) continue;
        const auto weight=(parameter ? 1 : -1)*use.direction*edge.direction;
        out.charts.push_back({[=](Real s,Real t) {
            Metric m{};
            m.x[axis]=level;
            const auto p=edge.trace(s);
            m.x[edge.parallel]=p.x;
            const auto distance=p.y-baseline;
            m.x[edge.normal]=baseline+t*distance;
            m.normal[axis]=sign*p.dx*distance;
            return m;
        },edge.linear,weight,{},false,Chart::Rule::LinearFiber});
    }
}

Surface sweep_surface(const ConnectivityData& data, const LocalIndex& cell, int axis, bool upper, const SectionFace& face) {
    const auto& sweep=*data.geometry;
    const auto axial=data.runs.axis;
    const auto i=cell[axial];
    const auto& edges=data.grid.exact_edges[axial];
    // Evaluate the entire sweep in one local frame, including cap trims.
    Frame origin;
    Vec base{};
    for(int d=0;d<3;++d){
        base[d]=double(number(data.grid.exact_edges[d][cell[d]]));
        origin[d]=double(base[d]);
    }
    const auto axial_offset=[&](const auto& e){return value(Rational(e)-origin[axial]);};
    const auto low=axial_offset(edges[i]),high=axial_offset(edges[i+1]);
    const auto rep=data.runs.cells[i];
    const bool extra=sweep.levels.size()==data.runs.cell_repeats.size()+2;
    const bool split=extra && sweep.levels[rep]==edges[i] && sweep.levels[rep+2]==edges[i+1];
    Surface result;
    for (auto index : face.patches) {
        const auto& patch=sweep.patches.at(index);
        int sign=face.reversed ? -1 : 1;
        if (patch.kind==SweepPatchKind::Side) {
            // Compressed runs preserve incidence, not physical slab widths.
            Real from=low,to=high;
            if (split) {
                const auto cut=axial_offset(sweep.levels[rep+1]);
                if (patch.level==rep) to=cut;
                else from=cut;
            }
            side(result,data,patch,sweep.atlas.arcs.at(patch.stratum),from,to,sign,origin);
        } else {
            const auto& area=sweep.atlas.areas.at(patch.stratum);
            Real level;
            if (axis==axial) level=axial_offset(edges[i+upper]);
            else {
                level=axial_offset(sweep.levels.at(patch.level));
                if (patch.independent_axis) sign=number(sweep.independent.value().slope)>0 ? 1 : -1;
                else sign=(area.sign==Sign::Negative)==sweep.proof->cut.value().mixed_low ? 1 : -1;
            }
            cap(result,data,area,level,sign,origin);
        }
    }
    if (result.charts.empty()) throw MissingSupport("empty compact section support");
    for(auto& chart:result.charts){
        chart.residual=chart.origin;
        chart.origin=base;
    }
    return result;
}
} // namespace

// G.T has bound this row to all roots (or the complete indicated side)
// inside the physical box. Split only at the stored stationary planes.
Surface bounded_quadratic(const QuadraticPatch& patch){
    const auto& form=*patch.form;
    Surface result;
    std::array<Interval,3> axes{};
    const auto visit=[&](const auto& self,int a,const Rational& level)->void{
        if(a==3){
            const Rational extent=axes[0].width+axes[1].width+axes[2].width;
            if(patch.axis==3&&(level<=0||level>=extent))return;
            append_atom(result,axes,level,patch.axis,patch.positive);
            return;
        }
        const Rational low(patch.lower[a]),high(patch.upper[a]);
        if(a==patch.axis){
            const double fixed=double(value(low));
            axes[a].branch.origin=fixed;
            axes[a].residual=value(low-Rational(fixed));
            self(self,a+1,level-low*(Rational(form.square[a].mpq())*low+Rational(form.linear[a].mpq())));
            return;
        }
        const auto span=[&](const Rational& left,const Rational& right){
            axes[a]=interval(form,a,left,right);
            self(self,a+1,level-axes[a].minimum);
        };
        if(patch.stationary[a]){
            const Rational turn(*patch.stationary[a]);
            if(low<turn&&turn<high){span(low,turn);span(turn,high);return;}
        }
        span(low,high);
    };
    visit(visit,0,-Rational(form.constant.mpq()));
    if(result.charts.empty())throw MissingSupport("empty quadratic snapshot support");
    return result;
}

const ExactGridDescriptor& compact_grid(const MaterialConnectivity& graph){
    return CompactAccess::data(graph).grid;
}
MinimumCharts compact_minimum(const MaterialConnectivity& graph){
    const auto& data=CompactAccess::data(graph);
    MinimumCharts counts;
    if(data.height){
        for(const auto& [key,faces]:data.height->faces){
            const auto axis=key.second;
            if(axis==data.height->law.x||(axis<3&&faces.size()==1))counts.polynomial+=faces.size();
            else if(axis==3&&!data.height->law.wave())counts.strips+=faces.size();
            else counts.fibers+=faces.size();
        }
        return counts;
    }
    if(data.nodal){
        // Every wall incident on a split cell is explicitly triangulated.
        // A complete exterior facet of a whole cell can instead use the
        // regular table. Match compact_exceptions without building charts.
        std::size_t triangles=0;
        for(const auto& [key,faces]:data.exceptions){
            const auto& [p,axis]=key;
            if(axis<3&&faces.size()==1&&faces.front().role!=FaceRole::MaterialInterface){
                auto low=p;
                const bool high_cut=p[axis]<data.grid.cell_shape[axis]&&data.cells[data.row(p)].count>1;
                if(p[axis])--low[axis];
                const bool low_cut=p[axis]&&data.cells[data.row(low)].count>1;
                if(!low_cut&&!high_cut)continue;
            }
            counts.polynomial+=faces.size();
            for(const auto& f:faces)triangles+=f.patches.size();
        }
        counts.nodal_triangles=triangles;
        return counts;
    }
    if(data.rectilinear){
        for(const auto& row:data.exceptions)counts.polynomial+=row.second.size();
        return counts;
    }
    if(data.convex&&!data.convex->field.profiles){
        for(const auto& [row,region]:data.convex->regions){
            const auto cell=data.index(row);
            for(const auto& eb:region.layout.surfaces)counts.curved_flags+=eb.flags.size();
            for(unsigned side=0;side<6;++side){
                if(side%2==0&&cell[side/2])continue; // shared, counted below it
                const auto& openings=region.layout.openings[side];
                if(openings.size()<2)continue;
                // A whole triangle belongs to one opening. A mixed triangle
                // occurs once per strict side in the retained wall layout.
                std::size_t uses=0;
                for(const auto& part:openings)uses+=part.flags.size();
                counts.mixed_triangles+=2*(uses-region.support.walls[side].size());
            }
        }
    }
    if(!data.quadratic)return counts;
    const auto& mesh=*data.quadratic;
    const auto& q=mesh.forms.front();
    bool curved[3]{};
    for(int d=0;d<3;++d)curved[d]=q.square[(d+1)%3]!=0||q.square[(d+2)%3]!=0;
    // Compare only retained counts. G.T stores a shared wall on one event.
    // A simplex EB costs at least one SmoothStrip rule. A simplex wall
    // can contain a whole triangle, so only assume a polynomial rule there.
    for(const auto& block:mesh.blocks)if(block.detail){
        for(const auto& event:block.detail->events){
            const bool simplex=mesh.envelope&&event.diagonal()!=quad::EnvelopeCut::monotone;
            if(simplex||curved[0]||curved[1])counts.strips+=event.interface.count;
            else counts.polynomial+=event.interface.count;
            for(int slot=0;slot<6;++slot){
                const auto n=event.walls[slot].count;
                if(n<2)continue;
                if(!simplex&&curved[slot/2])counts.fibers+=n;
                else counts.polynomial+=n;
            }
        }
    }
    return counts;
}

void compact_exceptions(const MaterialConnectivity& graph,
        const std::function<void(ConnectivityIndex,std::size_t)>& split,
        const std::function<void(const ConnectivityFace&)>& coincident){
    const auto& data=CompactAccess::data(graph);
    if(data.uniform)return;
    const auto& n=data.grid.cell_shape;
    const auto visit=[&](LocalIndex cell){
        auto index=data.grid.original.first_cell;
        for(int d=0;d<3;++d)index[d]+=static_cast<std::int64_t>(cell[d]);
        const auto count=graph.fragments_at(index).size();
        if(count>1)split(index,count);
    };
    if(data.quadratic){
        // Regular blocks contain neither split cells nor coincident EB.
        const auto& mesh=*data.quadratic;
        for(std::size_t i=0;i<mesh.blocks.size();++i){
            if(!mesh.blocks[i].detail)continue;
            const auto start=mesh.origin(i);
            for(std::size_t a=start[0];a<std::min(n[0],start[0]+quad::width);++a)
                for(std::size_t b=start[1];b<std::min(n[1],start[1]+quad::width);++b)
                    for(std::size_t c=start[2];c<std::min(n[2],start[2]+quad::width);++c)
                        if(mesh.touches({a,b,c}))visit({a,b,c});
        }
        return;
    }
    // Expand only split representatives. The inverse of a repeated slab
    // and that of a repeated knot are distinct monotone ranges in G.T.
    const auto& runs=data.runs;
    const auto expand=[&](LocalIndex p,bool knot,const auto& apply){
        const auto& map=knot?runs.knots:runs.cells;
        auto [first,last]=std::equal_range(map.begin(),map.end(),p[runs.axis]);
        for(;first!=last;++first){
            p[runs.axis]=static_cast<std::size_t>(first-map.begin());
            apply(p);
        }
    };
    if(data.nodal){
        for(const auto& entry:data.nodal->split)visit(data.index(entry.first));
    }else if(data.convex){
        for(const auto& [row,region]:data.convex->regions)
            if(region.layout.volumes.size()>1)visit(data.index(row));
    }else{
        for(std::size_t i=0;i<data.cells.size();++i)
            if(data.cells[i].count>1)expand(data.index(i),false,visit);
    }
    // A seam between two whole cells can carry the reversed source normal.
    // Split-cell incidences were already walked, including all local ordinals.
    for(const auto& [key,group]:data.exceptions){
        const auto& [p,axis]=key;
        if(axis==3||group.empty()||
           (group.size()==1&&group.front().role!=FaceRole::MaterialInterface))continue;
        expand(p,axis==runs.axis,[&](LocalIndex a){
            auto anchor=data.grid.original.first_cell;
            for(int d=0;d<3;++d)anchor[d]+=static_cast<std::int64_t>(a[d]);
            auto owner=anchor;
            if(a[axis])--owner[axis];
            if(graph.fragments_at(owner).size()!=1)return;
            graph.for_each_incident({owner,0},[&](const ConnectivityFace& f,unsigned){
                if(f.key.axis==axis&&f.key.anchor==anchor)coincident(f);
            });
        });
    }
}

Surface compact_surface(const MaterialConnectivity& graph, const ConnectivityFace& face) {
    const auto& data=CompactAccess::data(graph);
    const auto& key=face.key;
    LocalIndex anchor{};
    for (int a=0; a<3; ++a)
        anchor[a]=static_cast<std::size_t>(key.anchor[a]-data.grid.original.first_cell[a]);
    if (data.uniform) return whole_wall(data.grid,anchor,key.axis);
    if (data.quadratic) return quadratic_surface(data,anchor,key.axis,key.local);

    auto cell=anchor;
    const bool upper=key.axis<3 && cell[key.axis]>0;
    if (upper) --cell[key.axis];
    auto rep=cell;
    rep[data.runs.axis]=data.runs.cells[cell[data.runs.axis]];
    const auto row=data.row(rep);
    const auto mask=data.convex ? data.convex->cell(row).derived : data.cells[row].derived;
    const auto slot=data.face_slot(cell,rep,mask,key.axis,upper);
    if (slot.implicit) return whole_wall(data.grid,anchor,key.axis);
    const auto& group=data.exceptions.at({slot.key,key.axis});
    const auto& stored=group.at(key.local);
    if(data.nodal)return nodal_surface(*data.nodal,stored);
    if(data.rectilinear){
        Surface out;
        for(const auto index:stored.patches){
            const auto& tile=data.rectilinear->tiles.at(index);
            auto support=knot_rectangle(data.rectilinear->knots,tile.corner,tile.axis,tile.direction);
            out.charts.push_back(std::move(support.charts.front()));
        }
        return out;
    }
    if (key.axis<3 && group.size()==1 && (!face.source || stored.patches.size()==1))
        return whole_wall(data.grid,anchor,key.axis,stored.reversed ? -1 : 1);
    if (data.height) return height_surface(*data.height,anchor,key.axis,key.local);
    if (data.convex) return convex_surface(*data.convex,row,key.axis,upper,key.local);
    return sweep_surface(data,cell,key.axis,upper,stored);
}
} // namespace algoplasma::geometry::implicit::detail::integration

// 2026-12-26 21:41 +0800 | Kunpeng Zhong | create (Codex-assisted)
