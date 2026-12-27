// SPDX-License-Identifier: GPL-3.0-only
#include "moments_detail.hpp"

namespace algoplasma::geometry::implicit::detail {
namespace {
using integration::Revolution;
using Poly=std::vector<Real>; // powers of local parameter u in [-1,1]
Real even(unsigned k){return k%2?0:2.L/(k+1);}

// r = r_mid + dr*u, z = z_mid + dz*u + dd*u^2.
// On one smooth meridian use the axial normal moments as the known
// divergence data. n_z ds = dr du eliminates the auxiliary column.
// The resulting Schwartz system is triangular, with no fit of geometry.
Poly meridian(Real dr,Real dz,Real dd,unsigned degree,unsigned extra){
    const auto L=degree+extra;
    Poly n(L+1),s(L+1);
    const Real A=dr*dr+dz*dz,B=4*dz*dd,C=4*dd*dd;
    // 2 (A+Bu+Cu^2)n' + (B+2Cu)n = 0
    n[0]=dr/std::sqrt(A);
    for(unsigned j=1;j<=L;++j){
        const auto prev=j==1?0:n[j-2];
        n[j]=-((2*j-1)*B*n[j-1]+2*(j-1)*C*prev)/(2*j*A);
    }
    for(unsigned k=L+1;k-->0;){
        Real value=dr*even(k);
        for(unsigned j=1;j<=L-k;++j)value-=n[j]*s[k+j];
        s[k]=value/n[0];
    }
    return s;
}

struct Slice {
    Real dr,dz,dd;
    Poly ds;
    // Evaluate a polynomial against scalar and oriented meridional measures.
    std::array<Real,3> integrate(const Poly& p,int sign)const{
        std::array<Real,3> m{};
        for(unsigned j=0;j<p.size();++j){
            m[0]+=p[j]*ds[j];
            m[1]-=sign*p[j]*(dz*even(j)+2*dd*even(j+1));
            m[2]+=sign*p[j]*dr*even(j);
        }
        return m;
    }
};

Poly multiply(const Poly& a,Real c,Real b,Real q=0){
    Poly result(a.size()+(q?2:1));
    for(std::size_t i=0;i<a.size();++i){
        result[i]+=c*a[i];
        result[i+1]+=b*a[i];
        if(q)result[i+2]+=q*a[i];
    }
    return result;
}

// After fixing the meridian the angular integrand is a trigonometric
// polynomial of frequency <= degree+1. On the unit interval Gauss error
// is bounded by (n!)^4 omega^(2n) / ((2n+1) ((2n)!)^3), times the sum
// of the absolute Fourier coefficients. Choose the rule before evaluating.
unsigned angular_order(Real width,unsigned degree){
    const auto omega=width*(degree+1);
    // A sine or cosine varies by at least width^2/(2 pi^2) on a
    // subarc. Allow for cancellation in powers centred on the face,
    // particularly for high orders on very narrow sectors.
    const Real target=1e-19L*std::pow(width*width/80,degree);
    Real bound=1;
    for(unsigned n=1;n<=20;++n){
        const Real odd=2*n-1;
        bound*=omega*omega*n/(8*odd*odd*(2*n+1));
        if((n==4||n==6||n==8||n==10||n==12||n==16||n==20)&&n>=degree+2&&bound<=target)return n;
    }
    return 24;
}

struct Rotation {
    MomentWork& w;
    const Revolution& g;
    MomentBlock& block;
    std::vector<Row>& out;
    std::size_t leaves=1;

