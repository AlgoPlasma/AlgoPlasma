// SPDX-License-Identifier: GPL-3.0-only
#include <algoplasma/geometry/cylindrical_grid.hpp>
#include <algoplasma/geometry/hierarchy_topology.hpp>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <future>
#include <iostream>
#include <stdexcept>
#include <string_view>

namespace g=algoplasma::geometry;
namespace v=g::implicit;
namespace {
std::size_t checks=0;
void expect(bool yes,const char* message){++checks;if(!yes)throw std::runtime_error(message);}
template<class T>T take(g::Result<T> result){
    if(!result){const auto& d=result.diagnostics.front();throw std::runtime_error(d.code+" "+d.location+" "+d.message);}
    return std::move(*result.value);
}
v::AnalysisBudget budget(){
    v::AnalysisBudget out;
    out.maximum_nodes=1<<19;out.maximum_records=1<<22;out.maximum_comparisons=1<<18;
    return out;
}
v::MaterialTopologyOptions options(){
    v::MaterialTopologyOptions out;
    out.geometry_version="original surface";out.version="native height topology";out.budget=budget();
    return out;
}
v::Input input(v::Coordinates coordinates,std::string expression,bool reverse=false){
    v::Input out;
    out.coordinates=coordinates;
    out.functions={{{"F"},reverse?"-2*("+expression+")":std::move(expression)}};
    out.materials={{"plasma"},{"wall"}};
    out.rules={{{"negative"},{"plasma"},"F<0"},{{"positive"},{"wall"},"F>0"}};
    out.surfaces={{{"original boundary"},{"F"},g::MaterialId{"plasma"},g::MaterialId{"wall"}}};
    return out;
}
std::string expression(v::Coordinates c,bool curved){
    const bool xyz=c==v::Coordinates::XYZ;
    if(curved)return xyz?"z-.25-.25*(x*x+y*y)":"z-.25-.25*r*r";
    return xyz?"z-.5-.25*x":"z-.5-.25*r*cos(phi)";
}
v::ImplicitTopologyOutcome outcome(v::Input data,std::size_t sectors=4,std::vector<std::string> axes={"0","1"},
    std::vector<std::string> r={"0",".5","1"}){
    const v::CylindricalGridView grid{"external","real",{2,0},r,axes,v::FullTurnUniformSectors{sectors},{-6,7,-8}};
    return take(v::build_material_topology(take(v::check(std::move(data))),grid,options()));
}
v::ImplicitTopologySnapshot published(v::ImplicitTopologyOutcome graph){
    if(!graph.snapshot){
        const auto& e=graph.failures.back().diagnostics.back();
        throw std::runtime_error(e.code+" "+e.location+" "+e.message);
    }
    return std::move(*graph.snapshot);
}
v::ExactPhysicalPoint xyz(const char* x,const char* y,const char* z){return {v::Coordinates::XYZ,{x,y,z}};}
v::ExactPhysicalPoint polar(const char* r,const char* phi,const char* z){return {v::Coordinates::RPhiZ,{r,phi,z}};}
bool includes(v::Bounds b,double x){return b.lower-2e-14<=x&&x<=b.upper+2e-14;}
void normal(const v::FiniteNormalValue& actual,std::array<double,3> ray){
    expect(actual.target_reached&&actual.binary64_enclosure.has_value(),"actual physical normal received a certified enclosure");
    const auto n=std::sqrt(ray[0]*ray[0]+ray[1]*ray[1]+ray[2]*ray[2]);
    for(std::size_t i=0;i<ray.size();++i)
        expect(includes((*actual.binary64_enclosure)[i],ray[i]/n),"normal differs from the true source-direction calculation");
}
std::vector<const v::ImplicitFaceRecord*> hits(const v::ImplicitTopologySnapshot& graph,g::FaceRole role,const v::ExactPhysicalPoint& p){
    std::vector<const v::ImplicitFaceRecord*> out;
    for(const auto& face:graph.faces())if(face.role==role){
        auto hit=take(face.geometry.query(p));
        expect(hit.state==v::GeometryQueryState::Complete&&hit.location.has_value(),"actual support returns a definite scoped point relation");
        if(hit.location!=v::FacePointState::Outside)out.push_back(&face);
    }
    return out;
}
void trim_edge(const v::ImplicitTopologySnapshot& graph,const v::ExactPhysicalPoint& p,
    const v::ExactPhysicalPoint& off,std::array<double,3> grid_normal,int direction){
    const auto parent=hits(graph,g::FaceRole::MaterialInterface,p);
    const auto side=hits(graph,g::FaceRole::OrdinaryChannel,p);
    expect(parent.size()==2&&side.size()==2,"same true lifted curve trims both adjacent material openings and mother patches");
    std::optional<v::FiniteFeatureRef> root;
    for(const auto* owner:{parent[0],parent[1],side[0],side[1]}){
        const auto hit=take(owner->geometry.query(p));
        expect(hit.location==v::FacePointState::Boundary&&hit.lowest_atom_dimension==1,"true lifted edge is a finite boundary");
        const auto found=std::find_if(hit.boundary_occurrences.begin(),hit.boundary_occurrences.end(),[](const auto& use){return use.dimension()==1;});
        expect(found!=hit.boundary_occurrences.end()&&found->parameter_direction().has_value(),"actual boundary use preserves curve orientation");
        const auto feature=found->feature();
        expect(feature&&!feature->closed()&&take(feature->query(p)).hit&&!take(feature->query(off)).hit,
            "true curve accepts original root and rejects displaced height");
        if(root)expect(root->same_owner(*feature)&&root->key()==feature->key(),"one original lifted curve has all four actual adjacent occurrences");
        else root=feature;
    }
    const auto cut=hits(graph,g::FaceRole::OrdinaryChannel,off);
    expect(cut.size()==1&&cut.front()->direction.axis==direction&&cut.front()->sides[0].fragment&&cut.front()->sides[1].fragment,
        "positive-area grid aperture is trimmed by the actual surface and connects its two real material owners");
    auto n=take(graph.reference_normals(cut.front()->id,off));
    expect(n.finite_normals.size()==1&&!n.finite_normals.front().source,"ordinary opening keeps physical grid reference");
    normal(n.finite_normals.front().normal,grid_normal);
}
void verify(v::Coordinates coordinates,bool curved,bool reverse){
    const auto begin=std::chrono::steady_clock::now();
    auto found=outcome(input(coordinates,expression(coordinates,curved),reverse));
    const auto elapsed=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count();
    auto graph=published(std::move(found));
    const double sign=reverse?-1:1;
    const double scale=reverse?2:1;
    std::array<std::size_t,3> roles{};
    for(const auto& face:graph.faces()){
        if(face.role==g::FaceRole::MaterialInterface){
            ++roles[0];
            expect(face.geometry.cell()&&face.direction.source==g::SourceId{"F"}&&
                face.surface_tags==std::vector<g::SurfaceTag>{{"original boundary"}}&&face.sides[0].sigma==1&&face.sides[1].sigma==-1,
                "actual original interface has the source and negative/positive outward occurrences");
            const auto* n=take(graph.fragment(*face.sides[0].fragment));
            const auto* p=take(graph.fragment(*face.sides[1].fragment));
            expect(n->material.value=="plasma"&&p->material.value=="wall","original axial derivative reversal respects original rule signs");
        }else if(face.role==g::FaceRole::OrdinaryChannel)++roles[1];
        else if(face.role==g::FaceRole::PhysicalExterior)++roles[2];
    }
    expect(graph.cells().size()==8&&graph.fragments().size()==16&&roles==std::array<std::size_t,3>{8,24,24}&&
        graph.incidences().size()==88,"native eight-cell height section has all physical bodies, faces and occurrences");
    for(const std::string material:{"plasma","wall"}){
        const auto components=take(graph.material_components({{material},std::nullopt,budget()}));
        expect(components.result&&components.result->components.size()==1,"same physical material is connected across true openings");
    }
    struct Witness {const char* x;const char* y;const char* parabola;const char* tilt;double dx,dy;};
    for(const auto& witness:std::array<Witness,3>{{{"3/20","1/5","17/64","43/80",.15,.2},
        {"9/40","3/10","73/256","89/160",.225,.3},{"9/20","3/5","25/64","49/80",.45,.6}}}){
        const auto at=xyz(witness.x,witness.y,curved?witness.parabola:witness.tilt);
        const auto interfaces=hits(graph,g::FaceRole::MaterialInterface,at);
        expect(interfaces.size()==1,"mother face is single-valued in its actual transverse relative interior");
        const auto* face=interfaces.front();
        const auto finite=face->geometry.finite_support();
        const auto hit=take(finite.query(at));
        expect(hit.location==v::FacePointState::Interior&&hit.pieces.size()==1&&hit.pieces.front().sources.front().source().value=="F",
            "finite relative interior has exactly its real original source");
        const auto source=take(hit.pieces.front().sources.front().query(at));
        const std::array<double,3> ray{sign*(curved?-witness.dx/2:-.25),sign*(curved?-witness.dy/2:0),sign};
        expect(source.domain==v::Domain::Valid&&source.exact_value=="0"&&source.exact_gradient.has_value()&&source.gradient,
            "original evaluation retains exact value and Cartesian gradient");
        for(std::size_t i=0;i<3;++i)expect(includes((*source.gradient)[i],scale*ray[i]),"true original gradient magnitude");
        const auto norms=take(finite.effective_normals(at));
        expect(norms.state==v::GeometryQueryState::Complete&&norms.uses.size()==1,"one true regular source normal on the actual mother patch");
        normal(norms.uses.front().normal,ray);
        for(std::size_t side=0;side<2;++side){
            const auto* fragment=take(graph.fragment(*face->sides[side].fragment));
            const auto asc=(side==0)==reverse;
            expect(take(fragment->volume.query(at)).state==v::FragmentPointState::Boundary&&
                take(fragment->volume.query(xyz(witness.x,witness.y,asc?"9/10":"1/10"))).state==v::FragmentPointState::Interior&&
                take(fragment->volume.query(xyz(witness.x,witness.y,asc?"1/10":"9/10"))).state==v::FragmentPointState::Outside,
                "actual finite fragment has the correct signed upper/lower height window");
            for(const auto& id:fragment->incidences){
                const auto* occurrence=take(graph.incidence(id));
                if(occurrence->face!=face->id)continue;
                auto outward=take(graph.outward_normals(id,at));
                auto expected=ray;
                for(auto& x:expected)x*=side==0?1:-1;
                normal(outward.finite_normals.front().normal,expected);
            }
        }
    }
    const auto z=curved?"1/4":"1/2";
    const auto axis=polar("0","5",z);
    auto axis_faces=hits(graph,g::FaceRole::MaterialInterface,axis);
    expect(axis_faces.size()==4,"source axis belongs to the four actual sector closures");
    std::size_t axis_vertices=0;
    for(const auto& feature:graph.features())if(feature.dimension==0&&take(feature.geometry.query(axis)).hit){
        ++axis_vertices;
        const auto p=take(feature.geometry.locate_vertex("1e-25",budget()));
        expect(p.target_reached&&p.exact[0]=="0"&&p.exact[1]=="0"&&p.exact[2]==z,"one true analytic on-axis vertex");
    }
    expect(axis_vertices==1,"all angle labels on axis resolve to the same physical source vertex");
    normal(take(graph.reference_normals(axis_faces.front()->id,axis)).finite_normals.front().normal,
        {curved?0:sign*-.25,0,sign});
    trim_edge(graph,xyz("3/10","2/5",curved?"5/16":"23/40"),xyz("3/10","2/5","1/5"),{.6,.8,0},0);
    trim_edge(graph,xyz("1/4","0",curved?"17/64":"9/16"),xyz("1/4","0","9/10"),{0,1,0},1);
    if(curved){
        const auto at=polar("3/4","1","25/64");
        const auto faces=hits(graph,g::FaceRole::MaterialInterface,at);
        expect(faces.size()==1,"exact radial root is valid at general native angle");
        normal(take(graph.reference_normals(faces.front()->id,at)).finite_normals.front().normal,
            {-sign*.375*std::cos(1.0),-sign*.375*std::sin(1.0),sign});
        v::NormalQueryRequest narrow;
        narrow.budget=budget();
        narrow.maximum_component_width="1e-30";
        const auto enclosed=take(graph.reference_normals(faces.front()->id,at,narrow));
        expect(enclosed.state==v::GeometryQueryState::Complete&&enclosed.finite_normals.size()==1&&
            enclosed.finite_normals.front().normal.target_reached&&
            !enclosed.finite_normals.front().normal.exact_ray,"directed rational input normal remains precise without fabricating an exact Cartesian ray");
    }else{
        const auto detached=axis_faces.front()->geometry.finite_support();
        const auto value=take(detached.piece(0).source(0).query(polar("3/4","1","1/2")));
        expect(value.state==v::GeometryQueryState::Complete&&value.value&&!value.exact_value&&value.exact_gradient&&
            includes(*value.value,-sign*scale*.1875*std::cos(1.0)),"strict nonexact-angle original source gives a directed value enclosure");
    }
    std::cout<<(coordinates==v::Coordinates::XYZ?"XYZ":"r_phi_z")<<" "<<(curved?"parabola":"tilt")
        <<(reverse?" reversed ":" original ")<<elapsed<<" ms\n";
}
bool diagnosed(const v::ImplicitTopologyOutcome& out,std::string_view code){
    for(const auto& f:out.failures)for(const auto& d:f.diagnostics)if(d.code==code)return true;
    return false;
}
void diagonal(v::Coordinates coordinates,std::size_t sectors){
    const bool cart=coordinates==v::Coordinates::XYZ;
    auto graph=published(outcome(input(coordinates,cart?"z-.5-.25*(x+y)":
        "z-.5-.25*(r*cos(phi)+r*sin(phi))"),sectors));
    expect(graph.cells().size()==2*sectors&&graph.fragments().size()==4*sectors,
        "full cylinder diagonal uses the actual two radial bands and declared sectors");
    const auto p=xyz("3/20","1/5","47/80");
    const auto face=hits(graph,g::FaceRole::MaterialInterface,p);
    expect(face.size()==1,"diagonal point lies inside one actual finite interface");
    const auto ref=take(graph.reference_normals(face.front()->id,p));
    expect(ref.finite_normals.size()==1&&ref.finite_normals.front().normal.exact_ray==v::ExactVector3{{"-1/4","-1/4","1"}},
        "diagonal original physical gradient remains unscaled");
}
void through_caps(v::Coordinates coordinates,bool reverse,bool fitted,bool several=false){
    const bool xyz_source=coordinates==v::Coordinates::XYZ;
    const auto law=xyz_source?"z-.25-.5*(x*x+y*y)":"z-.25-.5*r*r";
    const auto radial=fitted?std::vector<std::string>{"0",".5","1"}:std::vector<std::string>{"0","1"};
    const auto z=several?std::vector<std::string>{"0",".28125",".375",".53125","1"}:
        std::vector<std::string>{"0",".375","1"};
    const auto start=std::chrono::steady_clock::now();
    auto graph=published(outcome(input(coordinates,law,reverse),4,z,radial));
    const auto ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
    std::array<std::size_t,3> counts{};
    for(const auto& face:graph.faces()){
        if(face.role==g::FaceRole::MaterialInterface)++counts[0];
        else if(face.role==g::FaceRole::OrdinaryChannel)++counts[1];
        else if(face.role==g::FaceRole::PhysicalExterior)++counts[2];
    }
    const auto expected=several?std::array<std::size_t,3>{16,56,28}:
        fitted?std::array<std::size_t,3>{8,40,28}:std::array<std::size_t,3>{8,24,20};
    expect(graph.cells().size()==(radial.size()-1)*(z.size()-1)*4&&graph.fragments().size()==(several?32u:fitted?24u:16u)&&
        counts==expected&&graph.incidences().size()==(several?172u:fitted?124u:84u),"actual multi-slab cells, faces and occurrences");
    for(const auto* m:{"plasma","wall"}){
        const auto components=take(graph.material_components({{m},std::nullopt,budget()}));
        expect(components.result&&components.result->components.size()==1,"each true material remains physically connected");
    }
    const auto p=xyz("3/10","2/5","3/8");
    const auto off_circle=xyz("7/25","2/5","3/8");
    const auto off_height=xyz("3/10","2/5","374/1000");
    const auto off_sector=xyz("-3/10","2/5","3/8");
    const auto e=hits(graph,g::FaceRole::MaterialInterface,p);
    const auto o=hits(graph,g::FaceRole::OrdinaryChannel,p);
    expect(e.size()==2&&o.size()==(fitted?4u:2u),"physical intersection circle has four or six true surface occurrences");
    std::optional<v::FiniteFeatureRef> shared;
    auto all=e;all.insert(all.end(),o.begin(),o.end());
    for(const auto* face:all){
        const auto located=take(face->geometry.query(p));
        expect(located.location==v::FacePointState::Boundary&&located.lowest_atom_dimension==1,
            "each actual adjoining support owns the real intersection as a curve");
        unsigned curves=0;
        for(const auto& use:located.boundary_occurrences)if(use.dimension()==1){
            ++curves;
            const auto current=use.feature();
            expect(current&&use.parameter_direction()&&take(current->query(p)).hit&&
                !take(current->query(off_circle)).hit&&!take(current->query(off_height)).hit&&
                !take(current->query(off_sector)).hit,
                "finite arc obeys exact radius, height and orientation");
            if(shared)expect(shared->same_owner(*current)&&shared->key()==current->key(),"all actual adjoining faces share one finite original arc");
            else shared=current;
        }
        expect(curves==1,"relative interior of the true circle arc belongs to one actual boundary curve");
        const auto n=take(graph.reference_normals(face->id,p));
        expect(n.finite_normals.size()==1,"each actual surface carries its own reference direction on the circle closure");
        std::array<double,3> ray;
        if(face->role==g::FaceRole::MaterialInterface){
            const double sign=reverse?-1:1;
            ray={-sign*.3,-sign*.4,sign};
            const auto original=take(located.pieces.front().sources.front().query(p));
            expect(original.exact_value=="0"&&original.exact_gradient&&
                *original.exact_gradient==(reverse?v::ExactVector3{{"3/5","4/5","-2"}}:
                    v::ExactVector3{{"-3/10","-2/5","1"}}),"original exact source and magnitude survive the axial cut");
        }else{
            expect(face->geometry.grid_face()&&face->sides[0].fragment&&face->sides[1].fragment,
                "shared grid support has its real two incident fragments");
            const auto axis=face->geometry.grid_face()->axis;
            expect(axis==0||axis==2,"arc is actually carried by a radial or axial face");
            ray=axis==2?std::array<double,3>{0,0,1}:std::array<double,3>{.6,.8,0};
        }
        normal(n.finite_normals.front().normal,ray);
        for(const auto& side:face->sides){
            const auto* body=take(graph.fragment(*side.fragment));
            unsigned uses=0;
            for(const auto& inc:body->incidences){
                if(take(graph.incidence(inc))->face!=face->id)continue;
                ++uses;
                const auto outward=take(graph.outward_normals(inc,p));
                expect(outward.sigma==side.sigma&&outward.finite_normals.size()==1,"actual arc incidence has its own outward sign");
                normal(outward.finite_normals.front().normal,{side.sigma*ray[0],side.sigma*ray[1],side.sigma*ray[2]});
            }
            expect(uses==1,"each actual material volume owns one oriented occurrence of this face");
        }
    }
    const auto on_cap=hits(graph,g::FaceRole::OrdinaryChannel,off_circle);
    const auto on_radius=hits(graph,g::FaceRole::OrdinaryChannel,off_height);
    expect(on_cap.size()==1&&on_cap.front()->geometry.grid_face()->axis==2,
        "off-circle point is interior to only one axial opening");
    if(fitted)expect(on_radius.size()==1&&on_radius.front()->geometry.grid_face()->axis==0,
        "fitted radial opening keeps its actual physical support");
    else expect(on_radius.empty(),"unfitted radius does not create a spurious ordinary grid face");
    const auto axis=hits(graph,g::FaceRole::MaterialInterface,polar("0","0","1/4"));
    expect(axis.size()==4,"one physical source axis point belongs to the first four cut sectors");
    std::optional<std::string> axis_vertex;
    for(const auto* face:axis){
        const auto where=take(face->geometry.query(polar("0","17","1/4")));
        const auto vertex=std::find_if(where.boundary_occurrences.begin(),where.boundary_occurrences.end(),[](const auto& use){
            return use.dimension()==0;
        });
        expect(vertex!=where.boundary_occurrences.end()&&vertex->feature(),"actual height root at the axis has a true shared vertex");
        const auto key=vertex->feature()->key();
        if(axis_vertex)expect(*axis_vertex==key,"nominal axis angles share one physical vertex");
        else axis_vertex=key;
    }
    const auto seam=polar("1/2","0","3/8");
    const auto meeting=hits(graph,g::FaceRole::MaterialInterface,seam);
    expect(meeting.size()==4,"the periodic seam joins both actual axial and angular sides of the root");
    std::optional<std::string> vertex_key;
    for(const auto* face:meeting){
        const auto hit=take(face->geometry.query(seam));
        for(const auto& occurrence:hit.boundary_occurrences)if(occurrence.dimension()==0){
            const auto vertex=occurrence.feature();
            const auto formal=std::find_if(graph.features().begin(),graph.features().end(),[&](const auto& feature){
                return feature.geometry.key()==vertex->key();
            });
            expect(formal!=graph.features().end(),"finite occurrence names an actual published vertex");
            const auto position=take(formal->geometry.locate_vertex("1e-24",budget()));
            expect(position.target_reached&&position.exact[0]=="1/2"&&position.exact[1]=="0"&&position.exact[2]=="3/8",
                "the periodic circle endpoint has its original exact physical coordinates");
            if(vertex_key)expect(*vertex_key==vertex->key(),"periodic closure keeps one canonical physical vertex");
            else vertex_key=vertex->key();
        }
    }
    expect(vertex_key.has_value(),"at least one real arc endpoint is published at the seam");
    struct VolumeSample {const char* x;const char* y;const char* z;bool below;};
    for(const auto& sample:std::array<VolumeSample,6>{{
        {"3/20","1/5","1/8",true},{"3/20","1/5","1/3",false},{"3/20","1/5","1/2",false},
        {"9/20","3/5","1/3",true},{"9/20","3/5","1/2",true},{"9/20","3/5","7/8",false}}}){
        unsigned interior=0;
        for(const auto& fragment:graph.fragments())
            if(take(fragment.volume.query(xyz(sample.x,sample.y,sample.z))).state==v::FragmentPointState::Interior){
                ++interior;
                expect(fragment.material.value==(sample.below!=reverse?"plasma":"wall"),"strict region uses the true original axial side");
            }
        expect(interior==1,"one actual cell fragment owns this physical interior");
    }
    std::cout<<(xyz_source?"XYZ":"r_phi_z")<<" crossed "<<(fitted?"fitted":several?"three caps":"interior")
        <<(reverse?" reversed ":" normal ")<<ms<<" ms\n";
}
void squared_circle(v::Coordinates coordinates,bool descending,bool reverse,std::size_t sectors=4){
    const bool xyz_source=coordinates==v::Coordinates::XYZ;
    const auto law=descending?(xyz_source?"z-.75+.5*(x*x+y*y)":"z-.75+.5*r*r"):
        (xyz_source?"z-.25-.5*(x*x+y*y)":"z-.25-.5*r*r");
    const std::vector<double> r{0,1};
    const std::vector<float> z{0,.5f,1};
    const v::CylindricalBinaryGridView grid{"binary actual","root",{2,0},r,z,v::FullTurnUniformSectors{sectors},{-6,7,-8}};
    const auto start=std::chrono::steady_clock::now();
    auto graph=published(take(v::build_material_topology(take(v::check(input(coordinates,law,reverse))),grid,options())));
    const auto ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
    std::array<std::size_t,3> counts{};
    for(const auto& face:graph.faces()){
        if(face.role==g::FaceRole::MaterialInterface)++counts[0];
        else if(face.role==g::FaceRole::OrdinaryChannel)++counts[1];
        else if(face.role==g::FaceRole::PhysicalExterior)++counts[2];
    }
    expect(graph.cells().size()==2*sectors&&graph.fragments().size()==4*sectors&&
        counts==std::array<std::size_t,3>{2*sectors,6*sectors,5*sectors},
        "irrational real circle preserves every original grid and physical piece count");
    for(const auto& fragment:graph.fragments())
        expect(fragment.volume.scope().cell.index[0]==-6&&fragment.volume.scope().lower[0]=="0"&&
            fragment.volume.scope().upper[0]=="1","exact squared cut creates no artificial host radial edge");
    const auto p=xyz("1/2","1/2","1/2");
    const auto inner=xyz("1/4","1/4","1/2"),outer=xyz("5/8","5/8","1/2");
    const auto e=hits(graph,g::FaceRole::MaterialInterface,p);
    if(sectors==4){
        const auto o=hits(graph,g::FaceRole::OrdinaryChannel,p);
        expect(e.size()==2&&o.size()==2,"one true circular arc has four physical face closures");
        auto adjoining=e;
        adjoining.insert(adjoining.end(),o.begin(),o.end());
        std::optional<v::FiniteFeatureRef> arc;
        for(const auto* face:adjoining){
            const auto landed=take(face->geometry.query(p));
            expect(landed.location==v::FacePointState::Boundary&&landed.lowest_atom_dimension==1,
                "exact Cartesian witness names the irrational-radius circle as a boundary curve");
            for(const auto& occurrence:landed.boundary_occurrences)if(occurrence.dimension()==1){
                const auto feature=occurrence.feature();
                expect(feature&&take(feature->query(p)).hit&&!take(feature->query(inner)).hit&&!take(feature->query(outer)).hit,
                    "the exact squared radius decides membership without rounding the physical witnesses");
                if(arc)expect(arc->same_owner(*feature)&&arc->key()==feature->key(),"each formal face shares the very same circle arc");
                else arc=feature;
            }
            const auto n=take(graph.reference_normals(face->id,p));
            expect(n.finite_normals.size()==1,"one reference direction per actual adjoining face");
            if(face->role==g::FaceRole::MaterialInterface){
                const double sign=reverse?-1:1;
                const double component=descending?.5:-.5;
                normal(n.finite_normals.front().normal,{sign*component,sign*component,sign});
            }else normal(n.finite_normals.front().normal,{0,0,1});
        }
        expect(arc.has_value(),"exact shared arc has an owning finite reference");
        for(bool inside:{false,true}){
            const auto which=hits(graph,g::FaceRole::OrdinaryChannel,inside?inner:outer);
            expect(which.size()==1&&which.front()->direction.axis==2,"one actual axial opening owns the point on this side of the circle");
            const bool positive=(inside!=descending)!=reverse;
            for(const auto& end:which.front()->sides)
                expect(end.fragment&&take(graph.fragment(*end.fragment))->material.value==(positive?"wall":"plasma"),
                    "both actual aperture owners agree with the strict original sign");
        }
    }else expect(e.size()==4,"the exact diagonal circle point is a shared vertex after angular fitting");
    unsigned cardinals=0,diagonal=0;
    const double radius=std::sqrt(.5);
    for(const auto& feature:graph.features())if(feature.dimension==0){
        const auto position=take(feature.geometry.locate_vertex("1e-30",budget()));
        if(position.exact[2]!="1/2")continue;
        const auto x=position.enclosure[0],y=position.enclosure[1];
        const bool on_x=position.exact[1]=="0"&&(includes(x,radius)||includes(x,-radius));
        const bool on_y=position.exact[0]=="0"&&(includes(y,radius)||includes(y,-radius));
        if(on_x||on_y){
            ++cardinals;
            expect(position.target_reached&&position.exact_bounds.has_value()&&!position.exact[on_x?0:1],
                "axis-direction vertex has a true narrow irrational physical enclosure");
        }
        if(position.exact[0]=="1/2"&&position.exact[1]=="1/2"){
            ++diagonal;
            expect(position.target_reached&&take(feature.geometry.query(p)).hit,
                "eight-sector diagonal vertex is exactly rational in physical Cartesian coordinates");
        }
    }
    expect(cardinals==4&&diagonal==(sectors==8?1u:0u),
        "real squared-radius circle identifies its four cardinal and declared diagonal vertices once");
    std::cout<<(xyz_source?"XYZ":"r_phi_z")<<" squared circle "<<(descending?"descending ":"ascending ")
        <<(reverse?"reversed ":"normal ")<<sectors<<" sectors "<<ms<<" ms\n";
}
void clipped_exterior(v::Coordinates coordinates,bool reverse,bool fitted){
    const bool cart=coordinates==v::Coordinates::XYZ;
    const auto law=cart?"z-.25-.5*(x*x+y*y)":"z-.25-.5*r*r";
    const auto radial=fitted?std::vector<std::string>{"0",".5","1"}:std::vector<std::string>{"0","1"};
    const auto start=std::chrono::steady_clock::now();
    auto graph=published(outcome(input(coordinates,law,reverse),4,{".28125",".375",".53125"},radial));
    const auto ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
    std::array<std::size_t,3> counts{};
    for(const auto& face:graph.faces()){
        if(face.role==g::FaceRole::MaterialInterface)++counts[0];
        else if(face.role==g::FaceRole::OrdinaryChannel)++counts[1];
        else if(face.role==g::FaceRole::PhysicalExterior)++counts[2];
    }
    expect(graph.cells().size()==8*(radial.size()-1)&&graph.fragments().size()==(fitted?24u:16u)&&
        counts==(fitted?std::array<std::size_t,3>{8,40,32}:std::array<std::size_t,3>{8,24,24})&&
        graph.incidences().size()==(fitted?128u:88u),"only the true two slabs and their physical exterior cap pieces are published");
    for(const auto* material:{"plasma","wall"}){
        const auto connected=take(graph.material_components({{material},std::nullopt,budget()}));
        expect(connected.result&&connected.result->components.size()==1,"the two clipped materials remain connected through ordinary openings");
    }
    struct EndCap {const char* z;const char* x;const char* y;const char* inside;const char* outside;double nx,ny;int outward;};
    const std::array<EndCap,2> ends{{{"9/32","3/20","1/5","1/10","1/5",-.15,-.2,-1},
        {"17/32","9/20","3/5","2/5","1/2",-.45,-.6,1}}};
    const double sign=reverse?-1:1;
    for(const auto& end:ends){
        const auto intersection=xyz(end.x,end.y,end.z);
        const auto interfaces=hits(graph,g::FaceRole::MaterialInterface,intersection);
        const auto outside=hits(graph,g::FaceRole::PhysicalExterior,intersection);
        expect(interfaces.size()==1&&outside.size()==2&&hits(graph,g::FaceRole::OrdinaryChannel,intersection).empty(),
            "one actual EB and two physical exterior pieces meet at the original end cap arc");
        const auto eb=take(graph.reference_normals(interfaces.front()->id,intersection));
        expect(eb.finite_normals.size()==1&&eb.finite_normals.front().source&&
            eb.finite_normals.front().source->source()==g::SourceId{"F"},
            "the clipped interface still directs from the original source");
        normal(eb.finite_normals.front().normal,{sign*end.nx,sign*end.ny,sign});
        std::optional<v::FiniteFeatureRef> arc;
        for(const auto* face:{interfaces.front(),outside.front(),outside.back()}){
            const auto hit=take(face->geometry.query(intersection));
            expect(hit.location==v::FacePointState::Boundary&&hit.lowest_atom_dimension==1,"end cap arc is a finite boundary on each face");
            const auto use=std::find_if(hit.boundary_occurrences.begin(),hit.boundary_occurrences.end(),[](const auto& item){return item.dimension()==1;});
            expect(use!=hit.boundary_occurrences.end()&&use->feature().has_value(),"every cap and EB closure provides the real finite arc");
            const auto feature=*use->feature();
            if(arc)expect(arc->same_owner(feature)&&arc->key()==feature.key(),"both exterior caps and their EB share one physical arc");
            else arc=feature;
        }
        for(const bool inner:{true,false}){
            const auto witness=xyz(inner?end.inside:end.outside,end.y,end.z);
            const auto exterior=hits(graph,g::FaceRole::PhysicalExterior,witness);
            expect(exterior.size()==1&&exterior.front()->direction.axis==2,"strict end cap point belongs to one physical axial piece");
            const auto& face=*exterior.front();
            expect(face.sides[0].fragment.has_value()!=face.sides[1].fragment.has_value()&&
                face.geometry.grid_face(),"physical end cap has exactly one incident fragment and the original native face");
            const auto& side=face.sides[face.sides[0].fragment?0:1];
            expect(side.sigma==end.outward,"physical exterior uses the native lower or upper outward occurrence");
            const auto* owner=take(graph.fragment(*side.fragment));
            expect(owner->material.value==(inner!=reverse?"wall":"plasma")&&
                take(owner->volume.query(witness)).state==v::FragmentPointState::Boundary,
                "physical end cap point and its finite volume have the exact same clipped side");
            const auto incidence=std::find_if(owner->incidences.begin(),owner->incidences.end(),[&](const auto& id){
                return take(graph.incidence(id))->face==face.id;
            });
            expect(incidence!=owner->incidences.end(),"the owning fragment can trace back to its actual exterior face");
            const auto outgoing=take(graph.outward_normals(*incidence,witness));
            expect(outgoing.finite_normals.size()==1&&!outgoing.finite_normals.front().source,"only the true grid cap supplies the exterior direction");
            normal(outgoing.finite_normals.front().normal,{0,0,static_cast<double>(end.outward)});
        }
    }
    for(const auto z:{"17/64","35/64"}){
        const auto off=xyz("3/10","2/5",z);
        for(const auto& fragment:graph.fragments())
            expect(take(fragment.volume.query(off)).state==v::FragmentPointState::Outside,"clipped domain exposes no fictitious exterior cell");
    }
    std::cout<<(cart?"XYZ":"r_phi_z")<<" physical caps "<<(fitted?"fitted ":"unfitted ")
        <<(reverse?"reversed ":"normal ")<<ms<<" ms\n";
}
void angular_caps(v::Coordinates coordinates,bool reverse,std::size_t sectors,bool steep){
    const bool cart=coordinates==v::Coordinates::XYZ;
    const auto law=std::string("z-.5-")+(steep?".25":".125")+
        (cart?"*(x+y)":"*(r*cos(phi)+r*sin(phi))");
    const auto start=std::chrono::steady_clock::now();
    auto graph=published(outcome(input(coordinates,law,reverse),sectors,{"0",".5","1"},{"0","1"}));
    const auto ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
    const bool fitted=sectors==8;
    const double k=steep?.25:.125,sgn=reverse?-1:1;
    std::array<std::size_t,3> counts{};
    for(const auto& face:graph.faces()){
        if(face.role==g::FaceRole::MaterialInterface)++counts[0];
        else if(face.role==g::FaceRole::OrdinaryChannel)++counts[1];
        else if(face.role==g::FaceRole::PhysicalExterior)++counts[2];
    }
    expect(graph.cells().size()==2*sectors&&graph.fragments().size()==(fitted?24u:14u)&&
        counts==(fitted?std::array<std::size_t,3>{8,30,40}:std::array<std::size_t,3>{6,18,22})&&
        graph.incidences().size()==(fitted?116u:70u),"actual supplied angular and axial cells and signed face occurrences");
    for(const auto* material:{"plasma","wall"}){
        const auto components=take(graph.material_components({{material},std::nullopt,budget()}));
        expect(components.result&&components.result->components.size()==1,"each physical side remains connected through actual finite openings");
    }
    const auto diameter=xyz("1/4","-1/4","1/2");
    const auto eb=hits(graph,g::FaceRole::MaterialInterface,diameter);
    const auto openings=hits(graph,g::FaceRole::OrdinaryChannel,diameter);
    expect(eb.size()==2&&openings.size()==(fitted?4u:2u),"two EB and every actual axial or fitted angular opening share the original half-diameter");
    std::optional<v::FiniteFeatureRef> line;
    auto owners=eb;
    owners.insert(owners.end(),openings.begin(),openings.end());
    for(const auto* face:owners){
        const auto hit=take(face->geometry.query(diameter));
        expect(hit.location==v::FacePointState::Boundary&&hit.lowest_atom_dimension==1,"true half-diameter is a finite curve boundary");
        const auto use=std::find_if(hit.boundary_occurrences.begin(),hit.boundary_occurrences.end(),[](const auto& item){return item.dimension()==1;});
        expect(use!=hit.boundary_occurrences.end()&&use->feature().has_value(),"real line carries an owning finite feature");
        const auto feature=*use->feature();
        expect(take(feature.query(diameter)).hit&&!take(feature.query(xyz("-1/4","1/4","1/2"))).hit,
            "the finite half-diameter accepts its true physical line segment only");
        if(line)expect(line->same_owner(feature)&&line->key()==feature.key(),"the same exact line feature occurs on all physical faces");
        else line=feature;
        const auto direction=take(graph.reference_normals(face->id,diameter));
        expect(direction.finite_normals.size()==1,"each formal cap role has its true single reference");
        if(face->role==g::FaceRole::MaterialInterface)
            normal(direction.finite_normals.front().normal,{-k*sgn,-k*sgn,sgn});
        else if(face->direction.axis==2)normal(direction.finite_normals.front().normal,{0,0,1});
        else normal(direction.finite_normals.front().normal,{1,1,0});
    }
    for(const bool higher:{false,true}){
        const auto point=xyz("1/4",higher?"-1/8":"-3/8","1/2");
        const auto caps=hits(graph,g::FaceRole::OrdinaryChannel,point);
        expect(caps.size()==1&&caps.front()->direction.axis==2,"one axial opening owns the strict cap point");
        for(const auto& side:caps.front()->sides)
            expect(side.fragment&&take(graph.fragment(*side.fragment))->material.value==(higher!=reverse?"plasma":"wall"),
                "actual cap sides use the same original material label");
    }
    std::optional<v::FiniteFeatureRef> axis;
    for(const auto* face:eb){
        const auto hit=take(face->geometry.query(polar("0","5","1/2")));
        const auto use=std::find_if(hit.boundary_occurrences.begin(),hit.boundary_occurrences.end(),[](const auto& item){return item.dimension()==0;});
        expect(hit.lowest_atom_dimension==0&&use!=hit.boundary_occurrences.end()&&use->feature(),"diameter has one true on-axis vertex for arbitrary phi");
        const auto feature=*use->feature();
        if(axis)expect(axis->same_owner(feature)&&axis->key()==feature.key(),"axis does not gain a vertex per sector or per slab");
        else axis=feature;
    }
    for(const bool higher:{false,true}){
        const auto on=xyz(higher?"4/5":"3/5",higher?"-3/5":"-4/5",higher?(steep?"11/20":"21/40"):(steep?"9/20":"19/40"));
        const auto off=xyz(higher?"3/5":"4/5",higher?"-4/5":"-3/5",higher?(steep?"9/20":"19/40"):(steep?"11/20":"21/40"));
        const auto curved_edge=hits(graph,g::FaceRole::MaterialInterface,on);
        expect(curved_edge.size()==1,"original tilted surface reaches the true outer circle");
        const auto where=take(curved_edge.front()->geometry.query(on));
        const auto use=std::find_if(where.boundary_occurrences.begin(),where.boundary_occurrences.end(),[](const auto& item){return item.dimension()==1;});
        expect(where.lowest_atom_dimension==1&&use!=where.boundary_occurrences.end()&&use->feature(),"finite round wall edge is a true lifted arc");
        const auto arc=*use->feature();
        expect(take(arc.query(on)).hit&&!take(arc.query(off)).hit,"round support keeps its actual angular restriction");
        for(const auto* outer:hits(graph,g::FaceRole::PhysicalExterior,on)){
            const auto hit=take(outer->geometry.query(on));
            const auto edge=std::find_if(hit.boundary_occurrences.begin(),hit.boundary_occurrences.end(),[&](const auto& item){
                const auto feature=item.feature();return feature&&arc.same_owner(*feature)&&arc.key()==feature->key();
            });
            expect(edge!=hit.boundary_occurrences.end(),"actual radial exterior and EB refer to the same curved support");
        }
    }
    const auto formal=std::find_if(graph.features().begin(),graph.features().end(),[&](const auto& record){return record.key==line->key();});
    expect(formal!=graph.features().end()&&formal->boundary_features.size()==2,"real diameter retains two formal endpoints");
    std::size_t outer_end=0;
    for(const auto& endpoint:formal->boundary_features){
        const auto position=take(take(graph.feature(endpoint))->geometry.locate_vertex("1e-30",budget()));
        expect(position.target_reached&&position.exact_bounds&&position.exact[2]=="1/2","diameter endpoint has the true cap height and a narrow physical position");
        if(position.exact[0]=="0")continue;
        ++outer_end;
        const auto component=std::sqrt(.5);
        expect(!position.exact[0]&&!position.exact[1]&&includes(position.enclosure[0],component)&&includes(position.enclosure[1],-component),
            "actual outer endpoint uses the normalized oriented ray in metres");
        auto limited=budget();limited.line.maximum_coefficient_bits=32;
        const auto coarse=take(take(graph.feature(endpoint))->geometry.locate_vertex("1e-30",limited));
        expect(!coarse.target_reached&&!coarse.diagnostics.empty()&&includes(coarse.enclosure[0],component)&&
            includes(coarse.enclosure[1],-component),"requested precision exhaustion keeps genuine physical position bounds");
    }
    expect(outer_end==1,"diameter half-segment shares the true axis and has one curved-edge endpoint");
    std::cout<<(cart?"XYZ":"r_phi_z")<<" angular caps "<<sectors<<(reverse?" reversed ":" normal ")<<ms<<" ms\n";
}
void chord_counts(const v::ImplicitTopologySnapshot& graph,std::array<std::size_t,5> expected){
    std::array<std::size_t,5> observed{graph.fragments().size(),0,0,0,graph.incidences().size()};
    for(const auto& face:graph.faces()){
        if(face.role==g::FaceRole::MaterialInterface)++observed[1];
        if(face.role==g::FaceRole::OrdinaryChannel)++observed[2];
        if(face.role==g::FaceRole::PhysicalExterior)++observed[3];
    }
    expect(graph.cells().size()==8&&observed==expected,"actual offset-chord supports have the exact finite topology and incidences");
    for(const auto* material:{"plasma","wall"}){
        const auto parts=take(graph.material_components({{material},std::nullopt,budget()}));
        expect(parts.result&&parts.result->components.size()==1,"true ordinary faces connect each actual material component");
    }
}
void offset_chord(v::Coordinates coordinates,bool reverse,bool mirror){
    const auto cart=coordinates==v::Coordinates::XYZ;
    const auto law=std::string("z-.5")+(mirror?"+":"-")+(cart?".25*x":".25*r*cos(phi)");
    const auto graph=published(outcome(input(coordinates,law,reverse),4,{"0",".625","1"},{"0","1"}));
    chord_counts(graph,{14,6,19,22,72});
    const auto p=xyz(mirror?"-1/2":"1/2","1/4","5/8");
    const auto off=xyz(mirror?"-5/8":"5/8","1/4","5/8");
    trim_edge(graph,p,off,{0,0,1},2);
    const auto holders=hits(graph,g::FaceRole::MaterialInterface,p);
    const double sign=reverse?-1:1;
    const auto n=take(graph.reference_normals(holders.front()->id,p));
    expect(n.finite_normals.size()==1&&n.finite_normals[0].source,"the actual chord has the original physical source binding");
    normal(n.finite_normals[0].normal,{(mirror?.25:-.25)*sign,0,sign});
    const auto germ=take(n.finite_normals[0].source->query(p,budget()));
    expect(germ.exact_value=="0"&&germ.exact_gradient&&(*germ.exact_gradient)[2]==(reverse?"-2":"1"),
        "the original gradient magnitude is retained on the actual chord");
    const auto chord=take(holders.front()->geometry.query(p));
    const auto edge=std::find_if(chord.boundary_occurrences.begin(),chord.boundary_occurrences.end(),[](const auto& x){return x.dimension()==1;});
    expect(edge!=chord.boundary_occurrences.end()&&edge->feature(),"the closed supported chord owns a single finite curve");
    const auto feature=*edge->feature();
    expect(!take(feature.query(xyz(mirror?"-1/2":"1/2","9/10","5/8"))).hit&&
        !take(feature.query(xyz(mirror?"-1/2":"1/2","-1/4","5/8"))).hit&&
        !take(feature.query(polar("0","3","5/8"))).hit,"the offset finite curve excludes its continuation, opposite half and the axis");
    const auto row=std::find_if(graph.features().begin(),graph.features().end(),[&](const auto& f){return f.key==feature.key();});
    expect(row!=graph.features().end()&&row->boundary_features.size()==2,"one native sector chord has two geometrically exact endpoints");
    unsigned wall=0,seam=0;
    for(const auto& id:row->boundary_features){
        const auto* endpoint=take(graph.feature(id));
        const auto position=take(endpoint->geometry.locate_vertex("1e-28",budget()));
        expect(position.target_reached&&position.exact_bounds&&position.exact[0]==(mirror?"-1/2":"1/2")&&
            position.exact[2]=="5/8","both endpoints remain at the original finite chord coordinates");
        if(position.exact[1]=="0"){
            ++seam;
            const auto p=xyz(mirror?"-1/2":"1/2","0","5/8");
            expect(take(endpoint->geometry.query(p)).hit&&hits(graph,g::FaceRole::MaterialInterface,p).size()==4,
                "one physical vertex joins both actual chord halves across the host angular ray");
        }else{
            ++wall;
            expect(!position.exact[1]&&includes(position.enclosure[1],std::sqrt(3.0)/2),
                "true irrational wall endpoint has its directed physical enclosure");
        }
    }
    expect(wall==1&&seam==1,"one wall and one angular endpoint in the selected quadrant");
    expect(hits(graph,g::FaceRole::MaterialInterface,polar("0","9","1/2")).size()==4,
        "the tilted plane keeps its unique true axis point away from the offset cap");
    if(!mirror&&!reverse){
        auto zero=budget();zero.maximum_evaluations=0;
        const auto base=take(v::make_mg_base(graph,zero));
        expect(base.fragments().size()==14&&base.consumption().evaluations==0,
            "MG0 retains the physical offset-chord volumes without reevaluating the source");
    }
}
void chord_disconnected_wall(){
    const auto graph=published(outcome(input(v::Coordinates::XYZ,"z-.5-(3*x+4*y)/16"),4,{"0",".8","1"},{"0","1"}));
    chord_counts(graph,{13,5,17,22,66});
    const auto mid=xyz("72/125","96/125","4/5");
    trim_edge(graph,mid,xyz("73/125","96/125","4/5"),{0,0,1},2);
    const auto a=xyz("12/13","5/13","51/64"),b=xyz("7/25","24/25","51/64"),c=xyz("3/5","4/5","51/64");
    const auto fa=hits(graph,g::FaceRole::PhysicalExterior,a),fb=hits(graph,g::FaceRole::PhysicalExterior,b),
        fc=hits(graph,g::FaceRole::PhysicalExterior,c);
    expect(fa.size()==1&&fb.size()==1&&fc.size()==1&&fa.front()->id!=fb.front()->id&&
        *fa.front()->geometry.grid_face()==*fb.front()->geometry.grid_face(),
        "two disconnected skin portions remain separate formal faces on the same actual cylinder carrier");
    const auto body=[&](const v::ImplicitFaceRecord& face){return face.sides[0].fragment?*face.sides[0].fragment:*face.sides[1].fragment;};
    expect(body(*fa.front())==body(*fb.front())&&take(graph.fragment(body(*fa.front())))->material.value=="wall"&&
        take(graph.fragment(body(*fc.front())))->material.value=="plasma","both wall pieces attach to the same actual volume around the intermediate plasma cap");
    expect(take(fa.front()->geometry.query(b)).location==v::FacePointState::Outside&&
        take(fb.front()->geometry.query(a)).location==v::FacePointState::Outside&&
        take(graph.reference_normals(fa.front()->id,c)).finite_normals.empty(),
        "a finite wall query excludes its sibling and the positive-width intervening opening");
    const auto hits_at=hits(graph,g::FaceRole::MaterialInterface,mid);
    const auto support=take(hits_at.front()->geometry.query(mid));
    const auto edge=std::find_if(support.boundary_occurrences.begin(),support.boundary_occurrences.end(),[](const auto& x){return x.dimension()==1;});
    expect(edge!=support.boundary_occurrences.end()&&edge->feature()&&take(edge->feature()->query(xyz("4/5","3/5","4/5"))).hit&&
        take(edge->feature()->query(xyz("44/125","117/125","4/5"))).hit,"both exact endpoints lie on the same closed native cap chord");
    const auto rejected=outcome(input(v::Coordinates::XYZ,"z-.5-(3*x+4*y)/16"),4,{"0",".6875","1"},{"0","1"});
    expect(!rejected.snapshot&&rejected.failures.back().diagnostics.back().code=="CYLINDRICAL_HEIGHT_CHORD_CORNER"&&
        rejected.failures.back().diagnostics.back().location=="external/real/axial/-7/F",
        "the true native outer corner case is diagnosed at the global signed host cap");
}
void radial_chord_graph(v::Coordinates coordinates,bool reverse){
    const bool cart=coordinates==v::Coordinates::XYZ;
    const auto axial=cart?"z-.5-.25*x":"z-.5-.25*r*cos(phi)";
    const auto diagonal=cart?"z-.5-.25*(x+y)":"z-.5-.25*r*(cos(phi)+sin(phi))";
    const auto tangent=cart?"z-.5-(3*x+4*y)/16":"z-.5-r*(3*cos(phi)+4*sin(phi))/16";
    const auto inventory=[&](const auto& graph,const std::array<std::size_t,7>& expected){
        std::array<std::size_t,7> seen{graph.fragments().size(),0,0,0,0,0,graph.incidences().size()};
        for(const auto& face:graph.faces()){
            if(face.role==g::FaceRole::MaterialInterface){
                ++seen[1];
                expect(face.direction.source==g::SourceId{"F"}&&face.surface_tags==std::vector<g::SurfaceTag>{{"original boundary"}},
                    "each lifted finite patch retains its one real original source and tag");
            }else if(face.role==g::FaceRole::OrdinaryChannel){
                const auto* key=face.geometry.grid_face();
                expect(key&&face.direction.axis==key->axis&&!face.direction.source,
                    "ordinary cylinder openings keep only their established physical grid direction");
                const auto* a=take(graph.fragment(*face.sides[0].fragment));
                const auto* b=take(graph.fragment(*face.sides[1].fragment));
                expect(a->material==b->material&&a->cell!=b->cell,"each native opening joins its two actual shared-material hosts");
                ++seen[2+key->axis];
            }else ++seen[5];
        }
        expect(seen==expected,"the complete annular offset-chord graph has its analytic physical inventory");
    };
    const auto point_star=[&](const auto& graph,const auto& p,std::size_t expected){
        unsigned hits=0;
        for(const auto& feature:graph.features())if(feature.dimension==0&&take(feature.geometry.query(p,budget())).hit){
            ++hits;
            expect(feature.fragments.size()==expected,"the unique finite contact has the true incident material stars");
            const auto physical=take(feature.geometry.locate_vertex("1e-23",budget()));
            expect(physical.target_reached&&physical.exact[0]==p.values[0]&&physical.exact[1]==p.values[1]&&
                physical.exact[2]==p.values[2],"the shared circle and chord endpoint stays at the exact physical position");
            for(const auto& id:feature.fragments)expect(
                take(take(graph.fragment(id))->volume.query(p,budget())).state==v::FragmentPointState::Boundary,
                "every named volume contains the actual chord contact in closure");
        }
        std::size_t closure=0;
        for(const auto& fragment:graph.fragments())if(take(fragment.volume.query(p,budget())).state==v::FragmentPointState::Boundary)++closure;
        expect(hits==1&&closure==expected,"the closed physical point belongs to exactly one feature and no additional volume");
    };
    for(const auto& test:std::array<std::pair<const char*,std::array<std::size_t,7>>,3>{{
        {".375",{26,10,12,25,10,30,144}},
        {".5",{26,10,12,24,10,30,142}},
        {".625",{28,12,14,25,12,30,156}}
    }}){
        const auto graph=published(outcome(input(coordinates,axial,reverse),4,{"0",".625","1"},{"0",test.first,"1"}));
        inventory(graph,test.second);
        if(test.second[0]!=28)continue;
        for(const auto* y:{"3/8","-3/8"})point_star(graph,xyz("1/2",y,"5/8"),8);
        const auto radial_point=xyz("1/2","3/8","1/8");
        const auto radial=hits(graph,g::FaceRole::OrdinaryChannel,radial_point);
        expect(radial.size()==1&&radial.front()->direction.axis==0&&radial.front()->geometry.grid_face()->fixed_index==-5,
            "the actual radial circle keeps its original host index and ordinary role");
        auto reference=take(graph.reference_normals(radial.front()->id,radial_point));
        expect(reference.finite_normals.size()==1,"a true radial opening exposes one original grid normal");
        normal(reference.finite_normals[0].normal,{.8,.6,0});
        for(const auto& use:graph.incidences())if(use.face==radial.front()->id){
            const auto outward=take(graph.outward_normals(use.id,radial_point));
            expect(outward.sigma==use.sigma&&outward.finite_normals.size()==1,
                "both true radial incidences expose their physical outward directions");
            normal(outward.finite_normals[0].normal,{.8*use.sigma,.6*use.sigma,0});
        }
        trim_edge(graph,xyz("1/2","1/4","5/8"),xyz("9/16","1/4","5/8"),{0,0,1},2);
        trim_edge(graph,xyz("1/2","1/2","5/8"),xyz("9/16","1/2","5/8"),{0,0,1},2);
        if(!reverse){
            auto zero=budget();zero.maximum_evaluations=0;
            const auto base=take(v::make_mg_base(graph,zero));
            expect(base.fragments().size()==28&&base.consumption().evaluations==0,
                "cylindrical MG0 keeps the new exact radial chord support with no original reevaluation");
        }
    }

    const auto diagonal_graph=published(outcome(input(coordinates,diagonal,reverse),4,{"0",".71875","1"},{"0",".625","1"}));
    const auto low=xyz("3/4","1/16","23/32"),high=xyz("1/16","3/4","23/32"),middle=xyz("1/2","1/2","23/32");
    const auto aa=hits(diagonal_graph,g::FaceRole::OrdinaryChannel,low),bb=hits(diagonal_graph,g::FaceRole::OrdinaryChannel,high),
        cc=hits(diagonal_graph,g::FaceRole::OrdinaryChannel,middle);
    expect(aa.size()==1&&bb.size()==1&&cc.size()==1&&aa.front()->id!=bb.front()->id&&bb.front()->id!=cc.front()->id&&
        aa.front()->id!=cc.front()->id&&*aa.front()->geometry.grid_face()==*bb.front()->geometry.grid_face()&&
        *bb.front()->geometry.grid_face()==*cc.front()->geometry.grid_face(),
        "one actual annular cap owns two separate wall openings with the positive-area intervening material");
    expect(aa.front()->sides[0].fragment!=bb.front()->sides[0].fragment&&aa.front()->sides[1].fragment==bb.front()->sides[1].fragment,
        "the two clipped lower components each reach the same real upper component");
    const auto* first=take(diagonal_graph.fragment(*aa.front()->sides[0].fragment));
    const auto* second=take(diagonal_graph.fragment(*bb.front()->sides[0].fragment));
    const auto lower_a=xyz("3/4","1/16","91/128"),lower_b=xyz("1/16","3/4","91/128");
    expect(take(first->volume.query(lower_a)).state==v::FragmentPointState::Interior&&
        take(first->volume.query(lower_b)).state==v::FragmentPointState::Outside&&
        take(second->volume.query(lower_b)).state==v::FragmentPointState::Interior&&
        take(second->volume.query(lower_a)).state==v::FragmentPointState::Outside,
        "the two physical volume queries cannot cross into another same-material lobe");
    expect(take(aa.front()->geometry.query(polar("3/4","1/10","23/32"))).location==v::FacePointState::Interior&&
        take(bb.front()->geometry.query(polar("3/4","1/10","23/32"))).location==v::FacePointState::Outside&&
        take(bb.front()->geometry.query(polar("3/4","147/100","23/32"))).location==v::FacePointState::Interior&&
        take(aa.front()->geometry.query(polar("3/4","147/100","23/32"))).location==v::FacePointState::Outside,
        "polar queries resolve each bounded projected lobe using its real angular limits");
    trim_edge(diagonal_graph,xyz("3/4","1/8","23/32"),xyz("3/4","1/16","23/32"),{0,0,1},2);
    trim_edge(diagonal_graph,xyz("1/8","3/4","23/32"),xyz("1/16","3/4","23/32"),{0,0,1},2);
    const auto holed=published(outcome(input(coordinates,diagonal,reverse),4,{"0",".71875","1"},{".625","1"}));
    inventory(holed,{16,8,0,14,8,36,96});
    expect(hits(holed,g::FaceRole::MaterialInterface,xyz("7/16","7/16","23/32")).empty(),
        "the finite source contour cannot bridge a physical radial hole");

    const auto tangent_graph=published(outcome(input(coordinates,tangent,reverse),4,{"0",".6953125","1"},{"0",".625","1"}));
    inventory(tangent_graph,{27,11,13,25,11,30,150});
    const auto tangent_point=xyz("3/8","1/2","89/128");
    point_star(tangent_graph,tangent_point,8);
    const auto west=hits(tangent_graph,g::FaceRole::OrdinaryChannel,xyz("3/4","1/16","89/128"));
    const auto north=hits(tangent_graph,g::FaceRole::OrdinaryChannel,xyz("1/16","11/16","89/128"));
    expect(west.size()==1&&north.size()==1&&west.front()->id!=north.front()->id&&
        west.front()->sides[0].fragment!=north.front()->sides[0].fragment&&west.front()->sides[1].fragment==north.front()->sides[1].fragment&&
        take(west.front()->geometry.query(tangent_point)).location==v::FacePointState::Boundary&&
        take(north.front()->geometry.query(tangent_point)).location==v::FacePointState::Boundary,
        "the two independent annular cap openings share only their true tangent closure point");
}
void native_offset_chord(){
    const auto coordinates=v::Coordinates::XYZ;
    const std::array<std::pair<std::size_t,std::size_t>,6> expected{{{4,12},{6,16},{8,22},{12,30},{16,42},{32,80}}};
    for(const auto& [sectors,count]:expected){
        const auto graph=published(outcome(input(coordinates,expression(coordinates,false)),sectors,{"0",".5625","1"}));
        std::size_t cap_openings=0;
        for(const auto& face:graph.faces()){
            const auto* key=face.geometry.grid_face();
            if(!key||key->axis!=2||key->fixed_index!=-7)continue;
            ++cap_openings;
            expect(face.role==g::FaceRole::OrdinaryChannel&&face.sides[0].fragment&&face.sides[1].fragment&&
                face.sides[0].sigma==1&&face.sides[1].sigma==-1,
                "each positive native opening has both actual oriented occurrences");
        }
        expect(cap_openings==count,"actual annular cap contains the analytic number of openings");
        if(sectors!=16)continue;
        std::size_t vertices=0;
        const auto y=(std::sqrt(2.)-1.)/4.;
        for(const auto& feature:graph.features()){
            if(feature.dimension!=0)continue;
            const auto found=take(feature.geometry.locate_vertex("1e-15",budget()));
            if(found.exact[0]!="1/4"||found.exact[2]!="9/16"||!includes(found.enclosure[1],y))continue;
            ++vertices;
            const auto tightened=take(feature.geometry.locate_vertex("1e-32",budget()));
            expect(found.target_reached&&tightened.target_reached&&tightened.exact_bounds.has_value()&&
                tightened.exact[0]=="1/4"&&includes(tightened.enclosure[1],y),
                "the native pi/8 ray vertex refines on its original cap and original secant");
            auto low_budget=budget();
            low_budget.line.maximum_coefficient_bits=32;
            const auto limited=take(feature.geometry.locate_vertex("1e-150",low_budget));
            expect(!limited.target_reached&&limited.exact_bounds.has_value()&&limited.exact[0]=="1/4"&&
                includes(limited.enclosure[1],y)&&!limited.diagnostics.empty(),
                "exhausted native vertex precision retains its verified physical enclosure");
        }
        expect(vertices==1,"the two sides of the actual pi/8 ray share one finite vertex");
        const v::CylindricalGridView view{"external","real",{2,0},{"0",".5","1"},{"0",".5625","1"},
            v::FullTurnUniformSectors{sectors},{-6,7,-8}};
        auto constrained=options();
        constrained.budget.maximum_evaluations=graph.consumption().evaluations-1;
        const auto stopped=take(v::build_material_topology(take(v::check(input(coordinates,expression(coordinates,false)))),
            view,constrained));
        expect(!stopped.snapshot&&stopped.failures.front().kind==v::ImplicitTopologyFailureKind::BudgetExhausted&&
            stopped.failures.front().diagnostics.front().code=="ANALYSIS_EVALUATION_BUDGET",
            "the original evaluation stop leads its diagnostic chain");
        constrained=options();
        constrained.limits.maximum_relations=1;
        const auto quota=take(v::build_material_topology(take(v::check(input(coordinates,expression(coordinates,false)))),
            view,constrained));
        expect(!quota.snapshot&&quota.failures.front().kind==v::ImplicitTopologyFailureKind::BudgetExhausted&&
            quota.failures.front().diagnostics.front().code=="TOPOLOGY_RELATION_BUDGET"&&
            quota.failures.front().diagnostics.size()>1,"the local publication quota leads the preserved diagnostic chain");
    }
}

void native_multiple_offset_chords(){
    const auto graph=published(outcome(input(v::Coordinates::RPhiZ,"z-.5-r*sin(phi)/4",true),
        8,{"0",".15625",".375",".5625",".65625",".84375","1"},{"0",".25",".75","1"}));
    std::array<std::size_t,5> seen{};
    for(const auto& face:graph.faces()){
        if(face.role!=g::FaceRole::OrdinaryChannel||face.direction.axis!=2)continue;
        const auto& lower=*take(graph.fragment(*face.sides[0].fragment));
        const auto& upper=*take(graph.fragment(*face.sides[1].fragment));
        const auto& cap=*face.geometry.grid_face();
        ++seen.at(static_cast<std::size_t>(cap.fixed_index+7));
        expect(lower.material==upper.material&&face.sides[0].sigma==1&&face.sides[1].sigma==-1,
            "an actual multiband cap opens between physical slabs of the same material");
    }
    expect(seen==std::array<std::size_t,5>{24,30,30,30,24}&&graph.cells().size()==144&&graph.fragments().size()==186,
        "the certified multiband graph keeps full caps outside the actual tilted height range");
    for(const auto& contact:{xyz("0","1/4","9/16"),xyz("0","5/8","21/32")}){
        std::size_t vertices=0;
        for(const auto& feature:graph.features())if(feature.dimension==0&&take(feature.geometry.query(contact)).hit){
            ++vertices;
            const auto position=take(feature.geometry.locate_vertex("1e-18",budget()));
            expect(position.target_reached&&position.exact[0]==contact.values[0]&&position.exact[1]==contact.values[1]&&
                position.exact[2]==contact.values[2],"each original cap retains its own true native ray vertex");
        }
        expect(vertices==1,"a shared original multiband vertex has one feature identity");
    }
}

void native_parabolic_cap(){
    const auto graph=published(outcome(input(v::Coordinates::RPhiZ,"z-.25-.5*(r*sin(phi))*(r*sin(phi))",true),
        7,{"0",".53125","1"},{"0",".25",".875","1"}));
    const auto caps=std::count_if(graph.faces().begin(),graph.faces().end(),[](const auto& face){
        return face.role==g::FaceRole::OrdinaryChannel&&face.direction.axis==2;
    });
    expect(caps==31&&graph.fragments().size()==73,"an odd sector grid retains both original parabolic cutoff branches");
    for(const auto* y:{"4/5","-4/5"}){
        const auto p=xyz("1/16",y,"17/32");
        const auto matches=hits(graph,g::FaceRole::OrdinaryChannel,p);
        expect(matches.size()==1&&matches.front()->direction.axis==2&&
            take(matches.front()->geometry.query(p)).location==v::FacePointState::Interior,
            "each positive-area parabolic branch keeps its own actual opening");
    }
    const auto irrational=published(outcome(input(v::Coordinates::XYZ,"z-.25-.5*x*x"),
        16,{"0",".5","1"},{"0",".25",".875","1"}));
    const auto count=std::count_if(irrational.faces().begin(),irrational.faces().end(),[](const auto& face){
        return face.role==g::FaceRole::OrdinaryChannel&&face.direction.axis==2;
    });
    expect(count==60,"the two nonrational source traces cut their actual annular cap sectors");
    const auto x=std::sqrt(.5),y=x*(std::sqrt(2.)-1.);
    std::size_t vertices=0;
    for(const auto& feature:irrational.features())if(feature.dimension==0){
        const auto located=take(feature.geometry.locate_vertex("1e-27",budget()));
        if(located.exact[2]!="1/2"||!includes(located.enclosure[0],x)||!includes(located.enclosure[1],y))continue;
        ++vertices;
        expect(located.target_reached&&located.exact_bounds&&!located.exact[0]&&!located.exact[1],
            "the original nonrational cutoff is refined on its actual pi/8 ray");
    }
    expect(vertices==1,"one native nonrational root has a single shared finite vertex");
}

void parabolic_chords(v::Coordinates coordinates,bool reverse,bool along_y){
    const std::string w=coordinates==v::Coordinates::XYZ?(along_y?"y":"x"):
        (along_y?"(r*sin(phi))":"(r*cos(phi))");
    const auto surface=input(coordinates,"z-.25-.5*"+w+"*"+w,reverse);
    const auto at=[&](const char* u,const char* v,const char* z){return along_y?xyz(v,u,z):xyz(u,v,z);};
    const std::array<std::array<std::size_t,7>,3> expected{{
        {16,8,0,14,8,24,84},{32,16,16,26,16,32,180},{24,12,0,20,16,32,128}}};
    for(std::size_t shape=0;shape<expected.size();++shape){
        std::vector<std::string> r{"0","1"},z{"0",".375","1"};
        if(shape==1)r.insert(r.begin()+1,".625");
        if(shape==2)z.insert(z.end()-1,".53125");
        const auto graph=published(outcome(surface,4,z,r));
        std::array<std::size_t,7> count{graph.fragments().size(),0,0,0,0,0,graph.incidences().size()};
        for(const auto& f:graph.faces()){
            if(f.role==g::FaceRole::MaterialInterface)++count[1];
            else if(f.role==g::FaceRole::PhysicalExterior)++count[5];
            else{
                expect(f.geometry.grid_face()&&f.direction.axis==f.geometry.grid_face()->axis&&f.sides[0].fragment&&f.sides[1].fragment&&
                    take(graph.fragment(*f.sides[0].fragment))->material==take(graph.fragment(*f.sides[1].fragment))->material,
                    "each actual ordinary parabolic opening uses the host grid axis and both same-material sides");
                ++count[2+*f.direction.axis];
            }
        }
        expect(count==expected[shape],"centred parabolic section has the independently counted living volumes and finite faces");
        std::vector<v::FiniteFeatureRef> curves;
        for(std::size_t cap=1;cap+1<z.size();++cap)for(bool negative:{false,true}){
            const char* cut=cap==1?(negative?"-1/2":"1/2"):(negative?"-3/4":"3/4");
            const auto point=at(cut,"1/4",cap==1?"3/8":"17/32");
            const auto away=at("1/8","1/4",cap==1?"3/8":"17/32");
            trim_edge(graph,point,away,{0,0,1},2);
            const auto eb=hits(graph,g::FaceRole::MaterialInterface,point);
            const auto grad=(cap==1?.5:.75)*(negative?1:-1)*(reverse?-2:1);
            const std::array<double,3> ray{along_y?0:grad,along_y?grad:0,reverse?-2.:1.};
            const auto found=take(graph.reference_normals(eb.front()->id,point));
            expect(found.finite_normals.size()==1&&found.finite_normals.front().source&&
                found.finite_normals.front().source->source()==g::SourceId{"F"},
                "both finite projection branches retain the same original smooth parabolic source");
            normal(found.finite_normals.front().normal,ray);
            const auto evidence=take(eb.front()->geometry.query(point));
            const auto edge=std::find_if(evidence.boundary_occurrences.begin(),evidence.boundary_occurrences.end(),
                [](const auto& feature){return feature.dimension()==1;});
            expect(edge!=evidence.boundary_occurrences.end()&&edge->feature(),"the physical cap leaves an actual finite chord");
            for(const auto& previous:curves)expect(previous.key()!=edge->feature()->key()&&!take(previous.query(point)).hit,
                "other branches and cap levels keep their own bounded true chord identities");
            curves.push_back(*edge->feature());
        }
        if(shape==1){
            const auto real=at("1/2","3/8","3/8"),artificial=at("1/2","3/8","0");
            unsigned vertices=0;
            for(const auto& f:graph.features())if(f.dimension==0){
                expect(!take(f.geometry.query(artificial)).hit,"a foreign cap projection cannot create a vertex on the physical bottom");
                if(take(f.geometry.query(real)).hit){
                    ++vertices;
                    expect(f.fragments.size()==8,"four actual native cells contribute their two true materials at the circle/chord point");
                }
            }
            expect(vertices==1,"the actual circle and chord share their one true vertex");
            const auto radius=hits(graph,g::FaceRole::OrdinaryChannel,artificial);
            expect(radius.size()==1&&take(radius.front()->geometry.query(artificial)).lowest_atom_dimension==1,
                "the untouched physical bottom has a true circular interior edge at the same projected position");
        }
    }
}
void irrational_parabolic_graph(v::Coordinates coordinates,bool reverse,bool y){
    const std::string var=coordinates==v::Coordinates::XYZ?(y?"y":"x"):(y?"(r*sin(phi))":"(r*cos(phi))");
    const auto data=input(coordinates,"z-.25-.5*"+var+"*"+var,reverse);
    const auto at=[&](const char* q,const char* t,const char* z){return y?xyz(t,q,z):xyz(q,t,z);};
    const auto graph=published(outcome(data,4,{"0",".375",".5",".5625","1"},{"0",".75","1"}));
    unsigned count=0,nonrational=0,inner=0;
    const auto wide=budget();
    for(const auto& vertex:graph.features())if(vertex.dimension==0){
        const auto p=take(vertex.geometry.locate_vertex("1e-27",wide));
        expect(p.target_reached&&p.exact_bounds.has_value(),"bounded vertices remain available with their certified exact-coordinate intervals");
        const auto z=p.exact[2];
        const auto axis=y?1u:0u;
        const auto contains_absolute=[&](std::size_t i,double value){
            return includes(p.enclosure[i],value)||includes(p.enclosure[i],-value);
        };
        const bool on_half=contains_absolute(axis,std::sqrt(.5));
        if(on_half&&contains_absolute(1-axis,.25)){
            expect(z=="1/2"&&!p.exact[axis]&&(p.exact[1-axis]=="1/4"||p.exact[1-axis]=="-1/4")&&vertex.fragments.size()==8,
                "the internal circle retains its exact rational transverse component and eight actual incident volumes");
            ++inner;
        }
        const bool lower=on_half&&contains_absolute(1-axis,std::sqrt(.5));
        const bool upper=contains_absolute(axis,std::sqrt(.625))&&contains_absolute(1-axis,std::sqrt(.375));
        if(!lower&&!upper)continue;
        expect(z==(lower?"1/2":"9/16"),"an outer-circle chord endpoint cannot appear at a different physical height");
        expect(!p.exact[0]&&!p.exact[1]&&vertex.fragments.size()==4,
            "both independently irrational coordinates retain their true finite incidence at the original outer circle");
        ++count;
        nonrational+=upper;
        if(count==1){
            auto small=wide;
            small.line.maximum_refinement_steps=0;
            const auto stopped=take(vertex.geometry.locate_vertex("1e-150",small));
            expect(!stopped.target_reached&&!stopped.diagnostics.empty()&&stopped.exact_bounds.has_value(),
                "insufficient refinement gives an honest enclosing interval for the same true vertex");
        }
    }
    expect(count==8&&nonrational==4&&inner==4,
        "the two genuine levels have their own four outer endpoints and the lower level has four true internal circle endpoints");
    for(const bool inside:{true,false}){
        const auto p=at(inside?"7/10":"3/4","1/8","1/2");
        const auto faces=hits(graph,g::FaceRole::OrdinaryChannel,p);
        expect(faces.size()==1&&faces.front()->direction.axis==2&&
            take(faces.front()->geometry.query(p)).location==v::FacePointState::Interior,
            "a rational point on either strict side of the irrational chord has one actual finite opening");
        const auto* owner=take(graph.fragment(*faces.front()->sides[0].fragment));
        expect(owner->material.value==(inside!=reverse?"wall":"plasma"),
            "one exact original sign owns each ordinary opening across the irrational chord");
        expect(hits(graph,g::FaceRole::MaterialInterface,p).empty(),
            "approximation to the projected line cannot stand in for an exact embedded hit");
        const auto curved=at(inside?"7/10":"3/4","1/8",inside?"99/200":"17/32");
        const auto wall=hits(graph,g::FaceRole::MaterialInterface,curved);
        expect(wall.size()==1,"the actual curved surface is still queried by its original physical height");
        const auto direction=take(graph.reference_normals(wall.front()->id,curved));
        const auto slope=(inside?-.7:-.75)*(reverse?-2:1);
        expect(direction.finite_normals.size()==1&&direction.finite_normals.front().source,
            "curved original face keeps its true finite gradient binding");
        normal(direction.finite_normals.front().normal,{y?0:slope,y?slope:0,reverse?-2.:1.});
    }
}
void parabolic_scope_limits(){
    const auto original=input(v::Coordinates::XYZ,"z-.25-.5*x*x");
    const auto check=[&](std::vector<std::string> z,const char* code,const char* address){
        const auto graph=outcome(original,4,std::move(z),{"0","1"});
        expect(!graph.snapshot&&!graph.failures.empty(),"outside the certified centred domain there is no finite graph");
        const auto& failure=graph.failures.front();
        expect(failure.kind==v::ImplicitTopologyFailureKind::Unsupported&&failure.diagnostics.back().code==code&&
            failure.diagnostics.back().location==address,"unsupported parabolic scope identifies the true limiting axial host face");
    };
    check({".25",".375","1"},"CYLINDRICAL_HEIGHT_PARABOLIC_END","external/real/axial/-8/F");
    check({"0",".375",".75"},"CYLINDRICAL_HEIGHT_PARABOLIC_END","external/real/axial/-6/F");
    check({".25",".53125"},"CYLINDRICAL_HEIGHT_PARABOLIC_END","external/real/axial/-8/F");
    check({".375",".75"},"CYLINDRICAL_HEIGHT_PARABOLIC_END","external/real/axial/-7/F");
    check({"0",".75","1"},"CYLINDRICAL_HEIGHT_PARABOLIC_CAP","external/real/axial/-7/F");
}
void parabolic_physical_ends(){
    const auto law=input(v::Coordinates::XYZ,"z-.25-.5*x*x");
    const std::vector<std::string> z{".375",".53125"};
    const auto graph=published(outcome(law,4,z,{"0",".625","1"}));
    for(const bool top:{false,true}){
        const auto height=top?"17/32":"3/8";
        const auto point=xyz(top?"3/4":"1/2","1/4",height);
        const auto surface=hits(graph,g::FaceRole::MaterialInterface,point);
        const auto exterior=hits(graph,g::FaceRole::PhysicalExterior,point);
        expect(surface.size()==1&&exterior.size()==2&&hits(graph,g::FaceRole::OrdinaryChannel,point).empty(),
            "a real end chord is shared by one source surface and the two one-sided physical exterior faces");
        const auto reference=take(graph.reference_normals(surface.front()->id,point));
        expect(reference.finite_normals.size()==1&&reference.finite_normals.front().source,
            "the shared physical end chord has one true original normal");
        normal(reference.finite_normals.front().normal,{top?-.75:-.5,0,1});
        for(const auto* face:exterior){
            const auto* key=face->geometry.grid_face();
            expect(key&&key->axis==2&&key->fixed_index==(top?-7:-8)&&face->direction.axis==2&&
                !face->direction.source&&face->surface_tags.empty(),"actual end faces keep the signed host knot and grid reference");
            expect(bool(face->sides[0].fragment)==top&&bool(face->sides[1].fragment)!=top,
                "there is exactly one in-domain occurrence of an exterior face");
            const auto body=take(graph.fragment(*face->sides[top?0:1].fragment));
            const auto side=std::find_if(body->incidences.begin(),body->incidences.end(),[&](const auto& id){
                return take(graph.incidence(id))->face==face->id;
            });
            expect(side!=body->incidences.end(),"end face is incident to its actual in-domain material body");
            const auto outward=take(graph.outward_normals(*side,point));
            expect(outward.finite_normals.size()==1&&!outward.finite_normals.front().source,
                "the exterior direction comes from its physical host grid plane");
            normal(outward.finite_normals.front().normal,{0,0,top?1.:-1.});
        }
        const auto off=xyz(top?"3/4":"1/2","1/4",top?"35/64":"23/64");
        expect(hits(graph,g::FaceRole::MaterialInterface,off).empty()&&hits(graph,g::FaceRole::PhysicalExterior,off).empty(),
            "no curved or cap carrier extends outside the physical axial domain");
    }
    auto vertices_at=[&](const v::ExactPhysicalPoint& point){
        return std::count_if(graph.features().begin(),graph.features().end(),[&](const auto& feature){
            return feature.dimension==0&&take(feature.geometry.query(point,budget())).hit;
        });
    };
    expect(vertices_at(xyz("1/2","3/8","3/8"))==1&&vertices_at(xyz("1/2","3/8","17/32"))==0,
        "the real lower end vertex does not split the unrelated upper grid circle");
    for(const auto* face:hits(graph,g::FaceRole::PhysicalExterior,xyz("1/2","3/8","17/32")))
        expect(take(face->geometry.query(xyz("1/2","3/8","17/32"))).lowest_atom_dimension==1,
            "each real upper cap keeps the continuous physical round edge");

    auto zero=budget();
    zero.maximum_evaluations=0;
    struct Annulus {const char* inner;std::size_t walls;};
    for(const auto& test:std::array<Annulus,5>{{{"0",1},{".7490234375",1},{".75",2},{".7509765625",2},{".875",2}}}){
        const std::vector<std::string> r{test.inner,"1"};
        const auto fine=published(outcome(law,4,z,r));
        const v::CylindricalGridView target{"physical ends","parent",{2,1},r,z,v::FullTurnUniformSectors{1}};
        const auto parent=take(v::coarsen_material_topology(take(v::make_mg_base(fine,zero)),target,
            {{1,4,1},"original disconnected phases",zero,{}}));
        std::size_t plasma=0,wall=0;
        for(const auto& body:parent.fragments()){
            if(body.material.value=="plasma")++plasma;
            if(body.material.value=="wall")++wall;
        }
        expect(parent.cells().size()==1&&parent.consumption().evaluations==0&&plasma==2&&wall==test.walls,
            "zero-evaluation MG retains the two true plasma lobes and joins wall lobes only through a positive-area opening");
    }
}
void multiple_offset_chords(v::Coordinates coordinates,bool reverse){
    const auto law=coordinates==v::Coordinates::XYZ?"z-.5-.25*x":"z-.5-.25*r*cos(phi)";
    for(bool divided:{false,true}){
        const auto graph=published(outcome(input(coordinates,law,reverse),4,{"0",".375",".625","1"},
            divided?std::vector<std::string>{"0",".625","1"}:std::vector<std::string>{"0","1"}));
        std::array<std::size_t,7> counts{graph.fragments().size(),0,0,0,0,0,graph.incidences().size()};
        for(const auto& f:graph.faces()){
            if(f.role==g::FaceRole::MaterialInterface){++counts[1];continue;}
            if(f.role==g::FaceRole::PhysicalExterior){++counts[5];continue;}
            const auto* key=f.geometry.grid_face();
            expect(key&&f.direction.axis==key->axis&&!f.direction.source&&
                take(graph.fragment(*f.sides[0].fragment))->material==take(graph.fragment(*f.sides[1].fragment))->material,
                "an actual same-material opening preserves the physical grid direction and both owners");
            ++counts[2+key->axis];
        }
        expect(counts==(divided?std::array<std::size_t,7>{40,16,20,34,24,36,224}:
            std::array<std::size_t,7>{20,8,0,18,12,28,104}),"the complete graph matches the actual two-chord grid inventory");
        const auto left=xyz("-1/2","1/4","3/8"),right=xyz("1/2","1/4","5/8");
        trim_edge(graph,left,xyz("-9/16","1/4","3/8"),{0,0,1},2);
        trim_edge(graph,right,xyz("9/16","1/4","5/8"),{0,0,1},2);
        std::vector<v::FiniteFeatureRef> chords;
        for(const auto& p:{left,right}){
            const auto faces=hits(graph,g::FaceRole::OrdinaryChannel,p);
            const auto host=p.values[2]=="3/8"?-7:-6;
            expect(faces.size()==2&&faces[0]->geometry.grid_face()->fixed_index==host&&faces[1]->geometry.grid_face()->fixed_index==host,
                "each independent physical chord joins its two actual openings at its own axial knot");
            const auto patches=hits(graph,g::FaceRole::MaterialInterface,p);
            const auto direction=take(graph.reference_normals(patches.front()->id,p));
            expect(direction.finite_normals.size()==1&&direction.finite_normals[0].source&&
                direction.finite_normals[0].source->source()==g::SourceId{"F"},
                "both finite cuts retain the one checked original plane source");
            normal(direction.finite_normals[0].normal,{reverse?.5:-.25,0,reverse?-2.:1.});
            const auto q=take(patches.front()->geometry.query(p));
            const auto feature=std::find_if(q.boundary_occurrences.begin(),q.boundary_occurrences.end(),[](const auto& f){return f.dimension()==1;});
            expect(feature!=q.boundary_occurrences.end()&&feature->feature(),"a real chord is a complete bounded shared curve");
            chords.push_back(*feature->feature());
        }
        expect(chords[0].key()!=chords[1].key()&&!take(chords[0].query(right)).hit&&!take(chords[1].query(left)).hit,
            "the separately located physical chord handles cannot reach the other cut height");
        if(divided){
            for(const auto& p:{xyz("-1/2","3/8","3/8"),xyz("1/2","3/8","5/8")}){
                unsigned count=0;
                for(const auto& f:graph.features())if(f.dimension==0&&take(f.geometry.query(p,budget())).hit){
                    ++count;expect(f.fragments.size()==8,"the finite intersection of each real circle and chord has eight actual sectors");
                }
                expect(count==1,"a circle/chord contact is represented by its own unique point");
            }
        }else{
            for(const std::string sign:{"","-"}){
                const auto a=v::ExactPhysicalPoint{v::Coordinates::XYZ,{sign+"1/4","1/8","1/2"}};
                const auto b=v::ExactPhysicalPoint{v::Coordinates::XYZ,{sign+"3/4","1/8","1/2"}};
                const auto seam=v::ExactPhysicalPoint{v::Coordinates::XYZ,{sign+"1/2","1/8","1/2"}};
                unsigned matches=0;
                for(const auto& f:graph.fragments())if(take(f.volume.query(a)).state==v::FragmentPointState::Interior){
                    ++matches;
                    expect(take(f.volume.query(b)).state==v::FragmentPointState::Interior&&
                        take(f.volume.query(seam)).state==v::FragmentPointState::Interior,
                        "the middle volume is connected through the irrelevant projected cap subdivision");
                }
                expect(matches==1,"a strict middle-slab physical sample resolves one actual volume");
            }
            const auto irrelevant=xyz("1/2","0","1/2");
            const auto opening=hits(graph,g::FaceRole::OrdinaryChannel,irrelevant);
            expect(opening.size()==1&&opening.front()->direction.axis==1&&
                take(opening.front()->geometry.query(irrelevant)).location==v::FacePointState::Interior,
                "the true angular opening has no artificial boundary at an irrelevant cap's projected height");
            if(!reverse){
                auto zero=budget();zero.maximum_evaluations=0;
                const auto base=take(v::make_mg_base(graph,zero));
                expect(base.fragments().size()==20&&base.consumption().evaluations==0,
                    "MG0 retains the physical multi-chord graph with zero original evaluations");
            }
        }
    }
}
void unrelated_chord_projections(v::Coordinates coordinates,bool reverse){
    const auto law=coordinates==v::Coordinates::XYZ?"z-.5-(3*x+4*y)/16":"z-.5-r*(3*cos(phi)+4*sin(phi))/16";
    const auto graph=published(outcome(input(coordinates,law,reverse),4,{"0",".65625",".6953125","1"},{"0",".625","1"}));
    const auto found=[&](const auto& snapshot,const auto& p,int dimension){
        std::vector<const v::ImplicitFeatureRecord*> rows;
        for(const auto& feature:snapshot.features())if(feature.dimension==dimension&&take(feature.geometry.query(p,budget())).hit)
            rows.push_back(&feature);
        return rows;
    };
    const auto strict=[&](const auto& snapshot,const auto& p,bool on_edge){
        expect(found(snapshot,p,0).empty(),"an unrelated projected chord cannot introduce a physical vertex");
        const auto curves=found(snapshot,p,1);
        expect(curves.size()==static_cast<std::size_t>(on_edge),
            "the actual lower-height intersection has one ordinary curve or lies in the face interior");
        unsigned faces=0;
        for(const auto& face:snapshot.faces()){
            const auto q=take(face.geometry.query(p,budget()));
            expect(q.state==v::GeometryQueryState::Complete&&q.location.has_value(),"the physical probe can be placed on every bounded face");
            if(q.location==v::FacePointState::Outside)continue;
            ++faces;
            expect(face.role!=g::FaceRole::MaterialInterface&&q.lowest_atom_dimension==(on_edge?1:2)&&
                q.location==(on_edge?v::FacePointState::Boundary:v::FacePointState::Interior),
                "an unrelated raw subdivision leaves the real face membership and lowest physical dimension");
        }
        expect(faces>0,"the probe is on an actual radial, angular or axial face of the native graph");
        return curves;
    };
    for(const auto* z:{"0","21/32","1"}){
        strict(graph,xyz("3/8","1/2",z),true);
        strict(graph,xyz("0","25/32",z),true);
    }
    strict(graph,xyz("3/8","1/2","5/8"),false);
    strict(graph,xyz("0","25/32","5/8"),false);
    strict(graph,xyz("3/8","1/2","3/4"),false);
    strict(graph,xyz("0","25/32","3/4"),false);
    const auto* interval=strict(graph,xyz("3/8","1/2","21/32"),true).front();
    expect(take(interval->geometry.query(xyz("1/2","3/8","21/32"))).hit&&
        take(interval->geometry.query(xyz("7/40","3/5","21/32"))).hit&&
        !take(interval->geometry.query(xyz("5/8","0","21/32"))).hit&&
        !take(interval->geometry.query(xyz("3/8","1/2","89/128"))).hit,
        "one whole merged finite circle arc accepts witnesses on both sides and rejects its continuation and the other height");
    const auto* ray=strict(graph,xyz("0","25/32","21/32"),true).front();
    expect(take(ray->geometry.query(xyz("0","3/4","21/32"))).hit&&
        take(ray->geometry.query(xyz("0","7/8","21/32"))).hit&&
        !take(ray->geometry.query(xyz("0","1/2","21/32"))).hit,
        "one merged finite radial line covers both adjacent original intervals within its actual native ring");
    for(const auto& p:{xyz("3/8","1/2","89/128"),xyz("3/5","7/40","21/32"),xyz("0","25/32","89/128")}){
        const auto vertices=found(graph,p,0);
        expect(vertices.size()==1&&!hits(graph,g::FaceRole::MaterialInterface,p).empty(),
            "the correct-height tangency, secant and cardinal contacts each retain one physical vertex");
    }

    const auto plane=coordinates==v::Coordinates::XYZ?"z-.5-.25*x":"z-.5-.25*r*cos(phi)";
    const auto outer=published(outcome(input(coordinates,plane,reverse),4,{"0",".375",".65","1"},{"0","1"}));
    for(const auto* z:{"0","3/8","1"})strict(outer,xyz("3/5","4/5",z),true);
    strict(outer,xyz("3/5","4/5","3/4"),false);
    expect(found(outer,xyz("3/5","4/5","13/20"),0).size()==1,
        "the real secant endpoint on the physical outer wall remains a vertex at its own true height");
    for(const auto& radial:{std::vector<std::string>{"0","1"},std::vector<std::string>{"0",".625","1"}}){
        const auto single=published(outcome(input(coordinates,plane,reverse),4,{"0",".65","1"},radial));
        for(const auto* z:{"0","1"})strict(single,xyz("3/5","4/5",z),true);
        expect(found(single,xyz("3/5","4/5","13/20"),0).size()==1,
            "the one-cap routes retain the true endpoint and merge only the unrelated exterior rim");
    }
}
void angular_general(){
    struct Case {std::size_t sectors,rays_inside;bool annulus;const char* law;const char* x;const char* y;bool fitted;};
    const std::array<Case,3> cases{{{3,2,true,"z-.5-.125*(x+2*y)","2/5","-1/5",false},
        {5,1,false,"z-.5-.125*y","1/2","0",true},{7,2,true,"z-.5-.125*(3*x-y)","1/5","3/5",false}}};
    for(const auto& item:cases){
        auto graph=published(outcome(input(v::Coordinates::XYZ,item.law),item.sectors,{"0",".5","1"},
            {item.annulus?".375":"0",".625","1.25"}));
        std::array<std::size_t,3> counts{};
        for(const auto& face:graph.faces()){
            if(face.role==g::FaceRole::MaterialInterface)++counts[0];
            else if(face.role==g::FaceRole::OrdinaryChannel)++counts[1];
            else if(face.role==g::FaceRole::PhysicalExterior)++counts[2];
        }
        const auto n=item.sectors,bands=n+item.rays_inside,walls=2*n+bands;
        const auto expected=std::array<std::size_t,3>{2*bands,2*(3*n-2+item.rays_inside+bands)+walls,
            4*n+(item.annulus?2:1)*walls};
        expect(graph.cells().size()==4*n&&graph.fragments().size()==2*walls&&counts==expected,
            "generic original directions and positive-radius annuli keep the analytic actual bodies and finite faces");
        const auto point=xyz(item.x,item.y,"1/2");
        const auto eb=hits(graph,g::FaceRole::MaterialInterface,point);
        const auto ordinary=hits(graph,g::FaceRole::OrdinaryChannel,point);
        expect(eb.size()==2&&ordinary.size()==(item.fitted?4u:2u),"generic cap diameter retains its real finite side or seam occurrences");
    }
}
void controls(){
    auto caps=outcome(input(v::Coordinates::XYZ,"z-.25-.75*(x*x+y*y)"),4,{"0",".375","1"});
    expect(!caps.snapshot&&diagnosed(caps,"CYLINDRICAL_HEIGHT_CAPS"),"real contact at the physical exterior still needs a strict cap diagnostic");
    const auto more_caps=outcome(input(v::Coordinates::XYZ,"z-.5-.25*(x+y)"),4,{"0",".25",".5","1"});
    expect(!more_caps.snapshot&&diagnosed(more_caps,"CYLINDRICAL_HEIGHT_ANGULAR_GRID"),"several actual cap levels exceed the angular diameter certificate");
    const auto offset_cap=outcome(input(v::Coordinates::XYZ,"z-.5-.25*(x+y)"),2,{"0",".4","1"});
    expect(!offset_cap.snapshot&&diagnosed(offset_cap,"CYLINDRICAL_HEIGHT_CHORD_GRID"),
        "an offset cap with unsupported azimuth layout has a precise scope diagnostic");
    const auto outer_contact=outcome(input(v::Coordinates::RPhiZ,"z-.5-.3*r*cos(phi)-.4*r*sin(phi)"),8,{"0",".5","1"});
    expect(!outer_contact.snapshot&&diagnosed(outer_contact,"CYLINDRICAL_HEIGHT_ANGULAR_CAP"),"true angular contact with the physical exterior requires a separate proof");
    auto multiple=outcome(input(v::Coordinates::XYZ,"z*z-z+.15"));
    expect(!multiple.snapshot&&diagnosed(multiple,"CYLINDRICAL_HEIGHT_EXPRESSION"),"multiple height roots are outside the certified class");
    auto pole=outcome(input(v::Coordinates::RPhiZ,"z-.5+0*(1/(z-.25))"));
    expect(!pole.snapshot,"hidden undefined original term cannot enter the graph");
    auto shifted=outcome(input(v::Coordinates::RPhiZ,"z-.5+.2*r*cos(phi/2)"));
    expect(!shifted.snapshot,"nonperiodic original cannot be lifted through a seam");
    auto more=published(outcome(input(v::Coordinates::XYZ,"z-.5-.25*x"),3,{"0",".125",".875","1"}));
    const auto at=xyz("0","0","1/2");
    const auto faces=hits(more,g::FaceRole::MaterialInterface,at);
    expect(more.cells().size()==18&&more.fragments().size()==24&&faces.size()==3,
        "one true cut axial slab and pure neighboring slabs preserve the caller's actual radial, angular and axial cells");
    auto zero=budget();zero.maximum_evaluations=0;
    const auto base=take(v::make_mg_base(more,zero));
    expect(base.fragments().size()==more.fragments().size()&&base.consumption().evaluations==0,
        "opaque lifted supports remain owned by actual root volumes and faces through MG0 registration");
    std::size_t irrational_vertex=0;
    for(const auto& feature:more.features())if(feature.dimension==0){
        const auto p=take(feature.geometry.locate_vertex("1e-25",budget()));
        if(includes(p.enclosure[0],-.25)&&includes(p.enclosure[1],std::sqrt(3.0)/4)&&includes(p.enclosure[2],.4375)){
            ++irrational_vertex;
            expect(p.target_reached&&p.exact_bounds.has_value()&&!p.exact[1],
                "non-cardinal lifted circle vertex preserves its true bounded irrational physical coordinate");
        }
    }
    expect(irrational_vertex==1,"true non-cardinal lifted vertex is shared across all actual incidences");
    const auto full=published(outcome(input(v::Coordinates::RPhiZ,"z-.25-.25*r*r"),1));
    const auto seam=polar("1/4","0","17/64");
    const auto at_seam=hits(full,g::FaceRole::MaterialInterface,seam);
    expect(at_seam.size()==1&&take(at_seam.front()->geometry.query(seam)).location==v::FacePointState::Interior,
        "the true periodic parameter seam is interior to a full-turn curved patch");
    std::size_t self=0;
    for(const auto& face:full.faces())if(face.role==g::FaceRole::OrdinaryChannel&&face.sides[0].fragment==face.sides[1].fragment){
        ++self;
        expect(face.sides[0].fragment&&face.sides[0].sigma==1&&face.sides[1].sigma==-1,
            "an actual fully periodic lifted opening keeps both signed occurrences of the same volume");
    }
    expect(self==4,"full-turn curve cuts the two true periodic angular carriers into two pieces each");
}
void shared_readers(unsigned count,unsigned iterations){
    const auto graph=published(outcome(input(v::Coordinates::XYZ,"z-.5-.25*(x+y)"),4,
        {"0",".71875","1"},{"0",".625","1"}));
    const auto radial_point=xyz("1/2","3/8","1/2");
    const auto cap_point=xyz("21/32","1/32","23/32");
    const auto source_point=xyz("1/2","1/4","11/16");
    const auto contact=xyz("1/2","3/8","23/32");
    const auto one_face=[&](g::FaceRole role,const v::ExactPhysicalPoint& point){
        const auto found=hits(graph,role,point);
        expect(found.size()==1,"shared query uses one actual face");
        return found.front();
    };
    const auto* radial=one_face(g::FaceRole::OrdinaryChannel,radial_point);
    const auto* cap=one_face(g::FaceRole::OrdinaryChannel,cap_point);
    const auto* wall=one_face(g::FaceRole::MaterialInterface,source_point);
    const auto* body=take(graph.fragment(*radial->sides[0].fragment));
    const auto side=std::find_if(body->incidences.begin(),body->incidences.end(),[&](const auto& id){
        return take(graph.incidence(id))->face==radial->id;
    });
    expect(side!=body->incidences.end(),"shared query uses the actual radial neighbour incidence");
    const auto radial_finite=radial->geometry.finite_support();
    const auto cap_finite=cap->geometry.finite_support();
    const auto source=take(wall->geometry.finite_support().query(source_point)).pieces.front().sources.front();

    const v::ExactVector3 vertex_exact{{"1/2","3/8","23/32"}};
    const auto wide=budget();
    const auto vertex=std::find_if(graph.features().begin(),graph.features().end(),[&](const auto& feature){
        if(feature.dimension!=0||!take(feature.geometry.query(contact)).hit)return false;
        const auto located=take(feature.geometry.locate_vertex("1e-24",wide));
        return located.target_reached&&std::equal(vertex_exact.begin(),vertex_exact.end(),located.exact.begin());
    });
    expect(vertex!=graph.features().end(),"shared query fixture has the true radial chord vertex");

    const std::vector<std::string> r{"0","1"},z{"0","1"};
    const v::CylindricalGridView target{"shared readers","parent",{2,1},r,z,v::FullTurnUniformSectors{1}};
    auto inheritance=wide;
    inheritance.maximum_evaluations=0;
    const auto mg=take(v::coarsen_material_topology(take(v::make_mg_base(graph,inheritance)),target,
        {{2,4,2},"retained shared geometry",inheritance,{}}));
    const auto inherited=std::find_if(mg.faces().begin(),mg.faces().end(),[&](const auto& face){
        return face.original_face==wall->id;
    });
    expect(inherited!=mg.faces().end()&&mg.consumption().evaluations==0,"parent retains the same actual root face without reevaluation");
    const auto direction=inherited->finite_direction();

    const auto vertical=published(outcome(input(v::Coordinates::XYZ,"x-.25"),4,{"0","1"},{"0","1"}));
    const auto axis=xyz("0","0","1/2");
    const auto off_axis=xyz("1/8","1/8","1/2");
    const auto vertical_body=std::find_if(vertical.fragments().begin(),vertical.fragments().end(),[&](const auto& fragment){
        return fragment.material.value=="plasma"&&take(fragment.volume.query(off_axis)).state==v::FragmentPointState::Interior;
    });
    expect(vertical_body!=vertical.fragments().end(),"vertical cut has a real body adjacent to the physical axis");
    const auto vertical_surface=xyz("1/4","1/8","1/2");
    const auto vertical_faces=hits(vertical,g::FaceRole::MaterialInterface,vertical_surface);
    expect(vertical_faces.size()==1,"vertical cut has its actual finite surface");
    const auto vertical_source=take(vertical_faces.front()->geometry.finite_support().query(vertical_surface)).pieces.front().sources.front();

    const auto serial_cost=take(radial_finite.query(radial_point)).consumption.records;
    v::AnalysisBudget short_budget;
    short_budget.maximum_records=1;

    std::vector<std::future<void>> readers;
    std::promise<void> start;
    const auto released=start.get_future().share();
    for(unsigned i=0;i<count;++i)readers.push_back(std::async(std::launch::async,[&,released]{
        released.wait();
        for(unsigned pass=0;pass<iterations;++pass){
            const auto radial_hit=take(radial_finite.query(radial_point));
            if(radial_hit.location!=v::FacePointState::Interior||radial_hit.consumption.records!=serial_cost)
                throw std::runtime_error("shared radial geometry or independent accounting changed");
            if(take(cap_finite.query(cap_point)).location!=v::FacePointState::Interior)
                throw std::runtime_error("shared clipped cap lost its true finite interior");
            const auto* incidence=take(graph.incidence(*side));
            if(incidence->face!=radial->id||take(body->volume.query(radial_point)).state!=v::FragmentPointState::Boundary)
                throw std::runtime_error("shared topology lost the actual radial incidence or bounded body");
            const auto radial_normal=take(graph.outward_normals(*side,radial_point));
            if(radial_normal.state!=v::GeometryQueryState::Complete||radial_normal.finite_normals.size()!=1||
                !radial_normal.finite_normals.front().normal.binary64_enclosure||
                !includes((*radial_normal.finite_normals.front().normal.binary64_enclosure)[0],.8*radial->sides[0].sigma))
                throw std::runtime_error("shared radial normal does not enclose its physical value");
            const auto original=take(source.query(source_point));
            if(original.exact_value!="0"||original.exact_gradient!=v::ExactVector3{{"-1/4","-1/4","1"}})
                throw std::runtime_error("shared original function lost its exact value or gradient");
            const auto retained=take(direction.reference_normals(source_point));
            if(retained.state!=v::GeometryQueryState::Complete||retained.finite_normals.size()!=1||
                !retained.finite_normals.front().source)
                throw std::runtime_error("retained parent-facing source direction failed");
            const auto point=take(vertex->geometry.locate_vertex("1e-24",wide));
            if(!point.target_reached||!std::equal(vertex_exact.begin(),vertex_exact.end(),point.exact.begin()))
                throw std::runtime_error("same true vertex did not keep its exact coordinates");
            if(take(vertical_body->volume.query(axis)).state!=v::FragmentPointState::Boundary||
                take(vertical_body->volume.query(off_axis)).state!=v::FragmentPointState::Interior)
                throw std::runtime_error("shared vertical cut lost the correct axis or interior relation");
            const auto on_axis=take(vertical_source.query(axis));
            if(on_axis.exact_value!="-1/4"||on_axis.exact_gradient!=v::ExactVector3{{"1","0","0"}})
                throw std::runtime_error("shared vertical source lost its true value on the physical axis");
            if(take(cap_finite.query(cap_point,short_budget)).state==v::GeometryQueryState::Complete)
                throw std::runtime_error("one reader's short budget unexpectedly completed");
        }
    }));
    start.set_value();
    for(auto& reader:readers)reader.get();
    std::cout<<count<<" readers each completed "<<iterations<<" shared cylindrical query rounds\n";
}
}

