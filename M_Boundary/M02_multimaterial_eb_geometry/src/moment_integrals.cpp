// SPDX-License-Identifier: GPL-3.0-only
#include "moments_detail.hpp"
#include <exception>
#include <limits>

namespace algoplasma::geometry::implicit::detail {
using namespace integration;

MomentEnvironment::MomentEnvironment(){
    // A failed feholdexcept can already have cleared the caller's flags.
    // Capture the original state before the first mutating operation.
    if(std::fegetenv(&saved_)!=0)
        reject("MOMENT_ENVIRONMENT","cannot save floating-point context","moments");
    // Reset x87 precision and denormal handling as well as rounding before
    // computing or reusing the shared Gauss nodes.
    std::fenv_t held;
    if(std::feholdexcept(&held)!=0||std::fesetenv(FE_DFL_ENV)!=0||std::fegetround()!=FE_TONEAREST){
        if(std::fesetenv(&saved_)!=0)std::terminate();
        reject("MOMENT_ENVIRONMENT","cannot establish nearest rounding","moments");
    }
}
MomentEnvironment::~MomentEnvironment(){
    if(std::fesetenv(&saved_)!=0)std::terminate();
}

MomentWork::MomentWork(const MomentRequest& r):request(r){
    if((!r.xyz&&!r.rz)||!std::isfinite(r.tolerance)||r.tolerance<1e-14||r.tolerance>=1||
       r.maximum_depth>40||!r.maximum_leaves)
        reject("MOMENT_REQUEST","invalid family, tolerance or subdivision limit",location);
    families([&](unsigned,unsigned,MomentDegrees p){
        if(std::max({p.volume,p.area,p.normal})>8)
            reject("MOMENT_DEGREE","supported requested degrees are 0 through 8",location);
    });
}
void MomentWork::charge(std::size_t bytes){
    workspace(bytes);
    report.storage_bytes+=bytes;
}
void MomentWork::workspace(std::size_t bytes){
    if(chart_workspace>request.maximum_bytes-report.storage_bytes||
       bytes>request.maximum_bytes-report.storage_bytes-chart_workspace)
        reject("MOMENT_BUDGET","moment storage limit reached",location);
    report.peak_bytes=std::max(report.peak_bytes,report.storage_bytes+chart_workspace+bytes);
}
void MomentWork::point(){
    if(report.mapping_points>=request.maximum_points)
        reject("MOMENT_BUDGET","mapping point limit reached",location);
    ++report.mapping_points;
}

namespace {
std::vector<std::pair<Real,Real>> rule(unsigned n){
    std::vector<std::pair<Real,Real>> out(n);
    for(unsigned k=0;k<(n+1)/2;++k){
        Real x=std::cos(std::acos(-1.L)*(k+.75L)/(n+.5L)),derivative=0;
        for(unsigned l=0;l<32;++l){
            Real a=1,b=x;
            for(unsigned i=2;i<=n;++i){
                const Real c=((2*i-1)*x*b-(i-1)*a)/i;
                a=b;b=c;
            }
            derivative=n*(a-x*b)/(1-x*x);
            const auto step=b/derivative;
            x-=step;
            if(std::abs(step)<=4*std::numeric_limits<Real>::epsilon())break;
        }
        const Real w=1/((1-x*x)*derivative*derivative);
        out[k]={(1-x)/2,w};
        out[n-1-k]={(1+x)/2,w};
    }
    return out;
}
}
const std::vector<std::pair<Real,Real>>& gauss(unsigned n){
    static const auto two=rule(2),three=rule(3),four=rule(4),five=rule(5);
    if(n<6)return n<=2?two:n==3?three:n==4?four:five;
    static const auto small=rule(6),medium=rule(12),large=rule(24);
    static const auto eight=rule(8),ten=rule(10),sixteen=rule(16),twenty=rule(20);
    if(n==8||n==10)return n==8?eight:ten;
    if(n==16||n==20)return n==16?sixteen:twenty;
    return n==6?small:n==12?medium:large;
}

namespace {
using Rows=std::vector<Row>;
void consistent(MomentWork&,const MomentPair&);
struct Box {Real u,v,h,k;};

void project(Metric& m){
    const auto r=std::hypot(m.x[0],m.x[1]);
    if(!(r>0))throw MissingSupport("no cylindrical frame at a positive-weight axis point");
    const auto c=m.x[0]/r,s=m.x[1]/r;
    m.x={r,m.x[2],0};
    const auto n=m.normal;
    m.normal={c*n[0]+s*n[1],c*n[1]-s*n[0],n[2]};
}

// For a height graph the three projected normal moments N are already
// known. Eliminate the auxiliary volume before the descending solve.
// At each degree the column is n0 (unit norm), so its thin QR is (n0,1).
// Contract the triangular inverse along a ray from the patch centre.
// Products of homogeneous Taylor terms commute with integration. This
// evaluates all three-variable moments without storing a dense high-order jet.
struct HeightSeries {
    Vec g;
    Real norm2;
    static Vec gradient(const Vec& n){
        if(!n[2])throw MissingSupport("height chart has zero projected density");
        return {n[0]/n[2],n[1]/n[2],1};
    }
    explicit HeightSeries(const Vec& n):g(gradient(n)),norm2(1+g[0]*g[0]+g[1]*g[1]){}