    void add(Real t,Real h,unsigned depth){
        const Real local=g.r0+t*(g.r1-g.r0),r=g.radial_origin+local;
        const Real z=g.z0+t*(g.z1-g.z0)+g.bend*t*(1-t);
        const Real dr=(g.r1-g.r0)*h,dz=(g.z1-g.z0+g.bend*(1-2*t))*h,dd=-g.bend*h*h;
        const unsigned degree=2*block.degree+1;
        const Real speed=std::hypot(dr,dz);
        if(!(speed>0)||!(g.high>g.low))throw integration::MissingSupport("empty rotation interval");
        Slice slice{dr,dz,dd,Poly(degree+1)};
        if(!dd){
            for(unsigned i=0;i<=degree;++i)slice.ds[i]=speed*even(i);
        }else{
            if(!dr)throw integration::MissingSupport("height chart has no radial width");
            // A bound on the variation in the tangent controls the Taylor radius.
            Real error=1;
            if(2*std::abs(dd)<=.25L*speed){
                slice.ds=meridian(dr,dz,dd,degree,12);
                const auto lower=meridian(dr,dz,dd,degree,8);
                ++w.report.recurrence_solves;
                error=0;
                for(unsigned j=0;j<=degree;++j)
                    error=std::max(error,std::abs(lower[j]-slice.ds[j])/speed);
                // Independent direct checks for every meridian moment.
                Poly check(degree+1);
                for(auto [s,weight]:gauss(24)){
                    w.point();
                    const Real u=2*s-1;
                    Real value=2*weight*std::hypot(dr,dz+2*dd*u);
                    for(auto& q:check){q+=value;value*=u;}
                }
                for(unsigned j=0;j<=degree;++j)
                    error=std::max(error,std::abs(check[j]-slice.ds[j])/speed);
            }
            if(error>w.request.tolerance/16){
                if(depth>=w.request.maximum_depth||leaves>=w.request.maximum_leaves)
                    reject("MOMENT_ACCURACY","meridian subdivision limit reached",w.location);
                ++leaves;++w.report.subdivisions;
                add(t-h/2,h/2,depth+1);add(t+h/2,h/2,depth+1);
                return;
            }
            block.area_error+=error*speed*(r+std::abs(dr))*(g.high-g.low);
        }

        // Integrate RZ polynomials once, including r from the metric. Angular
        // factors are combined afterwards, even when the field varies with phi.
        const unsigned p=block.degree;
        const bool rz=block.dim==2;
        const auto& center=block.center;
        std::vector<std::array<Real,3>> values(terms(2,p));
        Poly radial{r,dr};
        for(unsigned i=0;i<=p;++i){
            auto integrand=radial;
            for(unsigned k=0;k<=p-i;++k){
                values[offset(2,{i,k,0})]=slice.integrate(integrand,g.sign);
                integrand=multiply(integrand,(g.axial_origin-center[rz?1:2])+z,dz,dd);
            }
            radial=multiply(radial,rz?(g.radial_origin-center[0])+local:0,dr);
        }
        const Real width=g.high-g.low;
        if(rz){
            for(std::size_t j=0;j<values.size();++j){
                out[j][0]+=width*values[j][0];
                out[j][1]+=width*values[j][1];
                out[j][3]+=width*values[j][2];
            }
            return;
        }
        const auto sections=static_cast<unsigned>(std::ceil(width/(std::acos(-1.L)/2)));
        const auto& rule=gauss(angular_order(width/sections,p));
        for(unsigned part=0;part<sections;++part)for(auto [s,weight]:rule){
            w.point();
            const Real phi=g.low+width*(part+s)/sections;
            const Real x=std::cos(phi),y=std::sin(phi);
            const Real factor=width*weight/sections;
            // Multiplication by a linear factor increases the degree by one.
            // Reuse these short polynomials in the innermost angular loop.
            auto next=[](auto& q,unsigned n,Real a,Real b){
                for(unsigned i=n+1;i>0;--i)q[i]=a*q[i]+b*q[i-1];
                q[0]*=a;
            };
            std::array<Real,10> px{1};
            for(unsigned a=0;a<=p;++a){
                auto xy=px;
                for(unsigned b=0;b<=p-a;++b){
                    for(unsigned k=0;k<=p-a-b;++k){
                        auto& v=out[offset(3,{a,b,k})];
                        for(unsigned i=0;i<=a+b;++i){
                            const Real f=factor*xy[i];
                            const auto& m=values[offset(2,{i,k,0})];
                            v[0]+=f*m[0];v[1]+=f*x*m[1];v[2]+=f*y*m[1];v[3]+=f*m[2];
                        }
                    }
                    if(a+b<p)next(xy,a+b,r*y-center[1],y);
                }
                if(a<p)next(px,a,r*x-center[0],x);
            }
        }
    }
};
}
void append_revolution(MomentWork& w,const integration::Revolution& g,MomentBlock& b,std::vector<Row>& sum){
    w.workspace(sum.size()*sizeof(Row)+terms(2,b.degree)*sizeof(Vec)+
        sizeof(Real)*16*(2*b.degree+14));
    const auto z=b.center[b.dim-1]-g.axial_origin;
    const auto r=b.center[0]-g.radial_origin;
    const auto radial=b.dim==2?std::max(std::abs(g.r0-r),std::abs(g.r1-r)):
        g.radial_origin+std::max(g.r0,g.r1)+std::hypot(b.center[0],b.center[1]);
    b.radius=std::max({Real(b.radius),radial,std::max(std::abs(g.z0-z),std::abs(g.z1-z))+std::abs(g.bend)/4});
    Rotation{w,g,b,sum}.add(.5L,.5L,0);
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-12-26 21:41 +0800 | Kunpeng Zhong | create (Codex-assisted)
