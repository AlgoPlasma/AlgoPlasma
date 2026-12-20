// SPDX-License-Identifier: GPL-3.0-only
#include "hierarchy_ml_regular_detail.hpp"
#include "cartesian_cell_detail.hpp"
#include "implicit_logic_detail.hpp"
#include <algorithm>
#include <type_traits>

namespace algoplasma::geometry::implicit::detail {
namespace {
using geometry_internal::Q;
using geometry_internal::Work;
using Point=std::array<Q,2>;

std::array<std::size_t,2> axes_of(int normal)noexcept{
    std::array<std::size_t,2> axes{};
    for(int axis=0,local=0;axis<3;++axis)if(axis!=normal)axes[local++]=axis;
    return axes;
}
void require(bool condition,const char* code,const char* message,const MLInterfaceJoin& join){
    if(!condition)fail(code,message,join.location);
}
constexpr auto regular_unsupported="ML_INTERFACE_SUPPORT_UNSUPPORTED";

std::size_t strict_sign(Sign sign,const MLInterfaceJoin& join){
    require(sign==Sign::Negative||sign==Sign::Positive,regular_unsupported,
        "regular opening must select exactly one strict source sign",join);
    return sign==Sign::Positive;
}

struct NativePlanarComponent {
    const PlanarAreaSupport& area;
    const CheckedDefinition& definition;
    const PlanarData* ordinary;
    const SelectionData* selection;
    const std::vector<StratifiedCell>* strata;
    const void* partition_owner;
    Sign sign;
    bool requires_strict_rectangle=false;

