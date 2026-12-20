// SPDX-License-Identifier: GPL-3.0-only
#include "cylindrical_material_detail.hpp"
#include "cylindrical_cut_detail.hpp"
#include "cylindrical_numeric_detail.hpp"
#include "cylindrical_skeleton_detail.hpp"
#include <algoplasma/geometry/cylindrical_grid.hpp>
#include <algorithm>
#include <chrono>
#include <cfenv>
#include <iostream>
#include <map>
#include <tuple>
#include <stdexcept>

namespace g=algoplasma::geometry;
namespace v=g::implicit;
namespace d=v::detail;
namespace {
std::size_t checks=0;
void check(bool result,const char* message){++checks;if(!result)throw std::runtime_error(message);}
template<class T>T take(g::Result<T> evaluated){
    if(!evaluated){
        const auto& reason=evaluated.diagnostics.front();
        throw std::runtime_error(reason.code+" "+reason.message+" at "+reason.location);
    }
    return std::move(*evaluated.value);
}
d::AnalysisWork ledger(){
    d::AnalysisWork work{v::AnalysisBudget{},{}};
    work.budget.maximum_records=1<<20;work.budget.maximum_nodes=1<<16;
    return work;
}
v::Input input(v::Coordinates coordinates,std::string expression,bool reversed=false){
    v::Input out;out.coordinates=coordinates;out.functions={{{"interface"},std::move(expression)}};
    out.materials={{"gas"},{"solid"}};
    out.rules={{{"inside"},{reversed?"solid":"gas"},"interface < 0"},
        {{"outside"},{reversed?"gas":"solid"},"interface > 0"}};
    return out;
}
d::CylindricalGridRequest grid(std::size_t sectors,bool annulus=false){
    d::CylindricalGridRequest request;
    request.id="pure cylinder";request.version="meters";
    request.radial_edges={annulus?".125":"0","1"};request.axial_edges={"0","1"};
    request.sectors=sectors;request.first_cell={-2,4,-9};return request;
}
d::CylindricalPoint point(const char* r,std::size_t j,std::size_t n,const char* z){
    return {d::Rational(r),d::CylindricalTurn(j,n),d::Rational(z)};
}
void pure(std::size_t sectors,bool annulus,v::Coordinates coordinates,bool reversed){
    const auto expression=coordinates==v::Coordinates::XYZ?"x-2":"r*cos(theta)-2";
    const auto saved=[&]{
        auto original=take(v::check(input(coordinates,expression,reversed)));
        auto work=ledger();
        return take(d::build_cylindrical_pure_with_work(original,grid(sectors,annulus),work));
    }();
    const auto& graph=*saved;auto work=ledger();
    check(graph.definition.input().functions.front().expression==expression&&
        graph.definition.input().coordinates==coordinates,"original checked definition outlives the build ledger");
    check(graph.fragments.size()==sectors&&graph.component_count==1&&graph.faces.size()==(annulus?5:4)*sectors&&
        graph.grid.incidence_count==(annulus?6:5)*sectors&&graph.grid.axis_segments.size()==(annulus?0u:1u),
        "pure materials publish exact graph counts");
    std::size_t ordinary=0,incidences=0;
    for(std::size_t f=0;f<graph.faces.size();++f){
        const auto& face=graph.faces[f];const auto& geom=graph.grid.faces[face.grid_face];
        ordinary+=face.ordinary();
        check(face.grid_face==f&&face.ordinary()==(geom.key.axis==1),"exact angular and external face roles");
        const auto area=take(d::cylindrical_face_measure_with_work(graph.grid,f,work));
        check(area.coefficient>0,"every published face has actual positive area");
        for(std::size_t k=0;k<face.incidences.size();++k){
            const auto& use=face.incidences[k];
            if(!use)continue;
            ++incidences;
            check(use->sigma==(k?-1:1)&&graph.grid.cells[use->cell].faces[2*geom.key.axis+!k]==f,
                "canonical face and fragment reciprocate the same signed slot");
            const auto& fragment=graph.fragments[use->cell];
            check(fragment.cell==use->cell&&fragment.component==0&&fragment.region.value=="inside"&&
                fragment.material.value==(reversed?"solid":"gas"),"occurrence owns the original region and its real material");
        }
        if(face.ordinary()&&geom.knot==0){
            check(face.incidences[0]->cell==sectors-1&&face.incidences[1]->cell==0,
                "periodic face keeps last and first sides even for a single fragment");
            const auto a=take(d::cylindrical_face_location_with_work(graph.grid,f,point("1/4",0,1,"1/2"),work));
            const auto b=take(d::cylindrical_face_location_with_work(graph.grid,f,point("1/4",1,1,"1/2"),work));
            check(a.location==d::CylindricalLocation::Interior&&b.location==a.location&&a.on_periodic_seam&&b.on_periodic_seam,
                "both chart representatives query the same finite seam interior");
        }
        if(geom.key.axis==0&&geom.knot==1){
            const auto witness=point("1",2*geom.tangential_cells[0]+1,2*sectors,"1/3");
            check(take(d::cylindrical_face_location_with_work(graph.grid,f,witness,work)).location==d::CylindricalLocation::Interior,
                "the curved outer cylinder locates a nonendpoint physical witness");
        }
        if(geom.key.axis==2){
            const auto witness=point("1/2",2*geom.tangential_cells[1]+1,2*sectors,geom.knot?"1":"0");
            check(take(d::cylindrical_face_location_with_work(graph.grid,f,witness,work)).location==d::CylindricalLocation::Interior,
                "finite end cap locates a nonendpoint physical witness");
        }
    }
    check(ordinary==sectors&&incidences==graph.grid.incidence_count,"ordinary face totals and actual incidences");
    const auto p=point("1/2",0,1,"1/2");
    const auto value=take(d::cylindrical_pure_source_with_work(graph,{"interface"},p,work));
    check(value.domain==v::Domain::Valid&&value.value&&value.value->lower<=-1.5&&value.value->upper>=-1.5&&
        value.value->upper-value.value->lower<1e-14&&value.derivative&&
        (*value.derivative)[0].lower<=1&&(*value.derivative)[0].upper>=1&&
        (*value.derivative)[0].upper-(*value.derivative)[0].lower<1e-14,
        "point source returns its original value and original-coordinate derivative");
    const auto equivalent=take(d::cylindrical_pure_source_with_work(graph,{"interface"},point("1/2",1,1,"1/2"),work));
    check(equivalent.value&&equivalent.value->lower==value.value->lower&&equivalent.value->upper==value.value->upper,
        "source values agree on both representatives of the periodic seam");
    if(!annulus){
        const auto p=point("0",3,7,"1/2");
        const auto value=take(d::cylindrical_pure_source_with_work(graph,{"interface"},p,work));
        check(value.value&&value.value->lower==-2&&value.value->upper==-2,"axis point retains the single original value");
        for(std::size_t c=0;c<graph.fragments.size();++c)
            check(take(d::cylindrical_cell_location_with_work(graph.grid,c,p,work)).location==
                (sectors==1?d::CylindricalLocation::Interior:d::CylindricalLocation::Boundary),
                "published fragment finite membership distinguishes the full disk from a sector axis boundary");
    }
    const auto outside=d::cylindrical_pure_source_with_work(graph,{"interface"},point("5/4",0,1,"1/2"),work);
    check(!outside&&outside.diagnostics.front().code=="CYLINDRICAL_SOURCE_SCOPE","source range stays in its certified support");
}

void masked_sources(){
    constexpr auto xyz=v::Coordinates::XYZ,polar=v::Coordinates::RThetaZ;
    for(auto coordinates:{xyz,polar})for(bool disjunction:{false,true}){
        const auto expression=coordinates==xyz?"x-2":"r*cos(theta)-2";
        auto source=input(coordinates,expression);
        source.functions.push_back({{"bad"},"1/(z-.5)"});
        if(disjunction)source.rules[0].expression="interface < 0 or bad > 0";
        else source.rules[1].expression="interface > 0 and bad > 0";
        const auto original=take(v::check(source));
        auto checker=take(v::prepare(original)).make_workspace();
        const auto baseline=take(checker.query(v::binary_point({.375,.25,.5})));
        check(baseline.material.state==v::MaterialState::Interior&&baseline.material.material==g::MaterialId{"gas"}&&
            baseline.functions[1].domain==v::Domain::Invalid,
            "original rule masks an independent domain failure at the actual pole");
        auto work=ledger();
        const auto topology=take(d::build_cylindrical_pure_with_work(original,grid(4),work));
        check(topology->fragments.size()==4&&topology->fragments[0].material==g::MaterialId{"gas"},
            "pure topology applies the same original decisive AND or OR");
        const auto bad=take(d::cylindrical_pure_source_with_work(*topology,{"bad"},point("1/2",1,8,"1/2"),work));
        check(bad.domain==v::Domain::Invalid&&!bad.value&&bad.diagnostics.front().code=="DIVISION_DOMAIN",
            "querying the masked source itself retains the actual original pole");
        const auto good_axis=take(d::cylindrical_pure_source_with_work(*topology,{"bad"},point("0",3,4,"1/4"),work));
        check(good_axis.domain==v::Domain::Valid&&good_axis.value&&good_axis.value->lower==-4&&good_axis.value->upper==-4,
            "a source masked over a slab still has its original value at an actual regular point");
        source.rules[0].expression="interface < 0 and bad > 0";
        source.rules[1].expression="interface > 0";
        const auto failed=d::build_cylindrical_pure_with_work(take(v::check(source)),grid(4),work);
        check(!failed&&failed.diagnostics.front().code=="DIVISION_DOMAIN"&&
            failed.diagnostics.front().location.find("functions/bad")!=std::string::npos,
            "a pole that affects material still rejects with the real source and geometry scope");
    }
    for(bool annulus:{false,true}){
        auto source=input(polar,"r*cos(theta)-2");
        source.functions.push_back({{"chart"},"theta-10"});
        source.rules[1].expression="interface > 0 and chart > 0";
        auto work=ledger();
        const auto topology=take(d::build_cylindrical_pure_with_work(take(v::check(source)),grid(4,annulus),work));
        const auto ordinary=take(d::cylindrical_pure_source_with_work(*topology,{"chart"},point("1/2",1,4,"1/2"),work));
        const auto seam=take(d::cylindrical_pure_source_with_work(*topology,{"chart"},point("1/2",0,1,"1/2"),work));
        check(ordinary.domain==v::Domain::Valid&&ordinary.value&&seam.domain==v::Domain::Unresolved&&
            seam.diagnostics.front().code=="CYLINDRICAL_SOURCE_PERIODIC",
            "masked chart source is queryable in chart interior and specifically unresolved at the seam");
        if(!annulus){
            const auto axis=take(d::cylindrical_pure_source_with_work(*topology,{"chart"},point("0",1,4,"1/2"),work));
            check(axis.domain==v::Domain::Unresolved&&axis.diagnostics.front().code=="CYLINDRICAL_SOURCE_AXIS",
                "masked chart source remains non-single-valued at the axis");
        }
    }
}

void physical_points(){
    constexpr auto xyz=v::Coordinates::XYZ,polar=v::Coordinates::RThetaZ;
    auto work=ledger();
    const auto original=take(v::check(input(polar,"r*cos(theta)-2")));
    const auto graph=take(d::build_cylindrical_pure_with_work(original,grid(4),work));
    const auto& g=graph->grid;
    const auto raw=[](v::Coordinates coordinates,const std::array<std::string,3>& exact){
        return d::CylindricalPhysicalPoint{coordinates,{d::original_rational(exact[0],4096),
            d::original_rational(exact[1],4096),d::original_rational(exact[2],4096)}};
    };
    const auto locate=[&](v::Coordinates c,const std::array<std::string,3>& p){
        return take(d::cylindrical_locate_point_with_work(g,raw(c,p),work));
    };
    const auto find_face=[&](int axis,std::size_t knot,std::array<std::size_t,2> t){
        for(std::size_t i=0;i<g.faces.size();++i){
            const auto& f=g.faces[i];
            if(f.key.axis==axis&&f.knot==knot&&f.tangential_cells==t)return i;
        }
        throw std::runtime_error("expected face is absent");
    };
    const auto contains=[](v::Bounds b,long double q){return b.lower<=q&&q<=b.upper;};
    const auto zero_ray=find_face(1,0,{0,0}),outward_wall=find_face(0,1,{0,0});
    const auto near_first=locate(polar,{".5","0.000000000000000000001",".5"});
    const auto near_last=locate(polar,{".5","6.283185307179586",".5"});
    check(near_first.angular==0&&!near_first.angular_knot&&near_last.angular==3&&!near_last.angular_knot,
        "ordinary radians on either side of the seam keep actual locations");
    for(const auto& p:{near_first,near_last})
        check(take(d::cylindrical_face_location_with_work(g,zero_ray,p,work)).location==d::CylindricalLocation::Outside,
            "near-seam radian points are not on the seam face");
    const auto cart_first=locate(xyz,{".5","1e-80",".5"});
    const auto cart_last=locate(xyz,{".5","-1e-80",".5"});
    check(cart_first.angular==0&&!cart_first.angular_knot&&cart_last.angular==3&&!cart_last.angular_knot,
        "arbitrarily small signed Cartesian y preserves the two actual sectors");
    const auto exact_seam=locate(xyz,{".5","0",".5"});
    check(exact_seam.seam()&&take(d::cylindrical_face_location_with_work(g,zero_ray,exact_seam,work)).location==
        d::CylindricalLocation::Interior,"positive x ray is the exact finite seam");
    const auto exact_y=locate(xyz,{"0",".5",".5"});
    check(exact_y.angular_knot&&exact_y.angular==1&&
        take(d::cylindrical_face_location_with_work(g,find_face(1,1,{0,0}),exact_y,work)).location==d::CylindricalLocation::Interior,
        "Cartesian positive y ray has a proved common boundary");

    const auto wall=locate(xyz,{".6",".8",".5"});
    const auto inside=locate(xyz,{".6",".799999999999999999999",".5"});
    const auto outside=locate(xyz,{".6",".800000000000000000001",".5"});
    check(take(d::cylindrical_cell_location_with_work(g,0,wall,work)).location==d::CylindricalLocation::Boundary&&
        take(d::cylindrical_cell_location_with_work(g,0,inside,work)).location==d::CylindricalLocation::Interior&&
        take(d::cylindrical_cell_location_with_work(g,0,outside,work)).location==d::CylindricalLocation::Outside,
        "Cartesian radial closure and strict sides use exact squared radius");
    const auto cart_normal=take(d::cylindrical_face_normal_with_work(g,outward_wall,wall,work));
    check(contains(cart_normal[0],.6L)&&contains(cart_normal[1],.8L)&&cart_normal[2].lower==0&&cart_normal[2].upper==0,
        "round wall normal follows the actual Cartesian point");
    const auto chart_wall=locate(polar,{"1",".2",".5"});
    const auto chart_normal=take(d::cylindrical_face_normal_with_work(g,outward_wall,chart_wall,work));
    check(contains(chart_normal[0],.980066577841241631L)&&contains(chart_normal[1],.198669330795061215L),
        "round wall normal follows the actual .2-radian point");
    check(!d::cylindrical_face_normal_with_work(g,outward_wall,inside,work),
        "a normal is scoped to its finite face");

    const auto axis_a=locate(polar,{"0",".2",".5"}),axis_b=locate(polar,{"0","1000",".5"});
    for(const auto& p:{axis_a,axis_b,locate(xyz,{"0","0",".5"})}){
        const auto value=take(d::cylindrical_pure_source_with_work(*graph,{"interface"},p,work));
        check(p.axis()&&!p.seam()&&value.value&&value.value->lower==-2&&value.value->upper==-2&&
            take(d::cylindrical_axis_location_with_work(g,0,p,work)).location==d::CylindricalLocation::Interior,
            "all axis representatives share one value and the same support");
    }
    const auto value=take(d::cylindrical_pure_source_with_work(*graph,{"interface"},wall,work));
    check(value.value&&contains(*value.value,-1.4L),"actual Cartesian point feeds the declared RThetaZ source");
    const auto cart_original=take(v::check(input(xyz,"x-2")));
    const auto cart_graph=take(d::build_cylindrical_pure_with_work(cart_original,grid(4),work));
    const auto cart_value=take(d::cylindrical_pure_source_with_work(*cart_graph,{"interface"},chart_wall,work));
    check(cart_value.value&&contains(*cart_value.value,-1.019933422158758369L),
        "actual radian input feeds the declared Cartesian source");

    const auto above=d::cylindrical_locate_point_with_work(g,raw(polar,{".5","6.283185307179587",".5"}),work);
    check(!above&&above.diagnostics.front().code=="CYLINDRICAL_POINT_ANGLE","out-of-range radians are rejected without snapping");
    const auto hard=raw(polar,{".5","6.2831853071795864769252867665590057683943387987502116419498891846156328125724",".5"});
    auto tight=ledger();tight.budget.line.maximum_refinement_steps=0;
    const auto separated=d::cylindrical_locate_point_with_work(g,hard,tight);
    check(!separated&&separated.diagnostics.front().code=="CYLINDRICAL_ANGLE_UNRESOLVED",
        "a near angle remains unresolved when the proof has no refinement budget");
    const auto fine=take(d::cylindrical_locate_point_with_work(g,hard,work));
    check(fine.angular==3&&!fine.angular_knot&&work.used.refinement_steps>0,"bounded refinement separates a rational from the exact turn");
    const auto eight=take(d::build_cylindrical_grid_with_work(grid(8),work));
    const auto diagonal=take(d::cylindrical_locate_point_with_work(eight,raw(xyz,{".5",".5",".5"}),work));
    check(diagonal.angular_knot&&diagonal.angular==1,"exact Cartesian diagonal lies on the eighth-turn ray");
    const auto three=take(d::build_cylindrical_grid_with_work(grid(3),work));
    const auto irregular=take(d::cylindrical_locate_point_with_work(three,raw(xyz,{"-.5",".9",".5"}),work));
    check(!irregular.angular_knot&&irregular.angular==0,"a nonaxis Cartesian point is isolated against a nonquadrant ray");
    check(!d::cylindrical_cell_location_with_work(three,0,exact_seam,work),
        "point address cannot be used on a different angular grid");
}

d::AnalysisWork cut_ledger(){
    auto work=ledger();
    work.budget.maximum_nodes=8'000'000;work.budget.maximum_records=32'000'000;
    work.budget.maximum_evaluations=2'000'000;work.budget.maximum_comparisons=4'000'000;
    work.budget.maximum_location_calls=1'100'000;work.budget.maximum_traces=1024;
    return work;
}
void cut_section(v::Coordinates coordinate,const std::string& expression,
    std::array<std::size_t,5> counts,const std::array<d::Rational,3>& coefficients){
    auto work=cut_ledger();
    const auto original=take(v::check(input(coordinate,expression)));
    const auto topology=take(d::build_cylindrical_cut_with_work(original,grid(4),work));
    const auto& t=*topology;using Kind=d::CylindricalCutFaceKind;
    check(t.plane.coefficients==coefficients&&t.definition.input().functions[0].expression==expression,
        "cut proof retains exact original sign, magnitude and declaration");
    check(t.fragments.size()==counts[0]&&t.faces.size()==counts[1]&&t.incidences.size()==counts[2]&&
        t.component_count==2,"true cut has the analytic full graph counts and material components");
    for(std::size_t c=0;c<t.fragments.size();++c){
        const auto& fragment=t.fragments[c];const auto& cell=t.grid.cells[fragment.cell];
        const auto& area=t.footprints[cell.offset[1]].areas[fragment.area];
        check(area&&area->material.value==(fragment.area?"solid":"gas"),"strict native area has its original rule material");
        for(const auto i:fragment.incidences)
            check(t.incidences[i].fragment==c&&t.faces[t.incidences[i].face].incidences[t.incidences[i].sigma==1?0:1]==i,
                "each cut association reciprocates its actual finite face and direction");
    }
    std::size_t embedded=0,openings=0;
    for(const auto& f:t.faces){
        if(f.kind==Kind::Embedded){
            ++embedded;
            check(!f.grid_face&&f.incidences[0]&&f.incidences[1]&&!f.arcs.empty()&&
                t.fragments[t.incidences[*f.incidences[0]].fragment].area==0&&
                t.fragments[t.incidences[*f.incidences[1]].fragment].area==1,
                "actual native line has negative and positive original owners");
        }else if(f.kind==Kind::Angular){
            ++openings;
            check(f.grid_face&&f.radius&&(*f.radius)[0]<(*f.radius)[1]&&!f.arcs.empty()&&!f.other_arcs.empty()&&
                f.incidences[0]&&f.incidences[1],
                "ordinary opening has matching positive-length native scopes on both sides");
            if(t.grid.faces[*f.grid_face].knot==0)
                check(t.grid.cells[t.fragments[t.incidences[*f.incidences[0]].fragment].cell].offset[1]==3&&
                    t.grid.cells[t.fragments[t.incidences[*f.incidences[1]].fragment].cell].offset[1]==0,
                    "cut periodic face preserves last/first order");
        }
    }
    check(embedded==counts[3]&&openings==counts[4],"formal EB and positive-area open faces match independently");
    const auto locate=[&](v::Coordinates q,const std::array<d::Rational,3>& at){
        return take(d::cylindrical_locate_point_with_work(t.grid,{q,at},work));
    };
    const auto witness=locate(v::Coordinates::XYZ,
        {coefficients[0]==0?d::Rational("1/3"):d::Rational("1/4"),
            coefficients[1]==4?d::Rational("1/8"):coefficients[0]==0?d::Rational("1/4"):d::Rational("1/3"),
            d::Rational("1/2")});
    const auto binding=take(d::cylindrical_cut_source_with_work(t,{"interface"},witness,work));
    check(binding.original.domain==v::Domain::Valid&&binding.original.value&&binding.original.value->lower==0&&
        binding.original.value->upper==0&&binding.physical_gradient[0].lower==coefficients[0].doubleValue()&&
        binding.physical_gradient[1].lower==coefficients[1].doubleValue()&&binding.physical_gradient[2].lower==0,
        "finite cut binding returns actual original zero and unscaled physical gradient");
    const auto chosen=std::find_if(t.faces.begin(),t.faces.end(),[](const auto& f){
        return f.kind==Kind::Embedded&&f.sector==0;
    });
    check(chosen!=t.faces.end(),"rotation or reversal retains the actual quadrant-zero EB");
    const auto direction=take(d::cylindrical_cut_face_normal_with_work(t,
        static_cast<std::size_t>(chosen-t.faces.begin()),witness,work));
    const long double nx=coefficients[0]==3?.6L:coefficients[0].doubleValue();
    const long double ny=coefficients[1]==4?.8L:coefficients[1].doubleValue();
    check(direction[0].lower<=nx&&direction[0].upper>=nx&&direction[1].lower<=ny&&direction[1].upper>=ny,
        "every real planar transform returns its original unit normal");
    if(coefficients!=std::array<d::Rational,3>{1,0,d::Rational("-1/4")})return;
    const auto eb_at=locate(v::Coordinates::XYZ,{d::Rational("1/4"),d::Rational("1/3"),d::Rational("1/2")});
    const auto physical=locate(v::Coordinates::RThetaZ,{d::Rational("1/2"),d::Rational("1/5"),d::Rational("1/2")});
    const auto wall=locate(v::Coordinates::XYZ,{d::Rational("3/5"),d::Rational("4/5"),d::Rational("1/2")});
    bool finite_eb=false,actual_volume=false,actual_circle=false;
    for(std::size_t i=0;i<t.faces.size();++i){
        const auto& f=t.faces[i];
        if(f.sector!=0)continue;
        if(f.kind==Kind::Embedded){
            const auto member=take(d::cylindrical_cut_face_location_with_work(t,i,eb_at,work));
            const auto normal=take(d::cylindrical_cut_face_normal_with_work(t,i,eb_at,work));
            finite_eb=member.location==d::CylindricalLocation::Interior&&normal[0].lower==1&&normal[0].upper==1&&
                normal[1].lower==0&&normal[1].upper==0;
            for(const auto id:f.incidences){
                const auto fragment=t.incidences[*id].fragment;
                const auto relation=take(d::cylindrical_cut_fragment_location_with_work(t,fragment,eb_at,work));
                check(relation.location==d::CylindricalLocation::Boundary,"true EB belongs to both fragment closures");
                const auto matching=take(d::cylindrical_cut_fragment_location_with_work(t,fragment,physical,work));
                if(t.fragments[fragment].area==1)actual_volume=matching.location==d::CylindricalLocation::Interior;
                else check(matching.location==d::CylindricalLocation::Outside,".2-radian query does not enter the wrong material");
            }
        }
        if(f.kind==Kind::Radial&&f.area==1){
            const auto membership=take(d::cylindrical_cut_face_location_with_work(t,i,wall,work));
            actual_circle=membership.location==d::CylindricalLocation::Interior;
        }
    }
    check(finite_eb&&actual_volume&&actual_circle,"real 3D EB, circle and material queries agree");
}
void cut_numeric_environment(){
    constexpr auto xyz=v::Coordinates::XYZ,polar=v::Coordinates::RThetaZ;
    auto work=cut_ledger();
    const auto definition=take(v::check(input(xyz,"x/3-.1")));
    const auto topology=take(d::build_cylindrical_cut_with_work(definition,grid(4),work));
    const auto locate=[&](v::Coordinates c,const std::array<d::Rational,3>& q){
        return take(d::cylindrical_locate_point_with_work(topology->grid,{c,q},work));
    };
    const auto fragment=locate(polar,{d::Rational("1/2"),d::Rational("1/5"),d::Rational("1/2")});
    const auto wall=locate(polar,{d::Rational(1),d::Rational("1/5"),d::Rational("1/2")});
    const auto surface=locate(xyz,{d::Rational("3/10"),d::Rational("2/5"),d::Rational("1/2")});
    using Kind=d::CylindricalCutFaceKind;
    const auto find=[&](Kind kind,std::size_t area){
        const auto f=std::find_if(topology->faces.begin(),topology->faces.end(),[&](const auto& x){
            return x.sector==0&&x.kind==kind&&x.area==area;
        });
        if(f==topology->faces.end())throw std::runtime_error("required cut face unavailable");
        return static_cast<std::size_t>(f-topology->faces.begin());
    };
    const auto radial=find(Kind::Radial,1),embedded=find(Kind::Embedded,0);
    const auto positive=topology->incidences[*topology->faces[embedded].incidences[1]].fragment;
    struct Restore {
        d::CylindricalMpfrState mpfr;
        std::fenv_t floating;
        Restore(){std::fegetenv(&floating);}
        ~Restore(){mpfr.restore();std::fesetenv(&floating);}
    };
    for(const auto mode:{FE_TONEAREST,FE_DOWNWARD,FE_UPWARD,FE_TOWARDZERO})for(const bool low_max:{false,true}){
        const Restore restore;
        const auto min=low_max?MPFR_EMIN_DEFAULT:10,max=low_max?-10:MPFR_EMAX_DEFAULT;
        const auto original_flags=d::MpfrNaN|d::MpfrUnderflow;
        const auto ready=mpfr_set_emin(min)==0&&mpfr_set_emax(max)==0&&std::fesetround(mode)==0&&
            std::feclearexcept(FE_ALL_EXCEPT)==0&&std::feraiseexcept(FE_DIVBYZERO)==0;
        d::cylindrical_set_mpfr_flags(original_flags);
        const auto retained=[&]{
            return ready&&mpfr_get_emin()==min&&mpfr_get_emax()==max&&d::cylindrical_mpfr_flags()==original_flags&&
                std::fegetround()==mode&&std::fetestexcept(FE_ALL_EXCEPT)==FE_DIVBYZERO;
        };
        auto quota=cut_ledger();
        const auto body=d::cylindrical_cut_fragment_location_with_work(*topology,positive,fragment,quota);
        check(body&&body.value->location==d::CylindricalLocation::Interior&&retained(),
            "cut material membership encloses 1/3 correctly and restores both numeric environments");
        const auto support=d::cylindrical_cut_face_location_with_work(*topology,radial,wall,quota);
        check(support&&support.value->location==d::CylindricalLocation::Interior&&retained(),
            "cut circular support restores both numeric environments");
        const auto direction=d::cylindrical_cut_face_normal_with_work(*topology,radial,wall,quota);
        check(direction&&(*direction.value)[0].lower<=.980066577841241631L&&
            (*direction.value)[0].upper>=.980066577841241631L&&retained(),
            "actual cylindrical wall normal uses the verified numeric scope");
        const auto plane=d::cylindrical_cut_face_normal_with_work(*topology,embedded,surface,quota);
        check(plane&&(*plane.value)[0].lower==1&&(*plane.value)[0].upper==1&&retained(),
            "the cut plane normal restores abnormal exponents and flags");
        const auto source=d::cylindrical_cut_source_with_work(*topology,{"interface"},surface,quota);
        check(source&&source.value->original.sign==v::Sign::Zero&&
            source.value->physical_gradient[0].lower<=.33333333333333333333L&&
            source.value->physical_gradient[0].upper>=.33333333333333333333L&&retained(),
            "exact original source query preserves magnitude and caller flags");
        const auto proof=d::cylindrical_section_plane_with_work(definition,{"interface"},quota);
        check(proof&&proof.value->coefficients[0]==d::Rational("1/3")&&retained(),
            "standalone exact section proof uses the same MPFR scope");
        const auto invalid=d::cylindrical_cut_face_location_with_work(*topology,topology->faces.size(),wall,quota);
        check(!invalid&&invalid.diagnostics.front().code=="CYLINDRICAL_ADDRESS"&&retained(),
            "failed cut query restores abnormal caller environments");
    }
}

void cuts(){
    constexpr auto xyz=v::Coordinates::XYZ,polar=v::Coordinates::RThetaZ;
    const std::array<std::size_t,5> base{6,25,32,2,5},diagonal{7,29,38,3,6};
    const d::Rational quarter("-1/4"),five_quarters("-5/4");
    cut_section(xyz,"x-.25",base,{1,0,quarter});
    cut_section(polar,"r*cos(theta)-.25",base,{1,0,quarter});
    cut_section(xyz,"y-.25",base,{0,1,quarter});
    cut_section(polar,"r*cos(theta-pi/2)-.25",base,{0,1,quarter});
    cut_section(xyz,"3*x+4*y-5/4",diagonal,{3,4,five_quarters});
    cut_section(polar,"r*(3*cos(theta)+4*sin(theta))-5/4",diagonal,{3,4,five_quarters});
    cut_section(xyz,".25-x",base,{-1,0,-quarter});
    auto work=cut_ledger();
    auto source=input(polar,"r*cos(theta)-.25+0*tan(theta)");
    const auto unsupported=d::build_cylindrical_cut_with_work(take(v::check(source)),grid(4),work);
    check(!unsupported&&unsupported.diagnostics.front().code=="CYLINDRICAL_SECTION_PLANE",
        "algebraic shape recognition cannot erase an original domain failure");
    const auto good=take(v::check(input(xyz,"x-.25")));
    const auto nonquarter=d::build_cylindrical_cut_with_work(good,grid(7),work);
    check(!nonquarter&&nonquarter.diagnostics.front().code=="CYLINDRICAL_SECTION_SCOPE",
        "the published native comparison scope is explicit for unsupported angular grids");

    const auto two_arcs=take(d::build_cylindrical_cut_with_work(take(v::check(input(xyz,"3*x+4*y-4.9"))),grid(4),work));
    check(two_arcs->fragments.size()==5&&two_arcs->faces.size()==21&&two_arcs->incidences.size()==26,
        "two disjoint exterior arcs of one material have separate actual face supports");
    auto radial_face=[&](const char* theta,std::size_t sign){
        const auto point=take(d::cylindrical_locate_point_with_work(two_arcs->grid,
            {polar,{d::Rational(1),d::Rational(theta),d::Rational("1/2")}},work));
        std::optional<std::size_t> found;
        for(std::size_t i=0;i<two_arcs->faces.size();++i){
            const auto& f=two_arcs->faces[i];
            if(f.kind!=d::CylindricalCutFaceKind::Radial||f.sector!=0)continue;
            const auto member=take(d::cylindrical_cut_face_location_with_work(*two_arcs,i,point,work));
            if(member.location!=d::CylindricalLocation::Interior)continue;
            check(!found&&f.area==sign,"a true chart point belongs to exactly its own circle run");
            found=i;
        }
        check(found.has_value(),"native arc trim locates the expected cylindrical wall point");
        return *found;
    };
    check(radial_face("1/5",0)!=radial_face("3/2",0),"properly separated walls with the same material have different owners");
    (void)radial_face("9/10",1);
    auto layers=grid(4);layers.axial_edges={"0",".3","1"};
    const auto split=take(d::build_cylindrical_cut_with_work(good,layers,work));
    check(split->fragments.size()==12&&split->faces.size()==44&&split->incidences.size()==64&&split->component_count==2,
        "several physical axial layers share the same certified cut components");
    std::size_t axial_openings=0;
    for(const auto& f:split->faces)
        if(f.kind==d::CylindricalCutFaceKind::Axial&&f.incidences[0]&&f.incidences[1])++axial_openings;
    check(axial_openings==6,"each native area produces its own positive-area interlayer opening");
    {
        auto measured=cut_ledger();const auto start=std::chrono::steady_clock::now();
        const auto measured_graph=take(d::build_cylindrical_cut_with_work(good,grid(4),measured));
        const auto milliseconds=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
        std::cout<<"cut fragments="<<measured_graph->fragments.size()<<" faces="<<measured_graph->faces.size()
            <<" incidences="<<measured_graph->incidences.size()<<" nodes="<<measured.used.nodes
            <<" records="<<measured.used.records<<" milliseconds="<<milliseconds<<'\n';
    }
    const auto short_result=[&]{
        auto measured=cut_ledger();
        (void)take(d::build_cylindrical_cut_with_work(good,grid(4),measured));
        auto bounded=cut_ledger();bounded.budget.maximum_records=measured.used.records-1;
        return d::build_cylindrical_cut_with_work(good,grid(4),bounded);
    }();
    check(!short_result&&short_result.diagnostics.front().code=="ANALYSIS_RECORD_BUDGET",
        "one short global ledger stops before publishing any partial cut graph");

    auto masked=input(polar,"r*cos(theta)-2");
    masked.functions.push_back({{"axis_pole"},"1/theta"});
    masked.rules[1].expression="interface > 0 and axis_pole > 0";
    const auto pure=take(d::build_cylindrical_pure_with_work(take(v::check(masked)),grid(4),work));
    const auto zero=take(d::cylindrical_pure_source_with_work(*pure,{"axis_pole"},point("0",0,1,"1/2"),work));
    const auto other=take(d::cylindrical_pure_source_with_work(*pure,{"axis_pole"},point("0",3,7,"1/2"),work));
    check(zero.domain==v::Domain::Invalid&&other.domain==zero.domain&&!zero.value&&!other.value&&
        zero.diagnostics.front().code=="DIVISION_DOMAIN"&&other.diagnostics.front().location==zero.diagnostics.front().location,
        "one physical axis point has one original-domain diagnostic for all exact turn representatives");
}

void skeleton_incidence(const d::CylindricalSkeleton& skeleton){
    using Relation=d::CylindricalFeatureRelation;
    for(std::size_t f=0;f<skeleton.faces.size();++f){
        const auto& face=skeleton.faces[f];
        check(!face.edges.empty()&&!face.points.empty(),"every finite face has the corresponding feature support");
        for(const auto id:face.edges){
            const auto& use=skeleton.edge_uses[id];const auto& curve=skeleton.curves[use.curve];
            check(use.face==f&&std::find(curve.uses.begin(),curve.uses.end(),id)!=curve.uses.end()&&
                ((use.relation==Relation::Boundary)==(use.direction==1||use.direction==-1)),
                "edge uses reciprocate actual owner, role and direction");
        }
        for(const auto id:face.points){
            const auto& use=skeleton.point_uses[id];const auto& point=skeleton.points[use.point];
            check(use.face==f&&std::find(point.uses.begin(),point.uses.end(),id)!=point.uses.end(),
                "point use and feature have reciprocal ownership");
            for(const auto& branch:use.branches){
                const auto& e=skeleton.edge_uses[branch.edge_use];const auto& curve=skeleton.curves[e.curve];
                check(e.face==f&&(branch.end?curve.endpoints[*branch.end]==use.point:
                    std::find(curve.contacts.begin(),curve.contacts.end(),use.point)!=curve.contacts.end()),
                    "point branch uses an actual edge end or genuine interior contact");
            }
        }
    }
}
void fragment_boundary_balances(const d::CylindricalSkeleton& skeleton){
    const auto accumulate=[&](std::map<std::size_t,int>& chain,std::size_t face,int sigma){
        for(const auto use:skeleton.faces[face].edges){
            const auto& record=skeleton.edge_uses[use];chain[record.curve]+=record.direction*sigma;
        }
    };
    const auto verify=[&](const auto& chain){
        check(std::all_of(chain.begin(),chain.end(),[](const auto& e){return e.second==0;}),
            "actual oriented fragment sides sum to a closed physical boundary");
    };
    if(const auto* pure=std::get_if<std::shared_ptr<const d::CylindricalPureTopology>>(&skeleton.geometry)){
        for(const auto& cell:(**pure).grid.cells){
            std::map<std::size_t,int> sum;
            for(std::size_t slot=0;slot<cell.faces.size();++slot)
                if(cell.faces[slot])accumulate(sum,*cell.faces[slot],slot%2?1:-1);
            verify(sum);
        }
    }else{
        const auto& graph=*std::get<std::shared_ptr<const d::CylindricalCutTopology>>(skeleton.geometry);
        for(const auto& fragment:graph.fragments){
            std::map<std::size_t,int> sum;
            for(const auto id:fragment.incidences){
                const auto& i=graph.incidences[id];accumulate(sum,i.face,i.sigma);
            }
            verify(sum);
        }
    }
}
void pure_skeleton(){
    using Kind=d::CylindricalProjectedCurveKind;
    using Feature=d::CylindricalFeatureKind;
    using Relation=d::CylindricalFeatureRelation;
    for(const bool annulus:{false,true})for(const std::size_t n:{1,4}){
        const auto skeleton=[&]{
            auto work=cut_ledger();
            auto graph=take(d::build_cylindrical_pure_with_work(
                take(v::check(input(v::Coordinates::XYZ,"x-2"))),grid(n,annulus),work));
            return take(d::build_cylindrical_skeleton_with_work(std::move(graph),work));
        }();
        const auto& owner=*std::get<std::shared_ptr<const d::CylindricalPureTopology>>(skeleton->geometry);
        const auto points=n==1?4:annulus?16:10;
        const auto curves=n==1?(annulus?8:6):(annulus?32:21);
        check(skeleton->points.size()==static_cast<std::size_t>(points)&&skeleton->curves.size()==static_cast<std::size_t>(curves),
            "pure grid publishes actual curve and point counts");
        skeleton_incidence(*skeleton);fragment_boundary_balances(*skeleton);
        if(n!=1)continue;
        auto work=cut_ledger();
        const auto locate=[&](const std::array<d::Rational,3>& p){
            return take(d::cylindrical_locate_point_with_work(owner.grid,{v::Coordinates::XYZ,p},work));
        };
        const auto cap_seam=locate({d::Rational("1/2"),0,0});
        const auto wall_seam=locate({1,0,d::Rational("1/2")});
        const auto circle_witness=locate({d::Rational("-3/5"),d::Rational("4/5"),0});
        bool cap_inside=false,wall_inside=false,intrinsic_circle=false;
        for(std::size_t f=0;f<owner.grid.faces.size();++f){
            const auto& physical=owner.grid.faces[f];
            for(const auto edge_id:skeleton->faces[f].edges){
                const auto& use=skeleton->edge_uses[edge_id];const auto& curve=skeleton->curves[use.curve];
                if(physical.key.axis==2&&physical.knot==0&&curve.kind==Feature::Horizontal){
                    const auto& projected=skeleton->projected_curves[curve.projected];
                    if(projected.kind==Kind::Ray){
                        cap_inside=use.relation==Relation::Interior&&take(d::cylindrical_skeleton_curve_location_with_work(
                            *skeleton,use.curve,cap_seam,work)).location==d::CylindricalLocation::Interior&&
                            take(d::cylindrical_face_location_with_work(owner.grid,f,cap_seam,work)).location==d::CylindricalLocation::Interior;
                    }else if(projected.radius_squared==d::Rational(1)){
                        intrinsic_circle=!curve.endpoints[0]&&!curve.endpoints[1]&&curve.contacts.size()==1&&
                            take(d::cylindrical_skeleton_curve_location_with_work(*skeleton,use.curve,circle_witness,work)).location==
                            d::CylindricalLocation::Interior;
                    }
                }
                if(physical.key.axis==0&&physical.knot==1&&curve.kind==Feature::Vertical)
                    wall_inside=use.relation==Relation::Interior&&take(d::cylindrical_skeleton_curve_location_with_work(
                        *skeleton,use.curve,wall_seam,work)).location==d::CylindricalLocation::Interior&&
                        take(d::cylindrical_face_location_with_work(owner.grid,f,wall_seam,work)).location==d::CylindricalLocation::Interior;
            }
        }
        check(cap_inside&&wall_inside&&intrinsic_circle,"one sector preserves closed circle and both physically interior seam traces");
    }
}
void feature_precision(){
    auto work=cut_ledger();auto mesh=grid(7);mesh.radial_edges.back()=".3";
    const auto definition=take(v::check(input(v::Coordinates::XYZ,"x-2")));
    auto geometry=take(d::build_cylindrical_pure_with_work(definition,mesh,work));
    const auto skeleton=take(d::build_cylindrical_skeleton_with_work(std::move(geometry),work));
    const d::Rational r("3/10");
    const auto vertex=[&](std::size_t j){
        for(std::size_t i=0;i<skeleton->points.size();++i){
            const auto& p=skeleton->points[i];const auto& xy=*skeleton->projected_points[p.projected].polar;
            if(p.level==0&&xy.radius==r&&xy.turn==d::CylindricalTurn(j,7))return i;
        }
        throw std::runtime_error("no original grid endpoint");
    };
    const auto axis=vertex(0),angled=vertex(1);
    const auto exact=take(d::cylindrical_skeleton_point_position_with_work(*skeleton,axis,"1e-30",work));
    check(exact.target_reached&&exact.lower==std::array<std::string,3>{"3/10","0","0"}&&
        exact.upper==exact.lower&&exact.diagnostics.empty(),"a finite Cartesian axis endpoint keeps the exact original radius");
    const auto precise=take(d::cylindrical_skeleton_point_position_with_work(*skeleton,angled,"1e-70",work));
    check(precise.target_reached&&precise.diagnostics.empty()&&
        d::Rational(precise.upper[0])-d::Rational(precise.lower[0])<=d::original_rational("1e-70",4096)&&
        d::Rational(precise.upper[1])-d::Rational(precise.lower[1])<=d::original_rational("1e-70",4096),
        "both coordinates of an ordinary seventh-turn endpoint attain the requested exact width");
    struct Reference {
        mpfr_t angle,component,padding,lower,upper;
        Reference(){mpfr_inits2(512,angle,component,padding,lower,upper,(mpfr_ptr)nullptr);}
        ~Reference(){mpfr_clears(angle,component,padding,lower,upper,(mpfr_ptr)nullptr);}
    } probe;
    mpfr_const_pi(probe.angle,MPFR_RNDN);mpfr_mul_ui(probe.angle,probe.angle,2,MPFR_RNDN);
    mpfr_div_ui(probe.angle,probe.angle,7,MPFR_RNDN);
    mpfr_set_ui_2exp(probe.padding,1,-480,MPFR_RNDN);
    for(std::size_t a=0;a<2;++a){
        if(a==0)mpfr_cos(probe.component,probe.angle,MPFR_RNDN);
        else mpfr_sin(probe.component,probe.angle,MPFR_RNDN);
        mpfr_mul_q(probe.component,probe.component,r.get_mp(),MPFR_RNDN);
        mpfr_sub(probe.lower,probe.component,probe.padding,MPFR_RNDD);
        mpfr_add(probe.upper,probe.component,probe.padding,MPFR_RNDU);
        check(mpfr_cmp_q(probe.lower,d::Rational(precise.lower[a]).get_mp())>=0&&
            mpfr_cmp_q(probe.upper,d::Rational(precise.upper[a]).get_mp())<=0,
            "independent padded high-precision trigonometry lies inside the recovered exact coordinates");
    }
    auto degree=cut_ledger();degree.budget.line.maximum_coefficient_bits=128;
    const auto narrow=take(d::cylindrical_skeleton_point_position_with_work(*skeleton,angled,"1e-1000",degree));
    check(!narrow.target_reached&&narrow.diagnostics[0].code=="CYLINDRICAL_FEATURE_PRECISION"&&
        d::Rational(narrow.lower[0])<=d::Rational(precise.lower[0])&&d::Rational(narrow.upper[0])>=d::Rational(precise.upper[0]),
        "small existing precision limit reports its reason and keeps a genuine usable enclosure");
    auto no_refine=cut_ledger();no_refine.budget.line.maximum_refinement_steps=0;
    const auto fixed=take(d::cylindrical_skeleton_point_position_with_work(*skeleton,angled,"1e-70",no_refine));
    check(!fixed.target_reached&&fixed.diagnostics.front().code=="CYLINDRICAL_FEATURE_REFINEMENT",
        "line-step limit is reported separately from a precision limit");
    auto depleted=cut_ledger();depleted.budget.maximum_evaluations=5;
    const auto partial=take(d::cylindrical_skeleton_point_position_with_work(*skeleton,angled,"1e-70",depleted));
    check(!partial.target_reached&&partial.diagnostics.front().code=="ANALYSIS_EVALUATION_BUDGET"&&
        depleted.used.evaluations==5&&partial.lower==fixed.lower&&partial.upper==fixed.upper,
        "true parent work exhaustion preserves the last actually computed rigorous bounds");

    struct Restore {
        d::CylindricalMpfrState saved;
        std::fenv_t fenv;
        Restore(){std::fegetenv(&fenv);}
        ~Restore(){saved.restore();std::fesetenv(&fenv);}
    } restore;
    const auto configured=mpfr_set_emax(-10)==0&&std::fesetround(FE_DOWNWARD)==0;
    d::cylindrical_set_mpfr_flags(d::MpfrRange|d::MpfrUnderflow);
    const auto isolated=take(d::cylindrical_skeleton_point_position_with_work(*skeleton,angled,"1e-70",work));
    check(configured&&isolated.target_reached&&isolated.lower==precise.lower&&isolated.upper==precise.upper&&
        mpfr_get_emax()==-10&&d::cylindrical_mpfr_flags()==(d::MpfrRange|d::MpfrUnderflow)&&std::fegetround()==FE_DOWNWARD,
        "high-precision feature recovery isolates nondefault MPFR and C floating-point state");
}

void cut_skeleton(){
    using Kind=d::CylindricalProjectedCurveKind;
    using Feature=d::CylindricalFeatureKind;
    for(const auto coordinate:{v::Coordinates::XYZ,v::Coordinates::RThetaZ}){
        const auto skeleton=[&]{
            auto work=cut_ledger();
            const auto original=take(v::check(input(coordinate,coordinate==v::Coordinates::XYZ?"x-.25":"r*cos(theta)-.25")));
            auto graph=take(d::build_cylindrical_cut_with_work(original,grid(4),work));
            return take(d::build_cylindrical_skeleton_with_work(std::move(graph),work));
        }();
        const auto& owner=*std::get<std::shared_ptr<const d::CylindricalCutTopology>>(skeleton->geometry);
        auto work=cut_ledger();
        check(skeleton->projected_points.size()==8&&skeleton->projected_curves.size()==13&&skeleton->points.size()==16&&
            skeleton->curves.size()==34&&skeleton->edge_uses.size()==92,
            "cut ladder retains exactly the physical circle/plane crossings, finite arcs and vertical segments");
        skeleton_incidence(*skeleton);fragment_boundary_balances(*skeleton);
        const auto query=[&](const std::array<d::Rational,3>& exact){
            return take(d::cylindrical_locate_point_with_work(owner.grid,{v::Coordinates::XYZ,exact},work));
        };
        const auto p=query({d::Rational("1/4"),d::Rational("1/3"),0});
        const auto near=query({d::Rational("1/4")+d::Rational("1/1000"),d::Rational("1/3"),0});
        const auto upright=query({d::Rational("1/4"),0,d::Rational("1/2")});
        std::size_t chord_members=0,generator_members=0,native_expected=0;
        for(std::size_t i=0;i<skeleton->curves.size();++i){
            const auto& row=skeleton->curves[i];
            if(row.kind==Feature::Horizontal&&row.level==0&&
                skeleton->projected_curves[row.projected].kind==Kind::Chord){
                if(take(d::cylindrical_skeleton_curve_location_with_work(*skeleton,i,p,work)).location==d::CylindricalLocation::Interior)
                    ++chord_members;
                check(take(d::cylindrical_skeleton_curve_location_with_work(*skeleton,i,near,work)).location==d::CylindricalLocation::Outside,
                    "real finite chord excludes the nearby point off the original EB");
            }
            if(row.kind==Feature::Vertical&&take(d::cylindrical_skeleton_curve_location_with_work(*skeleton,i,upright,work)).location==
                d::CylindricalLocation::Interior)++generator_members;
        }
        for(std::size_t i=0;i<skeleton->points.size();++i){
            const auto& row=skeleton->points[i];const auto& proj=skeleton->projected_points[row.projected];
            if(proj.polar||row.level!=0)continue;
            const auto position=take(d::cylindrical_skeleton_point_position_with_work(*skeleton,i,"1e-12",work));
            const d::Rational xlo(position.lower[0]),xhi(position.upper[0]),ylo(position.lower[1]),yhi(position.upper[1]);
            const auto yl=ylo<0?-yhi:ylo,yh=ylo<0?-ylo:yhi;
            check(position.target_reached&&xlo<=d::Rational("1/4")&&xhi>=d::Rational("1/4")&&
                yl*yl<=d::Rational("15/16")&&yh*yh>=d::Rational("15/16"),
                "actual native circle chord endpoint encloses its independent algebraic coordinate");
            ++native_expected;
        }
        check(chord_members==1&&generator_members==1&&native_expected==2,
            "point and curve supports remain queryable after temporary topology construction");
    }
}

void skeleton_controls(){
    using Kind=d::CylindricalProjectedCurveKind;
    using Feature=d::CylindricalFeatureKind;
    auto work=cut_ledger();
    const auto build_pure=[&](const char* radius){
        auto mesh=grid(1);mesh.radial_edges.back()=radius;
        auto graph=take(d::build_cylindrical_pure_with_work(take(v::check(input(v::Coordinates::XYZ,"x-3"))),mesh,work));
        return take(d::build_cylindrical_skeleton_with_work(std::move(graph),work));
    };
    const auto small=build_pure("1"),large=build_pure("2");
    const auto small_grid=std::get<std::shared_ptr<const d::CylindricalPureTopology>>(small->geometry);
    const auto p=take(d::cylindrical_locate_point_with_work(small_grid->grid,
        {v::Coordinates::XYZ,{d::Rational("3/5"),d::Rational("4/5"),0}},work));
    const auto bottom_circle=[](const d::CylindricalSkeleton& s){
        for(std::size_t i=0;i<s.curves.size();++i)
            if(s.curves[i].kind==Feature::Horizontal&&s.curves[i].level==0&&
                s.projected_curves[s.curves[i].projected].kind==Kind::Circle)return i;
        throw std::runtime_error("missing full-circle owner");
    };
    check(take(d::cylindrical_skeleton_curve_location_with_work(*small,bottom_circle(*small),p,work)).location==
        d::CylindricalLocation::Interior&&
        take(d::cylindrical_skeleton_curve_location_with_work(*large,bottom_circle(*large),p,work)).location==
        d::CylindricalLocation::Outside,"equal grid labels cannot cross two owned physical curve supports");
    for(const auto& [expression,expected_points,expected_arcs]:std::array<std::tuple<const char*,std::size_t,std::size_t>,3>{{
            {".25-x",8,13},{"y-.25",8,13},{"3*x+4*y-4.9",7,11}}}){
        auto graph=take(d::build_cylindrical_cut_with_work(take(v::check(input(v::Coordinates::XYZ,expression))),grid(4),work));
        const auto built=take(d::build_cylindrical_skeleton_with_work(std::move(graph),work));
        check(built->projected_points.size()==expected_points&&built->projected_curves.size()==expected_arcs,
            "rotated, reversed or disconnected circle supports keep their actual planar skeleton");
        skeleton_incidence(*built);fragment_boundary_balances(*built);
    }
    const auto tangent=take(d::build_cylindrical_cut_with_work(
        take(v::check(input(v::Coordinates::XYZ,"3*x+4*y-5"))),grid(4),work));
    const auto touching=take(d::build_cylindrical_skeleton_with_work(tangent,work));
    check(tangent->fragments.size()==4&&tangent->faces.size()==17&&tangent->incidences.size()==21&&
        tangent->component_count==1&&touching->projected_points.size()==6,
        "the real tangent has one material component and no fictitious EB face");
    const auto tangent_point=take(d::cylindrical_locate_point_with_work(tangent->grid,
        {v::Coordinates::XYZ,{d::Rational("3/5"),d::Rational("4/5"),d::Rational("1/2")}},work));
    std::size_t tangent_curves=0,bindings=0;
    for(std::size_t i=0;i<touching->curves.size();++i){
        const auto& curve=touching->curves[i];
        const auto* source=d::cylindrical_skeleton_curve_source(*touching,i);
        bindings+=source!=nullptr;
        if(curve.kind!=Feature::Vertical)continue;
        const auto member=take(d::cylindrical_skeleton_curve_location_with_work(*touching,i,tangent_point,work));
        if(member.location!=d::CylindricalLocation::Interior)continue;
        ++tangent_curves;
        check(source&&source->value=="interface"&&curve.uses.size()==2,
            "the common real vertical wall trace has exactly its original source binding");
        for(const auto use:curve.uses){
            const auto& face=tangent->faces[touching->edge_uses[use].face];
            check(face.kind==d::CylindricalCutFaceKind::Radial&&face.area==0,
                "both actual occurrences belong to the two negative cylindrical patches");
        }
        for(const auto end:curve.endpoints){
            const auto position=take(d::cylindrical_skeleton_point_position_with_work(*touching,*end,"1e-12",work));
            check(position.target_reached&&d::Rational(position.lower[0])<=d::Rational("3/5")&&
                d::Rational(position.upper[0])>=d::Rational("3/5")&&d::Rational(position.lower[1])<=d::Rational("4/5")&&
                d::Rational(position.upper[1])>=d::Rational("4/5"),"true tangent endpoints enclose both exact physical coordinates");
        }
    }
    check(tangent_curves==1&&bindings==1,"tangent keeps one original-bound upright curve and no other zero curve");
    const auto raw=take(d::cylindrical_cut_source_with_work(*tangent,{"interface"},tangent_point,work));
    check(raw.original.sign==v::Sign::Zero&&raw.physical_gradient[0].lower==3&&raw.physical_gradient[1].lower==4,
        "non-EB tangent query retains the actual original value and gradient");
    fragment_boundary_balances(*touching);

    auto exact_mesh=grid(4);exact_mesh.axial_edges={"0",".3","1"};
    const auto original=take(v::check(input(v::Coordinates::XYZ,"x-.25")));
    auto graph=take(d::build_cylindrical_cut_with_work(original,exact_mesh,work));
    auto measured=cut_ledger();
    const auto built=take(d::build_cylindrical_skeleton_with_work(graph,measured));
    check(built->projected_points.size()==8&&built->projected_curves.size()==13&&built->points.size()==24&&built->curves.size()==55,
        "two actual axial slabs reuse one real planar skeleton and their own upright occurrences");
    auto bounded=cut_ledger();bounded.budget.maximum_records=measured.used.records-1;
    const auto stopped=d::build_cylindrical_skeleton_with_work(graph,bounded);
    check(!stopped&&stopped.diagnostics.front().code=="ANALYSIS_RECORD_BUDGET",
        "actual skeleton record limit rejects a partial topology with its original reason");
}

void controls(){
    const auto failed=[](v::Input in,d::CylindricalGridRequest mesh,const std::string& code,const std::string& where){
        auto work=ledger();
        auto result=d::build_cylindrical_pure_with_work(take(v::check(std::move(in))),mesh,work);
        const bool matched=!result&&result.diagnostics.front().code==code&&result.diagnostics.front().location.find(where)!=std::string::npos;
        if(!matched&&!result)std::cerr<<result.diagnostics.front().code<<' '<<result.diagnostics.front().location<<'\n';
        check(matched,"only whole-cell original evidence can yield a complete pure topology");
    };
    const auto cart=v::Coordinates::XYZ,cyl=v::Coordinates::RThetaZ;
    failed(input(cart,"x-.25"),grid(4),"CYLINDRICAL_CUT_UNRESOLVED","cell/-2/4/-9");
    failed(input(cyl,"r*cos(theta)-.25"),grid(4),"CYLINDRICAL_CUT_UNRESOLVED","cell/-2/4/-9");
    failed(input(cart,".95-y"),grid(3),"CYLINDRICAL_CUT_UNRESOLVED","cell/-2/4/-9");
    failed(input(cyl,"theta-10"),grid(4),"CYLINDRICAL_SOURCE_AXIS","axis/-2/4/-9");
    failed(input(cyl,"theta-10"),grid(4,true),"CYLINDRICAL_SOURCE_PERIODIC","periodic seam/-2/4/-9");
    failed(input(cyl,"r/(theta-3)-2"),grid(4),"DIVISION_DOMAIN","axis/");
    failed(input(cyl,"0*tan(theta)-2"),grid(4),"TAN_DOMAIN","axis/");
    failed(input(cyl,"cos(theta/2)-2"),grid(4,true),"CYLINDRICAL_SOURCE_PERIODIC","periodic seam/");
    auto rules=input(cart,"x-2");
    rules.rules[1].expression="interface < 0";
    failed(std::move(rules),grid(4),"RULE_OVERLAP","cell/");
    rules=input(cart,"x-2");
    rules.rules.erase(rules.rules.begin());
    failed(std::move(rules),grid(4),"RULE_GAP","cell/");

    auto work=ledger();
    const auto base=take(v::check(input(cart,"x-2")));
    (void)take(d::build_cylindrical_pure_with_work(base,grid(4),work));
    const auto replay=[&](std::size_t nodes,std::size_t records,bool success,const std::string& reason){
        auto exact=ledger();exact.budget.maximum_nodes=nodes;exact.budget.maximum_records=records;
        const auto built=d::build_cylindrical_pure_with_work(base,grid(4),exact);
        if(success)check(built&&exact.used.nodes==nodes&&exact.used.records==records,"exact quotas reproduce the determined graph");
        else check(!built&&built.diagnostics.front().code==reason,"one short reports the actual charged resource");
    };
    replay(work.used.nodes,work.used.records,true,{});
    replay(work.used.nodes-1,work.used.records,false,"ANALYSIS_NODE_BUDGET");
    replay(work.used.nodes,work.used.records-1,false,"ANALYSIS_RECORD_BUDGET");

    auto named=input(cyl,"r*carrier+z-3");
    named.functions.insert(named.functions.begin(),{{"carrier"},"sin(2*theta+z)"});
    named.functions.push_back({{"unused"},"theta"});
    auto separate=ledger();
    const auto g=take(d::build_cylindrical_pure_with_work(take(v::check(std::move(named))),grid(7),separate));
    const auto axis=take(d::cylindrical_pure_source_with_work(*g,{"interface"},point("0",2,3,"1/2"),separate));
    check(axis.value&&axis.value->lower==-2.5&&axis.value->upper==-2.5,
        "named integer-winding trigonometry respects the full-turn and nonconstant axial coordinate");
    check(!d::cylindrical_pure_source_with_work(*g,{"unused"},point("0",1,1,"1/2"),separate),
        "unused declarations do not become unsupported material sources");
}
}
// The positive-x half plane does not depend on q. Its seam must stay
// permeable even when it lies on a periodic grid face.
static void angular_materials(){
    v::Input in;
    in.functions={{{"p"},"x"},{{"q"},"y"}};
    in.materials={{"A"},{"B"},{"C"}};
    in.rules={{{"first"},{"A"},"p<0&&q<0"},{{"second"},{"B"},"p<0&&q>0"},{{"third"},{"C"},"p>0"}};
    in.surfaces={{{"alpha"},{"p"},{},{}},{{"beta"},{"q"},{},{}}};
    auto def=take(v::check(in));
    v::MaterialTopologyOptions opts;
    opts.geometry_version="original";opts.version="graph";opts.budget=ledger().budget;
    const std::vector<std::string> r{"0","1"},z{"-1","1"};
    for(std::size_t n:{4,5,6}){
        v::CylindricalGridView view{"mesh","one",{},r,z,v::FullTurnUniformSectors{n},{-5,8,0}};
        const auto result=take(v::build_material_topology(def,view,opts));
        check(bool(result.snapshot),"two independent planes on the host turn");
        const auto& graph=*result.snapshot;
        std::size_t eb=0,open=0,axis=0;
        for(const auto& f:graph.faces()){
            eb+=f.role==g::FaceRole::MaterialInterface;
            open+=f.role==g::FaceRole::OrdinaryChannel;
        }
        const v::ExactPhysicalPoint center{v::Coordinates::XYZ,{"0","0","0"}};
        for(const auto& feature:graph.features())if(feature.dimension==1&&take(feature.geometry.query(center)).hit){
            check(feature.fragments.size()==graph.fragments().size(),"axis is one shared physical feature");
            const auto k=feature.fragments.size();
            check(feature.contact_pairs.size()==k*(k-3)/2,"only non-neighbors meet solely at the axis");
            ++axis;
        }
        check(graph.cells().size()==n&&graph.fragments().size()==(n==4?4u:8u)&&
              eb==3&&open==(n==4?1u:5u)&&axis==1,"only material changes split actual host sectors");
    }
    const v::CylindricalGridView view{"mesh","one",{},r,z,v::FullTurnUniformSectors{5},{-5,8,0}};
    in.coordinates=v::Coordinates::RPhiZ;
    in.functions[0].expression="r*cos(phi)+(sin(phi)-sin(phi))";
    in.functions[1].expression="r*sin(phi)";
    const auto exact=take(v::build_material_topology(take(v::check(in)),view,opts));
    check(exact.snapshot&&exact.snapshot->fragments().size()==8,"original identity resolves an ambiguous chart at the axis");
    in.functions[0].expression="r*cos(phi)+sin(phi)";
    check(!take(v::build_material_topology(take(v::check(in)),view,opts)).snapshot,
          "genuine angular dependence on the axis remains unresolved");
    in.coordinates=v::Coordinates::XYZ;
    in.functions={{{"p"},"x"},{{"q"},"y"}};
    const std::vector<std::string> annulus{"1","2"};
    const v::CylindricalGridView ring{"mesh","one",{},annulus,z,v::FullTurnUniformSectors{8},{-5,8,0}};
    for(bool overlap:{false,true}){
        in.rules.resize(2);
        if(overlap){
            in.rules[0].expression="p>0";
            in.rules[1].expression="p>0||q<0";
        }
        const auto rejected=take(v::build_material_topology(take(v::check(in)),ring,opts));
        const auto& why=rejected.failures.at(0).diagnostics.at(0);
        check(!rejected.snapshot&&why.code==(overlap?"RULE_OVERLAP":"RULE_GAP")&&
            why.location.find("cell/-5/8/0")!=std::string::npos,"proved host rule errors retain the actual cell");
    }
}
int main()try{
    if(!d::cylindrical_mpfr_thread_local())return 0;
    angular_materials();
    for(auto coordinates:{v::Coordinates::XYZ,v::Coordinates::RThetaZ}){
        pure(4,false,coordinates,false);
        pure(1,false,coordinates,true);
        pure(4,true,coordinates,true);
    }
    controls();masked_sources();physical_points();cuts();cut_numeric_environment();pure_skeleton();feature_precision();cut_skeleton();skeleton_controls();
    auto work=ledger();const auto definition=take(v::check(input(v::Coordinates::RThetaZ,"r*cos(theta)-2")));
    const auto begin=std::chrono::steady_clock::now();
    const auto graph=take(d::build_cylindrical_pure_with_work(definition,grid(4),work));
    const auto microseconds=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-begin).count();
    std::cout<<"checks="<<checks<<" fragments="<<graph->fragments.size()<<" faces="<<graph->faces.size()
        <<" occurrences="<<graph->grid.incidence_count<<" records="<<work.used.records<<" microseconds="<<microseconds<<'\n';
}catch(const std::exception& e){std::cerr<<"checks="<<checks<<' '<<e.what()<<'\n';return 1;}

// 2026-12-02 17:36 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 17:37 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 17:43 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 17:51 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 17:57 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 18:00 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 18:02 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 18:06 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 18:15 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 18:16 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 18:17 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 18:32 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 13:02 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 00:48 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 00:55 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 01:03 +0800 | Kunpeng Zhong | edit (Codex-assisted)
