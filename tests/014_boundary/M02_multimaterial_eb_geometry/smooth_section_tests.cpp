// SPDX-License-Identifier: GPL-3.0-only
#include "moment_cases.hpp"

namespace {
using namespace moment_cases;

// Physical height above a unit square, expressed in a local frame.
// The whole graph lies in the test box, independent of its internal knots.
struct Example {
    std::string expression;
    long double amplitude;
    bool reverse=false;
};

MaterialTopologyRequest grid(bool reverse){
    auto r=cube();
    r.grid.edges[2]={"0",".406",".48",".516",".57","1"};
    r.grid.edges[1]=reverse?std::vector<std::string>{"-3","-2.73","-2.4","-2"}:
                            std::vector<std::string>{"0",".27",".6","1"};
    if(reverse){
        r.grid.edges[0].swap(r.grid.edges[2]);
        r.grid.edges[2]={"2","2.155","2.5","2.923","3"};
    }else r.grid.edges[0]={"0",".155",".5",".923","1"};
    return r;
}

// Composite Simpson on the original footprint. No trims, event coordinates
// or surface metric code are shared with the bounded chart implementation.
long double area(long double amplitude,int count){
    const auto tau=2*std::acos(-1.L);
    long double result=0;
    for(int i=0;i<=count;++i){
        const auto slope=.12L+tau*amplitude*std::cos(tau*i/count);
        const int weight=i==0||i==count?1:i%2?4:2;
        result+=weight*std::sqrt(1+slope*slope+.05L*.05L);
    }
    return result/(3*count);
}

void intersection(const MaterialConnectivity& graph,const Example& e){
    const auto sign=e.reverse?-1:1;
    const auto dx=.12+2*pi*e.amplitude*std::cos(pi);
    const auto length=std::sqrt(1+dx*dx+.05*.05);
    const int x=e.reverse?2:0,z=2-x;
    // A grid wall intersects the exact zero at u=1/2, v=1/2.
    for(std::int64_t i:{1,2}){
        ConnectivityIndex cell{i,1,2};
        ExactPhysicalPoint point{Coordinates::XYZ,{"1/2","1/2","103/200"}};
        if(e.reverse){
            cell={2,1,i};
            point.values={"103/200","-5/2","5/2"};
        }
        auto hit=take(graph.locate(cell,point));
        expect(hit.fragments.size()==2&&hit.faces.size()==3,"shared harmonic trim closure");
        const auto& cut=hit.faces.back();
        expect(cut.source&&cut.reference_normals.size()==1,"source gradient missing");
        const auto& n=cut.reference_normals.front();
        expect(n.target_reached&&n.unit_components,"normal proof absent");
        const auto rational=[](const std::string& value){
            const auto split=value.find('/');
            return split==std::string::npos?std::stold(value):
                std::stold(value.substr(0,split))/std::stold(value.substr(split+1));
        };
        const auto check=[&](int axis,double target){
            const auto& interval=(*n.unit_components)[axis];
            expect(rational(interval.lower)-2e-15<=target&&target<=rational(interval.upper)+2e-15,"wrong tilted normal");
        };
        check(x,-sign*dx/length);check(1,-sign*.05/length);check(z,sign/length);
        point.values[z]="257/500";
        auto interior=take(graph.locate(cell,point));
        expect(interior.fragments.size()==1&&interior.faces.size()==1,"spurious wave support");
        const auto owner=graph.fragments_at(cell)[interior.fragments.front()];
        expect(owner.material.value==(sign>0?"low":"high"),"wrong side of the sheet");
    }
}

void check(const Example& e){
    const auto r=grid(e.reverse);
    const auto graph=take(build_material_topology(definition(e.expression),r,ConnectivityOnly{}));
    const auto moments=take(prepare_moments(graph));
    const int x=e.reverse?2:0,z=2-x,sign=e.reverse?-1:1;
    const double shift=e.reverse?2:0;
    double mass=0,first_x=0,total=0;
    for(int i=0;i<4;++i)for(int j=0;j<3;++j)for(int k=0;k<5;++k){
        ConnectivityIndex p{i,j,k};
        if(e.reverse)std::swap(p[0],p[2]);
        const auto list=graph.fragments_at(p);
        for(std::size_t n=0;n<list.size();++n){
            const auto row=take(moments.volume(list[n].address));
            const auto volume=take(row.at({}));
            expect(volume>0,"empty body");
            total+=volume;
            if(list[n].material.value!=(sign>0?"low":"high"))continue;
            mass+=volume;
            first_x+=first(row,x)-shift*volume;
        }
    }
    near(total,1,1,5e-11);
    near(mass,.515,1,5e-11);
    near(first_x,.43/2+.12/3+.05/4-e.amplitude/(2*pi),1,5e-11);
    double area_sum=0,xx=0,planar=0,curved=0;
    std::array<double,3> normal{};
    graph.for_each_face([&](const ConnectivityFace& face){
        if(face.key.axis!=3){
            // One planar end wall and one interior curved opening.
            const bool end=face.key.axis==x&&face.key.anchor[x]==0;
            const bool lateral=face.key.axis==1&&face.key.anchor[1]==1;
            if(!end&&!lateral)return;
            const auto& owner=*face.sides[1];
            const auto part=graph.fragments_at(owner.cell)[owner.local];
            if(part.material.value!=(sign>0?"low":"high"))return;
            (end?planar:curved)+=take(take(moments.face(face.key)).area({}));
            return;
        }
        expect(face.source&&face.sides[0]&&face.sides[1],"unbound interface");
        const auto row=take(moments.face(face.key));
        const auto a=take(row.area({}));
        expect(a>0,"empty interface");
        area_sum+=a;
        const auto n=take(row.normal({}));
        for(int j=0;j<3;++j)normal[j]+=sign*n[j];
        std::array<unsigned,3> degree{};
        const double c=row.center()[x]-shift;
        degree[x]=1;
        const auto d=take(row.normal(degree))[x];
        degree[x]=2;
        xx+=sign*(take(row.normal(degree))[x]+2*c*d+c*c*n[x]);
    });
    const auto reference=area(e.amplitude,4096);
    near(area(e.amplitude,2048),reference,1,5e-13);
    near(planar,.43+.05/2,1,5e-11);
    near(curved,.43+.12/2+.05*.27,1,5e-11);
    near(area_sum,reference,1,5e-11);
    near(normal[x],-.12,1,5e-11);
    near(normal[1],-.05,1,5e-11);
    near(normal[z],1,1,5e-11);
    near(xx,-.12/3-e.amplitude/pi,1,5e-11);
    intersection(graph,e);
}

// The largest contribution of the first wave is bounded by pi*1e-22.
// For the second one |cos(t)-1| <= t^2/2 bounds it by 5e-62.
// These errors are far below the binary64 moment comparison below.
void large_wave(const std::string& formula,double volume,double wall,double dx,
                const std::string& zero){
    const auto graph=take(build_material_topology(definition(formula),cube(),ConnectivityOnly{}));
    const auto hit=take(graph.locate({0,0,0},{Coordinates::XYZ,{"0","1/2",zero}}));
    expect(hit.fragments.size()==2&&hit.faces.size()==3&&hit.faces.back().source,
           "lost the exact harmonic origin in topology");
    const auto list=graph.fragments_at({0,0,0});
    expect(list.size()==2,"unresolved harmonic fragments");
    const auto moments=take(prepare_moments(graph));
    bool opening=false,interface=false,found=false;
    for(std::size_t j=0;j<list.size();++j)if(list[j].material.value=="low"){
        found=true;
        const auto row=take(moments.volume(list[j].address));
        near(take(row.at({})),volume,1,5e-13);
    }
    graph.for_each_face([&](const ConnectivityFace& f){
        if(f.key.axis==3){
            interface=true;
            const auto surface=take(moments.face(f.key));
            near(take(surface.normal({}))[0],-dx,std::abs(dx),5e-13);
        }
        if(f.key.axis==0&&f.key.anchor[0]==0&&list[f.sides[1].value().local].material.value=="low"){
            opening=true;
            near(take(take(moments.face(f.key)).area({})),wall,1,5e-13);
        }
    });
    expect(found&&opening&&interface,"missing harmonic support");
}

void clipped_plane_wave(){
    // In the active y section, the clip at z=27/64 is y=1/2-2*x
    // up to a correction < 8e-61. It clips a triangle of area 1/16.
    auto r=cube();
    r.grid.edges[2]={"0",".421875","1"};
    const auto graph=take(build_material_topology(definition(
        "z-.390625-.125*x-.0625*y-1e18*(cos(pi*1e-40*x)-1)"),r,ConnectivityOnly{}));
    const auto moments=take(prepare_moments(graph));
    int cuts=0;
    graph.for_each_face([&](const ConnectivityFace& f){
        if(f.key.axis!=2||f.key.anchor[2]!=1)return;
        const auto& address=f.sides[0].value();
        const auto label=graph.fragments_at(address.cell)[address.local].material;
        const auto area=take(take(moments.face(f.key)).area({}));
        near(area,label.value=="low"?15./16:1./16,1,5e-13);
        ++cuts;
    });
    expect(cuts==2,"incorrect transverse aperture count");
}

void thin_end_wall(){
    // At x=.75 the last graph corner clears z=.57 by exactly 1e-8.
    // Directed edge differences preserve that opening on both owners.
    auto r=cube();
    r.grid.edges[0]={"0",".75","1"};
    r.grid.edges[2]={"0",".57","1"};
    const auto graph=take(build_material_topology(
        definition("z-.43-.12*x-.05*y-.00000001*sin(2*pi*x)"),r,ConnectivityOnly{}));
    const auto table=take(prepare_moments(graph));
    bool found=false;
    graph.for_each_face([&](const ConnectivityFace& f){
        if(f.key.axis!=0||f.key.anchor!=ConnectivityIndex{1,0,0})return;
        expect(f.sides[0].has_value()&&f.sides[1].has_value(),"unpaired harmonic clearance");
        const auto& row=*f.sides[0];
        if(graph.fragments_at(row.cell)[row.local].material.value=="high"){
            near(take(take(table.face(f.key)).area({})),.02500001,1,5e-13);
            found=true;
        }
    });
    expect(found,"missing harmonic end opening");
}

void reject(){
    auto r=grid(false);
    // A successful topology proof can need more digits than the bounded
    // integration chart. Neither a false opening nor a partial row is valid.
    // The offset is floor(10^94 / sqrt(2)). A 256-bit enclosure of
    // cos(pi/4) cannot resolve the O(1) residual after scaling.
    const auto unresolved=take(build_material_topology(
        definition("z-.4-.1*x-.04*y-(1e94*cos(pi*(.25+1e-120*x))-"
                   "7071067811865475244008443621048490392848359376884740365883398689953662392310535194251937671638)"),
        cube(),ConnectivityOnly{}));
    const auto failed=prepare_moments(unresolved);
    expect(!failed&&failed.diagnostics.front().code=="MOMENT_SUPPORT_UNAVAILABLE","ignored metric precision");
    const auto source=definition("z-.43-.12*x-.05*y-.03*sin(2*pi*x)");
    r.budget.maximum_refinement_steps=1;
    const auto limited=build_material_topology(source,r,ConnectivityOnly{});
    expect(!limited&&limited.diagnostics.front().code=="ANALYSIS_REFINEMENT_BUDGET","ignored proof limit");
    // The two physical levels induce distinct events closer than the
    // chart precision. Sharing one address would erase an opening.
    r=grid(false);
    r.grid.edges[2]={"0",".51",".510000000000000000000000000000000000000001","1"};
    const auto close=build_material_topology(source,r,ConnectivityOnly{});
    expect(!close&&close.diagnostics.front().code=="CONNECTIVITY_HEIGHT_UNRESOLVED","merged distinct events");
    const auto multiple=build_material_topology(
        definition("z-.43-.12*x-.05*y-.03*sin(2*pi*x)+.01*cos(pi*y)"),grid(false),ConnectivityOnly{});
    expect(!multiple&&multiple.diagnostics.front().code=="CONNECTIVITY_SECTION_UNSUPPORTED",
           "discarded second wave");
    // The cylindrical extractor shares the lowering pass. An axial
    // harmonic cannot be dropped when forming its transverse graph.
    const std::vector<std::string> radius{"0",".5","1"},level{"0",".5","1"};
    const CylindricalGridView cylinder{"disk","1",{0,0},radius,level,FullTurnUniformSectors{4}};
    const auto axial=build_material_topology(
        definition("z-.43-.11*sin(2*pi*x)+.03*cos(pi*z)"),cylinder,options());
    expect(!axial||!axial.value->snapshot,"lost axial term on a cylindrical chart");
    const auto mixed=build_material_topology(
        definition("z-.43-.12*x-.05*y-.03*sin(2*pi*(x+y))"),grid(false),ConnectivityOnly{});
    expect(!mixed&&mixed.diagnostics.front().code=="CONNECTIVITY_SECTION_UNSUPPORTED",
           "oblique phase treated as a coordinate profile");
}
}

