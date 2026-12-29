// SPDX-License-Identifier: GPL-3.0-only
#include "moment_cases.hpp"
#include <algoplasma/geometry/cylindrical_grid.hpp>
#include <algorithm>

using namespace moment_cases;
namespace {
void line_of_revolution(Coordinates system){
    const std::vector<std::string> radii{"0",".375","1"},heights{"0",".375",".5","1"};
    const CylindricalGridView mesh{"cone","1",{2,0},radii,heights,FullTurnUniformSectors{4},{-1,2,-4}};
    const auto f=system==Coordinates::XYZ?"2*z-.5-sqrt(x*x+y*y)":"2*z-.5-r";
    const auto graph=snapshot(build_material_topology(definition(f,system),mesh,options()));
    const ExactPhysicalPoint tip{Coordinates::RPhiZ,{"0","2","1/4"}};
    const ExactPhysicalPoint flank{Coordinates::XYZ,{"3/20","1/5","3/8"}};
    std::size_t tips=0,roots=0;
    for(const auto& face:graph.faces())if(face.role==g::FaceRole::MaterialInterface){
        const auto support=face.geometry.finite_support();
        const auto origin=take(support.query(tip));
        if(!origin.pieces.empty()){
            ++tips;
            const auto value=take(origin.pieces.at(0).sources.at(0).query(tip));
            expect(value.exact_value=="0"&&!value.gradient&&!value.exact_gradient&&
                value.smoothness==Smoothness::NonsmoothCandidate,"the original cone tip has no Cartesian gradient");
            const auto normal=take(support.effective_normals(tip));
            expect(normal.state==GeometryQueryState::Unresolved&&normal.uses.size()==1&&
                !normal.uses[0].normal.unit_components,"the cone tip cannot publish a fabricated unit normal");
            const auto native=take(graph.reference_normals(face.id,tip));
            expect(native.state==GeometryQueryState::Unresolved&&native.finite_normals.empty(),
                "the pointwise reference normal is ambiguous at the apex");
        }
        const auto sample=take(support.query(flank));
        if(sample.pieces.empty())continue;
        ++roots;
        const auto value=take(sample.pieces.at(0).sources.at(0).query(flank));
        expect(value.exact_value=="0"&&value.exact_gradient&&value.gradient,"the exact cap circle contains its rational XYZ witness");
        const auto ray=take(support.effective_normals(flank));
        expect(ray.state==GeometryQueryState::Complete&&ray.uses.size()==1,"one smooth-ray normal");
        const auto& n=ray.uses.front().normal;
        expect(n.target_reached&&n.binary64_enclosure.has_value(),"a certified cone gradient away from the axis");
        const std::array<double,3> normal{-.6,-.8,2};
        for(std::size_t i=0;i<3;++i){
            const auto range=n.binary64_enclosure->at(i);
            const auto expected=normal[i]/std::sqrt(5.);
            expect(range.lower-1.e-15<=expected&&range.upper+1.e-15>=expected,"true normalized physical gradient");
        }
    }
    expect(tips==4&&roots==2,"all sector closures share the tip and both height levels meet the true cap circle");

    MomentRequest request;
    request.rz=MomentDegrees{3,3,2};
    const auto prepared=take(prepare_moments(graph,request));
    double xyz=0,rz=0,radial=0,area=0,nr=0,nz=0;
    for(const auto& fragment:graph.fragments())if(fragment.material.value=="low"){
        xyz+=take(take(prepared.volume(fragment.id)).at({}));
        const auto row=take(prepared.rz_volume(fragment.id));
        const auto v=take(row.at({}));
        rz+=v;
        radial+=take(row.at({1,0}))+row.center()[0]*v;
    }
    for(const auto& face:graph.faces())if(face.role==g::FaceRole::MaterialInterface){
        const auto eb=take(prepared.rz_face(face.id));
        area+=take(eb.area({}));
        const auto normal=take(eb.normal({}));
        nr+=normal[0];nz+=normal[2];
    }
    // Directly integrate 2 pi r (1/4 + r/2) and the straight generator.
    near(xyz,7*pi/12,pi);near(rz,xyz,pi);near(radial,5*pi/12,pi);
    near(area,std::sqrt(5.)*pi/2,pi);near(nr,-pi/2,pi);near(nz,pi,pi);
}
// The meridian disk is fully contained even when no host carrier sees
// a crossing. Normals below are in the physical pointwise (r,phi,z) frame.
void circular_meridian(bool sphere,std::size_t sectors,std::vector<std::string> r,std::vector<std::string> z){
    const CylindricalGridView grid{"revolve","1",{2,0},r,z,FullTurnUniformSectors{sectors},{-3,5,-2}};
    const auto law=sphere?"r*r+(z-.5)^2-.25^2":"(r-.5)^2+(z-.5)^2-.25^2";
    const auto graph=snapshot(build_material_topology(definition(law,Coordinates::RPhiZ),grid,options()));
    MomentRequest request;
    request.rz=MomentDegrees{3,3,2};
    const auto bank=take(prepare_moments(graph,request));
    const double R=.25,V=sphere?4*pi*R*R*R/3:pi*pi*R*R,A=sphere?4*pi*R*R:2*pi*pi*R;
    double low=0,other=0,area=0,radial=0,nz=0,rz=0;
    std::size_t faces=0,poles=0;
    const ExactPhysicalPoint pole{Coordinates::RPhiZ,{"0","2","3/4"}};
    for(const auto& body:graph.fragments()){
        const auto value=take(take(bank.volume(body.id)).at({}));
        expect(value>0&&std::isfinite(value),"only actual positive-volume components");
        (body.material.value=="low"?low:other)+=value;
        if(body.material.value=="low")rz+=take(take(bank.rz_volume(body.id)).at({}));
    }
    for(const auto& face:graph.faces())if(face.role==g::FaceRole::MaterialInterface){
        ++faces;
        const auto xyz=take(bank.face(face.id));
        const auto rzrow=take(bank.rz_face(face.id));
        area+=take(xyz.area({}));
        radial+=take(rzrow.normal({}))[0];nz+=take(rzrow.normal({}))[2];
        if(!sphere||take(face.geometry.query(pole)).location==FacePointState::Outside)continue;
        if(r.size()==2&&z.size()==2)expect(take(face.geometry.query(pole)).location==
            (sectors==1?FacePointState::Interior:FacePointState::Boundary),"wrong relative topology at smooth pole");
        ++poles;
        const auto reference=take(graph.reference_normals(face.id,pole));
        expect(reference.state==GeometryQueryState::Complete&&reference.finite_normals.size()==1,
            "a regular pole has one regular Cartesian normal");
        const auto& normal=reference.finite_normals.front().normal;
        expect(normal.target_reached&&normal.binary64_enclosure&&normal.binary64_enclosure->at(2).lower>1-1e-14,
            "rotation preserves the upward pole normal");
    }
    near(low,V,V);near(rz,V,V);near(other,pi-V,pi-V);near(area,A,A);
    near(radial,sphere?pi*pi*R*R:2*pi*pi*R*R,A);near(nz,0,A);
    expect(poles==(sphere?sectors:0u),"each incident patch shares one actual pole");
    if(!sphere&&r.size()==2&&z.size()==2)
        expect(faces==sectors&&graph.fragments().size()==2*sectors,"one closed loop and its complement in each sector");
}

// z = 1/2 + (1/4) cos(3 pi r). The stationary levels touch z walls
// and the same chamber can have two disjoint closures on either side.
void radial_wave(Coordinates system,std::size_t sectors){
    const CylindricalGridView grid{"wave","1",{2,0},{"0",".2",".75","1"},
        {"0",".25",".5",".75","1"},FullTurnUniformSectors{sectors},{2,-5,3}};
    const auto f=system==Coordinates::XYZ?"z-.5-.25*cos(3*pi*sqrt(x*x+y*y))":"z-.5-.25*cos(3*pi*r)";
    const auto graph=snapshot(build_material_topology(definition(f,system),grid,options()));
    MomentRequest request;
    request.rz=MomentDegrees{3,3,2};
    const auto bank=take(prepare_moments(graph,request));
    double xyz=0,rz=0,other=0,area=0,radial=0,nz=0;
    for(const auto& body:graph.fragments()){
        const auto v=take(take(bank.volume(body.id)).at({}));
        (body.material.value=="low"?xyz:other)+=v;
        if(body.material.value=="low")rz+=take(take(bank.rz_volume(body.id)).at({}));
    }
    const ExactPhysicalPoint peak{Coordinates::XYZ,{"0","0","3/4"}};
    std::size_t poles=0;
    for(const auto& face:graph.faces())if(face.role==g::FaceRole::MaterialInterface){
        const auto eb=take(bank.rz_face(face.id));
        area+=take(take(bank.face(face.id)).area({}));
        radial+=take(eb.normal({}))[0];
        nz+=take(eb.normal({}))[2];
        if(take(face.geometry.query(peak)).location==FacePointState::Outside)continue;
        ++poles;
        const auto normals=take(graph.reference_normals(face.id,peak));
        expect(normals.state==GeometryQueryState::Complete&&normals.finite_normals.size()==1&&
            normals.finite_normals.at(0).normal.binary64_enclosure->at(2).lower>1-1e-14,
            "the vanishing radial slope at r=0 admits one regular axial normal");
    }
    expect(poles==sectors,"the point on the axis belongs to every incident angular sector");
    // The three half-periods have the same speed. Pair r with 1-r
    // before evaluating the complete elliptic integral of the second kind.
    const double volume=pi/2-1/(9*pi),slope=3*pi/4,scale=std::hypot(1.,slope);
    near(xyz,volume,volume);near(rz,volume,volume);near(other,pi-volume,pi);
    near(area,2*scale*std::comp_ellint_2(slope/scale),pi);
    near(radial,pi/2,pi);near(nz,pi,pi);
}

void translated(std::size_t sectors){
    const CylindricalGridView mesh{"translated","1",{0,0},{"0","1"},
        {"1000000000000","1000000000000.1"},FullTurnUniformSectors{sectors}};
    const auto graph=snapshot(build_material_topology(definition("z+1",Coordinates::RPhiZ),mesh,options()));
    MomentRequest request;
    request.rz=MomentDegrees{};
    const auto bank=take(prepare_moments(graph,request));
    const double v=.1*pi/sectors;
    for(const auto& body:graph.fragments()){
        const auto x=take(bank.volume(body.id));
        const auto y=take(bank.rz_volume(body.id));
        near(take(x.at({})),v,v);near(take(y.at({})),v,v);
        const double dx=(1.e12-x.center()[2])+.05,dy=(1.e12-y.center()[1])+.05;
        near(take(x.at({0,0,1})),v*dx,v);
        near(take(y.at({0,2})),v*(dy*dy+.01/12),v);
    }
}
void frequency_limit(){
    const CylindricalGridView mesh{"budget","1",{0,0},{"0","1"},{"0","1"},FullTurnUniformSectors{1}};
    const auto graph=snapshot(build_material_topology(definition("z-.5-.2*cos(1024*pi*r)",Coordinates::RPhiZ),mesh,options()));
    MomentRequest request;
    request.maximum_bytes=128*1024;
    const auto failed=prepare_moments(graph,request);
    expect(!failed&&failed.diagnostics.front().code=="MOMENT_BUDGET","unbounded oscillatory chart allocation");
}
void membership(std::size_t sectors){
    const CylindricalGridView mesh{"signed","1",{0,0},{"0","1"},{"0","1"},FullTurnUniformSectors{sectors}};
    for(unsigned kind=0;kind<3;++kind){
        const auto f=kind==0?"r*r+(z-.5)^2-.25^2":kind==1?".5+.25*cos(pi*r)-z":
            "z-.3-.1*cos((pi*r)*0)-.1*cos(pi*r)";
        const auto graph=snapshot(build_material_topology(definition(f,Coordinates::RPhiZ),mesh,options()));
        const auto bank=take(prepare_moments(graph));
        double low=0;
        for(const auto& body:graph.fragments())if(body.material.value=="low")
            low+=take(take(bank.volume(body.id)).at({}));
        near(low,kind==0?pi/48:kind==1?pi/2+1/pi:.4*pi-.4/pi,pi);
        for(bool inner:{false,true}){
            const auto x=inner?"1/10":"1/2";
            const ExactPhysicalPoint p{Coordinates::XYZ,{x,x,kind==2?"2/5":"1/2"}};
            unsigned hits=0;
            for(const auto& body:graph.fragments())if(take(body.volume.query(p)).state==FragmentPointState::Interior){
                expect((body.material.value=="low")==((kind==1)!=inner),"wrong material in a meridian chamber");
                ++hits;
            }
            expect(hits==1,"a regular interior point must have exactly one owner");
        }
    }
}
}
int main()try{
    translated(1);translated(4);
    frequency_limit();
    membership(1);membership(4);
    radial_wave(Coordinates::XYZ,1);
    radial_wave(Coordinates::RPhiZ,4);
    line_of_revolution(Coordinates::RPhiZ);
    line_of_revolution(Coordinates::XYZ);
    for(bool sphere:{false,true})for(const auto n:{1u,5u}){
        circular_meridian(sphere,n,{"0","1"},{"0","1"});
        circular_meridian(sphere,n,{"0",".125",".25",".5",".75","1"},{"0",".25",".5",".75","1"});
    }
    return 0;
}catch(const std::exception& error){
    std::cerr<<error.what()<<'\n';
    return 1;
}

// 2026-12-26 19:01 +0800 | Kunpeng Zhong | create (Codex-assisted)
