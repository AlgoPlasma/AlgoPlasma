// SPDX-License-Identifier: GPL-3.0-only
#include "hall_channel/hall_geometry.hpp"
#include <algoplasma/geometry/cylindrical_ml.hpp>
#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <set>
#include <stdexcept>

namespace g=algoplasma::geometry;
namespace v=g::implicit;
namespace {
std::size_t checks=0;
constexpr std::array<std::int64_t,3> coarse_origin{-11,23,-7},fine_origin{41,-29,13};
constexpr std::array<std::size_t,3> hall_ratio{6,2,2},pure_ratio{2,2,2};
void expect(bool pass,const char* message){
    ++checks;
    if(!pass)throw std::runtime_error(message);
}
template<class T>T take(g::Result<T> r){
    if(!r){
        const auto& d=r.diagnostics.front();
        throw std::runtime_error(d.code+": "+d.message+" @ "+d.location);
    }
    return std::move(*r.value);
}
template<class T>void rejects(const g::Result<T>& r,const char* code){
    if(r||r.diagnostics.empty()||r.diagnostics.front().code!=code)
        throw std::runtime_error(std::string("expected ")+code+", found "+(r.diagnostics.empty()?"no diagnostics":r.diagnostics.front().code));
    expect(!r.diagnostics.front().location.empty(),"diagnostic needs its physical position or source");
}
v::AnalysisBudget budget(){
    v::AnalysisBudget b;
    b.maximum_nodes=b.maximum_comparisons=1<<20;
    b.maximum_records=1<<22;
    b.maximum_evaluations=b.maximum_location_calls=1<<18;
    return b;
}
v::CheckedDefinition hall(v::Coordinates coordinates,bool reverse=false,bool scale=false){
    v::Input in;
    in.coordinates=coordinates;
    const auto f=hall_channel::expression(coordinates);
    in.parameters=hall_channel::parameters();
    in.functions={{{"F"},reverse?"-("+f+")":scale?"2*("+f+")":f}};
    in.materials={{"plasma"},{"wall"}};
    in.rules={{{"gas"},{"plasma"},reverse?"F>0":"F<0"},{{"solid"},{"wall"},reverse?"F<0":"F>0"}};
    in.surfaces={{{"wall reference"},{"F"},g::MaterialId{reverse?"wall":"plasma"},g::MaterialId{reverse?"plasma":"wall"}}};
    return take(v::check(in));
}
v::CheckedDefinition pure(){
    v::Input in;
    in.coordinates=v::Coordinates::RPhiZ;
    in.functions={{{"f"},"-1"}};
    in.materials={{"plasma"}};
    in.rules={{{"all"},{"plasma"},"f<0"}};
    return take(v::check(in));
}
v::ImplicitTopologySnapshot build(const v::CheckedDefinition& d,bool fine,bool channel,
    bool compound=false,unsigned ml=2,const char* version="fixture",unsigned fine_sectors=8,bool misaligned=false){
    std::vector<std::string> r=fine?std::vector<std::string>{".1",".3",".5",".7",".9"}:std::vector<std::string>{".1",".5",".9"};
    std::vector<std::string> z=fine?std::vector<std::string>{"0",".125",".25",".625","1"}:std::vector<std::string>{"0",".25","1"};
    if(channel){
        r=fine?std::vector<std::string>{"0",".0175",".035",".0425",".050",".060",".070"}:std::vector<std::string>{"0",".070"};
        z=fine?std::vector<std::string>{"0",".0125",".025",".0475",".070"}:std::vector<std::string>{"0",".025",".070"};
    }
    if(compound){r={"0",".070"};z={"0",".025",".040",".070"};}
    if(misaligned)z[2]=".026";
    const v::CylindricalGridView grid{fine?"fine":"coarse","external-grid",{ml+(fine?1u:0u),0},r,z,
        v::FullTurnUniformSectors{fine?fine_sectors:4u},fine?fine_origin:coarse_origin};
    v::MaterialTopologyOptions options;
    options.budget=budget();
    options.geometry_version="test checked definition";
    options.version=version;
    auto result=take(v::build_material_topology(d,grid,options));
    if(!result.snapshot){
        const auto& d=result.failures.back().diagnostics.back();
        throw std::runtime_error(d.code+": "+d.message+" @ "+d.location);
    }
    return std::move(*result.snapshot);
}
template<class Filter>
std::vector<v::FineCellPresence> inventory(const v::ImplicitTopologySnapshot& graph,Filter effective,bool ghosts=true){
    std::vector<v::FineCellPresence> result;
    for(const auto& cell:graph.cells()){
        const bool active=effective(cell.cell.index);
        if(active||ghosts)result.push_back({cell.cell.index,active});
    }
    return result;
}
v::ExactPhysicalPoint outlet(int sector,int half,int radius,int z=25){
    int x=half?3:4,y=half?4:3;
    for(int i=0;i<sector;++i){const int t=x;x=-y;y=t;}
    return {v::Coordinates::XYZ,{std::to_string(radius*x)+"/5000",std::to_string(radius*y)+"/5000",
        std::to_string(z)+"/1000"}};
}
v::ExactPhysicalPoint polar(const char* r,const char* phi,const char* z){return {v::Coordinates::RPhiZ,{r,phi,z}};}
void z_normal(const v::FaceNormalQuery& n,int direction){
    expect(n.state==v::GeometryQueryState::Complete&&n.finite_normals.size()==1,"normal must have exactly one finite local support");
    expect(n.finite_normals[0].normal.exact_ray==v::ExactVector3{{"0","0",std::to_string(direction)}},
        "expected exact directed physical z ray");
}
void endpoint(const v::CylindricalMLConnection& graph,std::size_t i,std::size_t side){
    const auto& piece=graph.interface_pieces()[i];
    const auto& end=piece.sides[side];
    const auto& snapshot=side?graph.fine():graph.coarse();
    const auto* body=take(snapshot.fragment(end.fragment));
    const auto* face=take(snapshot.face(end.original_face));
    const auto* use=take(snapshot.incidence(end.occurrence));
    expect(use->face==face->id&&use->fragment==body->id&&face->sides[use->side].fragment==body->id&&face->role==piece.role,
        "active endpoint retains its original occurrence and formal donor");
    expect(end.volume.key()==body->volume.key()&&end.donor.face().same_owner(face->geometry.finite_support()),
        "actual finite support and body remain attached");
    const auto ids=take(graph.interface_pieces(end.fragment));
    expect(std::find(ids.begin(),ids.end(),i)!=ids.end()&&take(graph.opposite(i,end.fragment))==piece.sides[1-side].fragment,
        "by-body piece and reciprocal end lookup");
}
void hall_case(v::Coordinates coordinates,bool upper,bool reverse){
    const auto d=hall(coordinates,reverse);
    const auto a=build(d,false,true),b=build(d,true,true);
    const auto valid=inventory(b,[&](const auto& index){return (index[2]>=fine_origin[2]+2)==upper;},upper);
    auto graph=take(v::connect_cylindrical_ml_faces(a,b,{hall_ratio,valid},budget()));
    expect(graph.interface_pieces().size()==48&&graph.consumption().evaluations==0,"exactly 48 common native tiles, no original evaluations");
    std::set<std::size_t> all;
    unsigned material=0;
    for(int q=0;q<4;++q){
        std::set<std::size_t> wall_donors;
        for(int half=0;half<2;++half)for(int radius:{10,25,40,46,55,65}){
            const auto point=outlet(q,half,radius);
            const bool opening=radius>35&&radius<50;
            unsigned hits=0;
            for(std::size_t i=0;i<graph.interface_pieces().size();++i){
                const auto& piece=graph.interface_pieces()[i];
                if(take(piece.geometry.query(point,budget())).location!=v::FacePointState::Interior)continue;
                ++hits;
                expect(all.insert(i).second,"two distinct strict points may not name the same fine atom of this fixture");
                expect(piece.role==(opening?g::FaceRole::OrdinaryChannel:g::FaceRole::MaterialInterface),"actual Hall cap or opening role");
                expect(piece.geometry.finite_support().same_owner(piece.sides[1].donor.face())&&
                    piece.geometry.finite_support().piece_count()==1,"common support is exactly the real fine face only");
                const int ref=opening||reverse?1:-1;
                v::NormalQueryRequest nr;
                nr.budget=budget();
                z_normal(take(piece.direction.reference_normals(point,nr)),ref);
                for(std::size_t side=0;side<2;++side){
                    endpoint(graph,i,side);
                    const auto& end=piece.sides[side];
                    const bool physical_upper=(side==1)==upper;
                    const int grid_sigma=physical_upper?-1:1;
                    expect(end.donor_grid_sigma==grid_sigma&&end.sigma==grid_sigma*ref&&
                        end.volume.scope().cell.index[2]==(side?fine_origin[2]+(upper?2:1):coarse_origin[2]+(upper?0:1)),
                        "physical fine coverage drives real active end and both orientations");
                    const auto& source=side?graph.fine():graph.coarse();
                    const auto body=take(source.fragment(end.fragment));
                    expect(body->material.value==(!physical_upper&&!opening?"wall":"plasma"),"active side has the actual material");
                    const auto outward=take(piece.outward_normals(side,point,nr));
                    expect(outward.sigma==end.sigma,"outward query carries active incidence");
                    z_normal(outward,grid_sigma);
                }
                if(!opening){
                    ++material;
                    if(upper)wall_donors.insert(piece.sides[0].fragment.ordinal());
                    const auto outside=outlet(q,1-half,radius);
                    const auto coarse_face=take(graph.coarse().face(piece.sides[0].original_face));
                    expect(take(coarse_face->geometry.query(outside,budget())).location==v::FacePointState::Interior&&
                        take(piece.geometry.query(outside,budget())).location==v::FacePointState::Outside,
                        "another interior point of the coarse donor is out of this actual common piece");
                    expect(take(piece.direction.reference_normals(outside,nr)).finite_normals.empty()&&
                        take(piece.outward_normals(0,outside,nr)).finite_normals.empty()&&
                        take(piece.outward_normals(1,outside,nr)).finite_normals.empty(),"outside point has no usable reference or outward normal");
                }
            }
            expect(hits==1,"one exact common piece at this strict physical witness");
        }
        if(upper)expect(wall_donors.size()==2,"two separate same-material wall bodies per active coarse sector");
    }
    expect(all.size()==48&&material==32,"32 EB and 16 ordinary physical pieces");
    unsigned axis=0;
    for(const auto& piece:graph.interface_pieces()){
        const auto point=polar("0","0","1/40");
        const auto here=take(piece.geometry.query(point,budget()));
        if(here.location==v::FacePointState::Outside)continue;
        ++axis;
        expect(here.location==v::FacePointState::Boundary&&piece.role==g::FaceRole::MaterialInterface,
            "the axis is a finite closure of only the true inner-cap pieces");
        z_normal(take(piece.direction.reference_normals(point)),reverse?1:-1);
    }
    expect(axis==8,"all inner disk sectors own the same physical axis endpoint");
    rejects(graph.interface_pieces({}),"CYLINDRICAL_ML_FRAGMENT");
    rejects(graph.opposite(48,graph.interface_pieces().front().sides[0].fragment),"CYLINDRICAL_ML_PIECE");
    const auto inactive=std::find_if(b.fragments().begin(),b.fragments().end(),[&](const auto& f){
        return (f.volume.scope().cell.index[2]>=fine_origin[2]+2)!=upper;
    });
    expect(inactive!=b.fragments().end()&&take(graph.interface_pieces(inactive->id)).empty(),"inactive valid ID has no interface occurrence");
    rejects(graph.opposite(0,inactive->id),"CYLINDRICAL_ML_FRAGMENT");
}
void pure_cases(){
    const auto definition=pure();
    const auto a=build(definition,false,false),b=build(definition,true,false);
    const auto radial=inventory(b,[](const auto& index){return index[0]<fine_origin[0]+2;});
    const auto rg=take(v::connect_cylindrical_ml_faces(a,b,{pure_ratio,radial}));
    expect(rg.interface_pieces().size()==32,"nonuniform ring radial split has 32 native fine cylinder pieces");
    const v::ExactPhysicalPoint on_cylinder{v::Coordinates::XYZ,{"2/5","3/10","1/16"}};
    unsigned hits=0;
    for(std::size_t i=0;i<rg.interface_pieces().size();++i){
        const auto& p=rg.interface_pieces()[i];
        if(take(p.geometry.query(on_cylinder)).location!=v::FacePointState::Interior)continue;
        ++hits;
        expect(p.role==g::FaceRole::OrdinaryChannel&&p.geometry.grid_face()->axis==0&&
            p.sides[0].volume.scope().cell.index[0]==coarse_origin[0]+1&&
            p.sides[1].volume.scope().cell.index[0]==fine_origin[0]+1,"actual radial piece and active cells");
        const auto n=take(p.direction.reference_normals(on_cylinder));
        expect(n.state==v::GeometryQueryState::Complete&&n.finite_normals.size()==1&&
            n.finite_normals.front().normal.exact_ray==v::ExactVector3{{"2/5","3/10","0"}},"cylinder normal follows the actual radius");
    }
    expect(hits==1,"one real ring-wall patch at the physical witness");
    const auto theta=inventory(b,[](const auto& index){return index[1]<fine_origin[1]+2;},false);
    const auto pg=take(v::connect_cylindrical_ml_faces(a,b,{pure_ratio,theta}));
    expect(pg.interface_pieces().size()==32,"sector 0 has one genuine periodic boundary and one interior angle boundary");
    const auto seam=polar("1/5","0","1/16");
    unsigned periodic=0;
    for(std::size_t i=0;i<pg.interface_pieces().size();++i){
        const auto& p=pg.interface_pieces()[i];
        if(take(p.geometry.query(seam)).location!=v::FacePointState::Interior)continue;
        ++periodic;
        endpoint(pg,i,0);
        endpoint(pg,i,1);
        expect(p.geometry.grid_face()->axis==1&&p.sides[0].volume.scope().cell.index[1]==coarse_origin[1]+3&&
            p.sides[1].volume.scope().cell.index[1]==fine_origin[1],"actual periodic pair uses last coarse and first fine sector");
        const auto left=take(p.outward_normals(0,seam)),right=take(p.outward_normals(1,seam));
        expect(left.finite_normals.size()==1&&right.finite_normals.size()==1&&
            left.finite_normals.front().normal.exact_ray==v::ExactVector3{{"0","1","0"}}&&
            right.finite_normals.front().normal.exact_ray==v::ExactVector3{{"0","-1","0"}},
            "two true outward directions along the periodic seam");
    }
    expect(periodic==1,"true periodic seam publishes once");
}
v::CylindricalMLInterfacePiece detached(){
    const auto d=hall(v::Coordinates::RPhiZ);
    const auto a=build(d,false,true),b=build(d,true,true);
    const auto valid=inventory(b,[](const auto& index){return index[2]>=fine_origin[2]+2;},false);
    const auto graph=take(v::connect_cylindrical_ml_faces(a,b,{hall_ratio,valid},budget()));
    const auto point=outlet(0,0,10);
    for(const auto& piece:graph.interface_pieces())
        if(take(piece.geometry.query(point)).location==v::FacePointState::Interior)return piece;
    throw std::runtime_error("detached test failed to find a true common piece");
}
void errors(){
    const auto d=hall(v::Coordinates::RPhiZ);
    const auto a=build(d,false,true),b=build(d,true,true);
    const auto all=inventory(b,[](const auto&){return true;});
    const std::vector<v::FineCellPresence> none;
    const auto full=take(v::connect_cylindrical_ml_faces(a,b,{hall_ratio,all}));
    const auto empty=take(v::connect_cylindrical_ml_faces(a,b,{hall_ratio,none}));
    expect(full.interface_pieces().empty()&&empty.interface_pieces().empty()&&
        take(empty.interface_pieces(b.fragments().front().id)).empty(),"whole coverage and no coverage have no interface");
    auto partial=all;
    partial.pop_back();
    rejects(v::connect_cylindrical_ml_faces(a,b,{hall_ratio,partial}),"CYLINDRICAL_ML_PARTIAL_COVERAGE");
    partial.push_back(partial.front());
    rejects(v::connect_cylindrical_ml_faces(a,b,{hall_ratio,partial}),"CYLINDRICAL_ML_CHILD_DUPLICATE");
    partial.back().index[1]=-10000;
    rejects(v::connect_cylindrical_ml_faces(a,b,{hall_ratio,partial}),"CYLINDRICAL_ML_CHILD_SCOPE");
    const auto good=inventory(b,[](const auto& index){return index[2]>=fine_origin[2]+2;},false);
    rejects(v::connect_cylindrical_ml_faces(a,b,{{6,3,2},good}),"CYLINDRICAL_ML_RATIO");
    rejects(v::connect_cylindrical_ml_faces(b,a,{hall_ratio,none}),"CYLINDRICAL_ML_LAYERS");
    const auto far=build(d,true,true,false,3);
    rejects(v::connect_cylindrical_ml_faces(a,far,{hall_ratio,good}),"CYLINDRICAL_ML_LAYERS");
    const auto other_sectors=build(d,true,true,false,2,"fixture",6);
    rejects(v::connect_cylindrical_ml_faces(a,other_sectors,{hall_ratio,good}),"CYLINDRICAL_ML_RATIO");
    const auto displaced=build(d,true,true,false,2,"fixture",8,true);
    rejects(v::connect_cylindrical_ml_faces(a,displaced,{hall_ratio,good}),"CYLINDRICAL_ML_ALIGNMENT");
    const auto changed_version=build(d,true,true,false,2,"new version");
    rejects(v::connect_cylindrical_ml_faces(a,changed_version,{hall_ratio,good}),"CYLINDRICAL_ML_VERSION");
    const auto changed_law=build(hall(v::Coordinates::RPhiZ,false,true),true,true);
    rejects(v::connect_cylindrical_ml_faces(a,changed_law,{hall_ratio,good}),"CYLINDRICAL_ML_DEFINITION");
    auto tiny=budget();
    tiny.maximum_nodes=1;
    rejects(v::connect_cylindrical_ml_faces(a,b,{hall_ratio,good},tiny),"ANALYSIS_NODE_BUDGET");
    tiny=budget();
    tiny.maximum_records=1;
    rejects(v::connect_cylindrical_ml_faces(a,b,{hall_ratio,good},tiny),"ANALYSIS_RECORD_BUDGET");
    auto limits=v::MaterialTopologyLimits{};
    limits.maximum_pieces=0;
    rejects(v::connect_cylindrical_ml_faces(a,b,{hall_ratio,good},budget(),limits),"CYLINDRICAL_ML_BUDGET");
    const auto graph=take(v::connect_cylindrical_ml_faces(a,b,{hall_ratio,good}));
    rejects(graph.interface_pieces(changed_version.fragments().front().id),"CYLINDRICAL_ML_FRAGMENT");
    const auto keep=detached();
    const auto point=outlet(0,0,10);
    expect(take(keep.geometry.query(point)).location==v::FacePointState::Interior,"detached common geometry is alive");
    z_normal(take(keep.direction.reference_normals(point)),-1);
    z_normal(take(keep.outward_normals(0,point)),1);
    expect(take(keep.sides[0].volume.query(point)).state==v::FragmentPointState::Boundary,
        "detached root volume still queries its real closure");
    rejects(keep.outward_normals(2,point),"FINITE_INCIDENCE_SIDE");
    const auto c=build(d,false,true,true),f=build(d,true,true,true);
    const auto above=inventory(f,[](const auto& index){return index[2]>=fine_origin[2]+2;},false);
    expect(std::any_of(f.faces().begin(),f.faces().end(),[](const auto& face){
        const auto* grid=face.geometry.grid_face();
        return grid&&grid->axis==2&&grid->fixed_index==fine_origin[2]+2&&face.geometry.finite_support().piece_count()>1;
    }),"real fine plasma opening is backed by several native RZ pieces");
    rejects(v::connect_cylindrical_ml_faces(c,f,{{1,2,1},above},budget()),"CYLINDRICAL_ML_FINE_CLIP_REQUIRED");
}
enum class HeightContact { FittedCap, UnfittedCap, IrrationalCap, Radial };

v::ImplicitTopologySnapshot height_snapshot(const v::CheckedDefinition& definition, bool fine,
    const std::vector<std::string>& r,const std::vector<std::string>& z,std::size_t sectors=0){
    const v::CylindricalGridView view{fine?"height fine":"height coarse","native",{fine?3u:2u,0},r,z,
        v::FullTurnUniformSectors{sectors?sectors:fine?8u:4u},fine?fine_origin:coarse_origin};
    v::MaterialTopologyOptions options;
    options.geometry_version="height fixture";options.version="cached";options.budget=budget();
    auto result=take(v::build_material_topology(definition,view,options));
    if(!result.snapshot){
        const auto& d=result.failures.back().diagnostics.back();
        throw std::runtime_error(d.code+": "+d.message+" @ "+d.location);
    }
    return std::move(*result.snapshot);
}

void cached_height(HeightContact contact){
    const bool radial=contact==HeightContact::Radial,irrational=contact==HeightContact::IrrationalCap;
    const bool fitted=contact==HeightContact::FittedCap;
    const std::vector<std::string> cr=fitted||radial?std::vector<std::string>{"0",".5","1"}:std::vector<std::string>{"0",".375","1"},
        fr=fitted||radial?std::vector<std::string>{"0",".25",".5",".75","1"}:std::vector<std::string>{"0",".1875",".375",".6875","1"},
        cz=radial?std::vector<std::string>{"0","1"}:std::vector<std::string>{"0",irrational?".3125":".375","1"},
        fz=radial?std::vector<std::string>{"0",".5","1"}:
            std::vector<std::string>{"0",irrational?".15625":".1875",cz[1],irrational?".65625":".6875","1"};
    v::Input input;
    input.coordinates=v::Coordinates::RPhiZ;
    input.functions={{{"h"},"z-1/4-r*r/2"}};
    input.materials={{"below"},{"above"}};
    input.rules={{{"low"},{"below"},"h<0"},{{"high"},{"above"},"h>0"}};
    const auto def=take(v::check(input));
    const auto a=height_snapshot(def,false,cr,cz),b=height_snapshot(def,true,fr,fz);
    const auto valid=inventory(b,[&](const auto& index){const auto axis=radial?0:2;return index[axis]<fine_origin[axis]+2;},false);
    const v::CylindricalMLCoverageView coverage{pure_ratio,valid};
    auto zero=budget();zero.maximum_evaluations=0;
    const auto joined=take(v::connect_cylindrical_ml_faces(a,b,coverage,zero));
    expect(joined.consumption().evaluations==0,"cached height support consumes no source evaluations");
    std::set<std::size_t> coarse_ids,fine_ids;
    for(std::size_t row=0;row<joined.interface_pieces().size();++row){
        const auto& tile=joined.interface_pieces()[row];
        expect(tile.role==g::FaceRole::OrdinaryChannel&&tile.sides[0].sigma==-1&&tile.sides[1].sigma==1,
            "cached height openings use their original reciprocal physical occurrences");
        const std::array<const v::ImplicitTopologySnapshot*,2> originals{&a,&b};
        for(std::size_t side=0;side<originals.size();++side){
            endpoint(joined,row,side);
            const auto& raw=tile.sides[side];
            const auto& graph=*originals[side];
            const auto* occurrence=take(graph.incidence(raw.occurrence));
            const auto* face=take(graph.face(raw.original_face));
            expect(occurrence->sigma==raw.sigma&&raw.donor.same_object(face->geometry.finite_support().piece(0)),
                "the raw occurrence and whole finite donor keep their physical direction");
            if(side==1)expect(tile.geometry.finite_support().same_owner(face->geometry.finite_support()),
                "the common geometry owns the full actual fine donor");
        }
        coarse_ids.insert(tile.sides[0].original_face.ordinal());
        expect(fine_ids.insert(tile.sides[1].original_face.ordinal()).second,"each selected complete fine donor occurs once");
    }
    expect(coarse_ids.size()==(radial||fitted?8u:12u)&&fine_ids.size()==(radial?24u:fitted?32u:40u),
        "split cap and radial contacts enumerate the exact real finite donors");

    const auto samples=radial?std::vector<int>{8,28,48}:irrational?std::vector<int>{8,16,23,32,56}:
        fitted?std::vector<int>{8,24,40,56}:std::vector<int>{6,18,28,36,52};
    const std::array<std::array<int,2>,8> rays{{{4,3},{3,4},{-3,4},{-4,3},{-4,-3},{-3,-4},{3,-4},{4,-3}}};
    for(int offset:samples)for(const auto& ray:rays){
        const int r=radial?32:offset,z=radial?offset:irrational?20:24;
        const auto above=radial?z>24:r*r<(irrational?512:1024);
        const v::ExactPhysicalPoint point{v::Coordinates::XYZ,
            {std::to_string(r*ray[0])+"/320",std::to_string(r*ray[1])+"/320",std::to_string(z)+"/64"}};
        std::size_t hits=0;
        for(const auto& tile:joined.interface_pieces()){
            if(take(tile.geometry.query(point,budget())).location!=v::FacePointState::Interior)continue;
            ++hits;
            const auto expected=above?"above":"below";
            expect(take(a.fragment(tile.sides[0].fragment))->material.value==expected&&
                take(b.fragment(tile.sides[1].fragment))->material.value==expected,
                "the analytic strict interior point selects equal actual phases");
        }
        expect(hits==1,"each analytic contact interior belongs to one complete finite tile");
    }
    const v::ExactPhysicalPoint boundary{v::Coordinates::XYZ,irrational?
        std::array<std::string,3>{"1/20","7/20","5/16"}:std::array<std::string,3>{"2/5","3/10","3/8"}};
    std::size_t borders=0;
    for(const auto& tile:joined.interface_pieces()){
        const auto at=take(tile.geometry.query(boundary,budget())).location;
        expect(at!=v::FacePointState::Interior,"the original material intersection is a finite contact boundary");
        borders+=at==v::FacePointState::Boundary;
    }
    expect(borders==2,"both adjacent finite material supports meet at the exact trace");
    if(radial){
        zero.maximum_records=joined.consumption().records;
        expect(bool(v::connect_cylindrical_ml_faces(a,b,coverage,zero)),"the measured cached record limit suffices exactly");
        --zero.maximum_records;
        rejects(v::connect_cylindrical_ml_faces(a,b,coverage,zero),"ANALYSIS_RECORD_BUDGET");
        const auto angular=inventory(b,[](const auto& index){return index[1]<fine_origin[1]+2;},false);
        rejects(v::connect_cylindrical_ml_faces(a,b,{pure_ratio,angular},budget()),"CYLINDRICAL_ML_SUPPORT");
        input.coordinates=v::Coordinates::XYZ;
        input.functions.front().expression="z-1/2-x/4";
        const auto nonaxisymmetric=take(v::check(input));
        const auto c=height_snapshot(nonaxisymmetric,false,cr,cz),f=height_snapshot(nonaxisymmetric,true,fr,fz);
        rejects(v::connect_cylindrical_ml_faces(c,f,coverage,budget()),"CYLINDRICAL_ML_SUPPORT");
    }
}

void cached_angular_height(int x,int y,bool upper,v::Coordinates coordinates,std::size_t sectors=4,std::size_t ratio=2){
    const std::vector<std::string> cr{"0","1"},fr{"0",".5","1"},z{"0",".5","1"};
    v::Input input;
    input.coordinates=coordinates;
    const auto first=coordinates==v::Coordinates::XYZ?"x":"r*cos(phi)";
    const auto second=coordinates==v::Coordinates::XYZ?"y":"r*sin(phi)";
    const auto equation=std::string("z-.5-(")+std::to_string(x)+"*"+first+"+"+std::to_string(y)+"*"+second+")/8";
    input.functions={{{"h"},upper?"-("+equation+")":equation}};
    input.materials={{"below"},{"above"}};
    input.rules={{{"lower"},{"below"},upper?"h>0":"h<0"},{{"higher"},{"above"},upper?"h<0":"h>0"}};
    const auto def=take(v::check(input));
    const auto a=height_snapshot(def,false,cr,z,sectors),b=height_snapshot(def,true,fr,z,sectors*ratio);
    const auto valid=inventory(b,[&](const auto& index){return (index[2]>fine_origin[2])==upper;},false);
    const v::CylindricalMLCoverageView coverage{{2,ratio,1},valid};
    auto zero=budget();zero.maximum_evaluations=0;
    const auto joined=take(v::connect_cylindrical_ml_faces(a,b,coverage,zero));
    expect(joined.consumption().evaluations==0,"angular opening correspondence uses only certified finite support");
    std::set<std::size_t> coarse,fine;
    for(std::size_t row=0;row<joined.interface_pieces().size();++row){
        endpoint(joined,row,0);
        endpoint(joined,row,1);
        const auto& piece=joined.interface_pieces()[row];
        const auto& donor=piece.sides[1];
        const auto* raw=take(b.face(donor.original_face));
        const auto direction=upper?1:-1;
        expect(piece.role==g::FaceRole::OrdinaryChannel&&piece.direction.role()==piece.role&&
            piece.sides[0].sigma==direction&&donor.sigma==-direction&&
            piece.sides[0].donor_grid_sigma==direction&&donor.donor_grid_sigma==-direction,
            "the horizontal connection preserves both true outward orientations");
        expect(raw->direction.axis==2&&donor.donor.same_object(raw->geometry.finite_support().piece(0))&&
            piece.geometry.finite_support().same_owner(raw->geometry.finite_support())&&fine.insert(raw->id.ordinal()).second,
            "each common face retains one full native fine opening and its actual grid carrier");
        coarse.insert(piece.sides[0].original_face.ordinal());
    }
    expect(coarse.size()==(x&&y?6u:4u)&&fine.size()==(y==2||sectors==3?20u:16u),
        "aligned and nonaligned diameter rays give the physical donor counts");
    const std::array<std::array<int,2>,8> rays{{{4,3},{3,4},{-3,4},{-4,3},{-4,-3},{-3,-4},{3,-4},{4,-3}}};
    for(const auto radius:{1,3})for(const auto& ray:rays){
        const v::ExactPhysicalPoint point{v::Coordinates::XYZ,{
            std::to_string(radius*ray[0])+"/20",std::to_string(radius*ray[1])+"/20","1/2"}};
        std::size_t hits=0;
        for(const auto& piece:joined.interface_pieces()){
            if(take(piece.geometry.query(point,budget())).location!=v::FacePointState::Interior)continue;
            ++hits;
            const auto label=x*ray[0]+y*ray[1]>0?"below":"above";
            expect(take(a.fragment(piece.sides[0].fragment))->material.value==label&&
                take(b.fragment(piece.sides[1].fragment))->material.value==label,
                "the exact diameter sign determines both native owners of a positive-area opening");
            z_normal(take(piece.direction.reference_normals(point)),1);
            z_normal(take(piece.outward_normals(0,point)),upper?1:-1);
        }
        expect(hits==1,"each exact point in an open sector belongs to precisely one fine face");
    }
    for(const auto sign:{1,-1}){
        const v::ExactPhysicalPoint diameter{v::Coordinates::XYZ,{
            std::to_string(-sign*y)+"/4",std::to_string(sign*x)+"/4","1/2"}};
        std::size_t boundary=0;
        for(const auto& piece:joined.interface_pieces()){
            const auto state=take(piece.geometry.query(diameter,budget())).location;
            expect(state!=v::FacePointState::Interior,"a diameter ray is only in the closure of either material opening");
            boundary+=state==v::FacePointState::Boundary;
        }
        expect(boundary==2,"the original ray is a shared boundary of two openings, including the periodic seam");
    }
    if(y==2){
        zero.maximum_records=joined.consumption().records;
        expect(bool(v::connect_cylindrical_ml_faces(a,b,coverage,zero)),"the exact cached angular record allowance suffices");
        --zero.maximum_records;
        rejects(v::connect_cylindrical_ml_faces(a,b,coverage,zero),"ANALYSIS_RECORD_BUDGET");
        const auto angular=inventory(b,[](const auto& index){return index[1]<fine_origin[1]+2;},false);
        rejects(v::connect_cylindrical_ml_faces(a,b,{{2,2,1},angular},budget()),"CYLINDRICAL_ML_SUPPORT");

        input.functions.front().expression="z-.5-(x-.25)/8";
        const auto chord=take(v::check(input));
        const auto c=height_snapshot(chord,false,cr,z,4),d=height_snapshot(chord,true,fr,z,4);
        const auto sector=inventory(d,[](const auto& index){return index[1]==fine_origin[1];},false);
        rejects(v::connect_cylindrical_ml_faces(c,d,{{2,1,1},sector},budget()),"CYLINDRICAL_ML_SUPPORT");
    }
}

enum class ChordContact {Line, Wings, Parabola};
void cached_chord_height(ChordContact type,bool upper,unsigned coarse_sectors,unsigned fine_sectors,
    std::array<std::size_t,2> expected){
    const auto wings=type==ChordContact::Wings,parabola=type==ChordContact::Parabola;
    const std::string cap=wings?"23/32":parabola?"17/32":"9/16";
    const std::vector<std::string> z{"0",wings?".71875":parabola?".53125":".5625","1"};
    const std::vector<std::string> cr=wings?std::vector<std::string>{"0",".625","1"}:std::vector<std::string>{"0","1"};
    const std::vector<std::string> fr=wings?std::vector<std::string>{"0",".3125",".625",".8125","1"}:
        std::vector<std::string>{"0",".5","1"};
    v::Input input;
    input.coordinates=parabola?v::Coordinates::RPhiZ:v::Coordinates::XYZ;
    const std::string expression=wings?"z-.5-(x+y)/4":parabola?"z-.25-(r*cos(phi))*(r*cos(phi))/2":"z-.5-x/4";
    input.functions={{{"h"},upper?"-("+expression+")":expression}};
    input.materials={{"lower"},{"higher"}};
    input.rules={{{"below"},{"lower"},upper?"h>0":"h<0"},{{"above"},{"higher"},upper?"h<0":"h>0"}};
    const auto def=take(v::check(input));
    const auto a=height_snapshot(def,false,cr,z,coarse_sectors),b=height_snapshot(def,true,fr,z,fine_sectors);
    auto valid=inventory(b,[&](const auto& index){return (index[2]>fine_origin[2])==upper;});
    const v::CylindricalMLCoverageView cover{{2,fine_sectors/coarse_sectors,1},valid};
    auto zero=budget();zero.maximum_evaluations=0;
    const auto connection=take(v::connect_cylindrical_ml_faces(a,b,cover,zero));
    std::set<std::size_t> coarse,fine;
    const auto& pieces=connection.interface_pieces();
    for(std::size_t i=0;i<pieces.size();++i){
        endpoint(connection,i,0);
        endpoint(connection,i,1);
        const auto& p=pieces[i];
        const auto& donor=p.sides[1];
        const auto* original=take(b.face(donor.original_face));
        const auto sign=upper?1:-1;
        expect(p.role==g::FaceRole::OrdinaryChannel&&p.direction.role()==p.role&&original->direction.axis==2&&
            p.sides[0].sigma==sign&&donor.sigma==-sign&&donor.donor_grid_sigma==-sign&&
            original->geometry.finite_support().same_owner(p.geometry.finite_support()),
            "the chord keeps the complete horizontal fine opening and opposing actual occurrences");
        coarse.insert(p.sides[0].original_face.ordinal());
        expect(fine.insert(donor.original_face.ordinal()).second,"a native connected fine opening is published once");
    }
    expect(connection.consumption().evaluations==0&&coarse.size()==expected[0]&&fine.size()==expected[1],
        "cached support keeps all true connected cap faces without re-evaluating the original");
    const auto select=[&](const std::string& x,const std::string& y,const std::string& material){
        const v::ExactPhysicalPoint point{v::Coordinates::XYZ,{x,y,cap}};
        std::vector<v::ImplicitFaceId> hits;
        for(const auto& p:pieces){
            if(take(p.geometry.query(point,budget())).location!=v::FacePointState::Interior)continue;
            const auto& c=p.sides[0];const auto& f=p.sides[1];
            expect(take(a.fragment(c.fragment))->material.value==material&&take(b.fragment(f.fragment))->material.value==material&&
                take(take(a.face(c.original_face))->geometry.query(point,budget())).location==v::FacePointState::Interior,
                "the analytic material point selects the same actual connected coarse and fine openings");
            z_normal(take(p.direction.reference_normals(point)),1);
            z_normal(take(p.outward_normals(0,point)),upper?1:-1);
            hits.push_back(c.original_face);
        }
        expect(hits.size()==1,"a strict interior point belongs to exactly one complete fine donor");
        return hits.front();
    };
    if(wings){
        const auto radial=select("69/100","12/100","higher"),tangent=select("12/100","69/100","higher");
        const auto* r=take(a.face(radial));const auto* t=take(a.face(tangent));
        expect(radial!=tangent&&*r->geometry.grid_face()==*t->geometry.grid_face(),
            "two disjoint same-material wings on one annular parent have different actual finite origins");
        select("3/5","1/2","lower");
        std::reverse(valid.begin(),valid.end());
        const auto reordered=take(v::connect_cylindrical_ml_faces(a,b,cover,zero));
        for(std::size_t i=0;i<pieces.size();++i)
            expect(pieces[i].sides[0].occurrence==reordered.interface_pieces()[i].sides[0].occurrence&&
                pieces[i].sides[1].occurrence==reordered.interface_pieces()[i].sides[1].occurrence,
                "inventory ordering leaves both physical chord incidences stable");
        auto cap_budget=zero;
        cap_budget.maximum_records=connection.consumption().records;
        expect(bool(v::connect_cylindrical_ml_faces(a,b,cover,cap_budget)),"all cached comparisons fit the exact shared record limit");
        --cap_budget.maximum_records;
        rejects(v::connect_cylindrical_ml_faces(a,b,cover,cap_budget),"ANALYSIS_RECORD_BUDGET");
        std::find_if(valid.begin(),valid.end(),[](const auto& row){return row.effective;})->effective=false;
        rejects(v::connect_cylindrical_ml_faces(a,b,cover,zero),"CYLINDRICAL_ML_PARTIAL_COVERAGE");
    }else{
        select(parabola?"4/5":"2/5","1/8","lower");
        select("1/8","1/10","higher");
        if(parabola)select("-4/5","1/8","lower");
    }
    const v::ExactPhysicalPoint trace{v::Coordinates::XYZ,{
        wings?"2/3":parabola?"3/4":"1/4",wings?"5/24":"1/8",cap}};
    std::size_t boundary=0;
    for(const auto& p:pieces){
        const auto state=take(p.geometry.query(trace,budget())).location;
        expect(state!=v::FacePointState::Interior,"the exact chord is in the closure of its two adjacent cap openings");
        boundary+=state==v::FacePointState::Boundary;
    }
    expect(boundary==2,"both actual finite supports meet at the original chord");
}
}
int main() try {
    const auto start=std::chrono::steady_clock::now();
    hall_case(v::Coordinates::RPhiZ,true,false);
    hall_case(v::Coordinates::XYZ,false,true);
    pure_cases();
    errors();
    cached_height(HeightContact::FittedCap);
    cached_height(HeightContact::UnfittedCap);
    cached_height(HeightContact::IrrationalCap);
    cached_height(HeightContact::Radial);
    cached_angular_height(1,0,false,v::Coordinates::XYZ);
    cached_angular_height(1,1,true,v::Coordinates::RPhiZ);
    cached_angular_height(1,2,false,v::Coordinates::XYZ);
    cached_angular_height(0,1,true,v::Coordinates::XYZ);
    cached_angular_height(0,1,false,v::Coordinates::XYZ,3,3);
    cached_chord_height(ChordContact::Line,false,4,4,{6,12});
    cached_chord_height(ChordContact::Wings,true,4,4,{13,23});
    cached_chord_height(ChordContact::Parabola,false,4,4,{8,12});
    cached_chord_height(ChordContact::Wings,true,4,8,{13,40});
    cached_chord_height(ChordContact::Line,false,8,16,{12,42});
    const auto ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
    std::cout<<checks<<" cylindrical ML public checks in "<<std::fixed<<std::setprecision(2)<<ms<<" ms\n";
    return 0;
}catch(const std::exception& error){
    std::cerr<<error.what()<<" after "<<checks<<" checks\n";
    return 1;
}

// 2026-12-03 11:29 +08:00 | Kunpeng Zhong | create (Codex-assisted)

// 2026-12-13 14:24 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 15:36 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 15:59 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 18:16 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-17 13:56 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 17:30 +0800 | Kunpeng Zhong | edit (Codex-assisted)
