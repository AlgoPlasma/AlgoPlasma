// SPDX-License-Identifier: GPL-3.0-only
#include "integration_envelope.hpp"
#include "convex_connectivity.hpp"
#include "convex_shell.hpp"
#include <cmath>
#include <type_traits>

namespace algoplasma::geometry::implicit::detail::integration {
namespace {
using Support=quad::EnvelopeSupport;
using quad::Byte;
Real convert(const Support::Exact& x){return number(x.get_str());}

// The negative and positive hulls together have four vertices on the EB
// (three on a wall). Each hull is a point, a segment or a triangle.
struct Hull {
    unsigned size=0;
    std::array<unsigned,3> corner{};
    Vec scale{};
    Vec weights(Real& s,Real t,Real& jac)const{
        if(size==1)return {1,0,0};
        const Real u=s;
        s=t;
        Vec w{1-u,u,0};
        if(size==3){
            jac*=u;
            w={1-u,u*(1-t),u*t};
        }
        // Projective barycentric coordinates. The Jacobian contains one
        // factor of scale[i]/total for every vertex, including the first.
        Real total=0;
        for(unsigned i=0;i<size;++i){
            w[i]*=scale[i];
            total+=w[i];
        }
        for(unsigned i=0;i<size;++i){
            w[i]/=total;
            jac*=scale[i]/total;
        }
        return w;
    }
};

// The certified crossing on [N,P] has homogeneous coordinates (l,h).
// Its polar equation is -a*l^2 + 2*b*l*h + c*h^2 = 0. Both spellings
// below give the same pair up to scale, avoiding like-size subtractions.
struct Crossing {Real left,right,speed;};
Crossing crossing(Real a,Real b,Real c){
    const Real speed=std::sqrt(b*b+a*c);
    if(!(a>0 && c>0 && speed>0))throw MissingSupport("degenerate envelope crossing");
    const Real l=b<0 ? c : speed+b;
    const Real h=b<0 ? speed-b : a;
    return {l/(l+h),h/(l+h),speed};
}

template<bool general=false>
struct Simplex {
    Hull low,high;
    std::array<Vec,4> vertices{};
    std::array<std::array<Real,4>,4> coefficient{};
    Vec gradient;
    std::conditional_t<general,std::array<Vec,3>,Vec> curvature;
    Real determinant;
    int axis;
    bool positive;

    void balance(){
        // Weight each hull vertex by its mean share at the incident edge
        // crossings (a common scale cancels). With a single opposite vertex
        // this exactly linearizes the parameterization of an affine cut.
        for(unsigned i=0;i<low.size;++i)for(unsigned j=0;j<high.size;++j){
            const auto n=low.corner[i],p=high.corner[j];
            const auto& q=coefficient;
            const auto edge=crossing(-q[n][n],q[n][p],q[p][p]);
            low.scale[i]+=edge.left;
            high.scale[j]+=edge.right;
        }
    }

    Real polar(const Hull& a,const Vec& u,const Hull& b,const Vec& v)const{
        Real result=0;
        for(unsigned i=0;i<a.size;++i)for(unsigned j=0;j<b.size;++j)
            result+=u[i]*v[j]*coefficient[a.corner[i]][b.corner[j]];
        return result;
    }