    Real solve(const Vec& normal,Real area,unsigned p,std::array<Real,10>& density)const{
        const auto v=gradient(normal);
        const Real dx=v[0]-g[0],dy=v[1]-g[1];
        const Real b=(dx*g[0]+dy*g[1])/norm2,d=(dx*dx+dy*dy)/norm2;
        // Outside the local Taylor disk, force refinement even if two
        // quadrature orders happen to agree.
        if(!(d<=.16L)){density.fill(area);return area;}
        const Real projected=std::abs(normal[2])*std::sqrt(norm2)*(1+b);
        // 1/(n0.n(t)) = sqrt(1+2bt+dt^2)/(1+bt).
        // A term of degree q can use L-q orders of the same inverse.
        Real prior=0,current=1,inverse=1,sum=1,error=0;
        const int L=int(p)+12;
        for(int j=1;j<=L;++j){
            const Real next=((3-2*j)*b*current+(3-j)*d*prior)/j;
            prior=current;current=next;
            inverse=next-b*inverse;
            sum+=inverse;
            if(j>=12){
                density[L-j]=projected*sum;
                error=std::max(error,std::abs(density[L-j]-area));
            }
        }
        return error;
    }
};

// Face estimates are also used by a directional divergence primitive.
// Record the defect after multiplying by the matching coordinate, instead
// of multiplying the worst normal defect by the widest side of a thin cell.
struct NormalDefect {
    Vec component{};
    Real flux=0;
    void include(unsigned dim,const Power& a,unsigned k,Real error,Real radius){
        component[k]=std::max(component[k],error);
        if(dim==3?a[k]!=0:k==2&&a[1])flux=std::max(flux,error*radius);
    }
    void add(MomentBlock& b)const{
        for(int k=0;k<3;++k)b.normal_error[k]+=component[k];
        b.flux_error+=flux;
    }
};
struct ChartIntegral {
    MomentWork& w;
    const Chart& chart;
    MomentBlock& block;
    std::size_t leaves=1;

