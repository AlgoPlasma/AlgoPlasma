// SPDX-License-Identifier: GPL-3.0-only
#include "hierarchy_ml_detail.hpp"
#include "material_topology_detail.hpp"

namespace algoplasma::geometry::implicit::detail {
namespace {
using geometry_internal::Q;
using geometry_internal::Work;
using Point=std::array<Q,2>;
using Polygon=std::vector<Point>;

void require(bool value,const char* code,const char* reason,const MLInterfaceJoin& joint) {
    if(!value)fail(code,reason,joint.location);
}

std::array<std::size_t,2> tangents(int axis) {
    std::array<std::size_t,2> kept;
    for(int i=0,k=0;i<3;++i)if(i!=axis)kept[k++]=static_cast<std::size_t>(i);
    return kept;
}
Q cross(const Point& a,const Point& b,const Point& c,Work& w) {
    const auto ax=w.add(b[0],-a[0]),ay=w.add(b[1],-a[1]);
    const auto bx=w.add(c[0],-a[0]),by=w.add(c[1],-a[1]);
    return w.add(w.mul(ax,by),-w.mul(ay,bx));
}
Q twice_area(const Polygon& polygon,Work& w) {
    Q total=0;
    for(std::size_t i=1;i+1<polygon.size();++i){
        charge_node();
        total=w.add(total,cross(polygon[0],polygon[i],polygon[i+1],w));
    }
    return total;
}
void append(Polygon& polygon,Point p,Work& w) {
    w.comparison();
    if(!polygon.empty()&&polygon.back()==p)return;
    w.record();
    polygon.push_back(std::move(p));
}

template<class Piece>
Polygon original_ring(const Piece& piece,const MLInterfaceJoin& joint,Work& w) {
    const auto& cycles=piece.boundary_cycles();
    require(cycles.size()==1&&!cycles[0].inner&&piece.isolated_boundary_points().empty(),"ML_INTERFACE_SUPPORT_UNSUPPORTED",
        "the finite donor needs a complete single boundary ring without isolated vertices",joint);
    const auto kept=tangents(joint.axis);
    const auto project=[&](const ExactPhysicalPoint& p){
        const auto xyz=geometry_internal::derived_point(p,w);
        require(xyz[joint.axis]==joint.plane,"ML_INTERFACE_PLANE",
            "an actual donor boundary vertex is outside the declared coincidence plane",joint);
        Point projected{xyz[kept[0]],xyz[kept[1]]};
        for(std::size_t a=0;a<2;++a){
            charge_comparison();
            require(joint.rectangle[0][a]<=projected[a]&&projected[a]<=joint.rectangle[1][a],
                "ML_INTERFACE_BOUNDS","actual donor extends beyond the coarse physical face",joint);
        }
        return projected;
    };
    Polygon ring;
    const auto& uses=cycles[0].uses;
    require(uses.size()>=3,"ML_INTERFACE_SUPPORT","the donor boundary needs at least three directed occurrences",joint);
    std::optional<Point> last;
    for(const auto& use:uses){
        charge_node();
        const auto& original=use.record();
        auto a=project(original.source),b=project(original.target);
        require(!last||*last==a,"ML_INTERFACE_RING","directed boundary occurrences do not join",joint);
        append(ring,std::move(a),w);
        last=std::move(b);
    }
    require(ring.size()>=3&&ring.front()==*last,"ML_INTERFACE_RING","the measured donor boundary is open or degenerate",joint);
    auto area=twice_area(ring,w);
    require(area!=0,"ML_INTERFACE_AREA","finite opening has no positive area",joint);
    if(area<0)std::reverse(ring.begin(),ring.end());
    // Testing all vertices against every side verifies convexity and excludes a
    // winding/re-entrant cycle whose local turns alone could be misleading.
    for(std::size_t i=0;i<ring.size();++i){
        charge_node();
        for(const auto& p:ring)
            require(cross(ring[i],ring[(i+1)%ring.size()],p,w)>=0,
                "ML_INTERFACE_SUPPORT_UNSUPPORTED","the first exact join requires convex finite donor pieces",joint);
    }
    return ring;
}

void validate_original_material(const MLInterfaceDonor& donor,const MLInterfaceJoin& joint,Work& w) {
    const auto sigma=donor.side.donor_grid_sigma;
    require((sigma==1||sigma==-1)&&donor.side.sigma==sigma,"ML_INTERFACE_DIRECTION",
        "donor must retain its original physical grid incidence at the join",joint);
    const auto spatial=sigma>0?0u:1u;
    const auto raw=donor.side.donor.piecewise_piece();
    if(!raw){
        const auto shared=donor.side.donor.shared_piece();
        require(shared&&shared->proof_domain().components.size()==2,"ML_INTERFACE_SUPPORT",
            "finite donor needs its original material component proof",joint);
        require(shared->proof_domain().components[spatial].material()==donor.material,"ML_INTERFACE_MATERIAL",
            "declared active material differs from its original finite donor",joint);
        return;
    }
    const auto& support=PiecewiseGeometryAccess::get(*raw).owner->support;
    require(!raw->proof_domains().empty(),"ML_INTERFACE_SUPPORT","finite piece needs its real proof domains",joint);
    for(const auto& domain:raw->proof_domains()){
        w.node();
        const auto& cell=support.cells().at(domain.surface_cell);
        require(cell.kind==SurfaceCellKind::BoxBoundary&&cell.two_sided,"ML_INTERFACE_SUPPORT",
            "coarse/fine donor must be an actual finite box boundary",joint);
        const auto& germ=cell.two_sided->sides[spatial];
        require(germ.kind==SideKind::MaterialComponent&&germ.component,"ML_INTERFACE_DIRECTION",
            "declared grid incidence disagrees with the original inward volume",joint);
        require(support.material_owner().material(germ.component->owner_slot).id()==donor.material,"ML_INTERFACE_MATERIAL",
            "declared active material differs from its original finite donor",joint);
    }
}

Polygon original_polygon(const MLInterfaceDonor& donor,const MLInterfaceJoin& joint,Work& w) {
    if(const auto piece=donor.side.donor.piecewise_piece())return original_ring(*piece,joint,w);
    if(const auto piece=donor.side.donor.shared_piece())return original_ring(*piece,joint,w);
    fail("ML_INTERFACE_SUPPORT_UNSUPPORTED","donor has no complete finite rational support ring",joint.location);
}

Point crossing(const Point& a,const Point& b,const Q& sa,const Q& sb,Work& w) {
    const auto t=w.div(sa,w.add(sa,-sb));
    Point position;
    for(std::size_t i=0;i<2;++i)
        position[i]=w.add(a[i],w.mul(t,w.add(b[i],-a[i])));
    return position;
}
Polygon intersect(Polygon subject,const Polygon& clip,Work& w) {
    for(std::size_t i=0;i<clip.size()&&!subject.empty();++i){
        charge_node();
        const auto& left=clip[i];
        const auto& right=clip[(i+1)%clip.size()];
        Polygon output;
        auto last=subject.back();
        auto before=cross(left,right,last,w);
        for(const auto& current:subject){
            charge_node();
            const auto after=cross(left,right,current,w);
            if((before<0)!=(after<0))append(output,crossing(last,current,before,after,w),w);
            if(after>=0)append(output,current,w);
            last=current;
            before=after;
        }
        if(output.size()>1&&output.front()==output.back())output.pop_back();
        subject=std::move(output);
    }
    return subject;
}

struct Footprint {
    Polygon polygon;
    Q area{},covered{};
};
std::vector<Footprint> footprints(const std::vector<MLInterfaceDonor>& donors,const MLInterfaceJoin& joint,Work& w) {
    std::vector<Footprint> result;
    w.record(donors.size());
    result.reserve(donors.size());
    Q total=0;
    for(const auto& donor:donors){
        charge_node();
        auto polygon=original_polygon(donor,joint,w);
        const auto area=twice_area(polygon,w);
        for(const auto& previous:result){
            charge_node();
            const auto overlap=twice_area(intersect(polygon,previous.polygon,w),w);
            require(overlap==0,"ML_INTERFACE_OVERLAP","same-side finite openings overlap in positive area",joint);
        }
        total=w.add(total,area);
        result.push_back({std::move(polygon),area,0});
    }
    const auto span0=w.add(joint.rectangle[1][0],-joint.rectangle[0][0]);
    const auto span1=w.add(joint.rectangle[1][1],-joint.rectangle[0][1]);
    require(span0>0&&span1>0&&total==w.mul(Q(2),w.mul(span0,span1)),"ML_INTERFACE_COVERAGE",
        "finite nonoverlapping donors do not cover the entire coarse physical face",joint);
    return result;
}
std::vector<ExactPhysicalPoint> physical_polygon(const Polygon& polygon,const MLInterfaceJoin& joint,Work& w) {
    const auto kept=tangents(joint.axis);
    std::vector<ExactPhysicalPoint> physical;
    w.record(polygon.size());
    physical.reserve(polygon.size());
    for(const auto& point:polygon){
        geometry_internal::P3 xyz;
        xyz[joint.axis]=joint.plane;
        xyz[kept[0]]=point[0];
        xyz[kept[1]]=point[1];
        physical.push_back(geometry_internal::point(xyz,w));
    }
    return physical;
}
}

std::vector<MLInterfacePiece> join_ml_interface(const MLInterfaceJoin& joint,geometry_internal::Work& w,bool defer_material_to_proof,
    const MLInterfaceRectangle* fine_rectangle) {
    require(joint.axis>=0&&joint.axis<3,"ML_INTERFACE_AXIS","the interface needs a real Cartesian coordinate plane",joint);
    require(!joint.coarse.empty()&&!joint.fine.empty(),"ML_INTERFACE_MISSING","a physical interface lacks an actual donor on one side",joint);
    auto coarse=footprints(joint.coarse,joint,w);
    std::vector<Footprint> fine;
    if(fine_rectangle){
        const auto& [lo,hi]=*fine_rectangle;
        for(std::size_t a=0;a<2;++a){
            w.comparison();w.comparison();
            require(joint.rectangle[0][a]<=lo[a]&&hi[a]<=joint.rectangle[1][a],
                "ML_INTERFACE_BOUNDS","descendant tile must stay inside the actual coarse donor",joint);
        }
        w.record(4);
        const Polygon window{lo,Point{hi[0],lo[1]},hi,Point{lo[0],hi[1]}};
        for(auto& footprint:coarse){
            w.node();
            footprint.polygon=intersect(std::move(footprint.polygon),window,w);
            footprint.area=twice_area(footprint.polygon,w);
        }
        w.record(1+joint.location.size());
        const MLInterfaceJoin restricted{joint.axis,joint.plane,*fine_rectangle,joint.location,{},{}};
        fine=footprints(joint.fine,restricted,w);
    }else fine=footprints(joint.fine,joint,w);
    if(defer_material_to_proof)for(const auto* side:{&joint.coarse,&joint.fine})
        for(const auto& donor:*side)validate_original_material(donor,joint,w);
    std::vector<MLInterfacePiece> result;
    for(std::size_t c=0;c<coarse.size();++c)for(std::size_t f=0;f<fine.size();++f){
        charge_node();
        const auto polygon=intersect(coarse[c].polygon,fine[f].polygon,w);
        const auto area=twice_area(polygon,w);
        if(area==0)continue;
        require(area>0,"ML_INTERFACE_AREA","oriented common support produced an invalid area",joint);
        const auto& left=joint.coarse[c];
        const auto& right=joint.fine[f];
        const bool ordinary=left.material==right.material;
        require(ordinary||defer_material_to_proof,"ML_INTERFACE_MATERIAL","opposing finite opening pieces have different active materials",joint);
        require((left.side.sigma==1||left.side.sigma==-1)&&left.side.sigma==-right.side.sigma,
            "ML_INTERFACE_DIRECTION","opposing finite opening pieces need reciprocal outward incidence",joint);
        coarse[c].covered=w.add(coarse[c].covered,area);
        fine[f].covered=w.add(fine[f].covered,area);
        w.record();
        const auto role=ordinary?FaceRole::OrdinaryChannel:FaceRole::MaterialInterface;
        result.push_back({{left.side,right.side},HierarchyFaceSupportAccess::polygon(joint.axis,
            physical_polygon(polygon,joint,w),w.text(w.div(area,Q(2)))),role});
    }
    for(const auto* side:{&coarse,&fine})for(const auto& support:*side){
        charge_comparison();
        require(support.covered==support.area,"ML_INTERFACE_COVERAGE",
            "opposite finite supports do not cover the entire original opening",joint);
    }
    return result;
}

HierarchyFaceSupport ml_regular_polygon_support(const MLInterfaceJoin& join,const GeometricFaceRef& native,
    const std::array<Point,2>& rectangle,const std::optional<std::array<Q,3>>& affine,bool positive,Work& w){
    const auto& lo=rectangle[0];
    const auto& hi=rectangle[1];
    const std::array<Point,4> square{lo,Point{hi[0],lo[1]},hi,Point{lo[0],hi[1]}};
    Polygon polygon;
    if(affine){
        const auto signed_value=[&](const Point& p){
            auto v=w.add(w.add(w.mul((*affine)[0],p[0]),w.mul((*affine)[1],p[1])),(*affine)[2]);
            return positive?v:-v;
        };
        auto previous=square.back();
        auto before=signed_value(previous);
        for(const auto& next:square){
            w.node();
            const auto after=signed_value(next);
            if((before<0&&after>0)||(before>0&&after<0))append(polygon,crossing(previous,next,before,after,w),w);
            if(after>=0)append(polygon,next,w);
            previous=next;
            before=after;
        }
    }else{
        w.record(square.size());
        polygon.assign(square.begin(),square.end());
    }
    const auto doubled=twice_area(polygon,w);
    require(doubled>0,"ML_INTERFACE_AREA","exact polygon certificate disagrees with the occupied regular sign cell",join);
    auto geometry=HierarchyFaceSupportAccess::polygon(join.axis,physical_polygon(polygon,join,w),w.text(w.div(doubled,Q(2))));
    HierarchyFaceSupportAccess::attach_native(geometry,native);
    return geometry;
}

namespace {
Polygon patch_polygon(const MLInterfacePiece& piece,const MLInterfaceJoin& joint,Work& w){
    const auto kept=tangents(joint.axis);
    Polygon polygon;
    const auto* vertices=piece.geometry.exact_polygon();
    require(vertices,"ML_INTERFACE_SUPPORT_UNSUPPORTED","this operation requires a certified rational polygon",joint);
    for(const auto& point:*vertices){
        w.node();
        const auto xyz=geometry_internal::derived_point(point,w);
        require(xyz[joint.axis]==joint.plane,"ML_INTERFACE_PLANE","common polygon must remain on its actual face",joint);
        append(polygon,{xyz[kept[0]],xyz[kept[1]]},w);
    }
    return polygon;
}
Polygon chart_polygon(const ChartRecord& chart,std::size_t face,const MLInterfaceJoin& joint,Work& w){
    const auto& record=chart.faces.at(face);
    require(record.outer_cycles.size()==1&&record.inner_cycles.empty()&&record.isolated_vertices.empty(),
        "ML_INTERFACE_SUPPORT_UNSUPPORTED","a selected native chart atom needs one exact finite ring",joint);
    Polygon polygon;
    for(auto h:chart.cycles.at(record.outer_cycles.front()).halfedges){
        w.node();
        append(polygon,chart.vertices.at(chart.halfedges.at(h).source).point2,w);
    }
    require(polygon.size()>=3,"ML_INTERFACE_SUPPORT","selected native atom has no area",joint);
    if(twice_area(polygon,w)<0)std::reverse(polygon.begin(),polygon.end());
    for(std::size_t i=0;i<polygon.size();++i)for(const auto& p:polygon){
        w.node();
        require(cross(polygon[i],polygon[(i+1)%polygon.size()],p,w)>=0,
            "ML_INTERFACE_SUPPORT_UNSUPPORTED","coincident groups require real convex proof atoms",joint);
    }
    return polygon;
}
struct TileOwners {
    unsigned fine_spatial;
    std::array<std::shared_ptr<const PiecewiseGeometryContext>,2> contexts;
    std::array<const PiecewiseVolumeSupportRef*,2> volumes{};
    std::optional<GridFaceKey> fine_key;
    std::shared_ptr<const std::string> definition_identity;
};
TileOwners tile_owners(const MLTileInput& input,const MLInterfaceJoin& joint,Work& w){
    const auto& piece=*input.piece;
    TileOwners result{piece.sides[1].donor_grid_sigma>0?0u:1u,{},{},{},{}};
    for(unsigned i=0;i<2;++i){
        w.node();
        const auto spatial=i==1?result.fine_spatial:1-result.fine_spatial;
        const auto& donor=piece.sides[i].donor;
        const auto raw=donor.piecewise_piece();
        const auto volume=input.volumes[i].piecewise_support();
        require(raw&&volume,"ML_INTERFACE_EB_SUPPORT_UNSUPPORTED","coincident pieces need actual finite planar donors and volumetric germs",joint);
        const auto finite=donor.face();
        const auto& geometry=FiniteAccess::data(finite);
        const auto& owner=PiecewiseGeometryAccess::get(*raw).owner;
        require(geometry.cell&&*geometry.cell==owner->cell&&owner->cell==volume->cell(),
            "ML_INTERFACE_MATERIAL","containing finite face and volume have different original cell owners",joint);
        const auto& scope=PiecewiseGeometryAccess::get(*volume);
        const auto address=volume->component_address();
        require(address.owner_slot<owner->support.component_owners().size()&&
            address.component<owner->support.component_owners()[address.owner_slot].components().size()&&
            &scope.component.record()==&owner->support.component_owners()[address.owner_slot].components()[address.component],"ML_INTERFACE_MATERIAL",
            "active volume is not the original component of the finite donor",joint);
        result.contexts[spatial]=owner;
        result.volumes[spatial]=volume;
        if(i==1){result.fine_key=geometry.grid_face;result.definition_identity=geometry.definition_identity;}
    }
    require(result.fine_key&&result.fine_key->axis==joint.axis&&result.definition_identity,
        "ML_INTERFACE_DIRECTION","fine donor lacks an actual canonical face",joint);
    return result;
}
void bind_ml_group(const TileOwners& actual,const MLInterfaceJoin& joint,MLInterfacePiece& piece,
    SharedFaceSupportRef face,const MaterialTopologyOptions& options,std::size_t& source_bindings,Work& w){
    std::optional<SharedFaceDirectionRef> reference;
    if(piece.role==FaceRole::MaterialInterface){
        std::optional<SourceId> source;
        std::optional<unsigned> negative_side;
        for(const auto& atom:face.pieces()){
            bool no_source=true;
            for(const auto& handle:atom.source_facts()){
                w.node();
                const auto& fact=handle.record();
                if(!fact.effective)continue;
                require(fact.spatial_source_sides&&fact.positive_ray_keys.size()==1,"ML_INTERFACE_DIRECTION",
                    "effective source has no single original normal and side map",joint);
                const auto negative=fact.spatial_source_sides->at(0);
                require(!negative_side||*negative_side==negative,"ML_INTERFACE_DIRECTION","paired effective source sides disagree across the face",joint);
                require(!source||*source==fact.source,"ML_INTERFACE_SOURCE_UNSUPPORTED","continuous EB needs one effective original source",joint);
                if(!source){w.record(fact.source.value.size()+1);source=fact.source;}
                negative_side=negative;
                no_source=false;
            }
            require(!no_source,"ML_INTERFACE_MATERIAL","each exact shared atom needs its effective original material rule",joint);
        }
        require(source&&negative_side,"ML_INTERFACE_MATERIAL","paired support has no effective original material source",joint);
        std::array<unsigned,2> spatial_to_face{};
        spatial_to_face[*negative_side]=0;
        spatial_to_face[1-*negative_side]=1;
        const auto direction=shared_material_direction(face,spatial_to_face,false,w,source_bindings,options.limits.maximum_source_bindings);
        require(direction.shared&&direction.kind==ImplicitDirectionKind::SourceGradient&&direction.source==source,
            "ML_INTERFACE_DIRECTION","effective source and reference direction disagree",joint);
        piece.sides[0].sigma=spatial_to_face[1-actual.fine_spatial]==0?1:-1;
        piece.sides[1].sigma=-piece.sides[0].sigma;
        reference=direction.shared;
    }
    w.record(w.sum(face.key().size(),4));
    auto key=face.key();
    auto actual_geometry=BoundaryAccess::face(std::make_shared<const PreparationFaceData>(
        nullptr,PreparationFaceId{0},std::move(key),std::move(face),actual.fine_key,std::nullopt,std::nullopt,actual.definition_identity));
    HierarchyFaceSupportAccess::attach_native(piece.geometry,actual_geometry);
    if(reference)piece.paired=HierarchyPairedFaceEvidence{std::move(actual_geometry),std::move(*reference)};
}
}
void prove_ml_tile(const CheckedDefinition& definition,const MLInterfaceJoin& joint,const std::vector<MLTileInput>& inputs,
    const CartesianGrid3& fine_window,const MaterialTopologyOptions& options,std::size_t& source_bindings,Work& w){
    require(!inputs.empty(),"ML_INTERFACE_MISSING","fine tile has no actual common pieces",joint);
    const auto first=tile_owners(inputs.front(),joint,w);
    auto dependency=[&](const std::vector<Diagnostic>& diagnostics){
        require(!diagnostics.empty(),"ML_INTERFACE_MATERIAL","original paired donor proof is unavailable",joint);
        const auto& d=diagnostics.front();
        rethrow_numeric_environment_failure(diagnostics);
        if(support_internal::stopped(w.work))fail(d.code,d.message,joint.location+"/"+d.location);
        const auto code=d.code=="SHARED_SOURCE_DIRECTION"?"ML_INTERFACE_DIRECTION":"ML_INTERFACE_MATERIAL";
        fail(code,d.code+": "+d.message,joint.location);
    };
    const auto grid=shared_face_grid_with_work(fine_window,w.work);
    if(!grid)dependency(grid.diagnostics);
    const auto& contexts=first.contexts;
    const std::array<SharedFaceCellOwner,2> owners{{{contexts[0]->cell,contexts[0]->support},{contexts[1]->cell,contexts[1]->support}}};
    const SharedFaceRequest request{*grid.value,*first.fine_key,options.geometry_version,options.version,{}};
    const auto candidate=build_shared_face_window_with_work(definition,owners,request,first.fine_spatial,w.work);
    if(!candidate)dependency(candidate.diagnostics);
    if(!candidate.value->support)dependency(candidate.value->diagnostics);
    const auto& support=*candidate.value->support;
    std::vector<Polygon> atoms;
    w.record(support.atoms().size()+support.groups().size());
    atoms.reserve(support.atoms().size());
    for(const auto& atom:support.atoms())atoms.push_back(chart_polygon(support.atlas(),atom.overlay_face,joint,w));
    auto geometry=shared_geometry_internal::import_shared_geometry(support,contexts,w.work);
    std::vector<bool> used(support.groups().size());
    for(const auto& input:inputs){
        w.node();
        const auto actual=tile_owners(input,joint,w);
        require(actual.contexts==contexts&&actual.fine_spatial==first.fine_spatial&&actual.fine_key==first.fine_key,
            "ML_INTERFACE_MATERIAL","all pieces on a fine tile must retain the same physical owner cells",joint);
        auto& piece=*input.piece;
        const auto polygon=patch_polygon(piece,joint,w);
        const auto area=twice_area(polygon,w);
        require(area>0&&area==w.mul(Q(2),w.derived(*piece.geometry.exact_polygon_area())),"ML_INTERFACE_AREA",
            "common area must match its complete exact ring",joint);
        std::optional<std::size_t> matched;
        for(std::size_t g=0;g<support.groups().size();++g){
            w.node();
            const auto& group=support.groups()[g];
            Q total=0,intersection=0;
            for(auto atom:group.atoms){
                w.node();
                total=w.add(total,twice_area(atoms[atom],w));
                intersection=w.add(intersection,twice_area(intersect(polygon,atoms[atom],w),w));
            }
            if(total!=area||intersection!=area)continue;
            const auto role=group.role==SharedFaceRole::MaterialInterface?FaceRole::MaterialInterface:FaceRole::OrdinaryChannel;
            require(role==piece.role,"ML_INTERFACE_MATERIAL","declared role differs from the real paired material rule",joint);
            for(unsigned side=0;side<2;++side){
                const auto address=actual.volumes[side]->component_address();
                require(group.components[side].local.owner_slot==address.owner_slot&&group.components[side].local.component==address.component,
                    "ML_INTERFACE_MATERIAL","paired original material germ differs from the active donor fragment",joint);
            }
            require(!matched&&!used[g],"ML_INTERFACE_OVERLAP","one real native group is assigned more than once",joint);
            matched=g;
        }
        require(matched.has_value(),"ML_INTERFACE_COVERAGE","common support does not equal the full exact native group",joint);
        used[*matched]=true;
        bind_ml_group(actual,joint,piece,shared_geometry_internal::freeze_shared_group(geometry,*matched,w),options,source_bindings,w);
    }
    require(std::all_of(used.begin(),used.end(),[&](bool found){w.node();return found;}),"ML_INTERFACE_COVERAGE",
        "native role groups contain a finite part without an active common patch",joint);
}

void prove_ml_eb_piece(const CheckedDefinition& definition,const MLInterfaceJoin& joint,MLInterfacePiece& piece,
    const std::array<FragmentVolumeRef,2>& volumes,const CartesianGrid3& fine_window,
    const MaterialTopologyOptions& options,std::size_t& source_bindings,Work& w){
    piece.role=FaceRole::MaterialInterface;
    w.record();
    prove_ml_tile(definition,joint,{{&piece,volumes}},fine_window,options,source_bindings,w);
}

bool ml_shares_edge(const MLInterfacePiece& a,const MLInterfacePiece& b,const MLInterfaceJoin& joint,Work& w){
    const auto left=patch_polygon(a,joint,w),right=patch_polygon(b,joint,w);
    for(std::size_t i=0;i<left.size();++i){
        const auto& p=left[i];const auto& q=left[(i+1)%left.size()];
        const auto axis=p[0]==q[0]?1u:0u;
        if(p==q)continue;
        for(std::size_t j=0;j<right.size();++j){
            w.node();
            const auto& u=right[j];const auto& v=right[(j+1)%right.size()];
            if(cross(p,q,u,w)!=0||cross(p,q,v,w)!=0)continue;
            if(std::max(std::min(p[axis],q[axis]),std::min(u[axis],v[axis]))<
                std::min(std::max(p[axis],q[axis]),std::max(u[axis],v[axis])))return true;
        }
    }
    return false;
}

bool ml_contains_patch(const MLInterfaceJoin& joint,const MLInterfacePiece& outer,const MLInterfacePiece& inner,Work& w){
    auto kept=patch_polygon(outer,joint,w);
    auto selected=patch_polygon(inner,joint,w);
    const auto twice=twice_area(selected,w);
    return twice>0&&twice_area(intersect(std::move(selected),kept,w),w)==twice;
}

GeometricFaceRef ml_coarse_support(const MLInterfaceJoin& joint,const std::vector<const MLInterfacePiece*>& pieces,
    std::size_t maximum_key,Work& w){
    require(!pieces.empty(),"ML_INTERFACE_MISSING","coarse logical group has no supporting pieces",joint);
    auto donor=pieces.front()->sides[0].donor.face();
    const auto original=donor.original_geometry();
    const auto* raw=original.piecewise_support();
    require(raw,"ML_INTERFACE_COARSE_TRIM_UNSUPPORTED","coarse selection requires its original C4 native donor",joint);
    const auto& scoped=PiecewiseGeometryAccess::get(*raw);
    const auto& owner=*scoped.owner;
    std::map<std::size_t,Q> covered;
    for(const auto* piece:pieces){
        w.node();
        require(piece->sides[0].donor.face().same_owner(donor)&&piece->geometry.native_support()&&piece->geometry.native_support()->shared_support(),
            "ML_INTERFACE_COARSE_TRIM_UNSUPPORTED","one logical face needs the same actual coarse donor and paired fine support",joint);
        const auto& paired=*piece->geometry.native_support()->shared_support();
        const auto coarse_side=piece->sides[0].donor_grid_sigma>0?0u:1u;
        const auto& selected=SharedGeometryAccess::get(paired);
        require(selected.owner->originals[coarse_side]==scoped.owner,"ML_INTERFACE_MATERIAL","paired group has a different actual coarse C4 support",joint);
        for(const auto& atom:paired.pieces()){
            w.node();
            const auto source_cell=atom.proof_domain().original_surface_cells[coarse_side];
            const auto address=owner.support.cells().at(source_cell).face;
            const auto original_atom=chart_polygon(owner.support.charts().at(address.chart),address.ordinal,joint,w);
            const auto patch=original_ring(atom,joint,w);
            const auto area=twice_area(patch,w);
            require(area==twice_area(intersect(patch,original_atom,w),w),"ML_INTERFACE_COVERAGE",
                "paired area escapes its original coarse C4 proof domain",joint);
            auto known=covered.find(source_cell);
            if(known==covered.end()){w.record();covered.emplace(source_cell,area);}
            else known->second=w.add(known->second,area);
        }
    }
    std::vector<std::size_t> selection;
    for(auto cell:scoped.record().cells){
        w.node();
        const auto found=covered.find(cell);
        if(found==covered.end())continue;
        const auto address=owner.support.cells().at(cell).face;
        const auto original_atom=chart_polygon(owner.support.charts().at(address.chart),address.ordinal,joint,w);
        require(twice_area(original_atom,w)==found->second,"ML_INTERFACE_COARSE_TRIM_UNSUPPORTED",
            "paired material roles cut through a single indivisible original coarse proof atom",joint);
        w.record();
        selection.push_back(cell);
    }
    require(selection.size()==covered.size(),"ML_INTERFACE_COVERAGE","paired group uses a C4 atom outside its exact coarse donor",joint);
    if(selection==scoped.record().cells)return original;
    try{
        auto finite=geometry_internal::restrict_box_face(*raw,selection,maximum_key,w);
        w.record(w.sum(finite.key().size(),4));
        auto key=finite.key();
        const auto& ref=BoundaryAccess::get(original);
        const auto id=PreparationFaceId{finite.ordinal()};
        return BoundaryAccess::face(std::make_shared<const PreparationFaceData>(nullptr,
            id,std::move(key),std::move(finite),ref.grid_face,ref.cell,std::nullopt,ref.definition_identity));
    }catch(const Failure& e){
        fail(e.diagnostic.code,e.diagnostic.message,joint.location+"/"+e.diagnostic.location);
    }
}

}