int main(int argc,char** argv)try{
    if(argc>1){
        shared_readers(static_cast<unsigned>(std::stoul(argv[1])),
            argc>2?static_cast<unsigned>(std::stoul(argv[2])):512u);
        return 0;
    }
    for(const auto coordinate:{v::Coordinates::XYZ,v::Coordinates::RPhiZ}){
        for(bool curved:{false,true})for(bool reverse:{false,true})verify(coordinate,curved,reverse);
        for(const std::size_t sectors:{4u,8u})diagonal(coordinate,sectors);
        for(const bool reverse:{false,true})for(const bool fitted:{false,true})through_caps(coordinate,reverse,fitted);
        through_caps(coordinate,false,false,true);
        for(const bool descending:{false,true})for(const bool reverse:{false,true})squared_circle(coordinate,descending,reverse);
        squared_circle(coordinate,false,false,8);
        for(const bool reverse:{false,true})for(const bool fitted:{false,true})clipped_exterior(coordinate,reverse,fitted);
        for(const bool reverse:{false,true})for(const bool steep:{false,true})for(const auto sectors:{4u,8u})
            angular_caps(coordinate,reverse,sectors,steep);
        for(bool reverse:{false,true})for(bool mirror:{false,true})offset_chord(coordinate,reverse,mirror);
        for(bool reverse:{false,true})radial_chord_graph(coordinate,reverse);
        for(bool reverse:{false,true})multiple_offset_chords(coordinate,reverse);
        for(bool reverse:{false,true})for(bool along_y:{false,true}){
            parabolic_chords(coordinate,reverse,along_y);
            irrational_parabolic_graph(coordinate,reverse,along_y);
        }
        for(bool reverse:{false,true})unrelated_chord_projections(coordinate,reverse);
    }
    chord_disconnected_wall();
    native_offset_chord();
    native_multiple_offset_chords();
    native_parabolic_cap();
    parabolic_scope_limits();
    parabolic_physical_ends();
    angular_general();
    controls();
    std::cout<<checks<<" public cylindrical height checks\n";
    return 0;
}catch(const std::exception& error){
    std::cerr<<"height topology check "<<checks<<": "<<error.what()<<'\n';
    return 1;
}

// 2026-12-03 01:08 +08:00 | Kunpeng Zhong | create (Codex-assisted)

// 2026-12-03 01:09 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 12:19 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 12:31 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-03 12:46 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 12:50 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 13:05 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 14:12 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 21:38 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 21:39 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 21:40 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 21:54 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 22:01 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 22:02 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 22:05 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 22:15 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 22:20 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 23:07 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 23:17 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 23:19 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 23:31 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 23:32 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 18:06 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 18:12 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 18:18 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 18:22 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
