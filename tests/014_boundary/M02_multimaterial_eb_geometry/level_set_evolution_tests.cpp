// SPDX-License-Identifier: GPL-3.0-only
#include "moment_cases.hpp"
#include <algoplasma/geometry/level_set_projection.hpp>
#include <algoplasma/geometry/level_set_change.hpp>
#include <algoplasma/geometry/topology_resources.hpp>
#include <algorithm>
#include <chrono>
#include <iomanip>
#include <map>
#include <numeric>
#include <sstream>

namespace {
using namespace moment_cases;
using Clock=std::chrono::steady_clock;
using Bank=PreparedMoments<MaterialConnectivity>;

MaterialTopologyRequest lattice(int n,const std::string& epoch){
    auto grid=cube().grid;
    for(auto& axis:grid.edges){
        axis.clear();
        for(int i=0;i<=n;++i){
            std::ostringstream text;
            text<<std::fixed<<std::setprecision(12)<<static_cast<double>(i)/n;
            axis.push_back(text.str());
        }
    }
    return take(make_topology_request(grid,epoch,epoch,TopologyRoute::Connectivity));
}

void steps(){
    auto r=cube();
    r.grid.edges[2]={"0",".5","1"};
    auto initial=take(project_level_set(definition("z-.25"),r));
    auto old=take(build_material_topology(initial.field,r,ConnectivityOnly{}));
    const auto active=take(prepare_moments(old));
    const auto volume=[](const Bank& m){
        const auto list=m.topology().fragments_at({0,0,0});
        for(std::size_t i=0;i<list.size();++i)if(list[i].material.value=="low")
            return take(take(m.volume(list[i].address)).at({}));
        throw std::runtime_error("missing first layer");
    };
    near(volume(active),.25);
    auto field=initial.field;
    r.geometry_version=field.geometry_version="step";
    for(double& v:field.values)v*=2;
    auto candidate=take(build_material_topology(field,r,ConnectivityOnly{}));
    auto info=take(compare_level_sets(old,candidate,r.budget));
    expect(info.displacement_bound==0&&info.changed_node_signs==0,"positive rescaling moved the wall");
    expect(!compare_level_sets(old,old,r.budget),"same version accepted");
    auto cap=r.budget;cap.maximum_comparisons=0;
    expect(!compare_level_sets(old,candidate,cap),"ignored comparison budget");
    // A sign-preserving redistancing perturbation can move the piecewise
    // linear interface. Its new moments must be computed on the new graph.
    for(double& v:field.values)if(v<0)v*=3;
    candidate=take(build_material_topology(field,r,ConnectivityOnly{}));
    info=take(compare_level_sets(old,candidate,r.budget));
    expect(info.displacement_bound&&*info.displacement_bound>=.125&&
           *info.displacement_bound<=.375&&info.changed_node_signs==0,"lost a moving cut on a diagonal");
    near(volume(take(prepare_moments(candidate))),.375);
    field.values=initial.field.values;
    for(double& v:field.values)v-=.375;
    candidate=take(build_material_topology(field,r,ConnectivityOnly{}));
    info=take(compare_level_sets(old,candidate,r.budget));
    expect(info.changed_node_signs==4&&!info.displacement_bound,"translation across a physical wall");
    MomentRequest tight;tight.maximum_bytes=1;
    expect(!prepare_moments(candidate,tight),"moment failure was ignored");
    near(volume(active),.25);
    near(volume(take(prepare_moments(candidate))),.5);
    field.source={"other"};
    expect(!compare_level_sets(old,take(build_material_topology(field,r,ConnectivityOnly{})),r.budget),
           "different physical source");
    field.values.assign(field.values.size(),0);
    expect(!build_material_topology(field,r,ConnectivityOnly{}),"plateau accepted");
    near(volume(active),.25);
}

struct Metrics {
    double v=0,mx=0,xx=0,a=0,nx=0,nxx=0,ax=0;
};
Metrics measure(const Bank& m,int n){
    const auto& graph=m.topology();
    Metrics out;
    for(int i=0;i<n;++i)for(int j=0;j<n;++j)for(int k=0;k<n;++k){
        const auto list=graph.fragments_at({i,j,k});
        for(std::size_t l=0;l<list.size();++l)if(list[l].material.value=="low"){
            const auto volume=take(m.volume(list[l].address));
            out.v+=take(volume.at({}));
            out.mx+=first(volume,0);out.xx+=second(volume,0);
        }
    }
    graph.for_each_face([&](const auto& f){
        if(f.role!=g::FaceRole::MaterialInterface)return;
        const auto face=take(m.face(f.key));
        const auto x=face.center()[0];
        const auto a=take(face.area({}));
        out.a+=a;
        out.ax+=take(face.area({1,0,0}))+x*a;
        out.nx+=normal_xx(face);
        out.nxx+=take(face.normal({2,0,0}))[0]+2*x*take(face.normal({1,0,0}))[0]+
                 x*x*take(face.normal({}))[0];
    });
    near(out.nx,out.v,1,1e-11);
    near(out.nxx,2*out.mx,1,1e-11);
    return out;
}

constexpr double radius=.234375;
constexpr double cx=.4375,cy=.46875,cz=.53125;
double square(double x){return x*x;}
double distance(double x,double y,double z){
    return std::sqrt(square(x-cx)+square(y-cy)+square(z-cz))-radius;
}

// Independent test driver. One-way advection uses the centered
// Lax-Wendroff update. The test polynomial also supplies exact inflow
// and outflow ghost values. No cut information enters either stencil.
void advance(std::vector<double>& v,int n,bool expand){
    const int stride=n+1,plane=stride*stride;
    const double h=1./n,courant=.25;
    const int steps=n/4;
    auto next=v;
    for(int step=0;step<steps;++step){
        for(int i=0;i<=n;++i)for(int j=0;j<=n;++j)for(int k=0;k<=n;++k){
            const int row=i*plane+j*stride+k;
            if(!expand){
                const auto ghost=[&](int l){
                    return square(l*h-cx-step*courant*h)+square(j*h-cy)+square(k*h-cz)-square(radius);
                };
                const auto left=i?v[row-plane]:ghost(-1);
                const auto right=i<n?v[row+plane]:ghost(n+1);
                next[row]=v[row]-.5*courant*(right-left)+.5*square(courant)*(right-2*v[row]+left);
            }else if(i==0||j==0||k==0||i==n||j==n||k==n){
                next[row]=distance(i*h,j*h,k*h)-(step+1)*courant*h;
            }else{
                // Godunov Hamiltonian for constant positive normal speed.
                double norm=0;
                for(int shift:{1,stride,plane}){
                    const auto up=std::max(v[row]-v[row-shift],0.);
                    const auto down=std::min(v[row+shift]-v[row],0.);
                    norm+=std::max(square(up),square(down));
                }
                next[row]=v[row]-courant*std::sqrt(norm);
            }
        }
        v.swap(next);
    }
}
// Stationary control and a deliberately uncorrected Eikonal update. The
// initial field is twice the signed distance, so a constant rescaling is
// an exact, independently known redistancing that preserves every cut.
void redistance(int n){
    auto r=lattice(n,"stationary");
    NodalLevelSet field;
    field.grid_id=r.grid.id;field.grid_version=r.grid.version;
    field.geometry_version=r.geometry_version;field.negative={"low"};field.positive={"high"};
    const double h=1./n;
    for(int i=0;i<=n;++i)for(int j=0;j<=n;++j)for(int k=0;k<=n;++k)
        field.values.push_back(2*distance(i*h,j*h,k*h));
    const auto old=take(build_material_topology(field,r,ConnectivityOnly{}));
    const auto initial=measure(take(prepare_moments(old)),n);
    const auto input=field.values;
    const auto check=[&](const std::string& label){
        field.geometry_version=r.geometry_version=r.version=label;
        const auto graph=take(build_material_topology(field,r,ConnectivityOnly{}));
        const auto change=take(compare_level_sets(old,graph,r.budget));
        const auto result=measure(take(prepare_moments(graph)),n);
        const auto dv=result.v/initial.v-1,da=result.a/initial.a-1;
        if(label=="scale"){
            expect(change.changed_node_signs==0&&change.displacement_bound==0,
                   "exact redistancing moved the interface");
            near(dv,0.,1);near(da,0.,1);
        }else{
            expect(change.changed_node_signs||change.displacement_bound.value_or(0.)>0,
                   "undetected drift in a stationary test");
            expect(std::abs(dv)>1.e-9,"stationary negative control lost its volume signal");
        }
        std::cout<<n<<','<<label<<','<<change.changed_node_signs<<',';
        if(change.displacement_bound)std::cout<<*change.displacement_bound;
        std::cout<<','<<dv<<','<<da<<'\n';
    };
    std::cout<<"n,method,changed,bound_m,relative_dV,relative_dA\n"<<std::setprecision(12);
    for(auto& value:field.values)value*=.5;
    check("scale");
    field.values=input;
    // Frozen smoothed sign, one-sided Godunov Hamiltonian, dtau=h/4.
    // Keep the exterior boundary fixed. No subcell anchoring or clipping.
    const int side=n+1,plane=side*side;
    auto next=input;
    for(int step=0;step<8;++step){
        const auto& v=field.values;
        for(int i=1;i<n;++i)for(int j=1;j<n;++j)for(int k=1;k<n;++k){
            const int q=i*plane+j*side+k;
            const double s=input[q]/std::hypot(input[q],2*h);
            const double direction=s<0?-1.:1.;
            double norm=0;
            for(int d:{1,side,plane}){
                const auto left=std::max(0.,direction*(v[q]-v[q-d]));
                const auto right=std::max(0.,direction*(v[q]-v[q+d]));
                norm+=std::max(square(left),square(right));
            }
            next[q]=v[q]-.25*s*(std::sqrt(norm)-h);
        }
        field.values.swap(next);
    }
    check("unanchored");
}
// Connectivity oracle for two expanding balls. Count only paths through
// actual ordinary faces, never through a point of contact.
std::size_t components(const MaterialConnectivity& graph,int n){
    using Key=std::pair<ConnectivityIndex,std::size_t>;
    std::map<Key,std::size_t> index;
    for(int i=0;i<n;++i)for(int j=0;j<n;++j)for(int k=0;k<n;++k){
        const auto cells=graph.fragments_at({i,j,k});
        for(std::size_t l=0;l<cells.size();++l)if(cells[l].material.value=="low")
            index.emplace(Key{cells[l].address.cell,l},index.size());
    }
    std::vector<std::size_t> parent(index.size());
    std::iota(parent.begin(),parent.end(),0);
    const auto root=[&](std::size_t i){
        while(parent[i]!=i){parent[i]=parent[parent[i]];i=parent[i];}
        return i;
    };
    auto count=index.size();
    graph.for_each_face([&](const auto& face){
        if(face.role!=g::FaceRole::OrdinaryChannel)return;
        const auto& a=*face.sides[0];
        const auto& b=*face.sides[1];
        const auto first=index.find({a.cell,a.local});
        if(first==index.end())return;
        const auto i=root(first->second),j=root(index.at({b.cell,b.local}));
        if(i!=j){parent[i]=j;--count;}
    });
    return count;
}
void merger(int n){
    auto request=lattice(n,"balls");
    NodalLevelSet f;
    f.grid_id=request.grid.id;f.grid_version=request.grid.version;
    f.negative={"low"};f.positive={"high"};
    // Uniform normal growth is an exact offset of the union distance.
    constexpr double separation=.375;
    std::optional<MaterialConnectivity> previous;
    for(int frame=0;frame<=2;++frame){
        const double r=.15625+frame*.03125;
        f.geometry_version=request.geometry_version=std::to_string(frame);
        request.version="balls-"+std::to_string(frame);
        f.values.clear();
        for(int i=0;i<=n;++i)for(int j=0;j<=n;++j)for(int k=0;k<=n;++k){
            const auto x=std::abs(double(i)/n-.5)-separation/2;
            f.values.push_back(std::sqrt(x*x+square(double(j)/n-.5)+square(double(k)/n-.5))-r);
        }
        auto graph=take(build_material_topology(f,request,ConnectivityOnly{}));
        if(previous)expect(!take(compare_level_sets(*previous,graph,request.budget)).displacement_bound,
                           "changed sign patterns do not supply a displacement certificate");
        const auto count=components(graph,n);
        expect(count==(frame<2?2u:1u),"contact merged early or positive-area opening lost");
        const auto actual=measure(take(prepare_moments(graph)),n);
        const auto height=std::max(0.,r-separation/2);
        const auto volume=8*pi*r*r*r/3-2*pi*height*height*(r-height/3);
        const auto area=8*pi*r*r-4*pi*r*height;
        const auto dv=std::abs(actual.v/volume-1),da=std::abs(actual.a/area-1);
        expect(dv<.12&&da<.12,"two-ball reference");
        std::cout<<n<<','<<frame<<','<<r<<','<<count<<','<<dv<<','<<da<<'\n';
        previous=std::move(graph);
    }
}

struct Errors {double v,a,xx;};
Errors trial(int n,bool expand,bool exact_motion=false,const MomentRequest& limits={}){
    auto request=lattice(n,"initial");
    const auto start=Clock::now();
    NodalLevelSet field;
    std::size_t unproved=0;
    if(!expand){
        const auto f=definition("(x-.4375)^2+(y-.46875)^2+(z-.53125)^2-.234375^2");
        // Count all unresolved initial cells. The manufactured spherical
        // reference independently checks the spatial approximation.
        auto init=take(project_level_set(f,request,{1.6/(n*n),n==8}));
        for(const auto& p:init.cells)unproved+=p.proof==ProjectionProof::Unresolved;
        field=std::move(init.field);
    }else{
        field.grid_id=request.grid.id;field.grid_version=request.grid.version;
        field.geometry_version=request.geometry_version;field.negative={"low"};field.positive={"high"};
        for(int i=0;i<=n;++i)for(int j=0;j<=n;++j)for(int k=0;k<=n;++k)
            field.values.push_back(distance(double(i)/n,double(j)/n,double(k)/n));
    }
    const auto ready=Clock::now();
    const auto old=take(build_material_topology(field,request,ConnectivityOnly{}));
    const auto initial=measure(take(prepare_moments(old,limits)),n);
    const auto before=Clock::now();
    if(exact_motion){
        // A translated distance value at every node gives an independent
        // spatial-only control at the same final radius.
        for(double& x:field.values)x-=.0625;
    }else advance(field.values,n,expand);
    request.geometry_version=field.geometry_version="advanced";
    request.version="graph-1";
    const auto advanced=Clock::now();
    const auto graph=take(build_material_topology(field,request,ConnectivityOnly{}));
    const auto built=Clock::now();
    const auto comparison=take(compare_level_sets(old,graph,request.budget));
    expect(comparison.changed_node_signs>0&&!comparison.displacement_bound,"a moving surface crosses nodes");
    const auto checked=Clock::now();
    const auto moments=take(prepare_moments(graph,limits));
    const auto prepared=Clock::now();
    const auto out=measure(moments,n);
    const double center=expand?cx:cx+.0625;
    const double r=expand?radius+.0625:radius;
    const double a=4*pi*r*r,v=a*r/3,xx=v*(square(center)+square(r)/5);
    const double original=4*pi*radius*radius*radius/3;
    const auto relative=[](double x,double y){return std::abs(x/y-1);};
    const auto ms=[](auto a,auto b){return std::chrono::duration<double,std::milli>(b-a).count();};
    const auto& stats=moments.report();
    std::cout<<std::setprecision(12)<<(exact_motion?"spatial":expand?"normal":"transport")<<','<<n<<','<<unproved<<','
             <<comparison.changed_node_signs<<','<<relative(initial.v,original)<<','
             <<relative(out.v,v)<<','<<relative(out.mx,v*center)<<','<<relative(out.xx,xx)<<','
             <<relative(out.a,a)<<','<<relative(out.ax,a*center)<<','<<relative(out.nx,v)<<','
             <<relative(out.nxx,2*v*center)<<','<<ms(start,ready)<<','<<ms(ready,before)<<','
             <<ms(before,advanced)<<','<<ms(advanced,built)<<','<<ms(built,checked)<<','
             <<ms(checked,prepared)<<','<<stats.storage_bytes<<','<<stats.peak_bytes<<','
             <<stats.mapping_points<<','<<graph.statistics().fragments<<','<<graph.statistics().faces<<'\n'<<std::flush;
    return {relative(out.v,v),relative(out.a,a),relative(out.xx,xx)};
}
} // namespace