    Rows evaluate(Box b,unsigned order,Real& radius,Real* truncation=nullptr){
        Rows sum(block.scalar.size());
        std::optional<HeightSeries> series;
        if(chart.quadratic_height&&truncation){
            w.point();
            series.emplace(chart.map(b.u+b.h/2,b.v+b.k/2).normal);
            ++w.report.recurrence_solves;
        }
        const auto& nodes=gauss(order);
        const auto& column=chart.rule==Chart::Rule::LinearFiber?gauss(Chart::fiber_order(block.degree)):
                           chart.rule==Chart::Rule::AffineFiber?gauss(Chart::polynomial_order(block.degree)):nodes;
        for(auto [s,ws]:nodes)for(auto [t,wt]:column){
            w.point();
            auto m=chart.map(b.u+s*b.h,b.v+t*b.k);
            if(block.dim==2&&chart.ray){
                const auto [r,c,s]=*chart.ray;
                const auto& p=m.x;
                const Vec x{(r-block.center[0])+c*p[0]+s*p[1],p[2],0};
                const auto n=m.normal;
                m={x,{c*n[0]+s*n[1],c*n[1]-s*n[0],n[2]}};
            }else if(block.dim==2){
                for(int i=0;i<2;++i)m.x[i]+=chart.origin[i]+chart.residual[i];
                project(m);
            }
            const auto& n=m.normal;
            const Real area=std::hypot(n[0],n[1],n[2]);
            if(!std::isfinite(area))reject("MOMENT_RANGE","invalid surface density",w.location);
            Real p[3][10]{};
            for(unsigned i=0;i<3;++i){
                const auto x=block.dim==2?(i==1?(chart.origin[2]-block.center[1])+(chart.residual[2]+m.x[1]):
                    chart.ray?m.x[i]:m.x[i]-block.center[i]):(chart.origin[i]-block.center[i])+(chart.residual[i]+m.x[i]);
                radius=std::max(radius,std::abs(x));
                p[i][0]=1;
                for(unsigned q=1;q<=block.degree;++q)p[i][q]=p[i][q-1]*x;
            }
            const Real weight=ws*wt*b.h*b.k;
            std::array<Real,10> density{};
            if(series)*truncation+=weight*series->solve(n,area,block.degree,density);
            powers(block.dim,block.degree,[&](Power a,std::size_t j){
                const Real x=weight*p[0][a[0]]*p[1][a[1]]*p[2][a[2]];
                auto& y=sum[j];
                y[0]+=x*(series?density[a[0]+a[1]+a[2]]:area);
                for(unsigned i=0;i<3;++i)y[i+1]+=x*n[i];
            });
        }
        return sum;
    }
    struct Leaf {
        Box box;
        unsigned depth;
        Rows value;
        Real error;
        NormalDefect normal;
        bool operator<(const Leaf& other)const{return error<other.error;}
    };
    void add(Rows& total){
        Real radius=0;
        auto append=[&](const Rows& values,int factor){
            for(std::size_t j=0;j<total.size();++j)
                for(unsigned k=0;k<4;++k)total[j][k]+=factor*chart.weight*values[j][k];
        };
        if(chart.polynomial){
            w.workspace(2*total.size()*sizeof(Row));
            // Bilinear coordinates, affine signed density. The integrand
            // has degree at most degree+1 in either variable separately.
            auto v=evaluate({0,0,1,1},Chart::polynomial_order(block.degree),radius);
            block.radius=std::max(radius,Real(block.radius));
            append(v,1);return;
        }
        // A chart can be integrable at a corner while the local relative
        // quadrature error there stays constant under bisection. Control the
        // sum of absolute defects, scaled once on the entire bounded patch.
        std::vector<Leaf> heap;
        Real measure=0,error=0;
        auto insert=[&](Box b,unsigned depth){
            // Include the running sum, both orders, the popped parent and
            // the backing array during a possible heap reallocation.
            w.workspace((heap.size()+4)*total.size()*sizeof(Row)+
                        (3*heap.capacity()+1)*sizeof(Leaf));
            Real extent=0,truncation=0;
            const bool strip=chart.rule!=Chart::Rule::General&&!chart.quadratic_height;
            auto fine=evaluate(b,strip?Chart::fine_order:24,extent,&truncation);
            auto coarse=evaluate(b,strip?Chart::coarse_order:12,extent);
            NormalDefect normal;
            auto estimate=[&]{
                normal={};
                if(!depth)radius=extent;
                if(!(fine[0][0]>0)||!(radius>0))reject("MOMENT_RANGE","degenerate chart",w.location);
                Real defect=truncation;
                powers(block.dim,block.degree,[&](Power p,std::size_t j){
                    Real scale=1;
                    for(unsigned l=0;l<p[0]+p[1]+p[2];++l)scale*=radius;
                    for(int i=0;i<4;++i){
                        const Real e=std::abs(fine[j][i]-coarse[j][i])/scale;
                        defect=std::max(defect,e);
                        if(i)normal.include(block.dim,p,i-1,e,radius);
                    }
                });
                return defect;
            };
            Real defect=estimate();
            if(strip&&defect>fine[0][0]*w.request.tolerance*w.refinement/16){
                coarse=std::move(fine);
                fine=evaluate(b,24,extent);
                defect=estimate();
            }
            measure+=fine[0][0];
            error+=defect;
            heap.push_back({b,depth,std::move(fine),defect,normal});
            std::push_heap(heap.begin(),heap.end());
        };
        insert({0,0,1,1},0);
        // The t column of a fiber rule is polynomial-exact on the whole
        // interval. Only the transverse coordinate needs subdivision.
        const bool fiber=chart.rule==Chart::Rule::LinearFiber||chart.rule==Chart::Rule::AffineFiber;
        const int columns=fiber?1:2;
        while(error>measure*w.request.tolerance*w.refinement/16){
            std::pop_heap(heap.begin(),heap.end());
            auto leaf=std::move(heap.back());
            heap.pop_back();
            if(leaf.depth>=w.request.maximum_depth||leaves+2*columns-1>w.request.maximum_leaves)
                reject("MOMENT_ACCURACY","chart subdivision limit reached",w.location);
            ++w.report.subdivisions;leaves+=2*columns-1;
            measure-=leaf.value[0][0];
            error-=leaf.error;
            const auto b=leaf.box;
            for(int u=0;u<2;++u)for(int v=0;v<columns;++v)
                insert({b.u+u*b.h/2,b.v+v*b.k/columns,b.h/2,b.k/columns},leaf.depth+1);
        }
        block.radius=std::max(Real(block.radius),radius);
        block.area_error+=error;
        for(const auto& leaf:heap){
            leaf.normal.add(block);
            append(leaf.value,1);
        }
    }
};

MomentBlock allocate(MomentWork& w,unsigned dim,MomentDegrees p,bool face,Vec c){
    const unsigned q=face?std::max({p.area,p.normal,p.volume+1}):p.volume;
    const auto count=terms(dim,q);
    w.charge(sizeof(MomentBlock)+count*sizeof(double));
    w.workspace(count*sizeof(Row));
    MomentBlock b{dim,q,p,{},{},{}};
    for(unsigned i=0;i<dim;++i)b.center[i]=double(c[i]);
    b.scalar.resize(count);
    b.face=face;
    return b;
}

void store(MomentWork& w,MomentBlock& b,const Rows& rows){
    if(b.face){
        unsigned columns=0;
        for(int k=0;k<3;++k){
            bool zero=true,same=true,opposite=true;
            for(const auto& row:rows){
                // Store compares the values in the published precision.
                // The error bound below still compares the retained row
                // with each original extended-precision component.
                const double v=double(row[k+1]),area=double(row[0]);
                zero&=v==0;
                same&=v==area;
                opposite&=v==-area;
            }
            b.column[k]=zero?0:same?1:opposite?-1:2+int(columns++);
        }
        w.charge(columns*rows.size()*sizeof(double));
        w.workspace(rows.size()*sizeof(Row));
        b.normal.resize(columns*rows.size());
    }
    Real round_scalar=0;
    NormalDefect round_normal;
    for(std::size_t j=0;j<rows.size();++j){
        for(unsigned i=0;i<(b.face?4u:1u);++i){
            const auto value=double(rows[j][i]);
            if(!std::isfinite(value)||(!value&&rows[j][i]!=0))
                reject("MOMENT_RANGE","moment outside binary64 range",w.location);
            if(!i)b.scalar[j]=value;
            else if(b.column[i-1]>1)b.normal[(b.column[i-1]-2)*rows.size()+j]=value;
        }
    }
    if(!(b.scalar.front()>0))reject("MOMENT_ACCURACY","nonpositive volume or area",w.location);
    powers(b.dim,b.degree,[&](Power a,std::size_t j){
        Real scale=1;
        for(unsigned i=0;i<a[0]+a[1]+a[2];++i)scale*=b.radius;
        if(!(scale>0)||!std::isfinite(scale))
            reject("MOMENT_RANGE","invalid local moment scale",w.location);
        round_scalar=std::max(round_scalar,std::abs(rows[j][0]-b.scalar[j])/scale);
        if(b.face)for(int k=0;k<3;++k)
            round_normal.include(b.dim,a,k,std::abs(rows[j][k+1]-b.component(j,k))/scale,b.radius);
    });
    b.area_error+=round_scalar;
    round_normal.add(b);
    const Real error=std::max(b.area_error,*std::max_element(b.normal_error.begin(),b.normal_error.end()));
    if(!(error<=w.request.tolerance*(b.scalar[0]-b.area_error)))
        reject("MOMENT_ACCURACY","propagated error exceeds requested tolerance",w.location);
    w.report.maximum_estimated_error=std::max(w.report.maximum_estimated_error,
        double(error/(b.scalar[0]-b.area_error)));
    if(b.face){
        const auto n=b.vector(0);
        if(std::hypot(n[0],n[1],n[2])>b.scalar[0]*(1+w.request.tolerance))
            reject("MOMENT_ACCURACY","oriented area exceeds scalar area",w.location);
    }
}

Vec midpoint(MomentWork& w,const Surface& s,unsigned dim){
    if(!s.rotated.empty()){
        const auto& p=s.rotated.front();
        const Real r=p.radial_origin+(p.r0+p.r1)/2,z=p.axial_origin+((p.z0+p.z1)/2+p.bend/4),phi=(p.low+p.high)/2;
        if(dim==2)return {r,z,0};
        if(p.high-p.low>=2*std::acos(-1.L))return {0,0,z};
        return {r*std::cos(phi),r*std::sin(phi),z};
    }
    if(s.charts.empty())throw MissingSupport("no integration charts");
    w.point();
    auto m=s.charts.front().map(.5L,.5L);
    for(unsigned i=0;i<3;++i)m.x[i]=s.charts.front().origin[i]+(s.charts.front().residual[i]+m.x[i]);
    if(dim==2)project(m);
    return m.x;
}
} // namespace

MomentPair integrate(MomentWork& w,const Surface& s){
    if(w.request.rz&&!s.rz)throw MissingSupport("surface has no meridional family");
    ++w.report.integrated_faces;
    MomentPair out;
    w.families([&](unsigned f,unsigned d,MomentDegrees p){
        auto b=allocate(w,d,p,true,midpoint(w,s,d));
        Rows sum(b.scalar.size());
        for(const auto& chart:s.charts)ChartIntegral{w,chart,b}.add(sum);
        for(const auto& part:s.rotated)append_revolution(w,part,b,sum);
        store(w,b,sum);
        out[f]=std::make_shared<const MomentBlock>(std::move(b));
    });
    consistent(w,out);
    return out;
}

MomentPair native(MomentWork& w,const GeometricFaceRef& g,const ImplicitFaceDirection& direction){
    struct ChartScope {
        MomentWork& w;
        ~ChartScope(){w.chart_workspace=0;}
    } scope{w};
    if(auto surface=cylindrical_surface(w,g))return integrate(w,*surface);
    return integrate(w,cartesian_surface(g,direction));
}

namespace {
// Binomial translation precedes any combination of different entities.
void accumulate(Rows& sum,const MomentBlock& src,const std::array<double,3>& c,int sign){
    const bool face=src.face;
    const unsigned d=src.dim,q=src.degree;
    Real shift[3][10][10]{};
    for(unsigned k=0;k<3;++k){
        const auto delta=Real(src.center[k])-c[k];
        shift[k][0][0]=1;
        for(unsigned i=1;i<=q;++i)for(unsigned j=0;j<=i;++j)
            shift[k][i][j]=delta*shift[k][i-1][j]+(j?shift[k][i-1][j-1]:0);
    }
    powers(d,q,[&](Power a,std::size_t i){
        auto& target=sum[i];
        for(unsigned x=0;x<=a[0];++x)for(unsigned y=0;y<=a[1];++y)for(unsigned z=0;z<=a[2];++z){
            const Real factor=shift[0][a[0]][x]*shift[1][a[1]][y]*shift[2][a[2]][z];
            const auto j=offset(d,{x,y,z});
            target[0]+=factor*src.scalar[j];
            if(face)for(unsigned k=0;k<3;++k)target[1+k]+=factor*sign*src.component(j,k);
        }
    });
}
Vec center(const Contributions& parts,unsigned family){
    Vec c{};
    const auto& ref=(*parts.front().moments)[family]->center;
    for(auto p:parts)for(int i=0;i<3;++i)c[i]+=Real((*p.moments)[family]->center[i])-ref[i];
    for(int i=0;i<3;++i)c[i]=ref[i]+c[i]/parts.size();
    return c;
}

// The maximum per-degree defect scales after a binomial shift by at
// most (radius + max|delta|)^degree. Signs never cancel error estimates.
void propagate(MomentBlock& target,const MomentBlock& source,bool recover_volume){
    Real distance=0,shift_error=0;
    for(unsigned i=0;i<source.dim;++i){
        const Real shift=std::abs(Real(source.center[i])-target.center[i]);
        distance=std::max(distance,shift);
        if(source.dim==3||i==1)
            shift_error=std::max(shift_error,shift*source.normal_error[source.dim==2?2:i]);
    }
    target.radius=std::max(Real(target.radius),source.radius+distance);
    // Split (x_i-c_new) into (x_i-c_old) and the centre shift before
    // expanding the other powers. XYZ averages the three primitives with
    // denominator >= 3, while RZ uses only the axial primitive.
    if(recover_volume)target.area_error+=source.flux_error+shift_error;
    else {
        target.area_error+=source.area_error;
        target.flux_error+=source.flux_error+shift_error;
        for(int k=0;k<3;++k)target.normal_error[k]+=source.normal_error[k];
    }
}

void closure(MomentWork& w,const Rows& boundary,const MomentBlock& v){
    const auto d=v.dim;
    powers(d,v.degree+1,[&](Power a,std::size_t j){
        Real scale=boundary[0][0];
        for(unsigned q=0;q<a[0]+a[1]+a[2];++q)scale*=v.radius;
        // Only the axial component has a Cartesian primitive in the RZ family.
        for(unsigned i=d==2?1:0;i<d;++i){
            auto b=a;
            Real expected=0;
            if(a[i]){
                --b[i];
                expected=a[i]*v.scalar[offset(d,b)];
            }
            const auto observed=boundary[j][d==2?3:i+1];
            if(std::abs(observed-expected)>scale*w.request.tolerance*10)
                reject("MOMENT_CLOSURE","divergence mismatch at exponent "+
                    std::to_string(a[0])+","+std::to_string(a[1])+","+std::to_string(a[2]),w.location);
            if(a[0]+a[1]+a[2]==1&&a[i]&&std::abs(observed-expected)>v.scalar[0]*w.request.tolerance*10)
                reject("MOMENT_CLOSURE","directional volumes disagree",w.location);
        }
    });
}
void consistent(MomentWork& w,const MomentPair& data){
    if(data[0]&&data[1]&&std::abs(data[0]->scalar[0]-data[1]->scalar[0])>
       w.request.tolerance*data[0]->scalar[0])
        reject("MOMENT_ACCURACY","inconsistent XYZ and RZ measures",w.location);
}
}

MomentPair aggregate(MomentWork& w,const Contributions& parts,bool face){
    if(parts.empty())throw MissingSupport("empty source list");
    if(face)++w.report.inherited_faces;else ++w.report.inherited_volumes;
    if(parts.size()==1&&parts.front().sign==1)return *parts.front().moments;
    MomentPair result;
    w.families([&](unsigned f,unsigned d,MomentDegrees p){
        auto b=allocate(w,d,p,face,center(parts,f));
        Rows sum(b.scalar.size());
        for(auto part:parts){
            const auto& src=*(*part.moments)[f];
            propagate(b,src,false);
            accumulate(sum,src,b.center,part.sign);
        }
        store(w,b,sum);
        result[f]=std::make_shared<const MomentBlock>(std::move(b));
    });
    consistent(w,result);
    return result;
}

MomentPair recover(MomentWork& w,const Contributions& parts){
    if(parts.empty())throw MissingSupport("no fragment boundary");
    MomentPair out;
    w.families([&](unsigned f,unsigned d,MomentDegrees p){
        auto b=allocate(w,d,p,false,center(parts,f));
        w.workspace(((*parts.front().moments)[f]->scalar.size()+b.scalar.size())*sizeof(Row));
        Rows boundary((*parts.front().moments)[f]->scalar.size()),sum(b.scalar.size());
        for(auto part:parts){
            const auto& src=*(*part.moments)[f];
            propagate(b,src,true);
            accumulate(boundary,src,b.center,part.sign);
        }
        powers(d,p.volume,[&](Power a,std::size_t j){
            // Divergence of (x-c)^a (x-c), or its axial primitive in RZ.
            for(unsigned axis=d==2?1:0;axis<d;++axis){
                ++a[axis];
                sum[j][0]+=boundary[offset(d,a)][d==2?3:axis+1];
                --a[axis];
            }
            sum[j][0]/=d==2?a[1]+1:a[0]+a[1]+a[2]+3;
        });
        store(w,b,sum);
        closure(w,boundary,b);
        out[f]=std::make_shared<const MomentBlock>(std::move(b));
    });
    consistent(w,out);
    return out;
}

void check_closure(MomentWork& w,const Contributions& parts,const MomentPair& value){
    if(parts.empty())throw MissingSupport("empty inherited shell");
    w.families([&](unsigned f,unsigned,MomentDegrees){
        w.workspace((*parts.front().moments)[f]->scalar.size()*sizeof(Row));
        Rows boundary((*parts.front().moments)[f]->scalar.size());
        for(auto part:parts)accumulate(boundary,*(*part.moments)[f],value[f]->center,part.sign);
        closure(w,boundary,*value[f]);
    });
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-12-27 14:14 +0800 | Kunpeng Zhong | create (Codex-assisted)
