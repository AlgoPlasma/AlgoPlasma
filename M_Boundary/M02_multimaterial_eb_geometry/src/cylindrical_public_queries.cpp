// SPDX-License-Identifier: GPL-3.0-only
#include "cylindrical_public_detail.hpp"
#include "cylindrical_skeleton_detail.hpp"
#include "cylindrical_aligned_detail.hpp"
#include "cylindrical_angular.hpp"
#include "cylindrical_channel_detail.hpp"
#include "cylindrical_height_detail.hpp"
#include "cylindrical_nodal.hpp"
#include "cylindrical_height_arithmetic.hpp"
#include "cylindrical_numeric_detail.hpp"
#include "finite_normal_interval_detail.hpp"
#include "scoped_mpfr_detail.hpp"
#include <algorithm>
#include <cmath>

namespace algoplasma::geometry::implicit::detail {
namespace {
using Location=CylindricalLocation;
using geometry_internal::Q;

template<class T>
T checked(Result<T> result) {
    if(!result){
        const auto& d=result.diagnostics.front();
        fail(d.code,d.message,d.location);
    }
    return std::move(*result.value);
}

const CylindricalCutTopology* cut(const CylindricalSkeleton& graph) noexcept {
    const auto* result=std::get_if<std::shared_ptr<const CylindricalCutTopology>>(&graph.geometry);
    return result?result->get():nullptr;
}
const CylindricalPureTopology& pure(const CylindricalSkeleton& graph) {
    return *std::get<std::shared_ptr<const CylindricalPureTopology>>(graph.geometry);
}
const CylindricalChannelSupport* channel(const CylindricalSkeleton& graph) noexcept {
    return cut(graph)?nullptr:pure(graph).channel.get();
}
const CylindricalChannelFace* channel_face(const CylindricalFaceRef& ref) noexcept {
    if(!ref.owner->ordinary_face_rows.empty())return nullptr;
    const auto* data=channel(*ref.owner);
    return data?&data->faces[ref.face]:nullptr;
}
const CylindricalHeightSupport* height(const CylindricalSkeleton& graph) noexcept {
    return cut(graph)?nullptr:pure(graph).height.get();
}
const CylindricalGrid& grid(const CylindricalSkeleton& graph) noexcept {
    return std::visit([](const auto& owner)->const CylindricalGrid&{return owner->grid;},graph.geometry);
}

Rational native(const Q& q) {
    Rational out;
    mpq_set(out.get_mp(),q.mpq());
    return out;
}
Q common(const Rational& r) {
    Q out;
    mpq_set(out.mpq(),r.get_mp());
    return out;
}
CylindricalPointAddress point_address(const CylindricalSkeleton& graph,const P3& p,Coordinates coordinates,AnalysisWork& work) {
    const CylindricalPhysicalPoint point{coordinates,{native(p[0]),native(p[1]),native(p[2])}};
    return checked(cylindrical_locate_point_with_work(grid(graph),point,work));
}
std::size_t native_ordinary_face(const CylindricalFaceRef& ref){
    const auto& selected=ref.owner->ordinary_face_rows;
    return selected.empty()?pure(*ref.owner).faces.at(ref.face).grid_face:selected.at(ref.face);
}

CylindricalPointLocation face_location(const CylindricalFaceRef& ref,const CylindricalPointAddress& p,AnalysisWork& work) {
    if(const auto* c=cut(*ref.owner))return checked(cylindrical_cut_face_location_with_work(*c,ref.face,p,work));
    if(height(*ref.owner))return checked(cylindrical_height_face_with_work(pure(*ref.owner),ref.face,p,work));
    return checked(cylindrical_face_location_with_work(grid(*ref.owner),native_ordinary_face(ref),p,work));
}
CylindricalPointLocation feature_location(const CylindricalFeatureRef& ref,const CylindricalPointAddress& p,AnalysisWork& work) {
    if(ref.dimension==1)return checked(cylindrical_skeleton_curve_location_with_work(*ref.owner,ref.feature,p,work));
    return checked(cylindrical_skeleton_point_location_with_work(*ref.owner,ref.feature,p,work));
}
bool unresolved_point(const Failure& e) {
    return e.diagnostic.code.find("_UNRESOLVED")!=std::string::npos;
}

Location channel_volume_location(const CylindricalGrid& grid,const CylindricalChannelSupport& data,
    std::size_t fragment,const CylindricalPointAddress& point,AnalysisWork& work) {
    bool closure=false;
    for(const auto cell:data.fragments[fragment].cells){
        charge_node();
        const auto location=checked(cylindrical_cell_location_with_work(grid,cell,point,work)).location;
        if(location==Location::Interior)return Location::Interior;
        closure|=location==Location::Boundary;
    }
    if(!closure)return Location::Outside;
    for(const auto index:data.fragments[fragment].faces){
        charge_node();
        const auto& face=data.faces[index];
        if(face.fragments[0]==face.fragments[1])continue; // Full-turn self-channel.
        for(const auto& piece:face.pieces){
            charge_node();
            if(checked(cylindrical_face_location_with_work(grid,piece.grid_face,point,work)).location!=Location::Outside)
                return Location::Boundary;
        }
    }
    return Location::Interior;
}

Result<FragmentPointQuery> volume_at(const CylindricalVolumeRef& ref,const P3& p,Coordinates coordinates,AnalysisWork& work) {
    FragmentPointQuery result;
    try {
        const auto point=point_address(*ref.owner,p,coordinates,work);
        auto location=Location::Outside;
        if(const auto* c=cut(*ref.owner))location=checked(cylindrical_cut_fragment_location_with_work(*c,ref.fragment,point,work)).location;
        else if(const auto* data=channel(*ref.owner))location=channel_volume_location(grid(*ref.owner),*data,ref.fragment,point,work);
        else if(height(*ref.owner))location=checked(cylindrical_height_volume_with_work(pure(*ref.owner),ref.fragment,point,work)).location;
        else {
            location=checked(cylindrical_cell_location_with_work(grid(*ref.owner),pure(*ref.owner).fragments.at(ref.fragment).cell,point,work)).location;
            const auto& aligned=pure(*ref.owner).aligned;
            if(aligned&&aligned->zero_on_axis&&location==Location::Interior&&point.axis())location=Location::Boundary;
        }
        switch(location){
        case Location::Outside:result.state=FragmentPointState::Outside;break;
        case Location::Boundary:result.state=FragmentPointState::Boundary;break;
        case Location::Interior:result.state=FragmentPointState::Interior;break;
        }
    }catch(const Failure& e){
        if(!unresolved_point(e)||work.failure)throw;
        result.diagnostics.push_back(e.diagnostic);
    }
    return success(std::move(result));
}

std::shared_ptr<const CylindricalFeatureRef> feature(const CylindricalFaceRef& ref,std::size_t index,int dimension) {
    auto key=cylindrical_feature_key(*ref.key_prefix,index,dimension);
    charge_record(key.size()+1);
    return std::make_shared<const CylindricalFeatureRef>(CylindricalFeatureRef{ref.owner,index,dimension,std::move(key)});
}
const CylindricalSkeletonFace& skeleton_face(const CylindricalFaceRef& ref) {
    return ref.owner->faces[ref.face];
}
CylindricalFeatureRelation relation(const CylindricalFaceRef& ref,std::size_t index) noexcept {
    const auto& face=skeleton_face(ref);
    if(index<face.edges.size())return ref.owner->edge_uses[face.edges[index]].relation;
    return ref.owner->point_uses[face.points[index-face.edges.size()]].relation;
}
// The two chart banks on a full turn share the same physical curve.
// Keep both uses, but enumerate a face's interior geometry only once.
// Lift::close_face already groups point uses by physical point.
bool first_interior_curve(const CylindricalFaceRef& ref,std::size_t ordinal)noexcept{
    const auto& graph=*ref.owner;
    const auto& edge=graph.edge_uses[ordinal];
    for(const auto prior:graph.curves[edge.curve].uses){
        if(prior==ordinal)break;
        const auto& use=graph.edge_uses[prior];
        if(use.face==ref.face&&use.relation==CylindricalFeatureRelation::Interior)return false;
    }
    return true;
}
template<class F>
void for_internal(const CylindricalFaceRef& ref,F visit) {
    const auto& face=skeleton_face(ref);
    for(auto i:face.edges){
        const auto& use=ref.owner->edge_uses[i];
        if(use.relation==CylindricalFeatureRelation::Interior&&first_interior_curve(ref,i))visit(use.curve,1);
    }
    for(auto i:face.points){
        const auto& use=ref.owner->point_uses[i];
        if(use.relation==CylindricalFeatureRelation::Interior)visit(use.point,0);
    }
}

void add_piece(FiniteFaceQuery& result,const FiniteFaceSupportRef& support,std::size_t index,bool boundary) {
    FinitePieceHit hit{support.piece(index),boundary?SupportRelation::ClosureOnly:SupportRelation::RelativeDomain,{}};
    charge_record(1+hit.piece.source_count());
    for(std::size_t i=0;i<hit.piece.source_count();++i)hit.sources.push_back(hit.piece.source(i));
    result.pieces.push_back(std::move(hit));
}
void add_features(FiniteFaceQuery& result,const FiniteFaceSupportRef& support,const CylindricalFaceRef& ref,
    const CylindricalPointAddress& point,AnalysisWork& work) {
    result.lowest_atom_dimension=2;
    const auto& face=skeleton_face(ref);
    for(std::size_t i=0;i<face.edges.size()+face.points.size();++i){
        charge_node();
        const auto f=cylindrical_use_feature(ref,i);
        try{
            if(feature_location(*f,point,work).location==Location::Outside)continue;
        }catch(const Failure& e){
            if(!unresolved_point(e)||work.failure)throw;
            result.diagnostics.push_back(e.diagnostic);
            continue;
        }
        result.lowest_atom_dimension=std::min(result.lowest_atom_dimension,f->dimension);
        charge_record();
        if(relation(ref,i)==CylindricalFeatureRelation::Boundary)
            result.boundary_occurrences.push_back(cylindrical_native_use(support,i));
        else{
            if(i>=face.edges.size()||first_interior_curve(ref,face.edges[i]))
                result.internal_features.push_back(FiniteAccess::feature(f));
            if(i<face.edges.size()&&ref.owner->edge_uses[face.edges[i]].crease)result.crease=true;
        }
    }
}
void add_channel_hits(FiniteFaceQuery& result,const FiniteFaceSupportRef& support,const CylindricalFaceRef& ref,
    const CylindricalChannelFace& face,const CylindricalPointAddress& point,AnalysisWork& work){
    const auto& g=grid(*ref.owner);
    for(std::size_t i=0;i<face.pieces.size();++i){
        charge_node();
        const auto loc=checked(cylindrical_face_location_with_work(g,face.pieces[i].grid_face,point,work)).location;
        if(loc!=Location::Outside)add_piece(result,support,i,loc==Location::Boundary);
    }
    if(result.pieces.empty()){
        result.location=FacePointState::Outside;
        return;
    }
    add_features(result,support,ref,point,work);
    result.boundary=!result.boundary_occurrences.empty();
    result.artificial_seam=!result.boundary&&!result.crease&&result.pieces.size()>1;
    result.location=result.boundary?FacePointState::Boundary:FacePointState::Interior;
}

P3 gradient(const CylindricalCutTopology& cut) {
    return {common(cut.plane.coefficients[0]),common(cut.plane.coefficients[1]),0};
}
FiniteNormalValue normal_enclosure(FiniteNormalValue value) {
    if(value.unit_components){
        Box bounds;
        charge_record(3);
        for(std::size_t a=0;a<bounds.size();++a){
            const auto& interval=(*value.unit_components)[a];
            bounds[a]=outward(Rational(interval.lower),Rational(interval.upper));
        }
        value.binary64_enclosure=bounds;
    }
    return value;
}
FiniteNormalValue unit(const P3& ray,const NormalQueryRequest& request,geometry_internal::Work& w) {
    ScopedMpfrEnvironment numeric("cylindrical normal");
    return normal_enclosure(finite_internal::normal_value(geometry_internal::normalize(ray,request,w),w));
}
FiniteNormalValue native_normal(const CylindricalGrid& g,std::size_t i,const CylindricalPointAddress& point,
    const NormalQueryRequest& request,geometry_internal::Work& w,int orientation=1) {
    const auto& f=g.faces[i];
    if(f.key.axis==2)return unit(P3{0,0,orientation},request,w);
    if(f.key.axis==0 && point.original.coordinates==Coordinates::XYZ)
        return unit(P3{orientation*common(point.original.values[0]),orientation*common(point.original.values[1]),0},request,w);
    if(f.key.axis==0 && point.seam())return unit(P3{orientation,0,0},request,w);
    auto bounds=checked(cylindrical_face_normal_with_work(g,i,point,w.work));
    if(orientation<0)for(auto& part:bounds)part={-part.upper,-part.lower};
    P3 exact;
    FiniteNormalValue result;
    std::array<RationalInterval,3> components;
    ScopedMpfrEnvironment numeric("cylindrical normal width");
    struct DirectedWidth {
        mpfr_t value;
        explicit DirectedWidth(std::size_t bits){mpfr_init2(value,static_cast<mpfr_prec_t>(bits));}
        ~DirectedWidth(){mpfr_clear(value);}
    } target(std::min<std::size_t>(request.maximum_precision_bits,128));
    w.record(request.maximum_component_width.size()+1);
    if(mpfr_set_str(target.value,request.maximum_component_width.c_str(),10,MPFR_RNDD)!=0)
        fail("CYLINDRICAL_NORMAL_WIDTH","cannot enclose the validated width","cylindrical normal");
    bool reached=true,all_exact=true;
    for(std::size_t a=0;a<components.size();++a){
        Q lo,hi;
        mpq_set_d(lo.mpq(),bounds[a].lower);
        mpq_set_d(hi.mpq(),bounds[a].upper);
        components[a]={w.text(lo),w.text(hi)};
        const auto width=w.add(hi,-lo);
        reached&=mpfr_cmp_q(target.value,width.mpq())>=0;
        all_exact&=lo==hi;
        exact[a]=lo;
    }
    if(all_exact)return unit(exact,request,w);
    result.binary64_enclosure=bounds;
    result.unit_components=std::move(components);
    result.target_reached=reached;
    result.state=reached?CertifiedNormalState::Certified:CertifiedNormalState::Unresolved;
    return result;
}
FiniteNormalValue background_normal(const CylindricalFaceRef& ref,const CylindricalPointAddress& point,
    const NormalQueryRequest& request,geometry_internal::Work& w,int orientation=1) {
    const auto* c=cut(*ref.owner);
    const auto* raised=height(*ref.owner);
    const auto i=c?*c->faces[ref.face].grid_face:raised?raised->faces[ref.face].carrier:native_ordinary_face(ref);
    return native_normal(grid(*ref.owner),i,point,request,w,orientation);
}

std::optional<std::array<Rational,3>> exact_gradient(const CylindricalHeightEvaluation& eval){
    std::array<Rational,3> out;
    for(std::size_t i=0;i<out.size();++i){
        if(eval.gradient[i][0]!=eval.gradient[i][1])return {};
        out[i]=eval.gradient[i][0];
    }
    return out;
}
Box physical_gradient(const CylindricalHeightEvaluation& eval){
    Box out;
    for(std::size_t i=0;i<out.size();++i)out[i]=outward(eval.gradient[i][0],eval.gradient[i][1]);
    return out;
}
FiniteNormalValue height_normal(const CylindricalHeightLaw& law,const CylindricalPointAddress& point,
    const NormalQueryRequest& request,geometry_internal::Work& w) {
    if(law.radial!=0&&point.axis())
        fail("CYLINDRICAL_CONE_TIP_UNRESOLVED","the cone tip has no single physical normal",law.source.value);
    ScopedMpfrEnvironment numeric("cylindrical height normal");
    const auto original=checked(cylindrical_height_at_with_work(law,point,w.work));
    if(const auto g=exact_gradient(original))return unit({common((*g)[0]),common((*g)[1]),common((*g)[2])},request,w);
    finite_internal::RationalGradientBounds bounds;
    for(std::size_t i=0;i<bounds.size();++i)
        bounds[i]={common(original.gradient[i][0]),common(original.gradient[i][1])};
    return normal_enclosure(finite_internal::interval_normal_with_work(bounds,request,w));
}

FiniteNormalValue original_normal(const CylindricalFaceRef& ref,const CylindricalPointAddress& point,
    const NormalQueryRequest& request,geometry_internal::Work& w){
    if(const auto* c=cut(*ref.owner))return unit(gradient(*c),request,w);
    if(const auto* data=height(*ref.owner)){
        if(data->meridian&&data->meridian->nodal){
            // Even at a kink there is one limiting normal per incident
            // segment. Its negative boundary runs CCW in (r,z).
            const auto& m=*data->meridian;
            const auto ends=*m.curves[*m.faces[ref.face].curve].endpoints;
            const auto& a=m.knots[ends[0]];
            const auto& b=m.knots[ends[1]];
            const height_arithmetic::Exact exact(w.work.budget.line.maximum_coefficient_bits);
            CylindricalHeightLaw plane{};
            plane.source=data->proof.law.source;
            plane.radial=exact.add(b.z.base,-a.z.base);
            plane.axial=exact.add(a.r.base,-b.r.base);
            plane.constant=exact.add(-exact.mul(plane.radial,a.r.base),-exact.mul(plane.axial,a.z.base));
            return height_normal(plane,point,request,w);
        }
        return height_normal(data->proof.law,point,request,w);
    }
    if(const auto& data=pure(*ref.owner).angular){
        const auto& a=data->planes.at(data->faces.at(ref.face).source.value()).coefficients;
        return unit({common(a[0]),common(a[1]),0},request,w);
    }
    const auto& law=pure(*ref.owner).aligned->law;
    return background_normal(ref,point,request,w,law.slope>0?1:-1);
}

Rational binary_value(double value){
    if(!std::isfinite(value))fail("CYLINDRICAL_METRIC_RANGE","nonfinite source bound","point");
    Rational result;
    mpq_set_d(result.get_mp(),value);
    return result;
}
Bounds scaled_original(Bounds interval,const Rational& factor){
    const Rational a=binary_value(interval.lower)*factor,b=binary_value(interval.upper)*factor;
    return outward(std::min(a,b),std::max(a,b));
}
void exact_original_gradient(FiniteSourceQuery& result,const std::array<Rational,3>& ray,geometry_internal::Work& w){
    result.exact_gradient=w.codec({common(ray[0]),common(ray[1]),common(ray[2])});
    result.gradient=Box{outward(ray[0],ray[0]),outward(ray[1],ray[1]),outward(ray[2],ray[2])};
}
void height_source(FiniteSourceQuery& result,const CylindricalPureTopology& topology,
    const CylindricalPointAddress& point,AnalysisWork& work){
    ScopedMpfrEnvironment numeric("cylindrical height source");
    const auto& grid=topology.grid;
    const auto& m=topology.height->meridian;
    // Never copy a published height law. Its CORE coefficients use
    // intrusive reference counts. Only P1 queries need a local plane.
    std::optional<NodalTrace> trace;
    if(m&&m->nodal)trace.emplace(nodal_trace(topology,point,work));
    const auto& law=trace?trace->plane:topology.height->proof.law;
    const auto& low=grid.radial_edges.front();
    const auto& high=grid.radial_edges.back();
    if(point.radius_squared<low*low||point.radius_squared>high*high||
        point.height()<grid.axial_edges.front()||point.height()>grid.axial_edges.back())
        fail("CYLINDRICAL_SOURCE_SCOPE","physical point lies outside the certified cylindrical grid",law.source.value);
    auto original=checked(cylindrical_height_at_with_work(law,point,work));
    geometry_internal::Ledger ledger(work);
    auto& w=ledger.w;
    result.state=original.sign==Sign::Unresolved?GeometryQueryState::Unresolved:GeometryQueryState::Complete;
    result.domain=Domain::Valid;
    result.smoothness=Smoothness::Smooth;
    result.diagnostics=std::move(original.diagnostics);
    result.value=outward(original.value[0],original.value[1]);
    if(original.value[0]==original.value[1])result.exact_value=w.text(common(original.value[0]));
    if((trace&&!trace->smooth)||(law.radial!=0&&point.axis())){
        result.smoothness=Smoothness::NonsmoothCandidate;
        return;
    }
    if(const auto g=exact_gradient(original))exact_original_gradient(result,*g,w);
    else result.gradient=physical_gradient(original);
}
void angular_source(FiniteSourceQuery& result,const CylindricalAngularSupport& support,
    std::size_t face,const CylindricalPointAddress& p,AnalysisWork& work){
    ScopedMpfrEnvironment numeric("angular original source query");
    const auto& host=support.host;
    const auto& law=support.planes.at(support.faces.at(face).source.value());
    const auto lo=cylindrical_rational_value(host.radial_edges.front());
    const auto hi=cylindrical_rational_value(host.radial_edges.back());
    if(p.radius_squared<lo*lo||p.radius_squared>hi*hi||
        p.height()<host.axial_edges.front()||p.height()>host.axial_edges.back())
        fail("CYLINDRICAL_SOURCE_SCOPE","physical point lies outside the certified cylindrical grid",law.source.value);
    // The proof is an identity for the original source, including the axis.
    geometry_internal::Ledger ledger(work);
    auto& w=ledger.w;
    const auto a=cylindrical_rational_value(law.coefficients[0]);
    const auto b=cylindrical_rational_value(law.coefficients[1]);
    exact_original_gradient(result,{a,b,0},w);
    result.domain=Domain::Valid;
    result.state=GeometryQueryState::Complete;
    result.smoothness=Smoothness::Smooth;
    const bool xyz=p.original.coordinates==Coordinates::XYZ;
    if(xyz||p.axis()||p.seam()){
        const auto& q=p.original.values;
        const auto exact=w.add(w.mul(common(a),common(q[0])),w.mul(common(b),xyz?common(q[1]):Q(0)));
        result.exact_value=w.text(exact);
        const auto value=native(exact);
        result.value=outward(value,value);
    }else{
        const auto box=checked(cylindrical_source_point_box_with_work(p,Coordinates::XYZ,work));
        // Sum exact endpoint products before the sole binary64 conversion.
        const auto bound=[&](bool upper){
            const auto term=[&](Bounds t,const Rational& scale){
                const double x=upper!=(scale<0)?t.upper:t.lower;
                return w.mul(common(scale),common(binary_value(x)));
            };
            return native(w.add(term(box[0],a),term(box[1],b)));
        };
        result.value=outward(bound(false),bound(true));
    }
    if(!std::isfinite(result.value->lower)||!std::isfinite(result.value->upper))
        fail("CYLINDRICAL_METRIC_RANGE","original source lacks a finite binary64 enclosure",law.source.value);
}
void aligned_source(FiniteSourceQuery& result,const CylindricalAlignedSupport& support,
    const CylindricalPointAddress& p,AnalysisWork& work){
    geometry_internal::Ledger ledger(work);
    auto& w=ledger.w;
    ScopedMpfrEnvironment numeric("cylindrical aligned source query");
    const auto& host=support.host;
    const auto& law=support.law;
    const auto& q=p.original.values;
    if(p.radius_squared<host.radial_edges.front()*host.radial_edges.front()||
        p.radius_squared>host.radial_edges.back()*host.radial_edges.back()||
        p.height()<host.axial_edges.front()||p.height()>host.axial_edges.back())
        fail("CYLINDRICAL_SOURCE_SCOPE","physical point lies outside the certified cylindrical grid",law.source.value);
    result.domain=Domain::Valid;
    result.state=GeometryQueryState::Complete;
    result.smoothness=Smoothness::Smooth;
    auto value=[&](const Rational& exact){
        result.exact_value=w.text(common(exact));
        result.value=outward(exact,exact);
    };
    if(law.variable==CylindricalAlignedVariable::Height){
        value(law.slope*p.height()+law.intercept);
        exact_original_gradient(result,{0,0,cylindrical_rational_value(law.slope)},w);
        return;
    }
    const bool xyz=p.original.coordinates==Coordinates::XYZ;
    const bool known_direction=xyz||p.axis()||p.seam();
    if(law.variable==CylindricalAlignedVariable::RadiusSquared){
        value(law.slope*p.radius_squared+law.intercept);
        const Rational scale=2*law.slope;
        if(known_direction){
            exact_original_gradient(result,{scale*q[0],xyz?scale*q[1]:Rational(0),0},w);
        }else{
            const auto box=checked(cylindrical_source_point_box_with_work(p,Coordinates::XYZ,work));
            result.gradient=Box{scaled_original(box[0],scale),scaled_original(box[1],scale),{0,0}};
        }
        return;
    }

    charge_node();
    const auto radius=xyz?cylindrical_exact_sqrt(p.radius_squared):std::optional<Rational>{q[0]};
    if(radius)value(law.slope*(*radius)+law.intercept);
    else{
        const auto bounds=checked(cylindrical_source_point_box_with_work(p,Coordinates::RPhiZ,work))[0];
        const Rational a=law.slope*binary_value(bounds.lower)+law.intercept;
        const Rational b=law.slope*binary_value(bounds.upper)+law.intercept;
        result.value=outward(std::min(a,b),std::max(a,b));
    }
    if(p.axis()){
        result.smoothness=Smoothness::NonsmoothCandidate;
        return;
    }
    if(known_direction&&radius){
        exact_original_gradient(result,{law.slope*q[0]/(*radius),xyz?law.slope*q[1]/(*radius):Rational(0),0},w);
        return;
    }
    const auto polar=checked(cylindrical_source_point_box_with_work(p,Coordinates::RPhiZ,work));
    const auto physical=checked(cylindrical_source_point_box_with_work(p,Coordinates::XYZ,work));
    const Rational lower=radius?*radius:binary_value(polar[0].lower);
    const Rational upper=radius?*radius:binary_value(polar[0].upper);
    Box derivatives;
    const auto magnitude=abs(law.slope);
    for(unsigned i=0;i<2;++i){
        charge_node();
        Rational lo=-magnitude,hi=magnitude;
        if(lower>0){
            const auto a=binary_value(physical[i].lower),b=binary_value(physical[i].upper);
            const std::array<Rational,4> bounds{law.slope*a/lower,law.slope*a/upper,law.slope*b/lower,law.slope*b/upper};
            auto [min,max]=std::minmax_element(bounds.begin(),bounds.end());
            lo=std::max(lo,*min);hi=std::min(hi,*max);
        }
        derivatives[i]=outward(lo,hi);
    }
    derivatives[2]={0,0};
    result.gradient=derivatives;
}

std::optional<Rational> exact_radius(const CylindricalPointAddress& p){
    charge_node();
    if(p.original.coordinates==Coordinates::XYZ)return cylindrical_exact_sqrt(p.radius_squared);
    return p.original.values[0];
}
std::size_t channel_axis(const CylindricalGrid& grid,const CylindricalChannelPiece& piece){
    return grid.faces[piece.grid_face].key.axis==0?0:1;
}
bool channel_rz_open(const CylindricalGrid& grid,const CylindricalChannelPiece& piece,const CylindricalPointAddress& p){
    const auto& f=grid.faces[piece.grid_face];
    charge_comparison();charge_comparison();
    if(f.key.axis==0){
        const auto z=f.tangential_cells[1];
        return grid.axial_edges[z]<p.height()&&p.height()<grid.axial_edges[z+1];
    }
    const auto r=f.tangential_cells[0];
    const auto& low=grid.radial_edges[r];
    const auto& high=grid.radial_edges[r+1];
    return low*low<p.radius_squared&&p.radius_squared<high*high;
}

// Physical RZ partials are converted into the local Cartesian basis. At the
// axis an original nonzero radial partial has no single Cartesian derivative.
std::optional<Box> channel_physical_gradient(const CylindricalPointAddress& point,
    Bounds dr,Bounds dz,AnalysisWork& work){
    if(dr.lower==0&&dr.upper==0)return Box{{{0,0},{0,0},dz}};
    if(point.axis())return {};
    const auto physical=checked(cylindrical_source_point_box_with_work(point,Coordinates::XYZ,work));
    const auto polar=checked(cylindrical_source_point_box_with_work(point,Coordinates::RPhiZ,work));
    if(polar[0].lower<=0)return {};
    Box out;
    const ibex::Interval radial(dr.lower,dr.upper),radius(polar[0].lower,polar[0].upper);
    for(std::size_t i=0;i<2;++i){
        charge_evaluation();
        const auto value=radial*ibex::Interval(physical[i].lower,physical[i].upper)/radius;
        out[i]={value.lb(),value.ub()};
    }
    out[2]=dz;
    return out;
}
void channel_source(FiniteSourceQuery& result,const SourceSupportRef& ref,const CylindricalFaceRef& face,
    const CylindricalPointAddress& point,AnalysisWork& work){
    ScopedMpfrEnvironment numeric("cylindrical RZ source");
    const auto& owner=pure(*face.owner);
    const auto& data=*owner.channel;
    const auto& piece=data.faces[face.face].pieces[ref.piece().index()];
    const auto radius=exact_radius(point);
    if(!radius){
        const auto range=checked(cylindrical_pure_source_with_work(owner,ref.source(),point,work));
        result.state=range.domain==Domain::Unresolved?GeometryQueryState::Unresolved:GeometryQueryState::Complete;
        result.domain=range.domain;
        result.value=range.value;
        result.smoothness=range.smoothness;
        result.diagnostics=range.diagnostics;
        if(range.derivative){
            if(owner.definition.input().coordinates==Coordinates::XYZ)result.gradient=range.derivative;
            else result.gradient=channel_physical_gradient(point,(*range.derivative)[0],(*range.derivative)[2],work);
        }
        if(checked(cylindrical_face_location_with_work(owner.grid,piece.grid_face,point,work)).location!=Location::Outside){
            result.domain=Domain::Valid; // Every point in this finite RZ facet has proved original domain and exact Zero.
            result.exact_value="0";
            result.value=Bounds{0,0};
            if(result.gradient&&channel_rz_open(owner.grid,piece,point)&&channel_axis(owner.grid,piece)==1){
                (*result.gradient)[0]={0,0};
                (*result.gradient)[1]={0,0};
            }
        }
        return;
    }
    const CylindricalRZPoint rz{*radius,point.height()};
    geometry_internal::Ledger ledger(work);
    auto& w=ledger.w;
    result.state=GeometryQueryState::Complete;
    result.domain=Domain::Valid;
    CylindricalRZPoint lower{},upper{};
    if(channel_rz_open(owner.grid,piece,point)&&
        checked(cylindrical_face_location_with_work(owner.grid,piece.grid_face,point,work)).location!=Location::Outside){
        const auto axis=channel_axis(owner.grid,piece);
        const auto limits=checked(cylindrical_rz_axis_limits_with_work(data.proof,ref.source(),rz,rz,axis,work));
        lower[axis]=std::min(limits[0],limits[1]);
        upper[axis]=std::max(limits[0],limits[1]);
        result.exact_value="0";
        result.value=Bounds{0,0};
    }else{
        const auto jet=checked(cylindrical_rz_jet_with_work(data.proof,ref.source(),rz,work));
        result.exact_value=w.text(common(jet.value));
        result.value=outward(jet.value,jet.value);
        lower=jet.derivatives.front().gradient;upper=lower;
        for(const auto& branch:jet.derivatives){
            charge_node();
            for(std::size_t axis=0;axis<2;++axis){
                lower[axis]=std::min(lower[axis],branch.gradient[axis]);
                upper[axis]=std::max(upper[axis],branch.gradient[axis]);
            }
        }
    }
    const bool axis_regular=!point.axis()||(lower[0]==0&&upper[0]==0);
    result.smoothness=lower==upper&&axis_regular?Smoothness::Smooth:Smoothness::NonsmoothCandidate;
    if(lower==upper&&axis_regular){
        if(lower[0]==0){
            exact_original_gradient(result,{0,0,lower[1]},w);
            return;
        }
        const auto& xyz=point.original.values;
        if(point.original.coordinates==Coordinates::XYZ){
            exact_original_gradient(result,{lower[0]*xyz[0]/(*radius),lower[0]*xyz[1]/(*radius),lower[1]},w);
            return;
        }
        if(point.seam()){
            exact_original_gradient(result,{lower[0],0,lower[1]},w);
            return;
        }
    }
    result.gradient=channel_physical_gradient(point,outward(lower[0],upper[0]),outward(lower[1],upper[1]),work);
}

PiecewiseDifferentiability channel_original_regular(const CylindricalChannelSupport& data,
    const CylindricalGrid& grid,const CylindricalChannelPiece& piece,const CylindricalPointAddress& point,
    AnalysisWork& work){
    // Restrict the limiting branch calculation to the actual open piece.
    // The unreduced source may have other tied candidates at the rim.
    const auto radius=exact_radius(point);
    if(!radius)return PiecewiseDifferentiability::NotProven;
    const CylindricalRZPoint rz{*radius,point.height()};
    const auto axis=channel_axis(grid,piece);
    auto witness=rz;
    if(!channel_rz_open(grid,piece,point)){
        const auto& raw=grid.faces[piece.grid_face];
        const auto span=axis==0?raw.tangential_cells[1]:raw.tangential_cells[0];
        const auto& ends=axis==0?grid.axial_edges:grid.radial_edges;
        witness[1-axis]=(ends[span]+ends[span+1])/Rational(2);
    }
    const auto limits=checked(cylindrical_rz_axis_limits_with_work(data.proof,*piece.source,rz,witness,axis,work));
    if(limits[0]==0&&limits[1]==0)return PiecewiseDifferentiability::NotProven;
    return limits[0]==limits[1]?PiecewiseDifferentiability::Differentiable:PiecewiseDifferentiability::NotDifferentiable;
}

void finish_normal(GeometryQueryState& state,std::vector<Diagnostic>& diagnostics,const FiniteNormalValue& value) {
    if(!value.target_reached){
        state=GeometryQueryState::Unresolved;
        diagnostics.push_back({"CYLINDRICAL_NORMAL_PRECISION","cylindrical normal enclosure did not reach the requested width","cylindrical normal"});
    }
}
}

bool cylindrical_nodal(const CylindricalSkeleton& graph) noexcept {
    const auto* data=height(graph);
    return data&&data->meridian&&data->meridian->nodal;
}
bool cylindrical_nodal_axis_zero(const CylindricalSkeleton& graph,const P3& p,Coordinates coordinates,AnalysisWork& work){
    if(!cylindrical_nodal(graph))return false;
    const auto point=point_address(graph,p,coordinates,work);
    const auto trace=nodal_trace(pure(graph),point,work);
    const height_arithmetic::Exact exact(work.budget.line.maximum_coefficient_bits);
    return exact.add(trace.plane.constant,exact.mul(trace.plane.axial,point.height()))==0;
}
const CheckedDefinition& cylindrical_definition(const CylindricalSkeleton& graph) noexcept {
    return std::visit([](const auto& owner)->const CheckedDefinition&{return owner->definition;},graph.geometry);
}
bool cylindrical_material_axis(const CylindricalSkeleton& graph) noexcept {
    if(cut(graph))return false;
    if(const auto& angular=pure(graph).angular)
        return !angular->host.axis_segments.empty()&&std::any_of(angular->faces.begin(),angular->faces.end(),
            [](const auto& face){return face.source.has_value();});
    const auto& aligned=pure(graph).aligned;
    return aligned&&aligned->zero_on_axis;
}
std::string cylindrical_feature_key(const std::string& prefix,std::size_t index,int dimension) {
    return prefix+(dimension?"/curve/":"/point/")+std::to_string(index);
}
P3 cylindrical_query_coordinates(const PhysicalPoint& point,geometry_internal::Work& w) {
    ScopedMpfrEnvironment numeric("cylindrical decimal point");
    P3 parsed;
    for(std::size_t a=0;a<parsed.size();++a){
        const auto& token=point.values[a];
        w.node();
        if(token.size()>Limits::numeric_bytes)
            fail("CYLINDRICAL_POINT_NUMBER","requires a bounded original decimal coordinate","point");
        w.record(token.size()+1);
        auto q=original_rational(token,4096);
        auto p=common(q);
        w.record(1+geometry_internal::Work::number_bits(p)/64);
        parsed[a]=std::move(p);
    }
    return parsed;
}
std::size_t cylindrical_face_piece_count(const CylindricalFaceRef& ref) noexcept {
    if(const auto* data=channel_face(ref))return data->pieces.size();
    return 1;
}
std::size_t cylindrical_face_source_count(const CylindricalFaceRef& ref,std::size_t piece) noexcept {
    if(!ref.owner->ordinary_face_rows.empty())return 0;
    if(const auto* data=channel_face(ref))return data->pieces[piece].source.has_value();
    if(cut(*ref.owner))return 1;
    if(const auto& a=pure(*ref.owner).angular)return a->faces[ref.face].source.has_value();
    return pure(*ref.owner).active_sources.size();
}
const SourceId& cylindrical_face_source(const CylindricalFaceRef& ref,std::size_t piece,std::size_t slot) noexcept {
    if(const auto* data=channel_face(ref))return *data->pieces[piece].source;
    if(const auto* c=cut(*ref.owner))return c->plane.source;
    const auto& p=pure(*ref.owner);
    if(p.angular)return p.angular->planes[*p.angular->faces[ref.face].source].source;
    return p.definition.input().functions[p.active_sources[slot]].id;
}
int cylindrical_source_to_face(const CylindricalFaceRef& ref,std::size_t piece) noexcept {
    if(const auto* data=channel_face(ref))return data->pieces[piece].source_to_face;
    return 1;
}
bool cylindrical_face_embedded(const CylindricalFaceRef& ref) noexcept {
    if(const auto* data=channel_face(ref))return data->embedded();
    if(const auto* c=cut(*ref.owner))return !c->faces[ref.face].grid_face;
    const auto& p=pure(*ref.owner);
    if(p.angular)return p.angular->faces[ref.face].source.has_value();
    if(p.height)return p.height->faces[ref.face].trim==CylindricalHeightTrim::Surface;
    return p.aligned&&p.aligned->interfaces[ref.face];
}
std::size_t cylindrical_original_use_count(const CylindricalFaceRef& ref) noexcept {
    const auto& f=skeleton_face(ref);
    std::size_t count=0;
    for(std::size_t i=0;i<f.edges.size()+f.points.size();++i)
        count+=relation(ref,i)==CylindricalFeatureRelation::Boundary;
    return count;
}
FiniteBoundaryOccurrenceRef cylindrical_original_use(const FiniteFaceSupportRef& support,const CylindricalFaceRef& ref,std::size_t index) {
    const auto& f=skeleton_face(ref);
    for(std::size_t i=0;i<f.edges.size()+f.points.size();++i){
        if(relation(ref,i)==CylindricalFeatureRelation::Boundary&&index--==0)return cylindrical_native_use(support,i);
    }
    throw std::out_of_range("cylindrical original boundary");
}
std::size_t cylindrical_internal_feature_count(const CylindricalFaceRef& ref) noexcept {
    std::size_t count=0;
    for_internal(ref,[&](auto,auto){++count;});
    return count;
}
std::shared_ptr<const CylindricalFeatureRef> cylindrical_internal_feature(const CylindricalFaceRef& ref,std::size_t index) {
    std::shared_ptr<const CylindricalFeatureRef> result;
    std::size_t i=0;
    for_internal(ref,[&](auto ordinal,auto dimension){if(i++==index)result=feature(ref,ordinal,dimension);});
    if(!result)throw std::out_of_range("cylindrical internal feature");
    return result;
}
std::shared_ptr<const CylindricalFeatureRef> cylindrical_use_feature(const CylindricalFaceRef& ref,std::size_t i) {
    const auto& f=skeleton_face(ref);
    if(i<f.edges.size())return feature(ref,ref.owner->edge_uses[f.edges[i]].curve,1);
    return feature(ref,ref.owner->point_uses[f.points.at(i-f.edges.size())].point,0);
}
int cylindrical_use_dimension(const CylindricalFaceRef& ref,std::size_t i) noexcept {
    return i<skeleton_face(ref).edges.size()?1:0;
}
int cylindrical_use_direction(const CylindricalFaceRef& ref,std::size_t i) noexcept {
    const auto& f=skeleton_face(ref);
    return i<f.edges.size()?ref.owner->edge_uses[f.edges[i]].direction:0;
}
bool cylindrical_feature_closed(const CylindricalFeatureRef& ref) noexcept {
    if(ref.dimension!=1)return false;
    const auto& c=ref.owner->curves[ref.feature];
    return !c.endpoints[0]&&!c.endpoints[1];
}

Result<FragmentPointQuery> cylindrical_volume_query(const CylindricalVolumeRef& ref,const PhysicalPoint& p,AnalysisWork& work) {
    return cylindrical_public_query<FragmentPointQuery>(p,work,[&](const auto& xyz,auto& w){return volume_at(ref,xyz,p.coordinates,w);});
}
Result<FragmentPointQuery> cylindrical_volume_at(const CylindricalVolumeRef& ref,const P3& p,Coordinates coordinates,AnalysisWork& work) {
    return volume_at(ref,p,coordinates,work);
}
Result<FragmentPointQuery> cylindrical_volume_query(const CylindricalVolumeRef& ref,const ExactPhysicalPoint& p,const AnalysisBudget& budget) {
    return cylindrical_public_query<FragmentPointQuery>(p,budget,[&](const auto& xyz,auto& w){return volume_at(ref,xyz,p.coordinates,w);});
}
Result<PiecewiseFeatureQuery> cylindrical_feature_query(const CylindricalFeatureRef& ref,const ExactPhysicalPoint& p,const AnalysisBudget& budget) {
    return cylindrical_public_query<PiecewiseFeatureQuery>(p,budget,[&](const auto& coordinates,auto& work){
        PiecewiseFeatureQuery result;
        try {
            const auto address=point_address(*ref.owner,coordinates,p.coordinates,work);
            const auto hit=feature_location(ref,address,work).location;
            result.state=GeometryQueryState::Complete;
            result.hit=hit!=Location::Outside;
            result.boundary=hit==Location::Boundary;
            if(result.hit){
                result.position.binary64_enclosure=checked(cylindrical_source_point_box_with_work(address,Coordinates::XYZ,work));
                if(p.coordinates==Coordinates::XYZ){
                    geometry_internal::Ledger ledger(work);
                    result.position.exact=geometry_internal::point(coordinates,ledger.w);
                    result.position.target_reached=true;
                }
            }
        }catch(const Failure& e){
            if(!unresolved_point(e)||work.failure)throw;
            result={};
            result.state=GeometryQueryState::Unresolved;
            result.diagnostics.push_back(e.diagnostic);
        }
        return success(std::move(result));
    });
}
Result<BoundaryPosition> cylindrical_vertex_position(const CylindricalFeatureRef& ref,const std::string& width,const AnalysisBudget& budget) {
    AnalysisWork work{budget,{}};
    try{
        if(ref.dimension!=0)fail("TOPOLOGY_FEATURE_UNSUPPORTED","vertex location requires an actual vertex","feature");
        NumericExecutionScope execution;
        AnalysisScope scope(work);
        auto position=checked(cylindrical_skeleton_point_position_with_work(*ref.owner,ref.feature,width,work));
        ScopedMpfrEnvironment numeric("cylindrical vertex position");
        BoundaryPosition result;
        result.target_reached=position.target_reached;
        result.diagnostics=std::move(position.diagnostics);
        std::array<RationalInterval,3> bounds;
        for(std::size_t a=0;a<bounds.size();++a){
            result.enclosure[a]=outward(Rational(position.lower[a]),Rational(position.upper[a]));
            if(position.lower[a]==position.upper[a])result.exact[a]=position.lower[a];
            bounds[a]={std::move(position.lower[a]),std::move(position.upper[a])};
        }
        result.exact_bounds=std::move(bounds);
        result.consumption=work.used;
        return success(std::move(result));
    }catch(const Failure& e){return failure<BoundaryPosition>(e);}
}

Result<FiniteFaceQuery> cylindrical_face_query(const FiniteFaceSupportRef& support,const CylindricalFaceRef& ref,
    const P3& coordinates,Coordinates kind,AnalysisWork& work) {
    FiniteFaceQuery result;
    try{
        const auto point=point_address(*ref.owner,coordinates,kind,work);
        result.state=GeometryQueryState::Complete;
        result.owner=support;
        result.boundary_provenance=support.boundary_capability();
        if(const auto* data=channel_face(ref)){
            add_channel_hits(result,support,ref,*data,point,work);
            return success(std::move(result));
        }
        const auto located=face_location(ref,point,work).location;
        switch(located){
        case Location::Outside:
            result.location=FacePointState::Outside;
            return success(std::move(result));
        case Location::Boundary:
            result.location=FacePointState::Boundary;
            result.boundary=true;
            break;
        case Location::Interior:
            result.location=FacePointState::Interior;
            break;
        }
        add_piece(result,support,0,result.boundary);
        add_features(result,support,ref,point,work);
    }catch(const Failure& e){
        if(!unresolved_point(e)||work.failure)throw;
        result={};
        result.state=GeometryQueryState::Unresolved;
        result.diagnostics.push_back(e.diagnostic);
    }
    return success(std::move(result));
}

Result<FiniteSourceQuery> cylindrical_source_query(const SourceSupportRef& ref,const CylindricalFaceRef& face,const P3& coordinates,
    Coordinates kind,AnalysisWork& work) {
    FiniteSourceQuery result;
    result.owner=ref;
    std::optional<CylindricalPointAddress> address;
    try{address=point_address(*face.owner,coordinates,kind,work);}
    catch(const Failure& e){
        if(!unresolved_point(e)||work.failure)throw;
        result.state=GeometryQueryState::Unresolved;
        result.diagnostics.push_back(e.diagnostic);
        return success(std::move(result));
    }
    const auto& point=*address;
    if(!cut(*face.owner)){
        if(channel(*face.owner)){
            channel_source(result,ref,face,point,work);
            return success(std::move(result));
        }
        // Reduced supports preserve the sign and the unit normal on F=0.
        // Original scalar and gradient queries need the full expression.
        if(height(*face.owner)&&!pure(*face.owner).prepared){
            height_source(result,pure(*face.owner),point,work);
            return success(std::move(result));
        }
        if(const auto& angular=pure(*face.owner).angular){
            angular_source(result,*angular,face.face,point,work);
            return success(std::move(result));
        }
        const auto& support=pure(*face.owner).aligned;
        if(support){
            aligned_source(result,*support,point,work);
            return success(std::move(result));
        }
    }
    FunctionRange range;
    if(const auto* c=cut(*face.owner)){
        auto original=checked(cylindrical_cut_source_with_work(*c,ref.source(),point,work));
        range=std::move(original.original);
        if(range.domain==Domain::Valid){
            geometry_internal::Ledger ledger(work);
            auto& w=ledger.w;
            const auto g=gradient(*c);
            result.gradient=original.physical_gradient;
            result.exact_gradient=w.codec(g);
            if(kind==Coordinates::XYZ||point.axis()||point.seam()){
                const auto x=kind==Coordinates::XYZ||point.seam()?coordinates[0]:Q(0);
                const auto y=kind==Coordinates::XYZ?coordinates[1]:Q(0);
                result.exact_value=w.text(w.add(w.add(w.mul(g[0],x),w.mul(g[1],y)),common(c->plane.coefficients[2])));
            }
        }
    }else{
        range=checked(cylindrical_pure_source_with_work(pure(*face.owner),ref.source(),point,work));
        if(cylindrical_definition(*face.owner).input().coordinates==Coordinates::XYZ)
            result.gradient=range.derivative;
    }
    result.state=range.domain==Domain::Unresolved?GeometryQueryState::Unresolved:GeometryQueryState::Complete;
    result.domain=range.domain;
    result.value=range.value;
    result.smoothness=range.smoothness;
    result.diagnostics=std::move(range.diagnostics);
    return success(std::move(result));
}

Result<FiniteOriginalNormalQuery> cylindrical_original_normals(const FiniteFaceSupportRef& support,const CylindricalFaceRef& ref,
    const P3& coordinates,Coordinates kind,const NormalQueryRequest& request,AnalysisWork& work) {
    geometry_internal::Ledger ledger(work);
    geometry_internal::validate_normal_request(request,ledger.w);
    const auto hit=checked(cylindrical_face_query(support,ref,coordinates,kind,work));
    FiniteOriginalNormalQuery result;
    result.state=hit.state;
    result.owner=hit.owner;
    result.diagnostics=hit.diagnostics;
    if(!hit.pieces.empty()&&cylindrical_face_embedded(ref)){
        if(const auto* data=channel_face(ref)){
            const auto point=point_address(*ref.owner,coordinates,kind,work);
            const auto& native=grid(*ref.owner);
            const auto& proof=*channel(*ref.owner);
            for(const auto& use:hit.pieces){
                charge_node();
                const auto& piece=data->pieces[use.piece.index()];
                const auto regular=channel_original_regular(proof,native,piece,point,work);
                auto normal=native_normal(native,piece.grid_face,point,request,ledger.w,piece.orientation*piece.source_to_face);
                finish_normal(result.state,result.diagnostics,normal);
                if(regular==PiecewiseDifferentiability::NotProven&&!channel_rz_open(native,piece,point)){
                    result.state=GeometryQueryState::Unresolved;
                    result.diagnostics.push_back({"CYLINDRICAL_RZ_BRANCH_LIMIT_GRADIENT",
                        "finite source piece has a certified limiting direction but no regular original gradient at this boundary point",
                        piece.source->value});
                }
                charge_record();
                result.uses.push_back({use.piece,use.piece.source(0),std::move(normal),regular});
            }
            return success(std::move(result));
        }
        const auto piece=support.piece(0);
        const auto point=point_address(*ref.owner,coordinates,kind,work);
        if(const auto* data=height(*ref.owner);data&&data->meridian&&data->meridian->nodal){
            const auto trace=nodal_trace(pure(*ref.owner),point,work);
            if(!trace.smooth||(point.axis()&&trace.plane.radial!=0)){
                charge_record(2);
                result.state=GeometryQueryState::Unresolved;
                result.diagnostics.push_back({"CYLINDRICAL_NODAL_GRADIENT_UNRESOLVED",
                    "the interpolant has no unique Cartesian gradient here",trace.plane.source.value});
                result.uses.push_back({piece,piece.source(0),{},PiecewiseDifferentiability::NotDifferentiable});
                return success(std::move(result));
            }
        }
        if(const auto* data=height(*ref.owner);data&&data->proof.law.radial!=0&&point.axis()){
            charge_record(2);
            result.state=GeometryQueryState::Unresolved;
            result.diagnostics.push_back({"CYLINDRICAL_CONE_TIP_UNRESOLVED",
                "the cone tip has no single Cartesian gradient",data->proof.law.source.value});
            result.uses.push_back({piece,piece.source(0),{},PiecewiseDifferentiability::NotDifferentiable});
            return success(std::move(result));
        }
        auto normal=original_normal(ref,point,request,ledger.w);
        finish_normal(result.state,result.diagnostics,normal);
        charge_record();
        result.uses.push_back({piece,piece.source(0),std::move(normal),PiecewiseDifferentiability::Differentiable});
    }
    return success(std::move(result));
}

Result<FaceNormalQuery> cylindrical_reference_normals(const FiniteFaceDirectionRef& direction,const CylindricalFaceRef& ref,
    const P3& coordinates,Coordinates kind,const NormalQueryRequest& request,AnalysisWork& work) {
    const auto before=work.used;
    geometry_internal::Ledger ledger(work);
    geometry_internal::validate_normal_request(request,ledger.w);
    FaceNormalQuery result;
    result.finite_owner=direction;
    try{
        const auto point=point_address(*ref.owner,coordinates,kind,work);
        result.state=GeometryQueryState::Complete;
        if(const auto* data=channel_face(ref)){
            const auto& native=grid(*ref.owner);
            for(std::size_t i=0;i<data->pieces.size();++i){
                charge_node();
                const auto& piece=data->pieces[i];
                if(checked(cylindrical_face_location_with_work(native,piece.grid_face,point,work)).location==Location::Outside)continue;
                const auto handle=direction.geometry().piece(i);
                auto normal=native_normal(native,piece.grid_face,point,request,ledger.w,piece.orientation);
                finish_normal(result.state,result.diagnostics,normal);
                charge_record();
                result.finite_normals.push_back({handle,piece.source?std::optional<SourceSupportRef>{handle.source(0)}:std::nullopt,
                    piece.source?std::optional<int>{piece.source_to_face}:std::nullopt,std::move(normal)});
            }
        }else if(face_location(ref,point,work).location!=Location::Outside){
            const auto piece=direction.geometry().piece(0);
            const bool embedded=cylindrical_face_embedded(ref);
            auto normal=embedded?original_normal(ref,point,request,ledger.w):background_normal(ref,point,request,ledger.w);
            finish_normal(result.state,result.diagnostics,normal);
            charge_record();
            result.finite_normals.push_back({piece,embedded?std::optional<SourceSupportRef>{piece.source(0)}:std::nullopt,
                embedded?std::optional<int>{1}:std::nullopt,std::move(normal)});
        }
    }catch(const Failure& e){
        if(!unresolved_point(e)||work.failure)throw;
        result.state=GeometryQueryState::Unresolved;
        result.diagnostics.push_back(e.diagnostic);
    }
    result.finite_consumption=difference(work.used,before);
    return success(std::move(result));
}
}

// 2026-12-27 14:17 +0800 | Kunpeng Zhong | edit (Codex-assisted)