    Metric operator()(Real s,Real t)const{
        Real jac=determinant;
        const auto u=low.weights(s,t,jac),v=high.weights(s,t,jac);
        auto [left,right,speed]=crossing(-polar(low,u,low,u),polar(low,u,high,v),polar(high,v,high,v));
        if(axis<3){
            // Integrate the full interval from the selected strict hull
            // to the crossing. Both wall components have the +axis ray.
            jac*=positive ? left : right;
            if(positive){left*=t;right=1-left;}
            else{right*=t;left=1-right;}
        }
        for(unsigned i=1;i<low.size;++i)jac*=left;
        for(unsigned i=1;i<high.size;++i)jac*=right;
        Metric m{};
        const auto add=[&](const Hull& side,const Vec& w,Real scale){
            for(unsigned i=0;i<side.size;++i)
                for(int k=0;k<3;++k)m.x[k]+=scale*w[i]*vertices[side.corner[i]][k];
        };
        add(low,u,left);add(high,v,right);
        if(axis<3)m.normal[axis]=jac;
        else{
            // Coarea along P-N: dq/dh=2*speed at l+h=1. The remaining
            // oriented vector is the positive gradient, from side 0 to 1.
            for(int k=0;k<3;++k){
                Real derivative=gradient[k];
                if constexpr(general){
                    for(int j=0;j<3;++j)derivative+=curvature[k][j]*m.x[j];
                }else derivative+=curvature[k]*m.x[k];
                m.normal[k]=jac*derivative/(2*speed);
            }
        }
        return m;
    }
};

void append(Surface& out,const Support& cell,Byte vertices,int axis,bool positive){
    Simplex<> chart{};
    chart.axis=axis;
    chart.positive=positive;
    chart.determinant=1;
    Vec origin{},width{},residual{};
    for(int a=0;a<3;++a){
        origin[a]=double(convert(cell.low[a]));
        residual[a]=convert(cell.low[a]-mpq_class(double(origin[a])));
        width[a]=convert(cell.width[a]);
        if(a!=axis)chart.determinant*=width[a];
    }
    std::array<unsigned,4> corner{};
    unsigned count=0;
    for(unsigned i=0;i<8;++i)if(vertices&(1u<<i)){
        corner[count]=i;
        for(int a=0;a<3;++a)if(i&(1u<<a))chart.vertices[count][a]=width[a];
        ++count;
    }
    if(!(vertices&cell.minus)||!(vertices&~cell.minus)){
        if(axis==3)throw MissingSupport("single-sign envelope interface");
        std::vector<Vec> triangle(chart.vertices.begin(),chart.vertices.begin()+count);
        Vec ray{};
        ray[axis]=1;
        const auto start=out.charts.size();
        polygon(out,triangle,ray);
        for(auto j=start;j<out.charts.size();++j)
            for(int a=0;a<3;++a){
                out.charts[j].residual[a]=residual[a]+out.charts[j].origin[a];
                out.charts[j].origin[a]=origin[a];
            }
        return;
    }
    const auto* branch=cell.branch(vertices);
    if(!branch)throw MissingSupport("missing certified envelope simplex branch");
    const auto patch=cell.restrict_to(*branch,vertices);
    // An almost coincident seam can leave a sub-ulp opening near a
    // corner. Centre barycentric coordinates at its closest level vertex.
    // In particular a wall then has an identically zero normal coordinate,
    // even on a high side, without rounding a weighted sum of equal entries.
    auto anchor=corner[0];
    for(unsigned i=1;i<count;++i)
        if(abs(patch.level[corner[i]])<abs(patch.level[anchor]))anchor=corner[i];
    for(int a=0;a<3;++a){
        const bool high=anchor&(1u<<a);
        const Support::Exact shift=high?cell.width[a]:Support::Exact(0);
        const Support::Exact base=cell.low[a]+shift;
        origin[a]=double(convert(base));
        residual[a]=convert(base-mpq_class(double(origin[a])));
        if(high)for(unsigned i=0;i<count;++i)chart.vertices[i][a]-=width[a];
        chart.gradient[a]=convert(patch.gradient[a]+patch.curvature[a]*shift);
        chart.curvature[a]=convert(patch.curvature[a]);
    }
    for(unsigned i=0;i<count;++i){
        auto& side=(cell.minus&(1u<<corner[i])) ? chart.low : chart.high;
        side.corner[side.size++]=i;
        for(unsigned j=0;j<=i;++j)
            chart.coefficient[i][j]=chart.coefficient[j][i]=convert(patch.polar(corner[i],corner[j]));
    }
    chart.balance();
    out.charts.push_back({chart,false,1,origin,false,
                          axis<3?Chart::Rule::AffineFiber:Chart::Rule::General,residual});
}

// Physical flags carry the original polynomial value at every corner,
// a certified sign and a single controlling term. Recover the polar
// coefficients from those values and the constant quadratic matrix only.
using Exact=Support::Exact;
using Position=std::array<Exact,3>;
using Matrix=std::array<Position,3>;

Exact minor(const Position& a,const Position& b,unsigned k){
    const auto i=(k+1)%3,j=(k+2)%3;
    return a[i]*b[j]-a[j]*b[i];
}

template<std::size_t N>
void flag_chart(Surface& out,const convex::Cell& cell,const std::array<convex::Point,N>& points,
                const Matrix& q,const convex::Form& term,int axis,bool positive){
    static_assert(N==3||N==4);
    Simplex<true> chart{};
    chart.axis=axis;
    chart.positive=positive;
    std::array<Exact,N> level;
    std::array<bool,N> minus;
    unsigned anchor=0,neg=0;
    for(unsigned i=0;i<N;++i){
        const auto& v=cell.values.at(points[i]);
        level[i]=Exact(v.polynomial.mpq());
        minus[i]=v.sign<0;
        neg+=minus[i];
        if(abs(level[i])<abs(level[anchor]))anchor=i;
    }
    Vec origin{},residual{};
    std::array<Position,N> x;
    for(int k=0;k<3;++k){
        const Exact base(points[anchor][k].mpq());
        origin[k]=double(convert(base));
        residual[k]=convert(base-Exact(double(origin[k])));
        for(unsigned i=0;i<N;++i){
            x[i][k]=Exact(points[i][k].mpq())-base;
            chart.vertices[i][k]=convert(x[i][k]);
        }
    }
    // Shift by corner zero to form the determinant, independently of the
    // nearest level vertex chosen as expansion origin.
    std::array<Position,N-1> d;
    for(unsigned i=1;i<N;++i)for(int k=0;k<3;++k)d[i-1][k]=x[i][k]-x[0][k];
    Exact det=0;
    if constexpr(N==4){
        for(int k=0;k<3;++k)det+=d[0][k]*minor(d[1],d[2],k);
    }else det=minor(d[0],d[1],axis);
    chart.determinant=convert(abs(det));
    if(!(chart.determinant>0))throw MissingSupport("degenerate convex simplex");
    if(!neg||neg==N){
        if(axis==3||positive!=(neg==0))throw MissingSupport("inconsistent strict flag");
        const auto a=chart.vertices[0],b=chart.vertices[1],c=chart.vertices[2];
        const Real area=chart.determinant;
        out.charts.push_back({[=](Real u,Real v){
            Metric m{};
            for(int k=0;k<3;++k)m.x[k]=a[k]+u*(b[k]-a[k])+(1-u)*v*(c[k]-a[k]);
            m.normal[axis]=area*(1-u);
            return m;
        },true,1,origin});
        out.charts.back().residual=residual;
        return;
    }
    if constexpr(N==4){
        for(int k=0;k<3;++k){
            Exact gradient(term.linear[k].mpq());
            for(int j=0;j<3;++j){
                gradient+=2*q[k][j]*Exact(points[anchor][j].mpq());
                chart.curvature[k][j]=convert(2*q[k][j]);
            }
            chart.gradient[k]=convert(gradient);
        }
    }
    for(unsigned i=0;i<N;++i){
        auto& side=minus[i]?chart.low:chart.high;
        side.corner[side.size++]=i;
        chart.coefficient[i][i]=convert(level[i]);
        for(unsigned j=0;j<i;++j){
            Exact twice=level[i]+level[j];
            for(int a=0;a<3;++a)for(int b=0;b<3;++b)
                if(q[a][b]!=0)twice-=(x[i][a]-x[j][a])*q[a][b]*(x[i][b]-x[j][b]);
            chart.coefficient[j][i]=chart.coefficient[i][j]=convert(twice/2);
        }
    }
    chart.balance();
    out.charts.push_back({chart,false,1,origin,false,
                          axis<3?Chart::Rule::AffineFiber:Chart::Rule::SmoothStrip,residual});
}
} // namespace

// The connectivity face ordinal indexes the low incident cell's layout,
// or the high cell on a domain minimum. A split wall has both incident
// layouts when it is internal. G.T checks their matching flags and order.
static Surface trimmed_surface(const convex::Geometry& geometry,std::size_t row,int axis,
                       bool upper,std::size_t local,const convex::BranchFace* branch){
    const auto& field=geometry.field;
    const auto& region=geometry.regions.at(row);
    if(field.profiles){
        if(!region.profiles)throw MissingSupport("missing monotone support inventory");
        return profile_surface(*region.profiles,axis,upper,local);
    }
    const auto& cell=region.support;
    Matrix q;
    for(int i=0;i<3;++i)for(int j=0;j<3;++j)q[i][j]=Exact(field.quadratic[i][j].mpq());
    Surface result;
    if(axis==3){
        const auto& flags=branch?branch->flags:region.layout.surfaces.at(local).flags;
        for(auto id:flags){
            const auto& flag=cell.flags.at(id);
            flag_chart(result,cell,flag.corners,q,field.terms.at(flag.term),axis,false);
        }
    }else{
        const auto side=2*axis+upper;
        const auto& opening=region.layout.openings.at(side).at(local);
        for(auto id:opening.flags){
            const auto& triangle=cell.walls.at(side).at(id);
            const auto term=cell.flags.at(triangle.owner).term;
            flag_chart(result,cell,triangle.corners,q,field.terms.at(term),axis,
                       opening.volume>=region.layout.negative);
        }
    }
    if(result.charts.empty())throw MissingSupport("empty convex flag partition");
    return result;
}

Surface convex_surface(const convex::Geometry& geometry,std::size_t row,int axis,bool upper,std::size_t local){
    return trimmed_surface(geometry,row,axis,upper,local,nullptr);
}

Surface finite_convex_surface(const convex::Shell& shell,std::size_t ordinal){
    const auto& data=*shell.data;
    const auto& field=*data.convex;
    const auto& face=shell.faces.at(ordinal);
    const auto& [key,axis]=face.key;
    if(axis==3){
        const auto& branch=shell.skeleton.patches.at(ordinal);
        return trimmed_surface(field,branch.cell,axis,false,face.opening,&branch);
    }
    // Both incident layouts prove the same finite opening, including
    // across branch ties. Prefer the first actual divided host.
    for(auto body:face.bodies)if(body){
        const auto row=shell.bodies.at(*body).cell;
        if(field.regions.count(row)){
            const bool upper=data.index(row)[axis]<key[axis];
            return convex_surface(field,row,axis,upper,face.opening);
        }
    }
    Vec width{},origin{},residual{};
    for(int i=0;i<3;++i){
        const auto& knots=data.grid.exact_edges[i];
        const Exact low(knots[key[i]]);
        origin[i]=double(convert(low));
        residual[i]=convert(low-Exact(double(origin[i])));
        if(i!=axis)width[i]=convert(Exact(knots[key[i]+1])-low);
    }
    auto out=rectangle({},width,axis);
    out.charts.front().origin=origin;
    out.charts.front().residual=residual;
    return out;
}

Surface envelope_surface(const quad::EnvelopeSupport& cell,int axis,bool upper,
                         const quad::Part& part,bool positive){
    Surface result;
    cell.pieces(axis,upper,part.mask,[&](Byte vertices){append(result,cell,vertices,axis,positive);});
    if(result.charts.empty())throw MissingSupport("empty envelope partition");
    return result;
}
} // namespace algoplasma::geometry::implicit::detail::integration

// 2026-12-26 18:11 +0800 | Kunpeng Zhong | create (Codex-assisted)