// 2026-12-02 21:01 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 22:00 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 22:41 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

namespace algoplasma::geometry::implicit {
const HierarchyFaceSupport::Data* HierarchyFaceSupport::local()const noexcept{
    if(const auto* own=std::get_if<Data>(&data_))return own;
    const auto* shared=std::get_if<Shared>(&data_);
    return shared&&*shared?std::get_if<Data>(&(*shared)->data_):nullptr;
}
const std::vector<ExactPhysicalPoint>* HierarchyFaceSupport::exact_polygon()const noexcept{
    const auto* data=local();
    return data&&data->polygon?&data->polygon->vertices:nullptr;
}
const std::string* HierarchyFaceSupport::exact_polygon_area()const noexcept{
    const auto* data=local();
    return data&&data->polygon?&data->polygon->area:nullptr;
}
const GeometricFaceRef* HierarchyFaceSupport::native_support()const noexcept{
    const auto* data=local();
    return data&&data->native?&*data->native:nullptr;
}
Result<FiniteFaceQuery> HierarchyFaceSupport::query(const ExactPhysicalPoint& point,const AnalysisBudget& budget)const{
    if(const auto* native=native_support())return native->query(point,budget);
    const auto* data=local();
    if(!data||!data->polygon||data->polygon->vertices.empty())
        return {std::nullopt,{{"ML_INTERFACE_SUPPORT","finite face support is unavailable","hierarchy face query"}}};
    return detail::finite_internal::public_query<FiniteFaceQuery>(point,budget,[&](const auto& xyz,auto& work){
        using namespace detail;
        geometry_internal::Ledger ledger(work);
        auto& w=ledger.w;
        const auto& polygon=*data->polygon;
        const auto axes=tangents(polygon.axis);
        const auto project=[&](const auto& p){return Point{p[axes[0]],p[axes[1]]};};
        const auto first=geometry_internal::derived_point(polygon.vertices.front(),w);
        FiniteFaceQuery out;
        out.state=GeometryQueryState::Complete;
        out.location=FacePointState::Outside;
        out.outside_scope=true;
        if(xyz[polygon.axis]!=first[polygon.axis])return success(std::move(out));
        const auto target=project(xyz);
        auto previous=project(first);
        std::optional<Point> boundary_direction;
        bool corner=false;
        for(std::size_t i=1;i<=polygon.vertices.size();++i){
            w.node();
            auto next=i==polygon.vertices.size()?project(first):project(geometry_internal::derived_point(polygon.vertices[i],w));
            const auto turn=cross(previous,next,target,w);
            if(turn<0)return success(std::move(out));
            if(turn==0){
                const Point edge{w.add(next[0],-previous[0]),w.add(next[1],-previous[1])};
                if(boundary_direction){
                    const Point origin{0,0};
                    corner|=cross(origin,*boundary_direction,edge,w)!=0;
                }else boundary_direction=edge;
            }
            previous=std::move(next);
        }
        out.outside_scope=false;
        out.boundary=boundary_direction.has_value();
        out.location=out.boundary?FacePointState::Boundary:FacePointState::Interior;
        out.lowest_atom_dimension=corner?0:out.boundary?1:2;
        return success(std::move(out));
    });
}
} // namespace algoplasma::geometry::implicit

// 2026-12-06 16:27 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-06 16:32 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 12:21 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
