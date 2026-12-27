// SPDX-License-Identifier: GPL-3.0-only
#include "convex_charts.hpp"
#include "numeric_execution.hpp"
#include "scoped_mpfr_detail.hpp"
#include <algorithm>

namespace algoplasma::geometry::implicit::detail::convex {
namespace {
using support_internal::add3;
using support_internal::subtract3;
using support_internal::scale3;
using Id=std::size_t;
void require(bool ok,const char* why){
    if(!ok)fail("ENVELOPE_CHART_UNPROVED",why,"exact trimmed physical chart");
}
int sign(const Q& value){return mpq_sgn(value.mpq());}
std::optional<Q> rational_root(const Q& d,Work& w){
    require(d>=0,"negative radical");
    w.number(d);
    const auto n=mpq_numref(d.mpq()),k=mpq_denref(d.mpq());
    if(!mpz_perfect_square_p(n)||!mpz_perfect_square_p(k))return {};
    Q q;
    mpz_sqrt(mpq_numref(q.mpq()),n);
    mpz_sqrt(mpq_denref(q.mpq()),k);
    w.number(q);return q;
}
RadicalPoint point(Point base,Point direction,Q radicand,Work& w){
    if(const auto root=rational_root(radicand,w))
        return {add3(base,scale3(direction,*root,w),w),{},0};
    return {std::move(base),std::move(direction),std::move(radicand)};
}
// Exact sign in Q[sqrt(d)]. Squaring is needed only for opposing signs.
int order(const Q& a,const Q& b,const Q& d,Work& w){
    w.comparison();
    if(b==0||d==0)return sign(a);
    if(a==0||sign(a)==sign(b))return sign(b);
    return sign(a)*sign(w.add(w.mul(a,a),-w.mul(d,w.mul(b,b))));
}
int compare(const RadicalPoint& p,unsigned axis,const Q& level,Work& w){
    return order(w.add(p.base[axis],-level),p.direction[axis],p.radicand,w);
}
RadicalPoint root(const EdgeCrossing& event,Work& w){
    const auto scale=w.div(1,w.mul(2,event.a));
    const auto d=w.add(w.mul(event.b,event.b),-w.mul(4,w.mul(event.a,event.c)));
    const auto ray=scale3(subtract3(event.positive,event.negative,w),scale,w);
    return point(add3(event.negative,scale3(ray,-event.b,w),w),ray,d,w);
}
Q dot(const Point& u,const Point& v,Work& w){
    return w.add(w.mul(u[0],v[0]),w.add(w.mul(u[1],v[1]),w.mul(u[2],v[2])));
}
Point multiply(const Matrix& matrix,const Point& x,Work& w){
    return {dot(matrix[0],x,w),dot(matrix[1],x,w),dot(matrix[2],x,w)};
}
struct Projection {
    unsigned i,j,k;
    Point normal;
    Projection(const Triangle& t,Work& w){
        const auto a=subtract3(t[1],t[0],w),b=subtract3(t[2],t[0],w);
        for(k=0;k<3;++k){
            i=(k+1)%3;j=(k+2)%3;
            normal[k]=cross(a,b,w);
        }
        k=0;while(k<3&&!sign(normal[k]))++k;
        require(k<3,"flat carrier plane");
        i=(k+1)%3;j=(k+2)%3;
    }
    Q cross(const Point& a,const Point& b,Work& w)const{
        return w.add(w.mul(a[i],b[j]),-w.mul(a[j],b[i]));
    }
    bool interior(const Triangle& t,const RadicalPoint& p,Work& w)const{
        for(unsigned l=0;l<3;++l){
            const auto e=subtract3(t[(l+1)%3],t[l],w);
            const auto v=subtract3(p.base,t[l],w);
            if(sign(normal[k])!=order(cross(e,v,w),cross(e,p.direction,w),p.radicand,w))return false;
        }
        return true;
    }
    Ellipse ellipse(const Point& anchor,const Field& field,Id term,Work& w)const{
        // The projected basis lifts the two retained physical axes.
        // Orthogonalize it in the common positive Hessian metric, keeping
        // u[i]=1, v[i]=0, v[j]=1. Completing the square is then rational.
        Point u{},v{};u[i]=v[j]=1;
        u[k]=w.div(-normal[i],normal[k]);v[k]=w.div(-normal[j],normal[k]);
        const auto& H=field.quadratic;
        const auto Hv=multiply(H,v,w);
        const auto B=dot(v,Hv,w);
        require(B>0,"no strict transverse quadratic");
        u=subtract3(u,scale3(v,w.div(dot(u,Hv,w),B),w),w);
        const auto A=dot(u,multiply(H,u,w),w);
        require(A>0,"no strict axial quadratic");
        const auto g=gradient(field,term,anchor,w);
        const auto du=w.div(-dot(u,g,w),w.mul(2,A));
        const auto dv=w.div(-dot(v,g,w),w.mul(2,B));
        const auto center=add3(add3(anchor,scale3(u,du,w),w),scale3(v,dv,w),w);
        const auto R=-polynomial_part(field,term,center,w);
        require(R>0,"empty or singular section");
        return {center,u,v,A,B,R};
    }
};
int half(const Ellipse& e,const Projection& p,const RadicalPoint& r,Work& w){
    const auto t=[&](Point x){return w.add(x[p.j],-w.mul(e.u[p.j],x[p.i]));};
    return order(t(subtract3(r.base,e.center,w)),t(r.direction),r.radicand,w);
}

struct Builder {
    Atlas& atlas;
    const EnvelopeSkeleton& skeleton;
    Work& w;
    Id node(RadicalPoint p){
        w.record(7);
        const auto id=atlas.nodes.size();atlas.nodes.push_back(std::move(p));return id;
    }
    void append(Id curve,Id start,Id end,unsigned axis,int direction,int branch,std::optional<Id> ellipse){
        w.record(6);
        if(direction<0)std::swap(start,end);
        atlas.charts[curve].push_back({ellipse,{start,end},axis,direction,branch});
    }
    void segment(Id curve,const ShellArc& arc){
        const auto& a=atlas.nodes[arc.ends[0]];
        const auto& b=atlas.nodes[arc.ends[1]];
        for(unsigned axis=0;axis<3;++axis){
            if(a.direction[axis]==0&&b.direction[axis]==0&&a.base[axis]==b.base[axis])continue;
            append(curve,arc.ends[0],arc.ends[1],axis,arc.line_direction,0,{});return;
        }
        require(false,"constant physical edge");
    }
    void arc(Id curve,const ShellArc& use){
        const auto& carrier=skeleton.spans[*use.span];
        const auto& trim=carrier.trim;
        const Projection projection(trim,w);
        const auto& field=atlas.shell.data->convex->field;
        const auto term=skeleton.patches[carrier.uses.front().face].term;
        const auto& entry=skeleton.roots[use.ends[0]];
        const auto id=atlas.ellipses.size();
        w.record(12);
        const auto& e=atlas.ellipses.emplace_back(projection.ellipse(trim[0],field,term,w));
        // At the unique rising crossing, det(edge,CCW tangent) is a
        // positive multiple of the edge derivative. The side containing
        // the third corner therefore fixes the entire arc direction.
        const auto edge=subtract3(entry.positive,entry.negative,w);
        int turn=0;
        for(const auto& x:trim)if(x!=entry.negative&&x!=entry.positive)
            turn=sign(projection.cross(edge,subtract3(x,entry.negative,w),w));
        require(turn!=0,"ambiguous start tangent");
        auto start=use.ends[0];
        const auto& first=atlas.nodes[start];
        int branch=half(e,projection,first,w);
        if(!branch)branch=turn*compare(first,projection.i,e.center[projection.i],w);
        require(branch!=0,"degenerate trimmed ellipse");
        // Only interior extrema of the actual trim split the parameter.
        // A strict mixed triangle contains a single arc, since the whole
        // negative edge is inside the solid and the positive hull is out.
        const int next=-turn*branch;
        const auto square=w.div(e.R,e.A);
        for(int extreme:{next,-next}){
            auto cut=point(e.center,scale3(e.u,extreme,w),square,w);
            if(!projection.interior(trim,cut,w))continue;
            require(extreme==-turn*branch,"extrema occur in the wrong order");
            const auto end=node(std::move(cut));
            append(curve,start,end,projection.i,extreme,branch,id);
            start=end;branch=-branch;
        }
        const auto incoming=half(e,projection,atlas.nodes[use.ends[1]],w);
        require(incoming==0||incoming==branch,"parameter branch misses the terminal root");
        append(curve,start,use.ends[1],projection.i,-turn*branch,branch,id);
    }
};
RadicalPoint evaluate(const Atlas& atlas,const PhysicalChart& chart,const Q& coordinate,Work& w){
    if(!chart.ellipse){
        auto result=atlas.nodes[chart.limits[0]].base;result[chart.axis]=coordinate;
        return {result,{},0};
    }
    const auto& e=atlas.ellipses[*chart.ellipse];
    const auto s=w.add(coordinate,-e.center[chart.axis]);
    const auto t2=w.div(w.add(e.R,-w.mul(e.A,w.mul(s,s))),e.B);
    require(t2>=0,"physical chart escaped its conic");
    return point(add3(e.center,scale3(e.u,s,w),w),scale3(e.v,chart.branch,w),t2,w);
}
bool on(const RadicalPoint& p,const Point& x,Work& w){
    for(unsigned i=0;i<3;++i)if(compare(p,i,x[i],w))return false;
    return true;
}
bool inside(const Atlas& atlas,const PhysicalChart& chart,const Q& x,Work& w){
    return compare(atlas.nodes[chart.limits[0]],chart.axis,x,w)<=0&&
           compare(atlas.nodes[chart.limits[1]],chart.axis,x,w)>=0;
}
// One dyadic root bracket suffices for all three coordinates. Integer
// floor-square-root proves the enclosure without floating-point decisions.
BoundaryPosition position(const RadicalPoint& point,const Q& width,Work& w){
    require(width>0,"nonpositive target width");
    const auto& d=point.radicand;
    Q lo=0,hi=0;
    if(d>0){
        Q scale=1;
        for(;;){
            w.node();charge_refinement();
            const auto scaled=w.mul(d,w.mul(scale,scale));
            Q n;
            auto z=mpq_numref(n.mpq());
            mpz_fdiv_q(z,mpq_numref(scaled.mpq()),mpq_denref(scaled.mpq()));
            mpz_sqrt(z,z);w.number(n);
            lo=w.div(n,scale);hi=w.div(w.add(n,1),scale);
            bool meets=true;
            for(const auto& q:point.direction)
                if(w.div(q<0?-q:q,scale)>width)meets=false;
            if(meets)break;
            scale=w.mul(scale,scale==1?Q(256):scale);
        }
    }
    BoundaryPosition out;
    NumericExecutionScope scope;
    ScopedMpfrEnvironment environment("finite envelope physical position");
    std::array<RationalInterval,3> ranges;
    for(unsigned axis=0;axis<3;++axis){
        const auto c=point.direction[axis];
        const auto left=w.add(point.base[axis],w.mul(c,c<0?hi:lo));
        const auto right=w.add(point.base[axis],w.mul(c,c<0?lo:hi));
        Rational a,b;mpq_set(a.get_mp(),left.mpq());mpq_set(b.get_mp(),right.mpq());
        out.enclosure[axis]=outward(a,b);
        ranges[axis]={w.text(left),w.text(right)};
        if(left==right)out.exact[axis]=ranges[axis].lower;
    }
    out.exact_bounds=std::move(ranges);
    out.target_reached=true;
    return out;
}
}

Atlas parameterize(Shell shell,Work& w){
    Atlas out;out.shell=std::move(shell);
    const auto& inventory=out.shell;
    const auto& skeleton=inventory.skeleton;
    Builder build{out,skeleton,w};
    for(const auto& event:skeleton.roots)build.node(root(event,w));
    for(const auto& point:inventory.corners)build.node({point,{},0});
    w.record(inventory.curves.size());out.charts.resize(inventory.curves.size());
    for(Id i=0;i<inventory.curves.size();++i){
        for(const auto& use:inventory.curves[i].arcs){
            w.node();
            if(use.span)build.arc(i,use);
            else build.segment(i,use);
        }
        require(!out.charts[i].empty(),"finite curve lacks physical charts");
    }
    return out;
}
BoundaryPosition locate_node(const Atlas& atlas,Id vertex,const Q& width,Work& w){
    return position(atlas.nodes.at(atlas.shell.vertices.at(vertex)),width,w);
}
void curve_view(CurveViewData& out,const Atlas& atlas,Id curve,Work& w){
    for(const auto& chart:atlas.charts.at(curve)){
        w.node();w.record(9);
        auto& row=out.charts.emplace_back();
        row.address_kind=CurveViewChartAddressKind::MotherNative;
        row.original=out.charts.size()-1;row.mother_chart=MotherViewChartAddress{row.original,0};
        row.axis=chart.axis;row.direction=chart.direction;row.backing={0};
        for(unsigned i=0;i<2;++i){
            const auto& node=atlas.nodes[chart.limits[i]];
            if(node.direction[chart.axis]==0)row.rational[i]=w.text(node.base[chart.axis]);
        }
    }
    const auto& path=atlas.shell.curves[curve];
    out.topology=path.vertices.empty()?CurveTopology::Closed:CurveTopology::Open;
    if(!path.vertices.empty()){
        const auto a=out.charts.front().direction>0?ChartEnd::Lower:ChartEnd::Upper;
        const auto b=out.charts.back().direction>0?ChartEnd::Upper:ChartEnd::Lower;
        out.ends=std::array<CurveViewEndOccurrence,2>{{{0,a},{out.charts.size()-1,b}}};
    }
    out.capability=CurveViewCapability::Complete;
}
void chart_location(CurveChartLocation& out,const Atlas& atlas,Id curve,Id index,
                    const std::string* parameter,ChartEnd end,const std::string& width,Work& w){
    const auto& chart=atlas.charts.at(curve).at(index);
    const auto target=curve_view_internal::parameter(width,w);
    const auto limit=[&](unsigned side){
        out.membership=side?ChartMembership::UpperLimit:ChartMembership::LowerLimit;
        out.position=position(atlas.nodes.at(chart.limits[side]),target,w);
    };
    if(!parameter){limit(end==ChartEnd::Upper);return;}
    const auto x=curve_view_internal::parameter(*parameter,w);
    const auto left=compare(atlas.nodes[chart.limits[0]],chart.axis,x,w);
    const auto right=compare(atlas.nodes[chart.limits[1]],chart.axis,x,w);
    if(left>0||right<0)out.membership=ChartMembership::Outside;
    else if(!left||!right)limit(!right);
    else{
        out.membership=ChartMembership::Interior;
        out.position=position(evaluate(atlas,chart,x,w),target,w);
    }
}
bool node_hit(const Atlas& atlas,Id vertex,const Point& p,Work& w){
    return on(atlas.nodes.at(atlas.shell.vertices.at(vertex)),p,w);
}
int curve_hit(const Atlas& atlas,Id curve,const Point& p,Work& w){
    for(auto end:atlas.shell.curves.at(curve).vertices)if(node_hit(atlas,end,p,w))return 0;
    for(const auto& chart:atlas.charts.at(curve)){
        const auto& x=p[chart.axis];
        if(inside(atlas,chart,x,w)&&on(evaluate(atlas,chart,x,w),p,w))return 1;
    }
    return -1;
}
} // namespace algoplasma::geometry::implicit::detail::convex

// 2026-12-26 18:01 +0800 | Kunpeng Zhong | create (Codex-assisted)