int main(int argc,char** argv)try{
    steps();
    if(argc==3&&std::string(argv[1])=="reinit"){
        const int n=std::stoi(argv[2]);
        expect(n>=16&&n<=128&&(n&(n-1))==0,"power of two in [16,128]");
        redistance(n);
        return 0;
    }
    if(argc==3&&std::string(argv[1])=="merge"){
        const int n=std::stoi(argv[2]);
        expect(n>=16&&n<=128&&(n&(n-1))==0,"power of two in [16,128]");
        std::cout<<"n,frame,radius,components,V,A\n"<<std::setprecision(12);
        merger(n);
        return 0;
    }
    std::cout<<"case,n,unproved,changed,initial_V,V,Vx,Vxx,A,Ax,Nx,Nxx,init_ms,old_ms,pde_ms,gt_ms,compare_ms,gm_ms,table_B,gm_peak_B,points,fragments,faces\n";
    if(argc==3||argc==4){
        const auto n=std::stoi(argv[2]);
        expect(n>=8&&n<=256&&(n&(n-1))==0,"power of two in [8,256]");
        const std::string name=argv[1];
        expect(name=="normal"||name=="transport"||name=="spatial","normal, spatial or transport");
        MomentRequest limits;
        if(argc==4){
            expect(std::string(argv[3])=="expanded","use expanded for the explicit larger moment budget");
            limits.maximum_bytes=1024u<<20;
            limits.maximum_points=1u<<26;
        }
        trial(n,name!="transport",name=="spatial",limits);
        return 0;
    }
    for(bool normal:{false,true}){
        const auto coarse=trial(8,normal),fine=trial(16,normal);
        expect(fine.v<.7*coarse.v&&fine.a<.7*coarse.a&&fine.xx<.7*coarse.xx,
               "spatial refinement failed to reduce manufactured errors");
    }
    const auto a=trial(8,true,true),b=trial(16,true,true);
    expect(b.v<.4*a.v&&b.a<.4*a.a,"spatial-only sphere convergence");
    merger(16);
    redistance(16);
    return 0;
}catch(const std::exception& e){
    std::cerr<<e.what()<<'\n';return 1;
}

// 2026-12-26 21:49 +0800 | Kunpeng Zhong | create (Codex-assisted)
