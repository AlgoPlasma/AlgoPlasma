// SPDX-License-Identifier: GPL-3.0-only
// Exercise public solver inputs without consulting the original zero set.
#include "moment_cases.hpp"
#include "solver_rows.hpp"
#include <algoplasma/geometry/level_set.hpp>
#include <algoplasma/geometry/topology_resources.hpp>
#include <algorithm>
#include <array>
#include <iomanip>
#include <set>

namespace {
using namespace moment_cases;
using namespace solver_rows;
using Bank=PreparedMoments<MaterialConnectivity>;

Bank samples(CartesianGrid3 grid,std::vector<double> nodes){
    const auto req=take(make_topology_request(grid,"field","topology",TopologyRoute::Connectivity));
    NodalLevelSet field;
    field.grid_id=grid.id;field.grid_version=grid.version;
    field.geometry_version=req.geometry_version;field.layer=grid.layer;
    field.negative={"low"};field.positive={"high"};field.tags={{"interface"}};
    field.values=std::move(nodes);
    return take(prepare_moments(take(build_material_topology(field,req,ConnectivityOnly{}))));
}

bool high(const MaterialConnectivity& g,FragmentAddress a){
    return g.fragments_at(a.cell)[a.local].material.value=="high";
}
FragmentAddress body(const MaterialConnectivity& g,ConnectivityIndex i,bool positive){
    auto list=g.fragments_at(i);
    for(std::size_t j=0;j<list.size();++j)
        if(high(g,list[j].address)==positive)return list[j].address;
    throw std::runtime_error("missing phase");
}
bool equal(FragmentAddress a,FragmentAddress b){
    return a.cell==b.cell&&a.local==b.local;
}

// Search the induced local subgraph. A reachable remote gap must not make
// samples on the far side of a nearby wall admissible at a smaller radius.
void wall(){
    auto grid=cube().grid;
    grid.edges[0]=grid.edges[1]={"0","1","2","3","4"};
    std::vector<double> v;
    for(int i=0;i<=4;++i)for(int j=0;j<=4;++j)for(int k=0;k<=1;++k)
        v.push_back(i==2&&j<4?-0x1p-20:1.);
    const auto table=samples(grid,v);
    const auto& g=table.topology();
    const auto left=body(g,{1,0,0},true),right=body(g,{2,0,0},true);
    const double width=0x1p-20/(1+0x1p-20);
    for(int i:{1,2})for(int j=0;j<3;++j){
        const auto cut=take(table.volume(body(g,{i,j,0},false)));
        near(take(cut.at({})),width,width,5e-11);
    }
    const auto reachable=[&](int last){
        std::vector<FragmentAddress> frontier{left};
        for(std::size_t i=0;i<frontier.size();++i){
            if(equal(frontier[i],right))return true;
            g.for_each_incident(frontier[i],[&](const auto& f,unsigned side){
                if(f.role!=g::FaceRole::OrdinaryChannel)return;
                const auto next=f.sides[1-side].value();
                if(next.cell[1]>last)return;
                expect(high(g,next),"ordinary channel changed material");
                expect(take(take(table.face(f.key)).area({}))>0,"nonpositive opening");
                if(std::none_of(frontier.begin(),frontier.end(),
                    [&](auto a){return equal(next,a);}))frontier.push_back(next);
            });
        }
        return false;
    };
    expect(!reachable(2)&&reachable(3),"local reachability crossed a wall or lost the gap");
}

double worst=0;
void compare(double value,double reference){
    expect(std::isfinite(value)&&std::isfinite(reference),"nonfinite solver input");
    worst=std::max(worst,std::abs(value-reference));
    near(value,reference,1,5e-11);
}

// The two upper-material channels are disjoint triangles on a single
// Cartesian wall. Their two endpoint bodies are identical. Keep both.
void openings(int exponent){
    const double d=std::ldexp(1.,-exponent);
    auto grid=cube().grid;
    grid.edges[0]={"0","1","2"};
    auto table=samples(grid,{1,1,1,1, d-1,d,d,d-1, 1,1,1,1});
    const auto& g=table.topology();
    const auto a=body(g,{0,0,0},true),b=body(g,{1,0,0},true);
    std::set<std::size_t> faces;
    std::set<int> corners;
    g.for_each_incident(a,[&](const auto& f,unsigned side){
        if(f.role!=g::FaceRole::OrdinaryChannel)return;
        expect(equal(f.sides[1-side].value(),b)&&f.key.axis==0,"unexpected neighbor");
        expect(faces.insert(f.key.local).second,"repeated opening");
        const auto s=take(table.face(f.key));
        const auto area=take(s.area({}));
        compare(area/(d*d/2),1);
        expect(side==0,"opening direction from the lower cell");
        const auto n=take(s.normal({}));
        for(unsigned i=0;i<3;++i)compare(n[i]/area,i==0?1:0);
        const bool upper=s.center()[1]+take(s.area({0,1,0}))/area>.5;
        corners.insert(upper);
        const Point origin{1,double(upper),double(!upper)};
        const Point scale{1,upper?-d:d,upper?d:-d};
        for(unsigned j=0;j<=3;++j)for(unsigned k=0;k+j<=3;++k){
            const auto integral=shifted(s.center(),origin,scale,{0,j,k},
                                        [&](Power p){return take(s.area(p));});
            compare(integral/area,2.*fact(j)*fact(k)/fact(2+j+k));
        }
    });
    expect(faces.size()==2&&corners.size()==2,"lost an independent opening");
}

// At a translated cube corner the negative phase is a tetrahedron with
// three equal intercepts. Its normalized rows are independent of size.
void tetra(int exponent,int offset){
    auto grid=cube().grid;
    for(auto& e:grid.edges)e={std::to_string(offset),std::to_string(offset+1)};
    const double d=std::ldexp(1.,-exponent),o=offset;
    const Point origin{o,o,o},scale{d,d,d};
    const auto m=samples(grid,{-d,1-d,1-d,2-d,1-d,2-d,2-d,3-d});
    const auto& g=m.topology();
    const auto id=body(g,{},false);
    const auto volume=take(m.volume(id));
    const auto V=take(volume.at({}));
    compare(V/(d*d*d/6),1);
    const auto test=[&](const auto& row,auto value,unsigned dimension,double measure){
        for(unsigned i=0;i<=3;++i)for(unsigned j=0;j+i<=3;++j)
        for(unsigned k=0;k+j+i<=3;++k){
            const auto actual=shifted(row.center(),origin,scale,{i,j,k},value)/measure;
            compare(actual,double(fact(dimension)*fact(i)*fact(j)*fact(k))/fact(i+j+k+dimension));
        }
    };
    test(volume,[&](Power a){return take(volume.at(a));},3,V);
    unsigned interface_count=0;
    double net=0;
    g.for_each_incident(id,[&](const auto& f,unsigned side){
        const auto s=take(m.face(f.key));
        const auto A=take(s.area({}));
        const auto n=[&](int component,unsigned i,unsigned j,unsigned k){
            return shifted(s.center(),origin,scale,{i,j,k},
                [&](Power p){return take(s.normal(p))[component];});
        };
        if(f.role==g::FaceRole::MaterialInterface){
            ++interface_count;
            expect(f.surface_tags.size()==1&&f.surface_tags.front().value=="interface","missing BC tag");
            compare(A/(std::sqrt(3.)*d*d/2),1);
            test(s,[&](Power a){return take(s.area(a));},2,A);
            for(int a=0;a<3;++a)for(unsigned i=0;i<=2;++i)for(unsigned j=0;j+i<=2;++j)
            for(unsigned k=0;k+j+i<=2;++k)
                compare(n(a,i,j,k)/A,2.*fact(i)*fact(j)*fact(k)/fact(2+i+j+k)/std::sqrt(3.));
        }
        // In physical offsets X,Y,Z, u=X^2+Y^2+Z^2+XY and epsilon=1+X.
        // Integrate -epsilon grad u directly from the oriented vector rows.
        const auto linear=2*n(0,1,0,0)+n(0,0,1,0)+2*n(1,0,1,0)+n(1,1,0,0)+2*n(2,0,0,1);
        const auto quadratic=2*n(0,2,0,0)+n(0,1,1,0)+2*n(1,1,1,0)+n(1,2,0,0)+2*n(2,1,0,1);
        net-=(side?-1:1)*d*(linear+d*quadratic);
    });
    expect(interface_count==1,"one planar physical interface expected");
    compare(net/V,-6-9*d/4);
}
} // namespace

int main()try{
    wall();
    for(int p:{2,10,20,30}){
        worst=0;
        openings(p);
        tetra(p,0);
        tetra(p,1<<20);
        std::cout<<"length 2^-"<<p<<" max normalized error "<<std::setprecision(12)<<worst<<'\n';
    }
    return 0;
}catch(const std::exception& e){
    std::cerr<<e.what()<<'\n';return 1;
}

// 2026-12-27 14:05 +0800 | Kunpeng Zhong | create (Codex-assisted)
