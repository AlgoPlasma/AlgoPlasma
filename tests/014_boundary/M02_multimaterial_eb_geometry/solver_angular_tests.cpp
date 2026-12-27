// SPDX-License-Identifier: GPL-3.0-only
// A valid inherited graph may lose volume information in azimuth.
// Check this explicitly, independently of any solver policy on coarse levels.
#include "moment_cases.hpp"
#include "solver_rows.hpp"
#include <algoplasma/geometry/hierarchy_topology.hpp>
#include <algoplasma/geometry/topology_resources.hpp>
#include <algorithm>
#include <iomanip>

namespace {
using namespace moment_cases;
using namespace solver_rows;
using Row=std::vector<double>;
using Matrix=std::vector<Row>;

// Small bounded rank oracle for the manufactured, dimensionless rows.
// Complete pivoting, relative threshold on the initial largest entry.
std::size_t rank(Matrix a){
    double largest=0;
    for(const auto& row:a)for(double x:row){
        expect(std::isfinite(x),"nonfinite volume row");
        largest=std::max(largest,std::abs(x));
    }
    const auto n=a.at(0).size(),m=a.size();
    for(std::size_t k=0;k<std::min(n,m);++k){
        std::size_t p=k,q=k;
        for(std::size_t i=k;i<m;++i)for(std::size_t j=k;j<n;++j)
            if(std::abs(a[i][j])>std::abs(a[p][q])){p=i;q=j;}
        if(std::abs(a[p][q])<=largest*1.e-12)return k;
        std::swap(a[k],a[p]);
        for(auto& row:a)std::swap(row[k],row[q]);
        for(std::size_t i=k+1;i<m;++i){
            const double factor=a[i][k]/a[k][k];
            for(std::size_t j=k+1;j<n;++j)a[i][j]-=factor*a[k][j];
        }
    }
    return std::min(m,n);
}

Row basis(const VolumeMoments<3>& v){
    Row row;
    for(unsigned degree=0;degree<=3;++degree)
    for(unsigned i=0;i<=degree;++i)for(unsigned j=0;i+j<=degree;++j){
        const Power p{i,j,degree-i-j};
        const auto entry=shifted(v.center(),{0,0,0},{1,1,1},p,
                                 [&](Power a){return take(v.at(a));});
        row.push_back(entry/take(v.at({})));
    }
    return row;
}

// Surface functional for the first-ring angular face at the periodic seam.
// Each entry is the face mean of -(1+z) grad p . n for a global monomial p.
void seam(const LayerMoments& bank,unsigned n,bool emit){
    const auto& graph=bank.topology();
    unsigned count=0;
    for(std::size_t idx=0;idx<graph.faces().size();++idx){
        const auto& f=graph.faces()[idx];
        if(f.direction.axis!=1)continue;
        const auto& end=f.sides[f.sides[0].sigma==1?0:1];
        const auto cell=graph.cells().at(take(graph.fragment(end.fragment.value()))->cell).key.index;
        if(cell[0]!=0||cell[1]!=int(n-1)||cell[2]!=1)continue;
        const auto face=take(bank.face(idx));
        const double area=take(face.area({}));
        near(area,1./16,1./16);
        ++count;
        if(emit)std::cout<<"#flux,"<<n;
        for(unsigned d=0;d<=3;++d)for(unsigned i=0;i<=d;++i)for(unsigned j=0;j+i<=d;++j){
            const auto k=d-i-j;
            const Power p{i,j,k};
            double sum=0;
            for(unsigned a=0;a<3;++a)if(p[a]){
                auto q=p;
                --q[a];
                const auto normal=[&](Power b){return take(face.normal(b))[a];};
                for(int term=0;term<2;++term){
                    sum-=p[a]*shifted(face.center(),{},{1,1,1},q,normal);
                    ++q[2];
                }
            }
            const auto axial=[](unsigned b){
                return 4*(std::pow(.5,int(b+1))-std::pow(.25,int(b+1)))/(b+1);
            };
            const double ref=j==1?-std::pow(.25,int(i))*(axial(k)+axial(k+1))/(i+1):0;
            near(sum/area,ref,1,5.e-11);
            if(emit)std::cout<<','<<sum/area;
        }
        if(emit)std::cout<<'\n';
    }
    expect(count==1,"expected one first-ring seam face");
}

void check_rank(const LayerMoments& bank,unsigned n,bool export_rows){
    const auto& graph=bank.topology();
    if(n>=8)seam(bank,n,export_rows);
    Matrix xyz,rz,cubic;
    for(const auto& body:graph.fragments()){
        const auto v=take(bank.volume(body.id));
        const auto rv=take(bank.rz_volume(body.id));
        const auto V=take(v.at({}));
        near(take(rv.at({})),V,V);
        const auto r=take(rv.at({1,0}))/V+rv.center()[0];
        const auto z=take(rv.at({0,1}))/V+rv.center()[1];
        const auto rr=take(rv.at({2,0}))/V+rv.center()[0]*(2*r-rv.center()[0]);
        const auto zz=take(rv.at({0,2}))/V+rv.center()[1]*(2*z-rv.center()[1]);
        const auto rz_mean=take(rv.at({1,1}))/V+rv.center()[0]*z+rv.center()[1]*(r-rv.center()[0]);
        near((second(v,0)+second(v,1))/V,rr);
        if(n==4)near((second(v,0)-second(v,1))/V,0.);
        cubic.push_back(basis(v));
        xyz.emplace_back(cubic.back().begin(),cubic.back().begin()+10);
        rz.push_back({1,r,z,rr,rz_mean,zz});
        if(export_rows){
            const auto cell=graph.cells().at(body.cell).key.index;
            std::cout<<n<<','<<cell[0]<<','<<cell[1]<<','<<cell[2]<<','<<V;
            for(auto x:cubic.back())std::cout<<','<<x;
            for(auto x:rz.back())std::cout<<','<<x;
            std::cout<<'\n';
        }
    }
    const auto d=rank(xyz),q=rank(rz),k=rank(cubic);
    expect(xyz.size()==16*n&&d==(n==1?4u:n==2?6u:n==4?9u:10u)&&q==6,
           "unexpected rank for complete angular coverage");
    expect(k==(n==1?6u:n==2?10u:n==4?16u:20u),"unexpected third-degree rank");
    if(!export_rows)std::cout<<"sectors "<<n<<" rows "<<xyz.size()<<" ranks XYZ2="<<d
                            <<" RZ2="<<q<<" XYZ3="<<k<<'\n';
}

// epsilon=1+z. The four harmonic potentials x,y,x^2-y^2,2xy have
// zero net flux, including the nonzero angular contributions on the axis ring.
// The fifth potential r^2+z^2 has divergence -(6+8z).
void fluxes(const PreparedMoments<ImplicitTopologySnapshot>& m,unsigned n){
    const auto& g=m.topology();
    std::vector<std::array<double,6>> balance(g.fragments().size());
    std::size_t angular=0;
    double worst=0;
    for(const auto& f:g.faces()){
        const auto face=take(m.face(f.id));
        const auto nf=[&](int axis,unsigned i,unsigned j,unsigned k){
            return shifted(face.center(),{0,0,0},{1,1,1},{i,j,k},
                           [&](Power a){return take(face.normal(a))[axis];});
        };
        const auto e=[&](int axis,unsigned i,unsigned j,unsigned k){
            return nf(axis,i,j,k)+nf(axis,i,j,k+1);
        };
        const auto xx=e(0,1,0,0),yy=e(1,0,1,0);
        const auto s=take(m.rz_face(f.id));
        const auto c=s.center();
        const auto a=take(s.normal({})),r=take(s.normal({1,0})),z=take(s.normal({0,1}));
        const auto R=r[0]+c[0]*a[0],Z=z[2]+c[1]*a[2];
        const auto RZ=take(s.normal({1,1}))[0]+c[1]*R+c[0]*z[0];
        const auto ZZ=take(s.normal({0,2}))[2]+c[1]*(Z+z[2]);
        const std::array<double,6> F{
            -e(0,0,0,0),-e(1,0,0,0),-2*(xx-yy),-2*(e(0,0,1,0)+e(1,1,0,0)),
            -2*(xx+yy+e(2,0,0,1)),-2*(R+RZ+Z+ZZ)};
        const auto area=take(face.area({}));
        near(F[4],F[5],area,5.e-11);
        for(const auto& side:f.sides)if(side.fragment){
            auto& out=balance.at(side.fragment->ordinal());
            for(std::size_t j=0;j<F.size();++j)out[j]+=side.sigma*F[j];
        }
        if(f.direction.axis!=1)continue;
        ++angular;
        // For a +theta reference choose the low side of the angle knot.
        const auto& end=f.sides[f.sides[0].sigma==1?0:1];
        const auto cell=g.cells().at(g.fragments().at(end.fragment->ordinal()).cell.ordinal()).cell.index;
        const double theta=2*pi*(cell[1]+1)/n;
        const double radial=.25*(cell[0]+.5),axial=.25*(cell[2]+.5);
        const double A=1./16,w=A*(1+axial);
        near(area,A,A);
        const double expected[]={w*std::sin(theta),-w*std::cos(theta),
            2*radial*w*std::sin(2*theta),-2*radial*w*std::cos(2*theta),0,0};
        for(unsigned j=0;j<6;++j)near(F[j],expected[j],A,5.e-11);
    }
    expect(angular==16*n,"missing or repeated angular faces");
    for(const auto& body:g.fragments()){
        const auto& row=balance[body.id.ordinal()];
        const auto v=take(m.volume(body.id));
        const double V=take(v.at({}));
        for(unsigned j=0;j<6;++j){
            const double ref=j<4?0:-6-8*first(v,2)/V;
            near(row[j]/V,ref,1,5.e-11);
            worst=std::max(worst,std::abs(row[j]/V-ref));
        }
    }
    std::cout<<"angular faces "<<angular<<" max divergence defect "<<worst<<'\n';
}

void run(unsigned n,bool emit){
    const std::vector<std::string> edges{"0",".25",".5",".75","1"};
    const CylindricalGridView mesh{"angles","0",{0,0},edges,edges,FullTurnUniformSectors{n}};
    const auto source=definition("z-2",Coordinates::RPhiZ);
    auto o=take(make_topology_options(mesh,"initial","graph",source));
    const auto graph=snapshot(build_material_topology(source,mesh,o));
    MomentRequest request;
    request.xyz->normal=3;
    request.rz=MomentDegrees{};
    const auto bank=take(prepare_moments(graph,request));
    if(!emit)fluxes(bank,n);
    if(n!=16)return;
    o.budget.maximum_evaluations=0;
    auto current=take(prepare_moments(bank,take(make_mg_base(graph,o.budget))));
    check_rank(current,n,emit);
    for(unsigned mg=1;n>1;++mg){
        n/=2;
        const auto version=std::to_string(mg);
        const CylindricalGridView target{"angles",version,{0,mg},edges,edges,FullTurnUniformSectors{n}};
        const MGCoarseningOptions step{{1,2,1},version,o.budget,o.limits};
        const auto next=take(coarsen_material_topology(current.topology(),target,step));
        current=take(prepare_moments(current,next));
        expect(!current.report().mapping_points&&!current.report().integrated_faces,
               "coarse moments must use their immediate sources");
        check_rank(current,n,emit);
    }
}
} // namespace

int main(int argc,char** argv)try{
    std::cout<<std::setprecision(17);
    if(argc==2&&std::string(argv[1])=="rows")run(16,true);
    else{
        expect(argc==1,"optional argument: rows");
        for(unsigned n:{1u,2u,4u,8u,16u})run(n,false);
    }
    return 0;
}catch(const std::exception& e){
    std::cerr<<e.what()<<'\n';return 1;
}

// 2026-12-27 14:01 +0800 | Kunpeng Zhong | create (Codex-assisted)