int main()try{
    check({"z-.43-.12*x-.05*y-.00000001*sin(2*pi*x)",1.e-8L});
    check({"z-.43-.12*x-.05*y-.015*sin(2*pi*x)",.015L});
    check({".43+.12*(z-2)+.05*(y+3)+.112*cos(pi*(1/2-2*z))-x",.112L,true});
    large_wave("z-.4-.1*x-.04*y-1e18*sin(pi*1e-40*x)",.47,.42,.1,"21/50");
    const auto slope=std::ldexp(1.,-60);
    large_wave("z-.390625-x/1152921504606846976-y/1152921504606846976-1e18*(cos(pi*1e-40*x)-1)",
               .390625+slope,.390625+slope/2,slope,"900719925474099201/2305843009213693952");
    // An invariant transverse direction isolates tiny nonzero fluxes.
    large_wave("z-.4-1e18*sin(pi*1e-40*x)",.4,.4,pi*1e-22,"2/5");
    large_wave("z-.390625-1e18*(cos(pi*1e-40*x)-1)",.390625,.390625,-pi*pi*5e-63,"25/64");
    large_wave("z-.4-.1*x-.04*y-1e110*(cos(pi*1e-120*x)-1)",.47,.42,.1,"21/50");
    clipped_plane_wave();
    thin_end_wall();
    reject();
    std::cout<<"tilted harmonic sections passed\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}

// 2026-12-26 21:41 +0800 | Kunpeng Zhong | create (Codex-assisted)
