// SPDX-License-Identifier: GPL-3.0-only
#include "moment_cases.hpp"
#include <algoplasma/geometry/level_set.hpp>
#include <algoplasma/geometry/level_set_change.hpp>
#include <limits>

using namespace moment_cases;
namespace {
NodalLevelSet samples(std::vector<double> values){
    NodalLevelSet f;
    f.grid_id="rz";f.grid_version="1";f.geometry_version="geometry";f.layer={2,0};
    f.negative={"low"};f.positive={"high"};f.tags={{"wall"}};
    f.values=std::move(values);
    return f;
}

// Rebuild from a straight cone to a kinked cap on one physical lattice.
// Integrate 2*pi*r*z(r) exactly on the two half intervals.
void evolve(std::size_t sectors){
    const std::vector<std::string> r{"0",".5","1"},z{"0","1"};
    const CylindricalGridView mesh{"rz","1",{2,0},r,z,FullTurnUniformSectors{sectors},{-3,2,-1}};
    auto f=samples({-.25,.75,-.5,.5,-.75,.25});
    const auto cone=snapshot(build_material_topology(f,mesh,options()));
    f.values[4]=-.25;f.values[5]=.75;
    f.geometry_version="next";
    auto next=options();next.geometry_version="next";
    const auto cap=snapshot(build_material_topology(f,mesh,next));
    f.values.clear();f.tags.clear();
    const auto move=take(compare_level_sets(cone,cap,next.budget));
    expect(move.changed_node_signs==0&&move.displacement_bound&&
           *move.displacement_bound>=.5&&*move.displacement_bound<=std::sqrt(1.25),
           "matching RZ simplex edges include merged diagonal traces");
    expect(!compare_level_sets(cap,cap,next.budget),"repeated geometry version");
    for(const auto* graph:{&cone,&cap}){
        const bool straight=graph==&cone;
        MomentRequest request;
        request.rz=MomentDegrees{3,3,2};
        const auto bank=take(prepare_moments(*graph,request));
        const ExactPhysicalPoint probe{Coordinates::XYZ,{"3/20","1/5","3/8"}};
        const ExactPhysicalPoint test{Coordinates::XYZ,{"9/20","3/5","1/2"}};
        const ExactPhysicalPoint tip{Coordinates::RPhiZ,{"0","2","1/4"}};
        double low=0,rz=0,total=0,area=0,nr=0,nz=0,radial=0,height=0;
        unsigned tips=0,hits=0,owners=0;
        for(const auto& body:graph->fragments()){
            const auto v=take(take(bank.volume(body.id)).at({}));
            total+=v;
            if(body.material.value=="low"){
                const auto row=take(bank.rz_volume(body.id));
                low+=v;rz+=take(row.at({}));
                radial+=take(row.at({1,0}))+row.center()[0]*v;
                height+=first(take(bank.volume(body.id)),2);
            }
            if(take(body.volume.query(test)).state==FragmentPointState::Interior){
                expect((body.material.value=="low")==straight,"new chambers have their own finite support");
                ++owners;
            }
        }
        for(const auto& face:graph->faces())if(face.role==g::FaceRole::MaterialInterface){
            expect(face.surface_tags.size()==1&&face.surface_tags[0].value=="wall","own interface tags");
            expect(graph->fragments().at(face.sides[0].fragment->ordinal()).material.value=="low","negative side");
            const auto row=take(bank.rz_face(face.id));
            area+=take(row.area({}));
            const auto n=take(row.normal({}));nr+=n[0];nz+=n[2];
            near(take(take(bank.face(face.id)).area({})),take(row.area({})));
            const auto support=face.geometry.finite_support();
            if(!take(support.query(tip)).pieces.empty()){
                ++tips;
                expect(take(graph->reference_normals(face.id,tip)).state==GeometryQueryState::Unresolved,"axis tip");
            }
            const auto q=take(support.query(probe));
            if(q.pieces.empty())continue;
            ++hits;
            const auto source=q.pieces.front().sources.at(0);
            expect(take(source.query(probe)).exact_value=="0","finite root");
            expect(take(source.query(test)).exact_value==(straight?"-1/8":"1/8"),"owned continuous trace");
            const auto normal=take(graph->reference_normals(face.id,probe));
            expect(normal.state==GeometryQueryState::Complete,"reference normal");
            const auto bounds=*normal.finite_normals.at(0).normal.binary64_enclosure;
            const std::array<double,3> expected{-.3,-.4,1};
            for(std::size_t i=0;i<3;++i){
                const auto x=expected[i]/std::sqrt(1.25);
                expect(bounds[i].lower-1.e-15<=x&&bounds[i].upper+1.e-15>=x,"oriented normal");
            }
        }
        expect(tips==sectors&&hits==1&&owners==1,"axis and full-turn ownership");
        near(total,pi,pi);near(low,straight?7*pi/12:3*pi/8,pi);near(rz,low,pi);
        near(radial,straight?5*pi/12:23*pi/96,pi);
        near(height,straight?17*pi/96:7*pi/96,pi);
        near(area,std::sqrt(1.25)*pi,pi);near(nr,straight?-pi/2:pi/4,pi);near(nz,pi,pi);
    }
}
// F=-1-r+4z on the lower triangle and F=-1+r+2z on
// the upper one. They meet at (1/3,1/3). A bilinear interpolant
// would have a different zero locus and a different volume.
void crease(){
    const std::vector<std::string> knots{"0","1"};
    const CylindricalGridView grid{"rz","1",{2,0},knots,knots,FullTurnUniformSectors{1}};
    const auto graph=snapshot(build_material_topology(samples({-1,1,-2,2}),grid,options()));
    MomentRequest request;request.rz=MomentDegrees{3,3,2};
    const auto bank=take(prepare_moments(graph,request));
    double volume=0,nr=0,nz=0;
    unsigned hits=0,uses=0;
    const ExactPhysicalPoint ridge{Coordinates::XYZ,{"1/3","0","1/3"}};
    const ExactPhysicalPoint inside{Coordinates::XYZ,{"2/3","0","5/12"}};
    for(const auto& f:graph.fragments())if(f.material.value=="low")
        volume+=take(take(bank.volume(f.id)).at({}));
    for(const auto& face:graph.faces())if(face.role==g::FaceRole::MaterialInterface){
        const auto normal=take(take(bank.rz_face(face.id)).normal({}));
        nr+=normal[0];nz+=normal[2];
        const auto support=face.geometry.finite_support();
        if(!take(support.query(inside)).pieces.empty())++hits;
        const auto q=take(support.query(ridge));
        if(q.pieces.empty())continue;
        ++uses;
        const auto source=take(q.pieces.front().sources.at(0).query(ridge));
        expect(source.exact_value=="0"&&!source.gradient&&source.smoothness==Smoothness::NonsmoothCandidate,
            "both traces agree at the kink and original gradients differ");
        expect(take(graph.reference_normals(face.id,ridge)).state==GeometryQueryState::Complete,
            "one limiting normal per incident physical face");
        expect(take(support.effective_normals(ridge)).state==GeometryQueryState::Unresolved,
            "the physical source at the kink has no unique gradient");
    }
    expect(hits==1&&uses==2,"bounded true faces and a shared crease");
    near(volume,23*pi/54,pi);near(nr,-pi/6,pi);near(nz,pi,pi);
}
void components(){
    const std::vector<std::string> r{"1","2"},z{"0","1"};
    const CylindricalGridView grid{"rz","1",{2,0},r,z,FullTurnUniformSectors{1}};
    // The two positive corners are disconnected on the declared diagonal.
    const auto graph=snapshot(build_material_topology(samples({-1,1,1,-1}),grid,options()));
    expect(graph.fragments().size()==3,"positive-area connectivity on the chosen diagonal");
    const auto bank=take(prepare_moments(graph));
    double negative=0;
    unsigned found=0;
    for(const auto& f:graph.fragments()){
        const auto volume=take(take(bank.volume(f.id)).at({}));
        if(f.material.value=="low")negative+=volume;
        for(const auto& z:{"1/8","7/8"}){
            const ExactPhysicalPoint witness{Coordinates::XYZ,{z[0]=='1'?"15/8":"9/8","0",z}};
            if(take(f.volume.query(witness)).state==FragmentPointState::Interior){
                expect(f.material.value=="high","nonconvex region winding");
                ++found;
            }
        }
    }
    expect(found==2,"one owner per positive-corner witness");
    near(negative,9*pi/4,pi);
    const auto diagonal=snapshot(build_material_topology(samples({0,1,-1,0}),grid,options()));
    const auto diag=take(prepare_moments(diagonal));
    double area=0;
    for(const auto& face:diagonal.faces())if(face.role==g::FaceRole::MaterialInterface)
        area+=take(take(diag.face(face.id)).area({}));
    near(area,3*std::sqrt(2.)*pi,pi);
}

void thin_slice(){
    const std::vector<std::string> r{"0","1"},z{"1","2"};
    const CylindricalGridView grid{"rz","1",{2,0},r,z,FullTurnUniformSectors{1}};
    const double b=0x1.8p62;
    const auto graph=snapshot(build_material_topology(samples({-1,b,-1,b}),grid,options()));
    for(bool cartesian:{false,true}){
        MomentRequest q;
        q.rz=MomentDegrees{0,0,0};
        if(!cartesian)q.xyz.reset();
        const auto bank=take(prepare_moments(graph,q));
        double mass=0;
        for(const auto& body:graph.fragments())if(body.material.value=="low")
            mass+=take(take(bank.rz_volume(body.id)).at({}));
        const auto expected=pi/(b+1);
        near(mass,expected,expected,2e-12);
    }
    // RZ uses the local radial span, even below the absolute radial ulp.
    const CylindricalGridView ring{"rz","1",{2,0},z,r,FullTurnUniformSectors{1}};
    const auto shell=snapshot(build_material_topology(samples({-1,-1,b,b}),ring,options()));
    MomentRequest q;
    q.xyz.reset();q.rz=MomentDegrees{0,0,0};
    const auto result=take(prepare_moments(shell,q));
    const auto h=1/(b+1);
    double mass=0;
    for(const auto& body:shell.fragments())if(body.material.value=="low")
        mass+=take(take(result.rz_volume(body.id)).at({}));
    near(mass,pi*h*(2+h),pi*h*(2+h),2e-12);
    const auto xyz=prepare_moments(shell);
    expect(!xyz&&xyz.diagnostics.front().code=="MOMENT_RANGE","unresolved XYZ shell needs a range diagnostic");
}

// The two triangles in the last corner form a square of side h. The
// seam lies below one ulp of both absolute coordinates. Its normal has
// no axial component, so a volume-only check cannot detect a wrong row.
void thin_seam(unsigned sectors){
    const std::vector<std::string> r{"1","2"},z{"0","1"};
    const CylindricalGridView mesh{"rz","1",{2,0},r,z,FullTurnUniformSectors{sectors}};
    const double b=0x1.8p62,h=1/(b+1);
    const auto graph=snapshot(build_material_topology(samples({b,b,b,-1}),mesh,options()));
    MomentRequest q;
    q.xyz.reset();
    q.rz=MomentDegrees{2,2,2};
    const auto bank=take(prepare_moments(graph,q));
    unsigned count=0;
    for(const auto& face:graph.faces())if(face.direction.axis==1){
        const auto& body=graph.fragments().at(face.sides[0].fragment.value().ordinal());
        if(body.material.value!="low")continue;
        const auto seam=take(bank.rz_face(face.id));
        near(seam.center()[0],2);
        near(seam.center()[1],1);
        const double area=take(seam.area({}));
        near(area,h*h,h*h,2e-12);
        for(unsigned d=1;d<=2;++d)for(unsigned j=0;j<=d;++j){
            const double scale=area*std::pow(h,int(d));
            const double ref=(d==1?-1.:1.)/((j+1)*(d-j+1));
            near(take(seam.area({d-j,j}))/scale,ref,1,2e-12);
            const auto n=take(seam.normal({d-j,j}));
            for(unsigned a=0;a<3;++a)near(n[a]/scale,a==1?ref:0,1,2e-12);
        }
        ++count;
    }
    expect(count==sectors,"one small angular opening per sector");
}

void shared_axis(){
    const std::vector<std::string> knots{"0","1"};
    const CylindricalGridView grid{"rz","1",{2,0},knots,knots,FullTurnUniformSectors{4}};
    for(bool crosses:{false,true}){
        const auto f=crosses?samples({-.5,.5,-.5,.5}):samples({1,1,1,1});
        const auto graph=snapshot(build_material_topology(f,grid,options()));
        std::vector<std::size_t> ids;
        for(auto z:{"1/4","3/4"}){
            ExactPhysicalPoint point{Coordinates::XYZ,{"0","0",z}};
            unsigned count=0;
            for(const auto& feature:graph.features())if(feature.dimension==1){
                if(!take(feature.geometry.query(point,options().budget)).hit)continue;
                ++count;
                ids.push_back(feature.id.ordinal());
                expect(feature.faces.size()==4&&feature.fragments.size()==4,
                       "axis segment must touch every incident sector");
            }
            expect(count==1,"axial segment replicated per sector");
        }
        expect((ids[0]!=ids[1])==crosses,"wrong subdivision of axial trace");
    }
}

void sign_patterns(){
    const std::vector<std::string> knots{"0","1"};
    const CylindricalGridView grid{"rz","1",{2,0},knots,knots,FullTurnUniformSectors{1}};
    const std::vector<std::string> radial{"0","1","2"};
    const CylindricalGridView split{"rz","1",{2,0},radial,knots,FullTurnUniformSectors{2}};
    for(const double sign:{1.,-1.}){
        const auto f=samples({sign,sign,0,0,sign,sign});
        const auto wall=take(build_material_topology(f,split,options()));
        expect(!wall.snapshot&&wall.failures.front().diagnostics.front().code=="LEVEL_SET_ZERO_REGION",
               "a nonseparating zero wall cannot become a material channel");
    }
    for(unsigned pattern=0;pattern<81;++pattern){
        auto field=samples({});
        unsigned mask=pattern;
        for(unsigned j=0;j<4;++j){
            field.values.push_back(static_cast<int>(mask%3)-1);
            mask/=3;
        }
        const auto& f=field.values;
        const bool flat=f[0]==0&&f[3]==0&&(f[1]==0||f[2]==0);
        const auto built=take(build_material_topology(field,grid,options()));
        if(f[0]==0&&f[3]==0&&f[1]*f[2]>0){
            expect(!built.snapshot&&built.failures.front().diagnostics.front().code=="LEVEL_SET_ZERO_REGION",
                "reject a zero diagonal with no opposite material");
            continue;
        }
        if(flat){
            expect(!built.snapshot&&built.failures.front().diagnostics.front().code=="LEVEL_SET_FLAT",
                "reject a zero plateau");
            continue;
        }
        expect(built.snapshot.has_value(),"an admissible triangular sign pattern");
        const auto& graph=*built.snapshot;
        const auto bank=take(prepare_moments(graph));
        double total=0;
        for(const auto& body:graph.fragments()){
            const auto v=take(take(bank.volume(body.id)).at({}));
            expect(v>0,"component has positive physical volume");
            total+=v;
        }
        near(total,pi,pi);
        for(const auto& face:graph.faces()){
            if(face.direction.axis==1)
                expect(face.sides[0].fragment==face.sides[1].fragment&&face.sides[0].sigma==-face.sides[1].sigma,
                    "one seam per chamber with opposite uses");
        }
    }
}

void owned_grid(){
    std::vector<std::string> knots;
    auto f=samples({});
    for(int j=0;j<34;++j)knots.push_back(std::to_string(j));
    const CylindricalGridView grid{"rz","1",{2,0},knots,knots,FullTurnUniformSectors{1}};
    f.source.value="sampled field/rz";
    unsigned seed=1303;
    for(std::size_t i=0;i<knots.size()*knots.size();++i){
        seed=1664525u*seed+1013904223u;
        f.values.push_back((int(seed%1000)-499.5)/512.);
    }
    f.values.front()=0.;
    const auto prior=snapshot(build_material_topology(f,grid,options()));
    expect(prior.cells().size()==33*33,"sample count independent of parser quotas");
    const auto old=prior.identity_key();
    f.values.front()=-0.;
    expect(snapshot(build_material_topology(f,grid,options())).identity_key()==old,"signed zero");
    f.values.back()*=2;
    const auto later=snapshot(build_material_topology(f,grid,options()));
    expect(later.identity_key()!=old&&prior.identity_key()==old,"sample content binds the snapshot");
    for(const auto& face:prior.faces())if(face.role==g::FaceRole::MaterialInterface){
        const auto source=face.geometry.finite_support().piece(0).source(0);
        expect(source.declaration_index()==0&&source.source()==f.source,"the one physical source");
        expect(!source.analytic_definition()&&!face.geometry.finite_support().analytic_definition(),
               "sampled data must never leak into an analytic evaluator");
        bool blocked=false;
        try{(void)source.definition();}catch(const std::logic_error&){blocked=true;}
        expect(blocked,"sampled sources do not have an analytic expression");
        return;
    }
    throw std::runtime_error("missing source witness");
}

void aligned(){
    const std::vector<std::string> r{"0",".25","1"},z{"0",".2","1"};
    const CylindricalGridView grid{"rz","1",{2,0},r,z,FullTurnUniformSectors{3}};
    auto f=samples({1,1,1,0,0,0,-1,-1,-1});
    const auto graph=snapshot(build_material_topology(f,grid,options()));
    MomentRequest request;request.rz=MomentDegrees{3,3,2};
    const auto bank=take(prepare_moments(graph,request));
    double area=0,normal=0;
    unsigned hits=0;
    for(const auto& face:graph.faces())if(face.role==g::FaceRole::MaterialInterface){
        const auto row=take(bank.rz_face(face.id));
        area+=take(row.area({}));normal+=take(row.normal({}))[0];
        const ExactPhysicalPoint p{Coordinates::XYZ,{"3/20","1/5","3/4"}};
        if(take(face.geometry.query(p)).location!=FacePointState::Outside)++hits;
    }
    near(area,pi/2,pi);near(normal,-pi/2,pi);
    expect(hits==1,"aligned radial face shared once");
    auto reject=[&](const NodalLevelSet& field,const MaterialTopologyOptions& o,const std::string& code){
        const auto failed=take(build_material_topology(field,grid,o));
        expect(!failed.snapshot&&!failed.failures.empty()&&
            failed.failures[0].diagnostics[0].code==code,code);
    };
    auto exhausted=options();exhausted.budget.maximum_records=0;
    const auto denied=take(build_material_topology(f,grid,exhausted));
    expect(!denied.snapshot&&denied.failures.at(0).kind==ImplicitTopologyFailureKind::BudgetExhausted,
        "work exhausted before RZ sample publication");
    auto limited=options();limited.limits.maximum_faces=1;
    reject(f,limited,"FACE_GRID_COUNT_BUDGET");
    limited=options();limited.limits.maximum_identity_characters=40;
    reject(f,limited,"TOPOLOGY_IDENTITY_BUDGET");
    limited=options();limited.limits.maximum_fragments=1;
    reject(f,limited,"TOPOLOGY_FRAGMENT_BUDGET");
    f.values[4]=std::numeric_limits<double>::quiet_NaN();
    reject(f,options(),"LEVEL_SET_SAMPLE");
    f.values[4]=1;f.values[3]=1;
    f.grid_version="stale";reject(f,options(),"LEVEL_SET_VERSION");
    f.grid_version="1";f.values.clear();reject(f,options(),"LEVEL_SET_SHAPE");
    f.values.assign(9,0);f.values.back()=1;reject(f,options(),"LEVEL_SET_FLAT");
}
}
int main()try{
    evolve(1);evolve(4);
    thin_seam(1);thin_seam(7);
    crease();components();aligned();shared_axis();sign_patterns();owned_grid();thin_slice();
    return 0;
}catch(const std::exception& e){
    std::cerr<<e.what()<<'\n';
    return 1;
}

// 2026-12-27 14:05 +0800 | Kunpeng Zhong | create (Codex-assisted)
