// SPDX-License-Identifier: GPL-3.0-only
#include "cylindrical_cut_detail.hpp"
#include "algebraic_joint.hpp"
#include "cylindrical_numeric_detail.hpp"
#include "piecewise_geometry_detail.hpp"
#include "planar_algebraic_detail.hpp"

namespace algoplasma::geometry::implicit::detail {
namespace {
constexpr const char* location="cylindrical cut support";
using Kind=CylindricalCutFaceKind;
using PointLocation=CylindricalPointLocation;
using Location=CylindricalLocation;
[[noreturn]] void raise(const Diagnostic& d){fail(d.code,d.message,d.location);}
template<class Answer>auto take(Answer out){
    if(!out)raise(out.diagnostics.front());
    return std::move(*out.value);
}
template<class Table> const auto& at(const Table& rows,std::size_t i){
    if(i>=rows.size())fail("CYLINDRICAL_ADDRESS","address is outside this cut topology",location);
    return rows[i];
}
template<class F>auto query(AnalysisWork& work,F f)->Result<decltype(f())>{
    try{
        AnalysisScope scope(work);
        if(work.failure)raise(*work.failure);
        (void)remaining_resource(work,AnalysisResource::Nodes);
        CylindricalMpfrEnvironment mpfr(location);
        charge_location();
        return success(f());
    }catch(const Failure& e){return failure<decltype(f())>(e);}
}
Sign rational_sign(const Rational& value){return value<0?Sign::Negative:value>0?Sign::Positive:Sign::Zero;}
std::optional<Rational> exact_value_at(const CylindricalCutTopology& topology,const CylindricalPointAddress& point){
    const auto& a=topology.plane.coefficients;
    const auto& original=point.original;
    if(point.axis())return cylindrical_rational_value(a[2]);
    const auto add=[](const Rational& a,const Rational& b){return affine_add(a,b,16384);};
    const auto mul=[](const Rational& a,const Rational& b){return affine_mul(a,b,16384);};
    if(original.coordinates==Coordinates::XYZ)
        return add(add(mul(a[0],original.values[0]),mul(a[1],original.values[1])),a[2]);
    if(point.seam())return add(mul(a[0],original.values[0]),a[2]);
    return {};
}
Sign sign_at(const CylindricalCutTopology& topology,const CylindricalPointAddress& point,AnalysisWork& work){
    if(const auto exact=exact_value_at(topology,point))return rational_sign(*exact);
    const auto& a=topology.plane.coefficients;
    const auto xyz=take(cylindrical_source_point_box_with_work(point,Coordinates::XYZ,work));
    const auto bounds=[](const Rational& q){const auto b=outward(q,q);return ibex::Interval(b.lower,b.upper);};
    const auto value=bounds(a[0])*ibex::Interval(xyz[0].lower,xyz[0].upper)+
        bounds(a[1])*ibex::Interval(xyz[1].lower,xyz[1].upper)+bounds(a[2]);
    charge_evaluation();
    if(value.ub()<0)return Sign::Negative;
    if(value.lb()>0)return Sign::Positive;
    if(value==ibex::Interval(0))return Sign::Zero;
    fail("CYLINDRICAL_CUT_POINT_UNRESOLVED","point enclosure cannot separate the actual original planar sides",location);
}
PointLocation by_sign(PointLocation base,std::size_t area,Sign actual){
    if(actual==Sign::Zero){base.location=Location::Boundary;return base;}
    return (actual==Sign::Positive)==(area==1)?base:PointLocation{};
}
PointLocation native_circle(const CylindricalCutTopology& topology,const CylindricalCutFace& face,
    const CylindricalPointAddress& point,PointLocation base,AnalysisWork& work){
    const auto& partition=topology.footprints[face.sector].partition;
    const std::array<std::string,2> exact{text(point.original.values[0]),
        point.original.coordinates==Coordinates::XYZ?text(point.original.values[1]):"0"};
    const auto located=algebraic_query(*AlgebraicAccess::owned(partition),exact,work);
    if(located.state==StratifiedPointState::Unresolved){
        if(!located.diagnostics.empty())raise(located.diagnostics.front());
        fail("CYLINDRICAL_CUT_POINT_UNRESOLVED","native circular point could not be resolved",location);
    }
    if(!located.stratum)return {};
    const auto i=*located.stratum;
    if(located.dimension==1){
        if(std::find(face.arcs.begin(),face.arcs.end(),i)==face.arcs.end())return {};
        return base;
    }
    if(located.dimension!=0)return {};
    auto incident=0;
    for(const auto arc:face.arcs){
        charge_node();const auto& ends=partition.supports()[arc].arc->endpoints;
        if(ends[0]==i||ends[1]==i)++incident;
    }
    if(!incident)return {};
    // A native projection event inside a single contiguous physical circle
    // run need not be the boundary of the finite face.
    if(incident==1)base.location=Location::Boundary;
    return base;
}
PointLocation circle_run(const CylindricalCutTopology& topology,const CylindricalCutFace& face,
    const CylindricalPointAddress& point,PointLocation base,AnalysisWork& work){
    const auto xyz=take(cylindrical_source_point_box_with_work(point,Coordinates::XYZ,work));
    const auto& atlas=topology.footprints[face.sector].partition;
    // Exact dyadic enclosures include subnormals. Their denominators need
    // up to 1075 bits even for a small atlas with short input coefficients.
    auto request=atlas.request();
    request.maximum_input_bits=std::max<std::size_t>(request.maximum_input_bits,2048);
    request.maximum_coefficient_bits=std::max<std::size_t>(request.maximum_coefficient_bits,2048);
    AlgebraicJointWorkspace kernel(work,request);
    const auto& supports=atlas.supports();
    const auto& seed=*supports[face.arcs.front()].arc;
    const auto* lo=&*supports[seed.endpoints[0]].point;
    const auto* hi=&*supports[seed.endpoints[1]].point;
    for(const auto id:face.arcs){
        charge_node();const auto& arc=*supports[id].arc;
        const auto& first=*supports[arc.endpoints[0]].point;const auto& last=*supports[arc.endpoints[1]].point;
        if(take(kernel.compare_coordinates(first,0,*lo,0))<0)lo=&first;
        if(take(kernel.compare_coordinates(last,0,*hi,0))>0)hi=&last;
    }
    const auto first=cylindrical_rational_root(binary(xyz[0].lower)),last=cylindrical_rational_root(binary(xyz[0].upper));
    // Each retained circle run is connected in a quarter-circle chart,
    // whose x-coordinate is injective even at its axis limits.
    if(take(kernel.compare_coordinate_to_root(*lo,0,last))>0||
        take(kernel.compare_coordinate_to_root(*hi,0,first))<0)return {};
    if(take(kernel.compare_coordinate_to_root(*lo,0,first))<0&&
        take(kernel.compare_coordinate_to_root(*hi,0,last))>0)return base;
    fail("CYLINDRICAL_CUT_POINT_UNRESOLVED","point enclosure cannot separate the actual native circle endpoint",location);
}
PointLocation face_location(const CylindricalCutTopology& topology,const CylindricalCutFace& face,
    const CylindricalPointAddress& point,AnalysisWork& work){
    if(face.kind==Kind::Embedded){
        const auto seed=topology.incidences[*face.incidences[0]].fragment;
        auto base=take(cylindrical_cell_location_with_work(topology.grid,topology.fragments[seed].cell,point,work));
        if(base.location==Location::Outside||sign_at(topology,point,work)!=Sign::Zero)return {};
        return base;
    }
    auto base=take(cylindrical_face_location_with_work(topology.grid,*face.grid_face,point,work));
    if(base.location==Location::Outside)return base;
    if(face.kind==Kind::Angular){
        const auto& cuts=*face.radius;const auto lo=cuts[0]*cuts[0],hi=cuts[1]*cuts[1];
        charge_comparison();
        if(point.radius_squared<lo||point.radius_squared>hi)return {};
        if(point.radius_squared==lo||point.radius_squared==hi)base.location=Location::Boundary;
        return base;
    }
    if(face.kind==Kind::Radial){
        if(point.original.coordinates==Coordinates::XYZ||point.seam())return native_circle(topology,face,point,base,work);
        if(face.multiple_circle_runs)return circle_run(topology,face,point,base,work);
    }
    return by_sign(base,face.area,sign_at(topology,point,work));
}
}
Result<CylindricalPointLocation> cylindrical_cut_fragment_location_with_work(const CylindricalCutTopology& topology,std::size_t fragment,
    const CylindricalPointAddress& point,AnalysisWork& work){
    return query(work,[&]{
        const auto& body=at(topology.fragments,fragment);
        const auto base=take(cylindrical_cell_location_with_work(topology.grid,body.cell,point,work));
        if(base.location==Location::Outside)return base;
        return by_sign(base,body.area,sign_at(topology,point,work));
    });
}
Result<CylindricalPointLocation> cylindrical_cut_face_location_with_work(const CylindricalCutTopology& topology,std::size_t face,
    const CylindricalPointAddress& point,AnalysisWork& work){
    return query(work,[&]{return face_location(topology,at(topology.faces,face),point,work);});
}
Result<Box> cylindrical_cut_face_normal_with_work(const CylindricalCutTopology& topology,std::size_t face,const CylindricalPointAddress& point,
    AnalysisWork& work){
    return query(work,[&]{
        const auto& selected=at(topology.faces,face);
        const auto found=face_location(topology,selected,point,work);
        if(found.location==Location::Outside)fail("CYLINDRICAL_NORMAL_SCOPE","normal requires an actual point on this finite cut face",location);
        if(selected.grid_face)return take(cylindrical_face_normal_with_work(topology.grid,*selected.grid_face,point,work));
        geometry_internal::Ledger ledger(work);auto& w=ledger.w;
        const auto& a=topology.plane.coefficients;
        const geometry_internal::P3 ray{w.derived(text(a[0])),w.derived(text(a[1])),0};
        const auto normal=geometry_internal::normalize(ray,{},w);
        if(!normal.target_reached||!normal.unit_components)
            fail("CYLINDRICAL_NORMAL_UNRESOLVED","no unit enclosure reached from the actual original physical gradient",location);
        Box bounds;
        for(std::size_t i=0;i<3;++i){
            charge_evaluation();const auto& interval=(*normal.unit_components)[i];
            bounds[i]=outward(Rational(interval.lower),Rational(interval.upper));
        }
        return bounds;
    });
}
Result<CylindricalCutSourceRange> cylindrical_cut_source_with_work(const CylindricalCutTopology& topology,
    const SourceId& source,const CylindricalPointAddress& point,AnalysisWork& work){
    return query(work,[&]{
        const auto& grid=topology.grid;const auto& r=grid.radial_edges.back();
        charge_comparison();charge_comparison();
        if(source!=topology.plane.source||point.radius_squared>r*r||
            point.height()<grid.axial_edges.front()||point.height()>grid.axial_edges.back())
            fail("CYLINDRICAL_SOURCE_SCOPE","original source has no finite cut support at this point",location);
        const auto box=take(cylindrical_source_point_box_with_work(point,topology.definition.input().coordinates,work));
        const auto rows=SupportAccess::definition(topology.definition).nodes.size();
        charge_record(rows);
        for(std::size_t i=0;i<rows;++i)charge_node();
        charge_evaluation();
        auto scratch=topology.prepared.make_workspace();auto original=take(scratch.evaluate(source,box));
        const auto& a=topology.plane.coefficients;
        const Box physical_gradient{outward(a[0],a[0]),outward(a[1],a[1]),Bounds{0,0}};
        if(original.domain==Domain::Valid){
            if(const auto exact=exact_value_at(topology,point)){
                // Shape admission establishes equality of the actual value,
                // including its magnitude, throughout the original scope.
                original.sign=rational_sign(*exact);original.value=outward(*exact,*exact);
            }
        }
        return CylindricalCutSourceRange{std::move(original),physical_gradient};
    });
}
}

// 2026-12-02 17:56 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 17:57 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 17:59 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 17:59 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 18:02 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 18:02 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 18:06 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 22:20 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