    const void* component_owner()const noexcept{
        return selection?static_cast<const void*>(selection):partition_owner;
    }
    const auto& source()const noexcept{return area.traces().front().source;}
    const auto& trace()const noexcept{return area.traces().front().key;}
    const auto& fixed()const noexcept{return area.traces().front().fixed;}
    const auto& lower()const noexcept{return ordinary?ordinary->context->request.lower:area.lower();}
    const auto& upper()const noexcept{return ordinary?ordinary->context->request.upper:area.upper();}
    bool has_axis(int axis)const noexcept{
        return area.embedding()?area.embedding()->fixed_axis==axis:3-area.axes()[0]-area.axes()[1]==axis;
    }
};
NativePlanarComponent native_planar_component(const MLInterfaceJoin& join,const FiniteFacePieceRef& piece){
    const auto* area=piece.planar_area();
    require(area&&piece.face().piece_count()==1&&area->traces().size()==1,regular_unsupported,
        "regular joins need a complete native planar component of a single original source",join);
    const auto owned=AreaAccess::owned(*area);
    if(const auto* owner=std::get_if<std::shared_ptr<const PlanarData>>(&owned->owner)){
        const auto& proof=**owner;
        const auto& request=proof.context->request;
        require(proof.completeness==LineCompleteness::Complete&&proof.zero.empty()&&proof.unresolved.empty()&&
            area->component()<proof.regions.size()&&area->axes()==request.axes&&
            area->traces().front().source==request.source&&area->traces().front().fixed==request.fixed,
            regular_unsupported,"the complete native planar partition must have a strict selected region with no zero layer",join);
        return {*area,proof.context->definition,&proof,nullptr,nullptr,&proof,proof.regions[area->component()].sign};
    }
    const auto& selected=*std::get<std::shared_ptr<const SelectionData>>(owned->owner);
    require(selected.completeness==LineCompleteness::Complete&&area->component()<selected.components.size()&&
        selected.selector.nodes.size()==1&&selected.selector.root==0&&selected.selector.nodes.front().op==SelectorOp::Atom,
        regular_unsupported,"regular opening needs one complete strict original sign selection",join);
    const auto& atom=selected.selector.nodes.front();
    const auto& trace=area->traces().front();
    return std::visit([&](const auto& owner)->NativePlanarComponent{
        const auto& proof=*owner;
        // Complete native partitions certify the original domain on the closed rectangle.
        require(proof.completeness==LineCompleteness::Complete&&proof.planes.size()==1&&proof.analyses.size()==1&&
            proof.zero.empty()&&proof.request.axes==area->axes()&&proof.request.lower==area->lower()&&proof.request.upper==area->upper()&&
            proof.planes.front().analysis==0&&proof.planes.front().spec.key==trace.key&&atom.trace==trace.key&&
            proof.planes.front().spec.source==trace.source&&proof.planes.front().spec.fixed==trace.fixed&&
            proof.analyses.front().source==trace.source&&proof.analyses.front().fixed==trace.fixed,
            regular_unsupported,"regular opening needs its complete bounded original partition without a zero layer",join);
        constexpr bool rectangle_only=!std::is_same_v<typename std::decay_t<decltype(owner)>::element_type,const AlgebraicData>;
        return {*area,proof.definition,nullptr,&selected,&proof.strata,&proof,atom.sign,rectangle_only};
    },selected.base);
}

// The planar backends prove the original signed components and supply their
// point queries. The hierarchy checks which of them the actual host faces own.
template<class HasComponent,class VerifyAffine>
Sign check_native_components(const std::array<const FiniteFacePieceRef*,2>& representatives,
    const std::array<std::size_t,2>& supplied,HasComponent&& has_component,VerifyAffine&& verify_affine_cut,
    const MLInterfaceJoin& join,Work& w){
    const auto& primary=*(representatives[0]?representatives[0]:representatives[1]);
    const auto partition=native_planar_component(join,primary);
    std::array<bool,2> present{};
    auto whole=partition.sign;
    if(partition.ordinary){
        for(const auto& region:partition.ordinary->regions){
            w.node();
            const auto sign=strict_sign(region.sign,join);
            require(has_component(sign,region.id,nullptr),regular_unsupported,
                "the full native tile must expose one actual donor per connected strict-sign component",join);
            present[sign]=true;
        }
        whole=partition.ordinary->context->entire_sign;
    }else{
        for(const auto& stratum:*partition.strata){
            w.node();
            require(stratum.signs.size()==1&&stratum.signs.front().trace==partition.trace(),regular_unsupported,
                "each stratum of the native plane must carry the original source sign",join);
            const auto sign=stratum.signs.front().sign;
            if(sign!=whole)whole=Sign::Unresolved;
            if(stratum.request_interior&&stratum.dimension==2&&sign!=Sign::Zero)present[strict_sign(sign,join)]=true;
        }
        if(partition.requires_strict_rectangle&&
            (whole!=partition.sign||partition.selection->components.size()!=1)){
            // A nonconstant affine cut divides a rectangle into one convex strict
            // component per present sign. The actual selection still owns each one.
            require(present[0]&&present[1]&&supplied[0]==1&&supplied[1]==1&&verify_affine_cut(),regular_unsupported,
                "product and affine donors need a strict closed rectangle or a certified nonconstant affine split with one component per sign",join);
        }
        for(std::size_t sign=0;sign<2;++sign)if(representatives[sign]){
            const auto selected=native_planar_component(join,*representatives[sign]);
            const auto& components=selected.selection->components;
            require(components.size()==supplied[sign],regular_unsupported,
                "the full native tile must expose one donor per connected strict-sign component",join);
            for(const auto& component:components){
                w.node();
                require(has_component(sign,component.id,selected.component_owner()),regular_unsupported,
                    "all components of a sign must own the same actual strict selection",join);
            }
        }
    }
    require(present[0]==(representatives[0]!=nullptr)&&present[1]==(representatives[1]!=nullptr),regular_unsupported,
        "the actual donors must cover every present strict sign of the complete native tile",join);
    return whole;
}

bool repeated_sign(const NativePlanarComponent& parent,Work& w){
    if(parent.selection)return parent.selection->components.size()>1;
    const auto& regions=parent.ordinary->regions;
    if(regions.size()<=2)return regions.size()==2&&regions[0].sign==regions[1].sign;
    bool seen=false;
    for(const auto& region:regions){
        w.node();
        if(region.sign!=parent.sign)continue;
        if(seen)return true;
        seen=true;
    }
    return false;
}

std::size_t locate_parent_component(const MLInterfaceJoin& join,const NativePlanarComponent& parent,
    const FiniteFacePieceRef& child,Sign sign,RegularMLLocations& locations,Work& w){
    const auto parent_data=AreaAccess::owned(parent.area);
    const void* owner=parent.component_owner();
    const auto* area=child.planar_area();
    auto parent_cache=locations.components.find(owner);
    if(parent_cache!=locations.components.end()){
        const auto hit=parent_cache->second.find(area);
        if(hit!=parent_cache->second.end())return hit->second;
    }
    const auto face=child.face().original_geometry();
    const auto* patch=face.grid_patch();
    require(patch&&area&&area->traces().size()==1,regular_unsupported,
        "ambiguous parent requires a strict witness from the actual original child",join);
    const auto& witness=patch->witness();
    require(witness.certified&&witness.component==area->component()&&witness.signs.size()==1&&
        witness.signs.front().trace==area->traces().front().key&&witness.signs.front().sign==sign,
        regular_unsupported,"the native child lacks an interior witness of its own strict component",join);
    for(std::size_t a=0;a<2;++a){
        w.comparison();
        require(compare_parameters(area->lower()[a],witness.point[a])<0&&
            compare_parameters(witness.point[a],area->upper()[a])<0,regular_unsupported,
            "the native child witness must be strictly interior to its physical rectangle",join);
    }
    const auto check=[&](bool ok,const std::vector<Diagnostic>& diagnostics){
        if(w.work.failure){
            const auto& d=*w.work.failure;
            fail(d.code,d.message,d.location);
        }
        if(!ok&&!diagnostics.empty()){
            const auto& d=diagnostics.front();
            fail(d.code,d.message,join.location+"/"+d.location);
        }
        require(ok,regular_unsupported,"the certified child interior did not locate in a strict original parent component",join);
    };
    std::size_t selected=0;
    if(parent.ordinary){
        const auto partition=PlanarAccess::planar(std::get<std::shared_ptr<const PlanarData>>(parent_data->owner));
        const auto match=planar_query_with_work(partition,witness.point,w.work);
        const bool ok=match&&match.value->state==PlanarPointState::InteriorRegion&&match.value->dimension==2&&
            match.value->region&&*match.value->region<parent.ordinary->regions.size()&&
            parent.ordinary->regions[*match.value->region].sign==sign;
        check(ok,match?match.value->diagnostics:match.diagnostics);
        selected=parent.ordinary->regions[*match.value->region].id;
    }else{
        const auto selection=SelectionAccess::selection(std::get<std::shared_ptr<const SelectionData>>(parent_data->owner));
        const auto match=selection_query_with_work(selection,witness.point,w.work);
        const bool ok=match&&match.value->state==SelectionPointState::Interior&&match.value->dimension==2&&
            match.value->component&&*match.value->component<parent.selection->components.size()&&
            match.value->signs.size()==1&&match.value->signs.front().trace==parent.trace()&&match.value->signs.front().sign==sign;
        check(ok,match?match.value->diagnostics:match.diagnostics);
        selected=parent.selection->components[*match.value->component].id;
    }
    if(parent_cache==locations.components.end()){
        w.record();
        parent_cache=locations.components.try_emplace(owner).first;
    }
    w.record();
    parent_cache->second.emplace(area,selected);
    return selected;
}

std::optional<std::array<Q,3>> regular_affine(const NativePlanarComponent& native,Work& w){
    AffineRequest request;
    request.axes=native.area.axes();
    request.lower=native.lower();
    request.upper=native.upper();
    request.budget=w.work.budget;
    try{
        const auto result=prove_affine(native.definition,request,{{"regular ML seam"},native.source(),native.fixed(),"actual common plane"});
        return std::array<Q,3>{w.derived(result.coefficients[0]),w.derived(result.coefficients[1]),w.derived(result.coefficients[2])};
    }catch(const Failure& error){
        if(w.work.failure||(error.diagnostic.code!="AFFINE_PROOF_UNSUPPORTED"&&
            (native.ordinary||error.diagnostic.code!="AFFINE_ORIGINAL_DOMAIN")))throw;
        return std::nullopt;
    }
}

// Actual host ownership and coverage are checked independently of the backend.
struct RegularDonor {
    NativePlanarComponent partition;
    const CellKey* cell;
};

RegularDonor regular_donor(const CheckedDefinition& definition,const MLInterfaceJoin& join,
    const MLInterfaceDonor& donor,const std::array<Point,2>& rectangle,Work& w){
    w.node();
    const auto finite=donor.side.donor.face();
    const auto& face=FiniteAccess::geometry(finite);
    const auto* patch=face.grid_patch();
    require(patch,regular_unsupported,"regular opening must retain its actual native grid patch",join);
    const auto native=native_planar_component(join,donor.side.donor);
    const auto& area=native.area;
    require(&SupportAccess::definition(native.definition)==&SupportAccess::definition(definition),
        "ML_INTERFACE_MATERIAL","native planar donor must retain the same original checked definition",join);
    const auto axes=axes_of(join.axis);
    const std::array<int,2> chart_axes{static_cast<int>(axes[0]),static_cast<int>(axes[1])};
    const auto& chart=patch->chart();
    require(native.has_axis(join.axis)&&area.axes()==chart_axes&&chart.normal_axis==join.axis&&chart.axes==chart_axes&&
        (!area.embedding()||finite_internal::native_decimal(area.embedding()->fixed,w)==join.plane)&&
        finite_internal::native_decimal(native.fixed(),w)==join.plane&&finite_internal::native_decimal(chart.fixed,w)==join.plane,
        "ML_INTERFACE_PLANE","native area and its original chart must lie in the same physical host plane",join);
    for(std::size_t a=0;a<2;++a){
        w.comparison();
        require(finite_internal::native_decimal(native.lower()[a],w)==rectangle[0][a]&&finite_internal::native_decimal(native.upper()[a],w)==rectangle[1][a]&&
            finite_internal::native_decimal(area.lower()[a],w)==rectangle[0][a]&&finite_internal::native_decimal(area.upper()[a],w)==rectangle[1][a],
            "ML_INTERFACE_BOUNDS","native signed partition must cover the full actual donor grid rectangle",join);
    }
    const auto sigma=donor.side.donor_grid_sigma;
    require((sigma==1||sigma==-1)&&donor.side.sigma==sigma,"ML_INTERFACE_DIRECTION",
        "native regular donor must retain its physical signed occurrence",join);
    const auto slot=sigma>0?0u:1u;
    const auto& region=patch->sides()[slot];
    const auto* original=donor.original_volume?donor.original_volume->single_cell_support():nullptr;
    const auto* key=face.grid_face();
    const auto sign=native.sign;
    const auto volume=original?CellAccess::owned(*original):nullptr;
    require(region.kind==FaceSideKind::Region&&region.cell&&region.region&&region.volume&&original&&
        patch->sides()[1-slot].kind==FaceSideKind::Exterior&&region.grid_sigma==sigma&&region.sign==sign&&
        original->sign()==sign&&original->id()==*region.region&&region.volume->id()==*region.region&&
        volume==CellAccess::owned(*region.volume)&&original->request().source==native.source()&&
        &SupportAccess::definition(volume->definition)==&SupportAccess::definition(definition),
        "ML_INTERFACE_FRAGMENT","native regular region must be bound to the exact inward volume and sign",join);
    const auto& scope=donor.original_volume->scope();
    const auto& cell=scope.cell;
    require(scope.coordinates==Coordinates::XYZ&&key&&key->axis==join.axis&&key->grid==cell.grid&&key->version==cell.version&&
        ml_same_layer(key->layer,cell.layer)&&region.cell->grid==cell.grid&&region.cell->version==cell.version&&
        ml_same_layer(region.cell->layer,cell.layer)&&region.cell->index==cell.index&&
        key->fixed_index==cell.index[join.axis]+(sigma>0)&&
        key->tangent_index[0]==cell.index[axes[0]]&&key->tangent_index[1]==cell.index[axes[1]]&&
        finite_internal::native_decimal((sigma>0?scope.upper:scope.lower)[join.axis],w)==join.plane,
        "ML_INTERFACE_FRAGMENT","native regular occurrence must belong to its actual host cell and face",join);
    for(std::size_t a=0;a<2;++a){
        w.comparison();
        require(finite_internal::native_decimal(scope.lower[axes[a]],w)==rectangle[0][a]&&finite_internal::native_decimal(scope.upper[axes[a]],w)==rectangle[1][a],
            "ML_INTERFACE_BOUNDS","inward volume does not occupy the declared host tangent cell",join);
    }
    return {native,&cell};
}

struct RegularTile {
    std::array<const MLInterfaceDonor*,2> donors{};
    std::array<std::map<std::size_t,const MLInterfaceDonor*>,2> additional{};
    const void* owner=nullptr;
    std::array<Point,2> bounds;
    Sign whole_sign=Sign::Unresolved;
};

void register_regular_donor(RegularTile& tile,const MLInterfaceDonor& donor,const RegularDonor& native,
    const std::array<MaterialId,2>& materials,const SourceId& source,const MLInterfaceJoin& join,Work& w){
    const auto& partition=native.partition;
    const auto sign=strict_sign(partition.sign,join);
    require(partition.source()==source&&(!tile.owner||tile.owner==partition.partition_owner),regular_unsupported,
        "native donors on one tile need the same complete original planar partition",join);
    require(donor.material==materials[sign],"ML_INTERFACE_MATERIAL",
        "native regular face sign disagrees with the original material rule and actual volume",join);
    auto& first=tile.donors[sign];
    if(first){
        const auto component=donor.side.donor.planar_area()->component();
        require(component!=first->side.donor.planar_area()->component(),"ML_INTERFACE_COVERAGE",
            "one native planar component cannot supply multiple donor occurrences",join);
        w.record();
        require(tile.additional[sign].emplace(component,&donor).second,"ML_INTERFACE_COVERAGE",
            "one native planar component cannot supply multiple donor occurrences",join);
    }else first=&donor;
    if(!tile.owner){
        tile.owner=partition.partition_owner;
    }
}

const MLInterfaceDonor* component_donor(const RegularTile& tile,std::size_t sign,std::size_t component){
    const auto* first=tile.donors[sign];
    if(first&&first->side.donor.planar_area()->component()==component)return first;
    const auto found=tile.additional[sign].find(component);
    return found==tile.additional[sign].end()?nullptr:found->second;
}

template<class VerifyAffine>
void complete_regular_tile(RegularTile& tile,VerifyAffine&& verify_affine_cut,const MLInterfaceJoin& join,Work& w){
    std::array<const FiniteFacePieceRef*,2> representatives{};
    std::array<std::size_t,2> supplied{};
    for(std::size_t sign=0;sign<2;++sign)if(tile.donors[sign]){
        representatives[sign]=&tile.donors[sign]->side.donor;
        supplied[sign]=1+tile.additional[sign].size();
    }
    const auto has_component=[&](std::size_t sign,std::size_t row,const void* selection){
        const auto* donor=component_donor(tile,sign,row);
        return donor&&(!selection||native_planar_component(join,donor->side.donor).component_owner()==selection);
    };
    tile.whole_sign=check_native_components(representatives,supplied,has_component,verify_affine_cut,join,w);
}

} // namespace

MLFineTiling ml_fine_tiling(const MLInterfaceJoin& join,const MLGrid& fine,
    const MLInterfaceRectangle* fine_rectangle,Work& w){
    const auto axes=axes_of(join.axis);
    MLFineTiling result;
    for(std::size_t a=0;a<2;++a){
        const auto axis=axes[a];
        const auto& bounds=fine_rectangle?*fine_rectangle:join.rectangle;
        if(fine_rectangle){
            w.comparison();w.comparison();
            require(join.rectangle[0][a]<=bounds[0][a]&&bounds[1][a]<=join.rectangle[1][a],
                "ML_INTERFACE_BOUNDS","descendant tile must stay inside the actual coarse donor",join);
        }
        const auto find=[&](const Q& bound){
            const auto& knots=fine.exact_edges[axis];
            const auto it=std::lower_bound(knots.begin(),knots.end(),bound,[&](const auto& left,const auto& right){
                w.comparison();return left<right;
            });
            require(it!=knots.end()&&*it==bound,"ML_INTERFACE_BOUNDS",
                "actual parent tangent bounds must match original nested fine grid edges",join);
            return fine.range.lower[axis]+static_cast<std::int64_t>(it-knots.begin());
        };
        auto& side=result.indices[a];
        side={find(bounds[0][a]),find(bounds[1][a])};
        require(side.first<side.second,"ML_INTERFACE_BOUNDS","physical face needs positive tangential extent",join);
        result.count=w.product(result.count,static_cast<std::size_t>(side.second-side.first));
    }
    return result;
}
MLInterfaceRectangle ml_fine_rectangle(const MLInterfaceJoin& join,const MLGrid& fine,const MLFineTiling& tiling,
    const MLInterfaceDonor& donor){
    const auto axes=axes_of(join.axis);
    const auto* key=donor.side.donor.face().grid_face();
    require(key&&key->grid==fine.declaration->id&&key->version==fine.declaration->version&&key->axis==join.axis&&
        donor.side.sigma==-join.coarse.front().side.sigma,"ML_INTERFACE_DIRECTION",
        "regular fine donors must use the actual opposite host face and outward grid sign",join);
    require(fine.range.lower[join.axis]<=key->fixed_index&&key->fixed_index<=fine.range.upper[join.axis]&&
        fine.edge(join.axis,key->fixed_index)==join.plane,"ML_INTERFACE_PLANE",
        "native regular fine occurrence must use the actual interface knot index",join);
    std::array<Point,2> rectangle;
    for(std::size_t a=0;a<2;++a){
        const auto k=key->tangent_index[a];
        require(tiling.indices[a].first<=k&&k<tiling.indices[a].second,"ML_INTERFACE_BOUNDS",
            "actual regular fine donor lies outside the coarse tangential face",join);
        rectangle[0][a]=fine.edge(axes[a],k);
        rectangle[1][a]=fine.edge(axes[a],k+1);
    }
    return rectangle;
}

bool has_regular_ml_donors(const MLInterfaceJoin& join)noexcept{
    if(join.coarse.empty())return false;
    const auto geometry=join.coarse.front().side.donor.face().original_geometry();
    return geometry.grid_patch()||ordered_ml_face(geometry);
}

bool regular_ml_contains_patch(const MLInterfaceJoin& joint,const MLInterfacePiece& parent,
    const MLInterfacePiece& child,RegularMLLocations& locations,Work& w){
    if(ordered_ml_face(FiniteAccess::geometry(parent.sides[1].donor.face())))
        return ordered_ml_contains_patch(joint,parent,child,w);
    const auto partition=[&](const MLInterfacePiece& piece){
        const auto& donor=piece.sides[1].donor;
        const auto* native=piece.geometry.native_support();
        require(native&&native->grid_patch()&&native->finite_support().same_owner(donor.face()),
            regular_unsupported,"a signed contact must own its full native fine donor",joint);
        return native_planar_component(joint,donor);
    };
    const auto p=partition(parent),c=partition(child);
    if(p.sign!=c.sign)return false;
    require(&SupportAccess::definition(p.definition)==&SupportAccess::definition(c.definition)&&
        p.source()==c.source()&&p.area.axes()==c.area.axes()&&p.has_axis(joint.axis)&&c.has_axis(joint.axis)&&
        finite_internal::native_decimal(p.fixed(),w)==joint.plane&&finite_internal::native_decimal(c.fixed(),w)==joint.plane,
        "ML_INTERFACE_COVERAGE","a regular ancestor must use the same original planar restriction",joint);
    for(std::size_t a=0;a<2;++a){
        w.comparison();
        if(finite_internal::native_decimal(c.lower()[a],w)<finite_internal::native_decimal(p.lower()[a],w)||
            finite_internal::native_decimal(c.upper()[a],w)>finite_internal::native_decimal(p.upper()[a],w))return false;
    }
    // Continuity and the same original restriction put the complete connected
    // child open set into one strict parent component. Its stored interior
    // witness selects that component only when the original sign is ambiguous.
    return !repeated_sign(p,w)||locate_parent_component(joint,p,child.sides[1].donor,c.sign,locations,w)==p.area.component();
}

std::vector<MLInterfacePiece> join_regular_ml_interface(const CheckedDefinition& definition,const MLInterfaceJoin& join,
    const MLGrid& fine,std::size_t maximum_pieces,Work& w,const MLInterfaceRectangle* fine_rectangle){
    require(join.axis>=0&&join.axis<3&&!join.coarse.empty()&&!join.fine.empty(),"ML_INTERFACE_MISSING",
        "a physical regular interface needs both actual host sides",join);
    require(join.fine.size()<=maximum_pieces,"ML_INTERFACE_BUDGET",
        "complete fine regular openings exceed the available common piece quota",join);
    if(ordered_ml_face(FiniteAccess::geometry(join.coarse.front().side.donor.face())))
        return join_ordered_ml_interface(definition,join,fine,w,fine_rectangle);
    RegularTile coarse;
    const auto first=regular_donor(definition,join,join.coarse.front(),join.rectangle,w);
    const auto& source=first.partition.source();
    const auto material_for=[&](Sign sign){
        const auto material=interpret_with_work(definition,{{source,sign,Domain::Valid,{}}},w.work);
        if(w.work.failure){
            const auto& d=*w.work.failure;
            fail(d.code,d.message,d.location);
        }
        if(!material&&!material.diagnostics.empty()){
            const auto& d=material.diagnostics.front();
            fail(d.code,d.message,d.location);
        }
        require(material&&material.value->complete&&material.value->query.state==MaterialState::Interior&&material.value->query.material,
            regular_unsupported,"both strict source signs need complete unambiguous original material rules",join);
        return *material.value->query.material;
    };
    const std::array<MaterialId,2> materials{material_for(Sign::Negative),material_for(Sign::Positive)};
    require(materials[0]!=materials[1],regular_unsupported,
        "a regular ordinary interface needs distinct sign regions and unique original materials",join);
    register_regular_donor(coarse,join.coarse.front(),first,materials,source,join,w);
    for(std::size_t i=1;i<join.coarse.size();++i){
        const auto& donor=join.coarse[i];
        auto current=regular_donor(definition,join,donor,join.rectangle,w);
        require(current.cell->grid==first.cell->grid&&current.cell->version==first.cell->version&&
            ml_same_layer(current.cell->layer,first.cell->layer)&&current.cell->index==first.cell->index&&
            donor.side.sigma==join.coarse.front().side.sigma,
            "ML_INTERFACE_DIRECTION","one regular coarse host cell must own all actual coarse openings",join);
        register_regular_donor(coarse,donor,current,materials,source,join,w);
    }
    std::optional<std::array<Q,3>> affine;
    bool affine_checked=false;
    const auto verify_affine=[&]{
        if(affine_checked)return;
        affine=regular_affine(first.partition,w);
        affine_checked=true;
    };
    const auto verify_affine_cut=[&]{
        verify_affine();
        return affine&&((*affine)[0]!=0||(*affine)[1]!=0);
    };
    complete_regular_tile(coarse,verify_affine_cut,join,w);
    const auto tiling=ml_fine_tiling(join,fine,fine_rectangle,w);
    std::map<std::array<std::int64_t,2>,RegularTile> tiles;
    for(const auto& donor:join.fine){
        w.node();
        const auto* key=donor.side.donor.face().grid_face();
        auto rectangle=ml_fine_rectangle(join,fine,tiling,donor);
        const auto native=regular_donor(definition,join,donor,rectangle,w);
        auto tile=tiles.find(key->tangent_index);
        if(tile==tiles.end()){
            w.record();
            tile=tiles.emplace(key->tangent_index,RegularTile{{},{},nullptr,std::move(rectangle)}).first;
        }
        register_regular_donor(tile->second,donor,native,materials,source,join,w);
    }
    require(tiles.size()==tiling.count,"ML_INTERFACE_COVERAGE","actual fine grid rectangles must tile the whole coarse face once",join);
    if(first.partition.ordinary)verify_affine();
    // A fine tile can require the parent affine proof. Resolve admission for
    // every tile before choosing the representation of any published support.
    for(auto& entry:tiles)complete_regular_tile(entry.second,verify_affine_cut,join,w);
    const auto coefficients=std::move(affine);
    std::vector<MLInterfacePiece> result;
    RegularMLLocations locations;
    std::array<bool,2> supplied{};
    std::set<const MLInterfaceDonor*> supplied_additional;
    const auto publish=[&](const RegularTile& tile,const MLInterfaceDonor& right,std::size_t sign){
        const auto polarity=sign==0?Sign::Negative:Sign::Positive;
        const auto* left=coarse.donors[sign];
        if(!coarse.additional[sign].empty()){
            const auto component=locate_parent_component(join,native_planar_component(join,left->side.donor),right.side.donor,polarity,locations,w);
            left=component_donor(coarse,sign,component);
        }
        require(left,"ML_INTERFACE_COVERAGE","a strict fine sign opening must have its actual containing coarse component",join);
        if(left==coarse.donors[sign])supplied[sign]=true;
        else if(supplied_additional.find(left)==supplied_additional.end()){
            w.record();
            supplied_additional.insert(left);
        }
        const auto native=right.side.donor.face().original_geometry();
        w.record();
        const bool whole=tile.whole_sign==polarity;
        auto support=whole||coefficients?ml_regular_polygon_support(join,native,tile.bounds,whole?std::nullopt:coefficients,sign==1,w):
            HierarchyFaceSupportAccess::native(native);
        result.push_back({{left->side,right.side},std::move(support)});
    };
    for(const auto& [index,tile]:tiles){
        (void)index;
        for(std::size_t sign=0;sign<2;++sign){
            if(const auto* right=tile.donors[sign])publish(tile,*right,sign);
            for(const auto& [component,right]:tile.additional[sign]){
                (void)component;
                w.node();
                publish(tile,*right,sign);
            }
        }
    }
    for(std::size_t sign=0;!fine_rectangle&&sign<2;++sign){
        require(!coarse.donors[sign]||supplied[sign],"ML_INTERFACE_COVERAGE",
            "an actual coarse regular component lacks finite fine contributions",join);
        for(const auto& [component,donor]:coarse.additional[sign]){
            (void)component;
            w.node();
            require(supplied_additional.count(donor),"ML_INTERFACE_COVERAGE",
                "an actual coarse regular component lacks finite fine contributions",join);
        }
    }
    return result;
}

} // namespace algoplasma::geometry::implicit::detail

// 2026-12-06 16:32 +08:00 | Kunpeng Zhong | create (Codex-assisted)

// 2026-12-06 17:17 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-06 17:40 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-06 17:48 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-06 17:52 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-06 17:59 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-11 18:01 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-11 18:06 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-11 18:09 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 12:21 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 01:11 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 01:15 +0800 | Kunpeng Zhong | edit (Codex-assisted)
