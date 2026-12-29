// SPDX-License-Identifier: GPL-3.0-only
#include "moment_cases.hpp"
#include <cfenv>
#include <thread>
#include <limits>
#if defined(__GLIBC__) && defined(__x86_64__)
#include <fpu_control.h>
#endif

using namespace moment_cases;
namespace {
void box(){
    auto req=cube();
    req.grid.first_cell={-4,1,9};
    req.grid.edges[0]={"0",".125","1"};
    auto g=take(build_material_topology(definition("x+2"),req,ConnectivityOnly{}));
    const auto key=g.fragments_at(req.grid.first_cell)[0].address;
    MomentRequest p;
    p.xyz=MomentDegrees{4,2,1};
    const int mode=std::fegetround();
#if defined(__GLIBC__) && defined(__x86_64__)
    fpu_control_t saved,disturbed,restored;
    _FPU_GETCW(saved);
    disturbed=saved&~_FPU_EXTENDED;
    _FPU_SETCW(disturbed);
#endif
    std::fesetround(FE_DOWNWARD);
    auto v=take(prepare_moments(g,p));
    expect(std::fegetround()==FE_DOWNWARD,"caller rounding changed");
    std::fesetround(mode);
#if defined(__GLIBC__) && defined(__x86_64__)
    _FPU_GETCW(restored);
    _FPU_SETCW(saved);
    expect(restored==disturbed,"caller precision changed");
#endif
    auto m=take(v.volume(key));
    auto another=take(take(prepare_moments(g,p)).volume(key));
    expect(take(m.at({0,4,0}))==take(another.at({0,4,0})),"caller affected moments");
    near(take(m.at({})),.125);
    near(first(m,0),.125*.0625);
    near(second(m,0),std::pow(.125,3)/3);
    near(take(m.at({0,4,0})),.125/80);
    expect(!m.at({0,3,2})&&!v.rz_volume(key)&&!v.volume({key.cell,9}),"invalid requests");
    std::size_t shared=0;
    g.for_each_face([&](const auto& f){
        auto face=take(v.face(f.key));
        if(f.sides[0]&&f.sides[1]){
            ++shared;near(take(face.area({})),1);
            near(take(face.normal({}))[0],1);
            expect(!face.normal({0,2,0}),"private degrees leaked");
        }
    });
    expect(shared==1&&v.report().integrated_faces==g.statistics().faces,"face counted twice");
    auto read=[&]{
        double sum=0;
        for(int i=0;i<1000;++i)sum+=take(take(v.volume(key)).at({}));
        return sum;
    };
    double concurrent=0;
    std::thread worker([&]{concurrent=read();});
    const double local=read();
    worker.join();
    near(local,125);near(concurrent,local);
    p.maximum_points=0;
    std::fesetround(FE_UPWARD);
    const auto no_points=prepare_moments(g,p);
    expect(std::fegetround()==FE_UPWARD,"failure changed environment");
    std::fesetround(mode);
    expect(!no_points&&no_points.diagnostics[0].message.find("point limit")!=std::string::npos,
           "mapping budget ignored");
    p=MomentRequest{};
    p.maximum_bytes=1;
    auto limited=prepare_moments(g,p);
    expect(!limited&&limited.diagnostics.at(0).message.find("storage limit")!=std::string::npos,
           "memory budget ignored");
    auto far=cube();
    for(auto& edges:far.grid.edges)edges={"2251799813685248","2251799813685249"};
    auto large=take(build_material_topology(definition("x+2"),far,ConnectivityOnly{}));
    auto moments=take(prepare_moments(large));
    large.for_each_face([&](const auto& face){
        std::array<unsigned,3> alpha{};
        alpha.at((face.key.axis+1)%3)=2;
        near(take(take(moments.face(face.key)).area(alpha)),1./12);
    });
    near(take(take(moments.volume(large.fragments_at({})[0].address)).at({0,0,2})),1./12);
    auto thin=cube();
    thin.grid.edges[1]={"0",".000001"};
    auto plate=take(build_material_topology(definition("x+2"),thin,ConnectivityOnly{}));
    p=MomentRequest{};p.xyz=MomentDegrees{8,0,0};
    const auto tiny=take(take(prepare_moments(plate,p)).volume(plate.fragments_at({})[0].address));
    near(take(tiny.at({})),1.e-6,1.e-6);
    near(take(tiny.at({0,8,0})),1.e-54/(9*256),1.e-54);
    p.xyz->area=9;
    expect(!prepare_moments(plate,p),"degree limit ignored");
    p.xyz.reset();
    expect(!prepare_moments(plate,p),"empty family accepted");
}

void decimal_grid(){
    auto req=cube();
    for(auto& edges:req.grid.edges){
        edges.clear();
        for(int i=0;i<100;++i)edges.push_back("0."+std::to_string(100+i).substr(1));
        edges.push_back("1");
    }
    req.grid.first_cell={-23,4,78};
    req.limits.maximum_cells=1000000;
    req.limits.maximum_faces=4000000;
    req.limits.maximum_fragments=1000000;
    req.limits.maximum_incidences=6000000;
    auto g=take(build_material_topology(definition("x-2"),req,ConnectivityOnly{}));
    MomentRequest p;
    p.maximum_bytes=32u<<20;
    auto table=take(prepare_moments(g,p));
    const std::array<std::int64_t,3> local{13,68,49};
    auto cell=req.grid.first_cell;
    for(int i=0;i<3;++i)cell[i]+=local[i];
    const auto row=take(table.volume(g.fragments_at(cell)[0].address));
    const auto c=row.center();
    double mixed=1e-6;
    for(int d=0;d<3;++d)mixed*=std::fma(-200.,c[d],2*local[d]+1)/200;
    near(take(row.at({1,1,1})),mixed,std::abs(mixed));
    const auto face=take(table.face({cell,1,0}));
    const double shift=std::fma(-100.,face.center()[1],local[1])/100;
    near(take(face.normal({0,1,0}))[1],shift*1e-4,std::abs(shift)*1e-4);
    expect(!table.volume({{std::numeric_limits<std::int64_t>::max(),4,78},0})&&
           !table.face({cell,3,0})&&!table.face({cell,1,1}),"invalid compact keys accepted");
    p.maximum_bytes=table.report().peak_bytes-1;
    expect(!prepare_moments(g,p),"unaccounted tensor workspace");
}

void translated(){
    // An exact 1.1-wide cell loses its width when absolute floating
    // endpoints near 10^12 are subtracted before the wall is integrated.
    auto req=cube();
    req.grid.edges[0]={"1000000000000","1000000000001.1"};
    auto graph=take(build_material_topology(definition(
        "(x-1000000000000)^2+y*y+z*z-1/4"),req,ConnectivityOnly{}));
    auto geo=take(prepare_moments(graph));
    unsigned walls=0;
    graph.for_each_face([&](const auto& f){
        if(f.key.axis==1&&f.key.anchor[1]==1){
            near(take(take(geo.face(f.key)).area({})),1.1);
            ++walls;
        }
    });
    expect(walls==1,"lost translated wall");
    auto tube=cube();
    tube.grid.edges[2]={"2251799813685248","2251799813685249"};
    auto g=take(build_material_topology(definition("(x-.5)^2+(y-.5)^2-.25^2"),tube,ConnectivityOnly{}));
    MomentRequest p;
    p.xyz=MomentDegrees{0,2,0};
    auto table=take(prepare_moments(g,p));
    double area=0;
    g.for_each_face([&](const auto& f){
        if(f.key.axis!=3)return;
        const auto m=take(table.face(f.key));
        const double a=take(m.area({}));
        near(take(m.area({0,0,2}))/a,1./12);
        area+=a;
    });
    near(area,pi/2);
}

void tiny_openings(){
    // Decimal roundoff at a 3-D knot can leave a genuine opening much
    // smaller than an ulp of the absolute coordinate. Test the opening
    // itself, since a whole-domain sum could hide its complete loss.
    const auto check=[](const auto& req,const std::string& law,int knot,double reference){
        auto graph=take(build_material_topology(definition(law),req,ConnectivityOnly{}));
        auto geo=take(prepare_moments(graph));
        double area=0;
        graph.for_each_face([&](const auto& f){
            if(f.key.axis!=0||f.key.anchor[0]!=knot)return;
            auto side=f.sides[1-knot];
            if(side&&graph.fragments_at({})[side->local].material.value=="high")
                area+=take(take(geo.face(f.key)).area({}));
        });
        near(area,reference,reference,5e-10);
    };
    auto req=cube();
    req.grid.edges[0]={"0",".029411764705882353"};
    req.grid.edges[1]={".205882352941176471",".235294117647058824"};
    req.grid.edges[2]={".411764705882352941",".441176470588235294"};
    // At the upper corner q=y^2+z^2-1/4=1.17647...e-19. The tangent
    // triangle has area q^2/(8yz), with relative correction O(q).
    check(req,"x*x+y*y+z*z-1/4",0,1.6666666666666667e-38);
    req.grid.edges[0]={"-.708333333333333333","-.666666666666666667"};
    req.grid.edges[1]=req.grid.edges[2]={"-.166666666666666667","-.125"};
    // Two tangent lines with intercept 6q/5 and diagonal intercept
    // 3q/2 bound the positive opening. Here q=5e-19+O(1e-36).
    check(req,"min((x+.25)^2+(y-.25)^2+(z+.25)^2-17/48,"
              "(x+.25)^2+(y+.25)^2+(z-.25)^2-17/48)",1,4.5e-37);
}

void envelope(){
    auto req=cube();
    for(auto& edge:req.grid.edges)edge={"-1","-.75","-.5","-.25","0",".25",".5",".75","1"};
    // Unequal radii and a common anisotropic quadratic part. The two
    // ellipsoids exchange ownership at x=1/2. Integrate the elliptical
    // cross-section pi*(r^2-(x-c)^2)/sqrt(6) on each side.
    for(bool join:{false,true}){
        const std::string op=join?"min":"max";
        auto graph=take(build_material_topology(definition(op+
            "((x-1/4)^2+2*y^2+3*z^2-1/7,(x-5/8)^2+2*y^2+3*z^2-1/7+3/64)"),req,ConnectivityOnly{}));
        auto geo=take(prepare_moments(graph));
        double v=0,x=0,flux=0;
        for(int i=0;i<8;++i)for(int j=0;j<8;++j)for(int k=0;k<8;++k){
            const auto list=graph.fragments_at({i,j,k});
            for(std::size_t l=0;l<list.size();++l)if(list[l].material.value=="low"){
                auto m=take(geo.volume(list[l].address));
                v+=take(m.at({}));x+=first(m,0);
            }
        }
        graph.for_each_face([&](const auto& f){
            if(f.key.axis==3)flux+=normal_xx(take(geo.face(f.key)));
        });
        near(v,join?.12527105029863578:.017914758711426185,v,5e-10);
        near(x,join?.04630958453882862:.00855595533065991,v,5e-10);
        near(flux,v,v,5e-10);
    }
}

void sphere(){
    const auto graph=take(build_material_topology(definition("x*x+y*y+z*z-1/4"),cube(),ConnectivityOnly{}));
    const auto geometry=take(prepare_moments(graph));
    const auto bodies=graph.fragments_at({});
    expect(bodies.size()==2&&geometry.report().integrated_faces==10,"sphere identities");
    for(std::size_t j=0;j<2;++j){
        auto m=take(geometry.volume(bodies[j].address));
        if(bodies[j].material.value=="low"){
            near(take(m.at({})),pi/48,pi/48,5e-10);
            near(first(m,0),pi/256,pi/48,5e-10);
            near(second(m,1),pi/960,pi/48,5e-10);
        }else near(take(m.at({})),1-pi/48,1,5e-10);
    }
    graph.for_each_face([&](const auto& f){
        if(f.key.axis==3){
            const auto m=take(geometry.face(f.key));
            near(take(m.area({})),pi/8,pi/8,5e-10);
            near(take(m.normal({}))[1],pi/16,pi/8,5e-10);
            near(normal_xx(m),pi/48,pi/8,5e-10);
        }
    });
    // Shift the centre, change the radius, and exchange the original signs.
    auto moved=cube();
    moved.grid.edges[0]={"2","3"};
    moved.grid.edges[1]={"-1","0"};
    auto other=take(build_material_topology(
        definition("1/16-(x-2)*(x-2)-(y+1)*(y+1)-z*z"),moved,ConnectivityOnly{}));
    auto opposite=take(prepare_moments(other));
    const auto parts=other.fragments_at({});
    for(std::size_t i=0;i<parts.size();++i)if(parts[i].material.value=="high"){
        const auto v=take(opposite.volume(parts[i].address));
        near(take(v.at({})),pi/384,pi/384,5e-10);
        near(first(v,0),2*pi/384+pi/4096,pi/384,5e-10);
    }
    other.for_each_face([&](const auto& f){
        if(f.key.axis==3){
            auto row=take(opposite.face(f.key));
            near(take(row.area({})),pi/32,pi/32,5e-10);
            near(take(row.normal({}))[2],-pi/64,pi/64,5e-10);
        }
    });
    MomentRequest limited;
    limited.maximum_points=32;
    const auto stopped=prepare_moments(graph,limited);
    expect(!stopped&&stopped.diagnostics.front().code=="MOMENT_BUDGET"&&
           stopped.diagnostics.front().message.find("mandatory patch")!=std::string::npos,
           "missing lower bound on mandatory work");
    MomentRequest exact;
    exact.maximum_points=geometry.report().mapping_points;
    near(take(take(take(prepare_moments(graph,exact)).volume(bodies[0].address)).at({})),
         take(take(geometry.volume(bodies[0].address)).at({})));
    MomentRequest tight;tight.maximum_bytes=geometry.report().storage_bytes;
    expect(geometry.report().peak_bytes>tight.maximum_bytes,"workspace not reported");
    auto constrained=prepare_moments(graph,tight);
    expect(!constrained&&constrained.diagnostics.front().code=="MOMENT_BUDGET","workspace ignored");
    auto multiple=take(build_material_topology(definition(
        "min(x*x+y*y+z*z-1/9,(x-1)^2+y*y+z*z-1/9)"),cube(),ConnectivityOnly{}));
    auto separated=take(prepare_moments(multiple));
    unsigned components=0;
    double area=0,ax=0;
    const auto octants=multiple.fragments_at({});
    for(std::size_t i=0;i<octants.size();++i)if(octants[i].material.value=="low"){
        const auto m=take(separated.volume(octants[i].address));
        const auto V=take(m.at({}));
        near(V,pi/162,V,5e-11);
        const auto x=first(m,0)/V;
        near(std::abs(x-.5),.375,1,5e-11);
        ax+=x;
        ++components;
    }
    multiple.for_each_face([&](const auto& f){
        if(f.key.axis==3)area+=take(take(separated.face(f.key)).area({}));
    });
    expect(components==2,"disconnected octants merged");
    near(ax,1,1,5e-11);near(area,pi/9,pi/9,5e-11);
}
void convex_flags(){
    // The covariance of x^T Q x < 1/4 is Q^{-1}/20. A shared wall
    // partitions the ellipse and its complement in the same geometric plane.
    auto req=cube();
    req.grid.edges={{{"-1","1"},{"-1","1"},{"-1","0","1"}}};
    auto graph=take(build_material_topology(definition("x^2+x*y+2*y^2+3*z^2-1/4"),req,ConnectivityOnly{}));
    MomentRequest request;
    request.xyz=MomentDegrees{4,4,3};
    auto geometry=take(prepare_moments(graph,request));
    const double V=pi/(3*std::sqrt(21.)),A=pi/(2*std::sqrt(7.));
    for(int k=0;k<2;++k){
        unsigned count=0;
        const auto halves=graph.fragments_at({0,0,k});
        for(std::size_t i=0;i<halves.size();++i)if(halves[i].material.value=="low"){
            auto m=take(geometry.volume(halves[i].address));
            const auto c=m.center();
            const auto value=take(m.at({}));
            near(value,V/2,V,5e-11);
            const double xy=take(m.at({1,1,0}))+c[0]*first(m,1)+c[1]*first(m,0)-c[0]*c[1]*value;
            near(xy,-V/140,V,5e-11);
            const auto weights=[](double x){return std::array<double,3>{x*x,2*x,1};};
            double xxyy=0;
            for(unsigned a=0;a<=2;++a)for(unsigned b=0;b<=2;++b)
                xxyy+=weights(c[0])[a]*weights(c[1])[b]*take(m.at({a,b,0}));
            // E[x^2 y^2] = ((Q^-1)_xx (Q^-1)_yy + 2 (Q^-1)_xy^2)/560.
            near(xxyy,V/1372,V/1372,5e-10);
            ++count;
        }
        expect(count==1,"ellipsoid halves");
    }
    unsigned openings=0;
    double flux=0;
    graph.for_each_face([&](const auto& f){
        auto m=take(geometry.face(f.key));
        if(f.key.axis==3)flux+=normal_xx(m);
        if(f.role!=g::FaceRole::OrdinaryChannel)return;
        const auto& side=*f.sides[0];
        const bool inside=graph.fragments_at(side.cell)[side.local].material.value=="low";
        near(take(m.area({})),inside?A:4-A,4,5e-11);
        near(take(m.normal({}))[2],inside?A:4-A,4,5e-11);
        ++openings;
    });
    expect(openings==2,"elliptical openings");
    near(flux,V,V,5e-11);
    auto wave=take(build_material_topology(definition(
        "abs(z-1/8)-(cos(pi*x/2)+cos(pi*y/2)-3/2)/2"),req,ConnectivityOnly{}));
    const auto lens=take(prepare_moments(wave));
    // Independently integrate over 0<x<2/3, 0<y<acos(3/2-cos(k*x))/k,
    // k=pi/2. Sum the two graphs z=1/8 +/- (cos(k*x)+cos(k*y)-3/2)/2
    // and reflect both tangential coordinates. The 32 and 64 point rules
    // after x=(2/3)(1-t^2) agree to 33 places in 55-digit arithmetic.
    double core=0,skin=0,second_x=0;
    for(int k=0;k<2;++k){
        const auto parts=wave.fragments_at({0,0,k});
        for(std::size_t i=0;i<parts.size();++i)if(parts[i].material.value=="low"){
            const auto row=take(lens.volume(parts[i].address));
            core+=take(row.at({}));
            second_x+=second(row,0);
        }
    }
    wave.for_each_face([&](const auto& f){
        if(f.source)skin+=take(take(lens.face(f.key)).area({}));
    });
    near(core,.33273374763392417622,core,5e-11);
    near(skin,3.0723929804341988475,skin,5e-11);
    near(second_x,.02377068519919082647,second_x,5e-11);

    auto thin=cube();
    thin.grid.edges[0]={"0",".5"};
    // The directed sign at (.5,0,1) is positive, but its subtraction
    // has too few relative bits for the corner distance ratio.
    auto limited=take(build_material_topology(definition(
        "z-1+.70710678118654752441-cos(pi*x/2)+.2*y"),thin,ConnectivityOnly{}));
    auto unavailable=prepare_moments(limited);
    expect(!unavailable&&unavailable.diagnostics[0].code=="MOMENT_SUPPORT_UNAVAILABLE",
           "insufficient crossing metric must not produce a moment row");
}
void saddle(){
    auto req=cube();
    for(auto& edges:req.grid.edges)edges={"0",".25",".5",".75","1"};
    auto g=take(build_material_topology(definition("z-.5+(x-.5)^2-(y-.5)^2"),req,ConnectivityOnly{}));
    for(double tolerance:{1e-5,5e-11}){
        MomentRequest p;
        p.tolerance=tolerance;
        auto geo=take(prepare_moments(g,p));
        double volume=0;
        for(int i=0;i<4;++i)for(int j=0;j<4;++j)for(int k=0;k<4;++k){
            auto list=g.fragments_at({i,j,k});
            double total=0;
            for(std::size_t l=0;l<list.size();++l){
                const auto v=take(take(geo.volume(list[l].address)).at({}));
                total+=v;
                if(list[l].material.value=="low")volume+=v;
            }
            near(total,1./64,1./64,5e-11);
        }
        near(volume,.5,1,5e-11);
    }
}
void end_layers(){
    auto req=cube();
    req.grid.edges[1]={"0","2"};
    auto graph=take(build_material_topology(definition("y*y-x*x-x-4e-20"),req,ConnectivityOnly{}));
    MomentRequest p;
    p.xyz=MomentDegrees{0,0,0};
    auto geo=take(prepare_moments(graph,p));
    double nx=0;
    graph.for_each_face([&](const auto& f){
        if(f.key.axis==3)nx+=take(take(geo.face(f.key)).normal({}))[0];
    });
    near(nx,2e-10-std::sqrt(2.));
    req.grid.edges[1]={"2e-10","2"};
    const std::string q="x+z+y*y+1e-20*(x*x+z*z)-1";
    auto other=take(build_material_topology(definition("min("+q+","+q+"+1)"),req,ConnectivityOnly{}));
    auto table=take(prepare_moments(other,p));
    double opening=0;
    other.for_each_face([&](const auto& f){
        if(f.key.axis==0&&!f.key.anchor[0]&&f.sides[1]&&
           other.fragments_at({})[f.sides[1]->local].material.value=="low")
            opening+=take(take(table.face(f.key)).area({}));
    });
    near(opening,2./3-2e-10);
}

void section(){
    for(bool quadratic:{false,true}){
        auto req=cube();
        req.grid.edges[0]=req.grid.edges[1]={"0",".5","1"};
        const auto law=definition(quadratic?"y-x*x":"x+y-.75");
        const auto graph=take(build_material_topology(law,req,ConnectivityOnly{}));
        const auto table=take(prepare_moments(graph));
        double volume=0,area=0,nx=0,ny=0;
        for(int i=0;i<2;++i)for(int j=0;j<2;++j){
            const auto pieces=graph.fragments_at({i,j,0});
            for(std::size_t k=0;k<pieces.size();++k)if(pieces[k].material.value=="low")
                volume+=take(take(table.volume(pieces[k].address)).at({}));
        }
        graph.for_each_face([&](const auto& f){
            if(f.role!=g::FaceRole::MaterialInterface)return;
            const auto m=take(table.face(f.key));
            area+=take(m.area({}));nx+=take(m.normal({}))[0];ny+=take(m.normal({}))[1];
        });
        near(volume,quadratic?1./3:9./32);
        near(area,quadratic?std::sqrt(5.)/2+std::asinh(2.)/4:.75*std::sqrt(2.));
        near(nx,quadratic?-1:.75);near(ny,quadratic?1:.75);
    }
}
void piecewise(){
    auto req=cube();req.grid.edges={{{"-1","1"},{"0","1"},{"-2","1"}}};
    req.budget.maximum_nodes=500000000;
    req.budget.maximum_records=200000000;
    req.budget.maximum_comparisons=200000000;
    auto fold=snapshot(build_material_topology(definition("z+abs(x)"),req));
    auto prepared=take(prepare_moments(fold));
    for(const auto& body:fold.fragments())near(take(take(prepared.volume(body.id)).at({})),3);
    for(const auto& f:fold.faces())if(f.role==g::FaceRole::MaterialInterface){
        auto m=take(prepared.face(f.id));
        near(take(m.area({})),2*std::sqrt(2.));
        near(take(m.normal({}))[0],0);
        near(take(m.normal({}))[2],2);
        near(normal_xx(m),1);
    }
    // The decimal width has an infinite binary expansion. All six walls
    // could agree on a rounded width and still pass a closure test.
    auto far=req;
    far.grid.edges[1]={"1000000000000","1000000000001.1"};
    const auto translated=snapshot(build_material_topology(definition("z+abs(x)"),far));
    const auto remote=take(prepare_moments(translated));
    for(const auto& body:translated.fragments()){
        const auto v=take(remote.volume(body.id));
        const auto V=take(v.at({}));
        near(V,3.3);
        const auto shift=v.center()[1]-1.e12;
        near(take(v.at({0,1,0}))/V+shift,.55);
        near(take(v.at({0,2,0}))/V,1.21/12+(.55-shift)*(.55-shift));
    }
    for(const auto& f:translated.faces())if(f.role==g::FaceRole::MaterialInterface){
        const auto m=take(remote.face(f.id));
        near(take(m.area({})),2.2*std::sqrt(2.));
        near(take(m.normal({}))[2],2.2);
        near(normal_xx(m),1.1);
    }
    req.grid.edges={{{"-1","0","1"},{"-1","1"},{"-1","1"}}};
    auto split=snapshot(build_material_topology(definition("max(abs(x)-.25,abs(z)-.25)"),req));
    auto other=take(prepare_moments(split));
    expect(!other.volume(fold.fragments().front().id),"foreign snapshot accepted");
    int openings=0;
    for(const auto& f:split.faces())if(f.role==g::FaceRole::OrdinaryChannel){
        auto m=take(other.face(f.id));
        auto A=take(m.area({}));
        auto low=split.fragments().at(f.sides[0].fragment->ordinal()).material.value=="low";
        near(A,low?1:1.5);near(take(m.normal({}))[0],A);
        if(!low)near(std::abs(take(m.area({0,0,1}))+m.center()[2]*A),.9375);
        ++openings;
    }
    expect(openings==3,"lost distinct openings");
}
void planar(bool caps){
    auto req=cube();
    if(caps)req.grid.edges[2][1]=".125";
    else req.grid.edges[0][1]="+1";
    auto graph=snapshot(build_material_topology(definition(caps?"z+exp(x*x+y*y)-5/4":"x+y+z-1"),req));
    auto geometry=take(prepare_moments(graph));
    expect(!geometry.volume(ImplicitFragmentId{}),"default ID accepted");
    const double vol=caps?.016825996426137413:1./6;
    for(const auto& b:graph.fragments()){
        auto m=take(geometry.volume(b.id));
        if(b.material.value=="low"){
            near(take(m.at({})),vol,vol,caps?5e-10:5e-13);
            if(!caps)near(first(m,0),1./24);
        }else near(take(m.at({})),(caps?.125:1.)-vol,1,caps?5e-10:5e-13);
    }
    for(const auto& f:graph.faces())if(f.role==g::FaceRole::MaterialInterface){
        auto m=take(geometry.face(f.id));
        near(take(m.area({})),caps?.11597772390637457:std::sqrt(3.)/2,1,caps?5e-10:5e-13);
        near(take(m.normal({}))[2],caps?pi*std::log(10./9)/4:.5,1,caps?5e-10:5e-13);
    }
    if(!caps)piecewise();
    else {
        auto reflected=snapshot(build_material_topology(definition("5/4-z-exp(4*x*x+y*y)"),req));
        auto table=take(prepare_moments(reflected));
        for(const auto& b:reflected.fragments())if(b.material.value=="high")
            near(take(take(table.volume(b.id)).at({})),vol/2,vol,5e-10);
        for(const auto& f:reflected.faces())if(f.role==g::FaceRole::MaterialInterface)
            near(take(take(table.face(f.id)).normal({}))[2],-pi*std::log(10./9)/8);
    }
}
void extrusion(){
    const std::vector<std::string> r{"0","1"},z{"0",".25","1"};
    CylindricalGridView grid{"section","slabs",{0,0},r,z,FullTurnUniformSectors{4}};
    for(const bool reverse:{false,true}){
        // Oblique and axis-parallel cuts at distance 1/4 from the origin.
        auto law=definition(reverse?"1.25-3*x-4*y":"x-.25");
        auto graph=snapshot(build_material_topology(law,grid,options()));
        auto m=take(prepare_moments(graph));
        double V=0,A=0,nx=0,ny=0,zfirst=0;
        for(const auto& body:graph.fragments())if(body.material.value==(reverse?"low":"high")){
            auto v=take(m.volume(body.id));
            V+=take(v.at({}));zfirst+=first(v,2);
        }
        for(const auto& f:graph.faces())if(f.role==g::FaceRole::MaterialInterface){
            auto s=take(m.face(f.id));
            A+=take(s.area({}));
            nx+=take(s.normal({}))[0];ny+=take(s.normal({}))[1];
        }
        const double half=std::sqrt(15.)/4,segment=std::acos(.25)-half/4;
        near(V,segment);near(zfirst,segment/2);near(A,2*half);
        near(nx,reverse?-A*3/5:A);near(ny,reverse?-A*4/5:0);
    }
}
void tilt(){
    for(const auto& z:std::vector<std::vector<std::string>>{{"0","1"},{"0",".625","1"}}){
        std::vector<std::string> r{"0","1"};
        CylindricalGridView grid{"tilt","host",{0,0},r,z,FullTurnUniformSectors{4}};
        auto g=snapshot(build_material_topology(definition("z-.5-.25*x"),grid,options()));
        auto geometry=take(prepare_moments(g));
        double volume=0,A=0,nx=0,nz=0;
        for(const auto& b:g.fragments())if(b.material.value=="low")
            volume+=take(take(geometry.volume(b.id)).at({}));
        for(const auto& f:g.faces())if(f.role==g::FaceRole::MaterialInterface){
            const auto m=take(geometry.face(f.id));
            A+=take(m.area({}));nx+=take(m.normal({}))[0];nz+=take(m.normal({}))[2];
        }
        near(volume,pi/2);near(A,pi*std::sqrt(17.)/4);near(nx,-pi/4);near(nz,pi);
        expect(geometry.report().recurrence_solves>0,"missing graph recurrence");
        MomentRequest invalid;invalid.rz=MomentDegrees{};
        expect(!prepare_moments(g,invalid),"non-axisymmetric RZ accepted");
    }
    // The stored ray is shared by endpoints at different radii. Recovering
    // its angle independently by atan2 can break the boundary walk.
    for(bool narrow:{false,true}){
        const std::vector<std::string> thirds{"0",".333333333333333333",".666666666666666667","1"};
        const auto r=narrow?std::vector<std::string>{"0",".133333333333333333","1"}:thirds;
        const auto z=narrow?std::vector<std::string>{"0",".466666666666666667",".533333333333333333","1"}:thirds;
        CylindricalGridView grid{"clip","host",{0,0},r,z,FullTurnUniformSectors{8}};
        auto graph=snapshot(build_material_topology(definition("z-.5-.25*x"),grid,options()));
        auto view=take(prepare_moments(graph));
        double V=0,A=0,nx=0,nz=0,smallest=1;
        for(const auto& b:graph.fragments())if(b.material.value=="low"){
            const auto value=take(take(view.volume(b.id)).at({}));
            V+=value;
            smallest=std::min(smallest,value);
        }
        for(const auto& f:graph.faces())if(f.role==g::FaceRole::MaterialInterface){
            auto m=take(view.face(f.id));
            A+=take(m.area({}));nx+=take(m.normal({}))[0];nz+=take(m.normal({}))[2];
        }
        near(V,pi/2);near(A,pi*std::sqrt(17.)/4);near(nx,-pi/4);near(nz,pi);
        if(narrow){
            // At x = R-d with d=10^-18, one side of the cap integrates
            // (x-R+d)*sqrt(R^2-x^2)/4. The relative remainder is O(d/R).
            const double reference=std::sqrt(2*.133333333333333333)*1.e-45/15;
            near(smallest,reference,reference,5.e-11);
        }
    }
    // Saddle with the same surface density as a quadratic bowl but no rotational symmetry.
    std::vector<std::string> edges{"0","1"};
    CylindricalGridView grid{"saddle","host",{0,0},edges,edges,FullTurnUniformSectors{8}};
    auto g=snapshot(build_material_topology(definition("z-.5-.125*(x*x-y*y)"),grid,options()));
    auto geometry=take(prepare_moments(g));
    double area=0,V=0;
    for(const auto& b:g.fragments())if(b.material.value=="low")V+=take(take(geometry.volume(b.id)).at({}));
    for(const auto& f:g.faces())if(f.role==g::FaceRole::MaterialInterface)
        area+=take(take(geometry.face(f.id)).area({}));
    near(V,pi/2);near(area,32*pi/3*(std::pow(17./16,1.5)-1),pi,5.e-11);
    expect(geometry.report().recurrence_solves>0,"quadratic graph recurrence");
}
template<std::size_t D>
double mixed(const VolumeMoments<D>& m,unsigned i,unsigned j){
    const auto c=m.center();
    std::array<unsigned,D> a{};
    ++a[i];++a[j];
    double u=take(m.at(a))-c[i]*c[j]*take(m.at({}));
    --a[i];u+=c[i]*(take(m.at(a))+c[j]*take(m.at({})));
    --a[j];++a[i];u+=c[j]*(take(m.at(a))+c[i]*take(m.at({})));
    return u/take(m.at({}));
}
void wls(){
    const std::vector<std::string> edges{"0",".25",".75","1"};
    const double x[]={0,.25,.75,1};
    for(unsigned n:{1u,2u,3u,4u,5u,8u,16u}){
        CylindricalGridView grid{"rows","host",{0,0},edges,edges,FullTurnUniformSectors{n}};
        auto graph=snapshot(build_material_topology(definition("z-2",Coordinates::RPhiZ),grid,options()));
        MomentRequest p;p.rz=MomentDegrees{};
        auto m=take(prepare_moments(graph,p));
        expect(graph.fragments().size()==9*n,"unexpected body count");
        for(const auto& body:graph.fragments()){
            auto ijk=graph.cells().at(body.cell.ordinal()).cell.index;
            const auto a=x[ijk[0]],b=x[ijk[0]+1],l=x[ijk[2]],h=x[ijk[2]+1];
            const auto width=2*pi/n,phi=width*ijk[1],end=phi+width;
            const auto V=(b*b-a*a)*width*(h-l)/2;
            const auto r=2*(b*b*b-a*a*a)/(3*(b*b-a*a)),rr=(a*a+b*b)/2;
            const auto z=(l+h)/2,zz=(h*h+h*l+l*l)/3;
            const auto X=r*(std::sin(end)-std::sin(phi))/width;
            const auto Y=r*(std::cos(phi)-std::cos(end))/width;
            const auto XX=rr*(.5+(std::sin(2*end)-std::sin(2*phi))/(4*width));
            const auto XY=rr*(std::cos(2*phi)-std::cos(2*end))/(4*width);
            auto cart=take(m.volume(body.id));
            auto rz=take(m.rz_volume(body.id));
            near(take(cart.at({})),V,V);near(take(rz.at({})),V,V);
            near(first(cart,0)/V,X);near(first(cart,1)/V,Y);near(first(cart,2)/V,z);
            near(mixed(cart,0,0),XX);near(mixed(cart,1,1),rr-XX);near(mixed(cart,2,2),zz);
            near(mixed(cart,0,1),XY);near(mixed(cart,0,2),X*z);near(mixed(cart,1,2),Y*z);
            near(take(rz.at({1,0}))/V+rz.center()[0],r);
            near(take(rz.at({0,1}))/V+rz.center()[1],z);
            near(mixed(rz,0,0),rr);near(mixed(rz,0,1),r*z);near(mixed(rz,1,1),zz);
        }
    }
}
void sweep(){
    const std::vector<std::string> edges{"0","1"};
    CylindricalGridView grid{"fixed","host",{0,0},edges,edges,FullTurnUniformSectors{1}};
    auto graph=snapshot(build_material_topology(definition("z-1/4-r*r/2",Coordinates::RPhiZ),grid,options()));
    std::size_t previous=0;
    for(double tolerance:{1.e-3,1.e-6,1.e-9,1.e-12}){
        MomentRequest p;p.tolerance=tolerance;
        auto m=take(prepare_moments(graph,p));
        double V=0,A=0,N=0;
        for(const auto& b:graph.fragments())if(b.material.value=="low")V+=take(take(m.volume(b.id)).at({}));
        for(const auto& f:graph.faces())if(f.role==g::FaceRole::MaterialInterface){
            auto s=take(m.face(f.id));
            A+=take(s.area({}));N+=take(s.normal({}))[2];
        }
        auto area=2*pi*(2*std::sqrt(2.)-1)/3;
        near(A,area,area,tolerance);near(N,pi,pi);near(V,pi/2,pi/2);
        const auto& r=m.report();
        expect(r.subdivisions>=previous,"subdivision count decreased");previous=r.subdivisions;
        std::cout<<tolerance<<" "<<r.subdivisions<<" "<<r.mapping_points<<" "<<r.peak_bytes
                 <<" "<<r.maximum_estimated_error
                 <<" "<<std::abs(A-area)/area<<" "<<std::abs(N-pi)/pi<<" "<<std::abs(V-pi/2)/(pi/2)<<'\n';
    }
}
void narrow_sector(){
    const std::vector<std::string> r{"0","1"},z{"0",".001"};
    constexpr unsigned count=2048;
    CylindricalGridView grid{"thin","host",{0,0},r,z,FullTurnUniformSectors{count}};
    auto graph=snapshot(build_material_topology(definition("z-2",Coordinates::RPhiZ),grid,options()));
    MomentRequest request;
    request.xyz=MomentDegrees{0,8,0};
    const auto table=take(prepare_moments(graph,request));
    const double width=2*pi/count;
    for(const auto& f:graph.faces())if(f.direction.axis==0){
        const auto face=take(table.face(f.id));
        const auto c=face.center();
        if(c[0]<.99||c[1]<0||c[1]>width)continue;
        // Independent composite Simpson integral, normalized by the local
        // angular scale. A global unit scale would hide the high-order loss.
        constexpr unsigned n=4096;
        long double integral=0;
        for(unsigned j=0;j<=n;++j){
            const long double y=std::sin((long double)width*j/n)-c[1];
            integral+=(j==0||j==n?1:(j%2?4:2))*std::pow(y/(width/2),8);
        }
        near(take(face.area({0,8,0}))/take(face.area({}))/std::pow(width/2,8),
             double(integral/(3*n)),1,5e-11);
        return;
    }
    throw std::runtime_error("missing first radial wall");
}

void cylinder(bool curved){
    std::vector<std::string> r{"0","1"},z{"0","1"};
    for(unsigned sectors:{1u,4u}){
        CylindricalGridView grid{"cylinder","host",{0,0},r,z,FullTurnUniformSectors{sectors}};
        auto def=definition(curved?"z-1/4-r*r/2":"z-2",Coordinates::RPhiZ);
        auto graph=snapshot(build_material_topology(def,grid,options()));
        MomentRequest request;request.rz=MomentDegrees{};
        auto geometry=take(prepare_moments(graph,request));
        double volume=0,xx=0,rz=0,area=0,nz=0,nxx=0;
        for(const auto& b:graph.fragments())if(b.material.value=="low"){
            const auto m=take(geometry.volume(b.id));
            const auto a=take(geometry.rz_volume(b.id));
            near(take(m.at({})),take(a.at({})));
            volume+=take(m.at({}));
            xx+=second(m,0);
            rz+=take(a.at({1,0}))+a.center()[0]*take(a.at({}));
        }
        for(const auto& f:graph.faces()){
            auto m=take(geometry.face(f.id));
            if(curved?f.role==g::FaceRole::MaterialInterface:f.direction.axis==0){
                area+=take(m.area({}));
                nz+=take(m.normal({}))[2];
                nxx+=normal_xx(m);
                near(take(take(geometry.rz_face(f.id)).area({})),take(m.area({})));
            }
        }
        near(volume,curved?pi/2:pi);
        near(xx,curved?pi*7/48:pi/4);
        near(rz,curved?pi*11/30:2*pi/3);
        near(area,curved?2*pi*(2*std::sqrt(2.)-1)/3:2*pi,1,curved?5e-10:5e-13);
        near(nz,curved?pi:0);
        near(nxx,curved?-pi/4:pi);
        if(curved){
            expect(geometry.report().recurrence_solves&&geometry.report().subdivisions,"refinement not exercised");
            request.maximum_depth=0;
            auto fail=prepare_moments(graph,request);
            expect(!fail&&fail.diagnostics.at(0).code=="MOMENT_ACCURACY","depth limit ignored");
            request.maximum_depth=12;request.maximum_leaves=1;
            expect(!prepare_moments(graph,request),"leaf limit ignored");
        }else{
            request.xyz.reset();
            const auto rz_only=take(prepare_moments(graph,request));
            const auto id=graph.fragments().front().id;
            expect(!rz_only.volume(id),"unrequested XYZ family exposed");
            near(take(take(rz_only.rz_volume(id)).at({})),pi/sectors);
        }
    }
}
}
int main(int argc,char** argv)try{
    const std::string test=argc>1?argv[1]:"";
    if(test=="cartesian"){
        box();translated();decimal_grid();
        sphere();envelope();convex_flags();tiny_openings();
    }else if(test=="cylinder"){
        cylinder(false);narrow_sector();wls();
        cylinder(true);sweep();
    }else if(test=="plane"){
        planar(false);planar(true);
    }else if(test=="tilt"){
        tilt();extrusion();
    }else if(test=="section"){
        section();end_layers();saddle();
    }else throw std::runtime_error("expected a moment test name");
    std::cout<<test<<" passed\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}

// 2026-12-27 15:03 +0800 | Kunpeng Zhong | create (Codex-assisted)
