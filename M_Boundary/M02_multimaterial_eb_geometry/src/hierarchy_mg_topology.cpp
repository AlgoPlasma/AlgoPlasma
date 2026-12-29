// SPDX-License-Identifier: GPL-3.0-only
#include "hierarchy_components.hpp"
#include "hierarchy_ml_detail.hpp"
#include "cylindrical_grid_detail.hpp"
#include "cylindrical_public_detail.hpp"
#include "scoped_mpfr_detail.hpp"
#include <cmath>
#include <limits>

namespace algoplasma::geometry::implicit::detail {
namespace {
using Index=HierarchyIndex;
using geometry_internal::Q;
using geometry_internal::Work;
using Face=::algoplasma::geometry::implicit::HierarchyFaceRecord;
constexpr const char* location="MG geometry";

void require(bool yes,const char* code,const char* reason,const std::string& where=location) {
    if(!yes)fail(code,reason,where);
}

template<class T>
T checked(Result<T> result) {
    if(!result){
        const auto& d=result.diagnostics.front();
        fail(d.code,d.message,d.location);
    }
    return std::move(*result.value);
}

Q knot(const std::string& token,Work& w) {
    w.record(1+token.size());
    const auto value=original_rational(token,4096);
    Q exact;
    mpq_set(exact.mpq(),value.get_mp());
    w.record(1+Work::number_bits(exact)/64);
    return exact;
}

struct Grid {
    GridCellRange range;
    std::array<std::size_t,3> shape;
    std::array<std::vector<Q>,3> edges;
    std::size_t cells=0;
};

Grid grid_description(const CartesianGrid3& grid,std::size_t maximum_cells,Work& w,bool source_allocation=false) {
    require(!grid.id.empty()&&!grid.version.empty()&&grid.id.size()<=256&&grid.version.size()<=256,
        "MG_GRID_ID","physical Cartesian layout needs bounded nonempty grid and background versions",grid.id);
    require(!grid.periodic&&(!grid.halo||source_allocation),"MG_GRID_SCOPE","this MG step requires a complete finite Cartesian layer",grid.id);
    Grid result{{grid.first_cell,{}},{},{},1};
    for(std::size_t a=0;a<3;++a){
        const auto& axis=grid.edges[a];
        require(axis.size()>=2,"MG_GRID_EDGES","each physical axis needs two or more original edges",grid.id);
        const auto size=axis.size()-1;
        require(size<=maximum_cells/result.cells,"MG_CELL_BUDGET","physical tensor cell layout exceeds its capacity",grid.id);
        result.cells*=size;
        const auto max=std::numeric_limits<std::int64_t>::max();
        require(size<=static_cast<std::size_t>(max)&&grid.first_cell[a]<=max-static_cast<std::int64_t>(size),
            "MG_GRID_INDEX","physical axis indices exceed the signed key domain",grid.id);
        result.range.upper[a]=grid.first_cell[a]+static_cast<std::int64_t>(size);
        result.shape[a]=size;
        auto& exact=result.edges[a];
        charge_record(axis.size());
        exact.reserve(axis.size());
        for(const auto& token:axis){
            charge_node();
            auto edge=knot(token,w);
            require(exact.empty()||exact.back()<edge,"MG_GRID_ORDER","original edges must increase exactly",grid.id);
            exact.push_back(std::move(edge));
        }
    }
    return result;
}

GridCellRange cylindrical_range(const CylindricalGrid& grid){
    GridCellRange range{grid.request.first_cell,{}};
    for(std::size_t a=0;a<3;++a)range.upper[a]=range.lower[a]+static_cast<std::int64_t>(grid.shape[a]);
    return range;
}
std::string level_cell_location(const HierarchyLevelData& source,const Index& index){
    if(!source.cylindrical)return hierarchy_cell_location(source.grid,index);
    const auto& root=source.cylindrical->request;
    return cell_address({root.id,root.version,root.layer,index});
}
void require_complete_cells(const HierarchyLevelData& source,const GridCellRange& range,std::size_t cells,
    const CylindricalGridRequest* original_host=nullptr) {
    if(source.cell_rows.size()==cells)return;
    visit_ml_cells(range,[&](const auto& cell){
        if(!source.cell_rows.count(cell))fail("MG_CHILD_MISSING","previous geometry lacks this effective source cell",
            original_host?cell_address({original_host->id,original_host->version,original_host->layer,cell}):level_cell_location(source,cell));
    });
    fail("MG_CHILD_SCOPE","previous geometry contains extra cells outside its declared layout",
        source.cylindrical?source.cylindrical->request.id:source.grid.id);
}

const CartesianGrid3& original_grid(const ImplicitTopologySnapshot& graph) {
    if(const auto* material=graph.material_build_request())return material->grid;
    if(const auto* implicit=graph.current_build_request())return implicit->boundary.preparation.faces.grid;
    fail("MG_SOURCE_BACKEND","source has no owned complete Cartesian grid descriptor",location);
}

template<class DescribeAxis>
std::shared_ptr<const std::string> step_identity(const HierarchyLevel& previous,std::string_view layout,
    const std::string& target_id,const std::string& target_version,LayerKey layer,const Index& first_cell,
    const MGCoarseningOptions& options,const DescribeAxis& describe_axis) {
    std::string identity;
    const auto put=[&](std::string_view token){
        const auto prefix=std::to_string(token.size());
        const auto remaining=options.limits.maximum_identity_characters-identity.size();
        require(prefix.size()+1<=remaining&&token.size()<=remaining-prefix.size()-1,
            "MG_IDENTITY_BUDGET","step identity exceeds its character quota",target_id);
        charge_record(prefix.size()+1+token.size());
        identity+=prefix;
        identity+=':';
        identity+=token;
    };
    put(layout);
    put(previous.identity_key());
    put(target_id);
    put(target_version);
    put(options.version);
    put(std::to_string(layer.ml));
    put(std::to_string(layer.mg));
    for(std::size_t a=0;a<3;++a){
        put(std::to_string(first_cell[a]));
        put(std::to_string(options.ratio[a]));
        describe_axis(a,put);
    }
    charge_record();
    return std::make_shared<const std::string>(std::move(identity));
}

void copy_grid(HierarchyLevelData& out,const CartesianGrid3& grid) {
    charge_record(grid.id.size()+grid.version.size()+1);
    for(const auto& axis:grid.edges)for(const auto& token:axis){charge_node();charge_record(1+token.size());}
    out.grid=grid;
}

bool same_cell_site(const CellKey& actual,const CartesianGrid3& wanted) {
    return actual.grid==wanted.id&&actual.version==wanted.version&&ml_same_layer(actual.layer,wanted.layer);
}

HierarchyFragmentId add_fragment(HierarchyLevelData& level,std::size_t cell,const MaterialId& material) {
    const auto id=ImplicitTopologyAccess::id<HierarchyFragmentTag>(level.identity,level.fragments.size());
    charge_record(3+material.value.size());
    level.cells[cell].fragments.push_back(id);
    level.fragments.push_back({id,cell,material,{},{},{}});
    return id;
}

std::size_t add_cell(HierarchyLevelData& level,const CellKey& key) {
    const auto row=level.cells.size();
    charge_record(key.grid.size()+key.version.size()+2);
    if(!level.cell_rows.emplace(key.index,row).second)
        fail("MG_CHILD_DUPLICATE","physical cell site appears twice",
            level.cylindrical?cell_address(key):hierarchy_cell_location(level.grid,key.index));
    level.cells.push_back({key,false,{}});
    return row;
}
std::size_t add_cartesian_cell(HierarchyLevelData& level,const Index& index) {
    return add_cell(level,{level.grid.id,level.grid.version,level.grid.layer,index});
}

void add_face(HierarchyLevelData& level,Face face,bool contact=false) {
    for(const auto& side:face.sides)if(side.fragment&&(!contact||ml_same_layer(*side.layer,level.physical_layer()))){
        charge_record();
        level.fragments.at(side.fragment->ordinal()).faces.push_back(level.faces.size());
    }
    charge_record(4);
    level.faces.push_back(std::move(face));
}

void check_face(const Face& face,const HierarchyLevelData& level,bool contact=false) {
    require(face.geometry.finite_support().piece_count()>0,"MG_FACE_SUPPORT","physical source face has no finite support",face.geometry.key());
    unsigned bound=0,local=0;
    for(const auto& side:face.sides){
        if(!side.fragment)continue;
        ++bound;
        const auto owned=side.layer&&ml_same_layer(*side.layer,level.physical_layer());
        local+=owned;
        require(side.fragment->namespace_key()&&(owned?
            *side.fragment->namespace_key()==*level.identity&&side.fragment->ordinal()<level.fragments.size():
            contact&&side.layer&&*side.fragment->namespace_key()!=*level.identity),
            "MG_SOURCE_OPEN_LAYER","source face requires two actual same-layer owners at an interior opening",face.geometry.key());
        require(side.sigma==1||side.sigma==-1,"MG_FACE_DIRECTION","owned face side has no valid outward incidence",face.geometry.key());
    }
    const auto expected=face.role==FaceRole::PhysicalExterior?1u:2u;
    require(bound==expected&&(!contact||local==1),"MG_SOURCE_OPEN_LAYER",
        "source face is missing an actual owner of its declared physical role",face.geometry.key());
    if(bound==2)require(face.sides[0].sigma==-face.sides[1].sigma,
        "MG_FACE_DIRECTION","two-sided physical face requires opposing outward incidence",face.geometry.key());
}

bool fine_crop_contact(const Face& face,const HierarchyLevelData& level){
    if(!face.ml_interface||face.role!=FaceRole::OrdinaryChannel||!level.cylindrical||!level.cylindrical_root)return false;
    const auto* carrier=face.geometry.grid_face();
    const auto* finite=cylindrical_face(face.geometry);
    constexpr auto r=static_cast<int>(CylindricalAxis::Radial),z=static_cast<int>(CylindricalAxis::Axial);
    if(!carrier||!finite||(carrier->axis!=r&&carrier->axis!=z)||face.direction.axis!=carrier->axis)return false;
    const auto& host=*level.cylindrical_root;
    const auto& raw=cylindrical_host_grid(*finite->owner);
    const auto physical=level.physical_layer();
    if(carrier->grid!=host.request.id||carrier->version!=host.request.version||carrier->layer.ml!=physical.ml||
       raw.request.id!=host.request.id||raw.request.version!=host.request.version||
       !ml_same_layer(raw.request.layer,host.request.layer))return false;
    // A finite donor can be cut directly on the active band. Its local
    // ordinal is relative to that band, whereas the grid key is absolute.
    // Verify that the tangents still belong to the original host.
    for(int axis=0;axis<3;++axis)if(axis!=carrier->axis&&
        (raw.shape[axis]!=host.shape[axis]||raw.request.first_cell[axis]!=host.request.first_cell[axis]))return false;
    // A join with a real fine-host carrier may bound the effective fine
    // rectangle. Its already registered other occurrence stays in the coarser ML.
    const auto& sides=face.sides;
    if(!sides[0].layer||!sides[1].layer)return false;
    const auto local=ml_same_layer(*sides[0].layer,physical)?0u:1u;
    const auto& other=*sides[1-local].layer;
    if(!ml_same_layer(*sides[local].layer,physical)||other.mg!=0||other.ml>=physical.ml||physical.ml-other.ml!=1)return false;
    const auto& cut=carrier->axis==r?level.cylindrical->radial_edges:level.cylindrical->axial_edges;
    const auto& bounds=carrier->axis==r?host.radial_edges:host.axial_edges;
    const auto& native=carrier->axis==r?raw.radial_edges:raw.axial_edges;
    const auto first=host.request.first_cell[carrier->axis];
    if(carrier->fixed_index<=first||carrier->fixed_index>=first+static_cast<std::int64_t>(host.shape[carrier->axis]))return false;
    const auto knot=static_cast<std::size_t>(carrier->fixed_index-first);
    const auto origin=raw.request.first_cell[carrier->axis];
    if(origin<first||origin>carrier->fixed_index)return false;
    const auto offset=static_cast<std::size_t>(origin-first);
    if(offset>host.shape[carrier->axis]||raw.shape[carrier->axis]>host.shape[carrier->axis]-offset||
       knot-offset>=native.size())return false;
    if(origin!=first||native.size()!=bounds.size()){
        charge_comparison();charge_comparison();
        if(native.front()!=cut.front()||native.back()!=cut.back())return false;
    }
    charge_comparison();charge_comparison();
    return native[knot-offset]==bounds[knot]&&((sides[local].sigma==1&&bounds[knot]==cut.back())||
        (sides[local].sigma==-1&&bounds[knot]==cut.front()));
}

class BaseBuilder {
public:
    BaseBuilder(const ImplicitTopologySnapshot& source,Work& w):source_(source),w_(w),
        data_(std::make_shared<HierarchyLevelData>()) {}
    HierarchyLevel run(){return HierarchyTopologyAccess::level(register_base());}

    std::shared_ptr<HierarchyLevelData> run_for_ml(const CartesianGrid3& physical,const MaterialTopologyLimits& limits,bool sparse){
        const auto& native=original_grid(source_);
        require(native.id==physical.id&&native.version==physical.version&&native.first_cell==physical.first_cell&&
            native.edges==physical.edges&&native.layer.mg==0&&physical.layer.mg==0,
            "ML_STACK_OWNER","the native snapshot must own the same signed physical source window",physical.id);
        const auto rank=std::to_string(physical.layer.ml);
        auto id=checked_key({"Cartesian ML effective original v1",source_.identity_key(),rank},limits.maximum_identity_characters);
        charge_record(id.size()+1);
        data_->identity=std::make_shared<const std::string>(std::move(id));
        return register_base(&physical,sparse);
    }
private:
    std::shared_ptr<HierarchyLevelData> register_base(const CartesianGrid3* physical=nullptr,bool sparse=false){
        const auto& input=*ImplicitTopologyAccess::get(source_).input;
        if(!data_->identity)data_->identity=input.identity;
        if(const auto* cylinder=std::get_if<CylindricalTopologyBackend>(&input.backend)){
            const auto& host=cylindrical_host_grid(*cylinder->geometry);
            data_->cylindrical=std::shared_ptr<const CylindricalGrid>(cylinder->geometry,&host);
            data_->cylindrical_root=data_->cylindrical;
            data_->cylindrical_material_axis=cylindrical_material_axis(*cylinder->geometry);
            register_cylindrical(*cylinder,host);
        }else register_cartesian(physical,sparse);
        register_faces();
        data_->used=w_.work.used;
        return std::move(data_);
    }
    const ImplicitTopologySnapshot& source_;
    Work& w_;
    std::shared_ptr<HierarchyLevelData> data_;

    void register_fragment(const ImplicitFragmentRecord& body,const Index& index){
        const auto id=add_fragment(*data_,data_->cell_rows.at(index),body.material);
        require(id.ordinal()==body.id.ordinal(),"MG_FRAGMENT_INDEX","source fragment table is inconsistent with its actual ordinals");
        charge_record();
        data_->fragments.back().roots.push_back({body.id,body.volume});
    }
    void register_cartesian(const CartesianGrid3* physical,bool sparse){
        const auto& layout=original_grid(source_);
        require(layout.layer.mg==0,"MG_BASE_LAYER","base registration requires an actual MG0 source",layout.id);
        copy_grid(*data_,physical?*physical:layout);
        const auto shape=grid_description(layout,std::numeric_limits<std::size_t>::max(),w_);
        for(const auto& cell:source_.cells()){
            charge_node();
            require(same_cell_site(cell.cell,layout)&&ml_contains(shape.range,cell.cell.index)&&!cell.fragments.empty(),
                "MG_CHILD_SCOPE","published cell is absent or outside its actual physical layout",hierarchy_cell_location(layout,cell.cell.index));
            add_cartesian_cell(*data_,cell.cell.index);
        }
        if(!sparse)require_complete_cells(*data_,shape.range,shape.cells);
        for(const auto& body:source_.fragments()){
            charge_node();
            const auto& physical=*checked(source_.cell(body.cell));
            const auto& scope=body.volume.scope();
            require(physical.cell==scope.cell&&scope.coordinates==Coordinates::XYZ,"MG_CHILD_SCOPE",
                "actual source volume has no matching Cartesian cell scope",hierarchy_cell_location(layout,physical.cell.index));
            for(std::size_t a=0;a<3;++a){
                const auto p=static_cast<std::size_t>(physical.cell.index[a]-layout.first_cell[a]);
                const auto scope_number=[&](const std::string& token){return token.find('/')==std::string::npos?knot(token,w_):w_.derived(token);};
                require(scope_number(scope.lower[a])==shape.edges[a][p]&&scope_number(scope.upper[a])==shape.edges[a][p+1],
                    "MG_CHILD_SCOPE","actual finite volume bounds differ from its source grid edges",hierarchy_cell_location(layout,physical.cell.index));
            }
            register_fragment(body,physical.cell.index);
        }
    }
    void register_cylindrical(const CylindricalTopologyBackend& backend,const CylindricalGrid& host){
        const auto& layout=host.request;
        require(layout.layer.mg==0,"MG_BASE_LAYER","base registration requires an actual MG0 source",layout.id);
        require(source_.cells().size()<=host.cells.size(),"MG_CHILD_SCOPE","source exceeds its owned physical cylindrical layout",layout.id);
        for(std::size_t i=0;i<host.cells.size();++i){
            charge_node();
            const auto& actual=host.cells[i];
            if(i>=source_.cells().size())
                fail("MG_CHILD_MISSING","previous geometry lacks this effective cylindrical source cell",cell_address(actual.key));
            const auto& published=source_.cells()[i];
            require(published.id.ordinal()==i&&published.cell==actual.key&&!published.fragments.empty(),
                "MG_CHILD_SCOPE","published cell does not match its owned physical cylindrical site",cell_address(actual.key));
            add_cell(*data_,actual.key);
        }
        for(const auto& body:source_.fragments()){
            charge_node();
            const auto& physical=*checked(source_.cell(body.cell));
            const auto& scope=body.volume.scope();
            const auto& storage=ImplicitTopologyAccess::get(body.volume).support;
            const auto* ref=std::get_if<CylindricalVolumeRef>(&storage);
            require(ref&&ref->owner==backend.geometry&&ref->fragment==body.id.ordinal(),
                "MG_CHILD_SCOPE","source fragment must own its actual cylindrical volume",body.volume.key());
            const auto& site=host.cells[physical.id.ordinal()];
            const auto expected=cylindrical_host_cell_scope(host,site);
            for(std::size_t axis=0;axis<3;++axis){
                charge_node();
                charge_record(expected.lower[axis].size()+expected.upper[axis].size());
            }
            require(scope.coordinates==expected.coordinates&&scope.cell==site.key&&
                scope.lower==expected.lower&&scope.upper==expected.upper,
                "MG_CHILD_SCOPE","published volume does not match the exact owned radial, angular and axial scope",body.volume.key());
            register_fragment(body,physical.cell.index);
        }
        verify_cylindrical_incidences();
    }
    void verify_cylindrical_incidences(){
        charge_record(2*source_.faces().size());
        std::vector<std::array<bool,2>> incidence(source_.faces().size());
        for(const auto& occurrence:source_.incidences()){
            charge_node();
            const auto& face=*checked(source_.face(occurrence.face));
            require(occurrence.side<2,"MG_FACE_DIRECTION","source occurrence has no valid physical side",face.geometry.key());
            const auto& side=face.sides[occurrence.side];
            auto& seen=incidence[face.id.ordinal()][occurrence.side];
            require(!seen&&side.fragment==occurrence.fragment&&side.sigma==occurrence.sigma,
                "MG_FACE_DIRECTION","source occurrence is inconsistent with its exact fragment side",face.geometry.key());
            seen=true;
        }
        for(std::size_t i=0;i<source_.faces().size();++i){
            const auto& face=source_.faces()[i];
            require(face.id.ordinal()==i,"MG_FACE_SUPPORT","source face table differs from its actual finite support order",face.geometry.key());
            for(std::size_t side=0;side<2;++side){
                charge_node();
                require(incidence[i][side]==face.sides[side].fragment.has_value(),
                    "MG_FACE_DIRECTION","source cylindrical face lacks its actual occurrence",face.geometry.key());
            }
        }
    }
    void check_cylindrical_face(const ImplicitFaceRecord& face,const Face& level_face,const CylindricalTopologyBackend& backend){
        const auto& host=*data_->cylindrical;
        const auto* ref=cylindrical_face(face.geometry);
        require(ref&&ref->owner==backend.geometry&&ref->face==face.id.ordinal(),
            "MG_FACE_SUPPORT","source face does not own the published cylindrical support",face.geometry.key());
        std::array<std::optional<std::size_t>,2> cells;
        for(std::size_t side=0;side<2;++side){
            const auto& occurrence=level_face.sides[side];
            if(occurrence.fragment)cells[side]=data_->fragments[occurrence.fragment->ordinal()].cell;
        }
        const auto* carrier=face.geometry.grid_face();
        if(!carrier){
            const auto* site=face.geometry.cell();
            require(face.role==FaceRole::MaterialInterface&&site&&cells[0]&&cells[1]&&cells[0]==cells[1]&&
                *site==host.cells[*cells[0]].key,
                "MG_FACE_SUPPORT","inserted material face must retain both true sides inside its actual cylindrical cell",face.geometry.key());
            return;
        }
        require(carrier->axis>=0&&carrier->axis<3,
            "MG_FACE_SUPPORT","original cylindrical face has no actual carrier axis",face.geometry.key());
        const auto axis=static_cast<std::size_t>(carrier->axis);
        const auto& cell=host.cells[cells[0]?*cells[0]:*cells[1]];
        const CylindricalFace* native=nullptr;
        for(std::size_t side=0;side<2;++side)if(const auto n=cell.faces[2*axis+side]){
            charge_node();
            if(host.faces[*n].key==*carrier)native=&host.faces[*n];
        }
        require(native!=nullptr,"MG_FACE_SUPPORT","finite source carrier is absent from its actual cylindrical cell",face.geometry.key());
        for(std::size_t side=0;side<2;++side){
            const auto source_side=face.role==FaceRole::MaterialInterface&&
                native->occurrences[side]&&cells[side]!=native->occurrences[side]->cell?1-side:side;
            const auto& expected=native->occurrences[source_side];
            require(expected?cells[side]==expected->cell:!cells[side],
                "MG_FACE_SUPPORT","finite source carrier has inconsistent sides in the original cylindrical layout",face.geometry.key());
            if(expected&&face.role!=FaceRole::MaterialInterface)
                require(face.sides[side].sigma==expected->sigma,"MG_FACE_DIRECTION",
                    "ordinary or exterior occurrence disagrees with its physical grid direction",face.geometry.key());
        }
        if(face.role==FaceRole::OrdinaryChannel){
            const auto a=level_face.sides[0].fragment->ordinal(),b=level_face.sides[1].fragment->ordinal();
            require(data_->fragments[a].material==data_->fragments[b].material,
                "MG_FACE_MATERIAL","ordinary cylindrical opening has unlike materials",face.geometry.key());
        }
    }
    void register_faces(){
        const auto& backend=ImplicitTopologyAccess::get(source_).input->backend;
        const auto* cylinder=std::get_if<CylindricalTopologyBackend>(&backend);
        for(const auto& original:source_.faces()){
            charge_node();
            std::array<HierarchyFaceSideRecord,2> sides;
            for(unsigned s=0;s<2;++s){
                const auto& source=original.sides[s];
                auto& bound=sides[s];
                bound.sigma=source.sigma;
                if(!source.fragment)continue;
                const auto* fragment=checked(source_.fragment(*source.fragment));
                bound.layer=data_->physical_layer();
                bound.fragment=data_->fragments.at(fragment->id.ordinal()).id;
            }
            Face face{original.id,original.geometry,original.role,original.direction,std::move(sides),false,std::nullopt};
            check_face(face,*data_);
            if(cylinder)check_cylindrical_face(original,face,*cylinder);
            add_face(*data_,std::move(face));
        }
    }
};

class CoarseningBuilder {
public:
    CoarseningBuilder(const HierarchyLevel& previous,const CartesianGrid3& target,const MGCoarseningOptions& options,Work& w)
        :previous_(previous),input_(HierarchyTopologyAccess::data(previous)),cartesian_(&target),
         target_id_(target.id),target_layer_(target.layer),target_first_(target.first_cell),options_(options),w_(w),
         data_(std::make_shared<HierarchyLevelData>()) {}
    CoarseningBuilder(const HierarchyLevel& previous,const CylindricalGridRequest& target,const MGCoarseningOptions& options,Work& w)
        :previous_(previous),input_(HierarchyTopologyAccess::data(previous)),cylindrical_(&target),
         target_id_(target.id),target_layer_(target.layer),target_first_(target.first_cell),options_(options),w_(w),
         data_(std::make_shared<HierarchyLevelData>()) {}
    HierarchyLevel run(){
        assemble();
        return HierarchyTopologyAccess::level(std::move(data_));
    }
    CartesianMLParentDraft run_for_ml(std::string_view whole_host,const std::set<std::size_t>* retired){
        ml_=true;
        whole_host_=whole_host;
        retired_=retired;
        assemble();
        for(auto& cell:data_->cells){charge_node();cell.covered=true;}
        data_->used=w_.work.used;
        return {std::move(data_),std::move(parent_by_fragment_)};
    }
private:
    void assemble(){
        validate_layout();
        attach_children();
        collect_components();
        retain_faces();
        data_->source=previous_;
        data_->used=w_.work.used;
    }
    const HierarchyLevel& previous_;
    const HierarchyLevelData& input_;
    const CartesianGrid3* cartesian_=nullptr;
    const CylindricalGridRequest* cylindrical_=nullptr;
    const std::string& target_id_;
    LayerKey target_layer_;
    Index target_first_;
    const MGCoarseningOptions& options_;
    Work& w_;
    std::shared_ptr<HierarchyLevelData> data_;
    std::vector<std::size_t> target_by_cell_;
    std::vector<HierarchyFragmentId> parent_by_fragment_;
    std::vector<bool> remove_;
    std::size_t relations_=0,incidences_=0;
    bool ml_=false;
    std::string_view whole_host_;
    const std::set<std::size_t>* retired_=nullptr;

    void relation() {
        require(relations_<options_.limits.maximum_relations,"MG_RELATION_BUDGET","step relation quota exhausted",target_id_);
        ++relations_;
        charge_record();
    }
    void validate_layout() {
        require(static_cast<bool>(cylindrical_)==static_cast<bool>(input_.cylindrical),
            "MG_GRID_KIND","source and target must use the same physical layout kind",target_id_);
        const auto layer=input_.physical_layer();
        if(ml_)require(!cylindrical_&&!layer.mg&&!target_layer_.mg&&layer.ml>target_layer_.ml&&layer.ml-target_layer_.ml==1,
            "ML_GRID_LAYER","target must be the actual immediately coarser Cartesian MG0 host",target_id_);
        else require(layer.mg<std::numeric_limits<unsigned>::max()&&target_layer_.ml==layer.ml&&target_layer_.mg==layer.mg+1,
            "MG_LAYER_TRANSITION","target must be exactly the next MG level at the same ML layer",target_id_);
        require(!options_.version.empty()&&options_.version.size()<=256,"MG_VERSION","step version must be bounded and nonempty",target_id_);
        require(std::any_of(options_.ratio.begin(),options_.ratio.end(),[](auto value){return value>1;}),
            "MG_RATIO","at least one axis must truly coarsen",target_id_);
        if(cylindrical_)validate_cylindrical();
        else validate_cartesian();
    }
    void validate_axis(std::size_t axis,std::size_t old_size,std::size_t new_size)const {
        charge_node();
        const auto ratio=options_.ratio[axis];
        require(ratio>0,"MG_RATIO","all integer coarsening ratios must be positive",target_id_);
        const auto where=target_id_+"/axis/"+std::to_string(axis);
        require(old_size%ratio==0,"MG_NONDIVISIBLE","previous cell extent is not divisible by its specified ratio",where);
        require(new_size==old_size/ratio,"MG_GRID_ALIGNMENT","target axis does not describe the complete integer coarsening",where);
    }
    template<class Axis>void validate_edges(std::size_t axis,const Axis& previous,const Axis& target)const {
        const auto ratio=options_.ratio[axis];
        for(std::size_t k=0;k<target.size();++k){
            charge_comparison();
            if(target[k]!=previous[k*ratio])
                fail("MG_GRID_ALIGNMENT","target edge does not coincide with the specified source knot",
                    target_id_+"/axis/"+std::to_string(axis)+"/edge/"+std::to_string(k));
        }
    }
    void validate_cartesian(){
        const auto& carrier=*cartesian_;
        copy_grid(*data_,carrier);
        const auto previous=grid_description(input_.grid,std::numeric_limits<std::size_t>::max(),w_,true);
        require_complete_cells(input_,previous.range,previous.cells);
        require(!input_.grid.halo,"MG_GRID_SCOPE","ghost allocation cannot act as a complete physical source layer",input_.grid.id);
        const auto target=grid_description(carrier,options_.limits.maximum_cells,w_);
        for(std::size_t a=0;a<3;++a){
            validate_axis(a,previous.shape[a],target.shape[a]);
            validate_edges(a,previous.edges[a],target.edges[a]);
        }
        data_->identity=step_identity(previous_,ml_?"Cartesian covered ML window v1":"material-mg-step-v1",target_id_,carrier.version,target_layer_,target_first_,
            options_,[&](std::size_t a,const auto& put){
                put(std::to_string(target.edges[a].size()));
                for(const auto& q:target.edges[a])put(w_.text(q));
                if(a==0&&!whole_host_.empty())put(whole_host_);
            });
        visit_ml_cells(target.range,[&](const auto& cell){add_cartesian_cell(*data_,cell);});
    }
    void validate_cylindrical(){
        const auto& previous=*input_.cylindrical;
        const auto& request=*cylindrical_;
        require(static_cast<bool>(input_.cylindrical_root),"MG_SOURCE_BACKEND",
            "cylindrical source lacks its original physical turn descriptor",target_id_);
        const auto nr=request.radial_binary_edges.empty()?request.radial_edges.size():request.radial_binary_edges.size();
        const auto nz=request.axial_binary_edges.empty()?request.axial_edges.size():request.axial_binary_edges.size();
        check_full_cylindrical_host(previous,request,{nr-1,request.sectors,nz-1});
        require_complete_cells(input_,cylindrical_range(previous),previous.cells.size());
        validate_axis(0,previous.shape[0],nr-1);
        validate_axis(1,previous.shape[1],request.sectors);
        validate_axis(2,previous.shape[2],nz-1);
        auto target=checked(build_inherited_cylindrical_grid_with_work(request,previous,w_.work));
        validate_edges(0,previous.radial_edges,target.radial_edges);
        validate_edges(2,previous.axial_edges,target.axial_edges);
        data_->identity=step_identity(previous_,"material-mg-cylindrical-step-v1",target_id_,request.version,
            target_layer_,target_first_,options_,[&](std::size_t a,const auto& put){
                if(a==1){put(std::to_string(target.shape[1]));return;}
                const auto& edges=a==0?target.radial_edges:target.axial_edges;
                put(std::to_string(edges.size()));
                for(const auto& q:edges){charge_node();put(text(q));}
            });
        charge_record();
        data_->cylindrical=std::make_shared<const CylindricalGrid>(std::move(target));
        data_->cylindrical_root=input_.cylindrical_root;
        data_->cylindrical_material_axis=input_.cylindrical_material_axis;
        for(const auto& cell:data_->cylindrical->cells){
            charge_node();
            add_cell(*data_,cell.key);
        }
    }

    void check_full_cylindrical_host(const CylindricalGrid& previous,const CylindricalGridRequest& request,
        const std::array<std::size_t,3>& shape)const {
        const auto& host=*input_.cylindrical_root;
        if(input_.physical_layer().mg!=0||previous.shape==host.shape||input_.cell_rows.size()>=host.cells.size())return;
        for(std::size_t a=0;a<shape.size();++a){
            const auto ratio=options_.ratio[a];
            if(!ratio||host.shape[a]%ratio||shape[a]!=host.shape[a]/ratio)return;
        }
        for(std::size_t a=0;a<shape.size();++a)
            require(request.first_cell[a]<=std::numeric_limits<std::int64_t>::max()-static_cast<std::int64_t>(shape[a]),
                "FACE_GRID_INDEX","signed cylindrical grid index overflows",target_id_);
        // An MG0 crop has two possible physical extents. Only exact alignment
        // to the entire original host makes absent cells outside the crop
        // relevant. A grid of the right size alone does not establish this.
        const auto check_edges=[&](std::size_t axis,const auto& decimal,const auto& binary64,const auto& original){
            const auto matches=[&](std::size_t k,const Rational& expected){
                if(binary64.empty()){
                    const auto value=knot(decimal[k],w_);
                    return mpq_cmp(value.mpq(),expected.get_mp())==0;
                }
                charge_record(2);
                require(std::isfinite(binary64[k]),"FACE_GRID_NUMBER","cylindrical binary edges must be finite",target_id_);
                return binary(binary64[k])==expected;
            };
            for(std::size_t k=0;k<=shape[axis];++k){
                charge_node();
                charge_comparison();
                if(!matches(k,original[k*options_.ratio[axis]]))
                    fail("MG_GRID_ALIGNMENT","target edge does not coincide with the specified source knot",
                        target_id_+"/axis/"+std::to_string(axis)+"/edge/"+std::to_string(k));
            }
        };
        check_edges(0,request.radial_edges,request.radial_binary_edges,host.radial_edges);
        check_edges(2,request.axial_edges,request.axial_binary_edges,host.axial_edges);
        require_complete_cells(input_,cylindrical_range(host),host.cells.size(),&host.request);
    }

    void attach_children() {
        charge_record(input_.cells.size()+data_->cells.size());
        target_by_cell_.resize(input_.cells.size());
        std::vector<std::size_t> counts(data_->cells.size(),0);
        const auto& first=input_.cylindrical?input_.cylindrical->request.first_cell:input_.grid.first_cell;
        for(std::size_t c=0;c<input_.cells.size();++c){
            charge_node();
            const auto& cell=input_.cells[c].key;
            Index parent=target_first_;
            for(std::size_t a=0;a<3;++a){
                const auto offset=static_cast<std::size_t>(cell.index[a]-first[a]);
                parent[a]+=static_cast<std::int64_t>(offset/options_.ratio[a]);
            }
            const auto found=data_->cell_rows.find(parent);
            require(found!=data_->cell_rows.end(),"MG_CHILD_SCOPE","actual cell lies outside the declared integer parent layout",
                level_cell_location(input_,cell.index));
            target_by_cell_[c]=found->second;
            ++counts[found->second];
        }
        const auto expected=input_.cells.size()/data_->cells.size();
        for(std::size_t i=0;i<counts.size();++i){
            charge_node();
            require(counts[i]==expected,"MG_CHILD_MISSING","complete parent coverage lacks an effective child",
                level_cell_location(*data_,data_->cells[i].key.index));
        }
    }

    bool retained_periodic_self(const Face& face)const{
        if(!data_->cylindrical||data_->cylindrical->shape[1]!=1)return false;
        const auto* carrier=face.geometry.grid_face();
        const auto* finite=cylindrical_face(face.geometry);
        if(!carrier||!finite)return false;
        const auto& root=cylindrical_host_grid(*finite->owner).request;
        return carrier&&carrier->axis==1&&carrier->grid==root.id&&carrier->version==root.version&&
            ml_same_layer(carrier->layer,root.layer)&&carrier->fixed_index==root.first_cell[1];
    }
    void collect_components() {
        HierarchyComponents components(input_.fragments.size());
        charge_record(input_.faces.size());
        remove_.resize(input_.faces.size(),false);
        for(std::size_t i=0;i<input_.faces.size();++i){
            charge_node();
            if(retired_&&retired_->count(i))continue;
            const auto& face=input_.faces[i];
            const auto contact=fine_crop_contact(face,input_);
            check_face(face,input_,contact);
            if(contact||face.role!=FaceRole::OrdinaryChannel)continue;
            const auto a=face.sides[0].fragment->ordinal(),b=face.sides[1].fragment->ordinal();
            const auto& left=input_.fragments[a];
            const auto& right=input_.fragments[b];
            require(left.material==right.material,"MG_FACE_MATERIAL","original ordinary opening has unlike materials",face.geometry.key());
            if(target_by_cell_.at(left.cell)!=target_by_cell_.at(right.cell))continue;
            components.join(a,b);
            remove_[i]=!retained_periodic_self(face);
        }
        charge_record(2*input_.fragments.size());
        parent_by_fragment_.resize(input_.fragments.size());
        std::vector<std::optional<HierarchyFragmentId>> representatives(input_.fragments.size());
        for(std::size_t i=0;i<input_.fragments.size();++i){
            charge_node();
            const auto& child=input_.fragments[i];
            require(child.id.ordinal()==i&&!child.roots.empty(),"MG_CHILD_FRAGMENT","previous child has no original finite volume provenance");
            const auto root=components.root(i);
            auto& parent=representatives[root];
            if(!parent){
                require(data_->fragments.size()<options_.limits.maximum_fragments,
                    "MG_FRAGMENT_BUDGET","parent fragment quota exhausted",target_id_);
                parent=add_fragment(*data_,target_by_cell_.at(child.cell),child.material);
            }
            parent_by_fragment_[i]=*parent;
            auto& owner=data_->fragments[parent->ordinal()];
            relation();
            owner.children.push_back({input_.physical_layer(),child.id});
            for(const auto& original:child.roots){charge_node();relation();owner.roots.push_back(original);}
        }
    }

    void retain_faces() {
        for(std::size_t i=0;i<input_.faces.size();++i){
            charge_node();
            if(retired_&&retired_->count(i))continue;
            const auto& source=input_.faces[i];
            if(remove_[i]){
                const auto owner=parent_by_fragment_[source.sides[0].fragment->ordinal()];
                relation();
                data_->internalized_source_faces.push_back(i);
                relation();
                data_->internalized_by_fragment[owner.ordinal()].push_back(i);
                continue;
            }
            require(data_->faces.size()<options_.limits.maximum_faces,"MG_FACE_BUDGET","retained face quota exhausted",target_id_);
            auto face=source;
            face.source_face=i;
            const auto contact=fine_crop_contact(source,input_);
            face.ml_interface=contact;
            for(auto& side:face.sides)if(side.fragment&&(!contact||ml_same_layer(*side.layer,input_.physical_layer()))){
                require(incidences_<options_.limits.maximum_incidences,"MG_INCIDENCE_BUDGET","retained incidence quota exhausted",target_id_);
                ++incidences_;
                relation();
                side.fragment=parent_by_fragment_[side.fragment->ordinal()];
                side.layer=target_layer_;
            }
            check_face(face,*data_,contact);
            add_face(*data_,std::move(face),contact);
        }
    }
};

template<class F>
Result<HierarchyLevel> build_level(const AnalysisBudget& budget,F&& build) {
    AnalysisWork work{budget,{}};
    try{
        NumericExecutionScope execution;
        ScopedMpfrEnvironment numeric(location,"hierarchy geometry requires verifiable thread-local MPFR state");
        AnalysisScope scope(work);
        geometry_internal::Ledger ledger(work);
        return success(build(ledger.w));
    }catch(const support_internal::InputError& e){return {std::nullopt,{e.diagnostic}};}
    catch(const Failure& e){return failure<HierarchyLevel>(e);}
}
template<class GridView>
Result<HierarchyLevel> coarsen_cylindrical(const HierarchyLevel& previous,const GridView& target,
    const MGCoarseningOptions& options) {
    return build_level(options.budget,[&](auto& w){
        const auto request=read_cylindrical_grid(target,options.limits);
        return CoarseningBuilder(previous,request,options,w).run();
    });
}
}
std::shared_ptr<HierarchyLevelData> register_cartesian_ml_window_with_work(const ImplicitTopologySnapshot& source,
    const CartesianGrid3& physical,const MaterialTopologyLimits& limits,Work& w,bool sparse){
    return BaseBuilder(source,w).run_for_ml(physical,limits,sparse);
}
CartesianMLParentDraft aggregate_cartesian_ml_window_with_work(const HierarchyLevel& child,const CartesianGrid3& covered,
    const MGCoarseningOptions& options,Work& w,std::string_view whole_host,const std::set<std::size_t>* retired){
    return CoarseningBuilder(child,covered,options,w).run_for_ml(whole_host,retired);
}
}

namespace algoplasma::geometry::implicit {
Result<HierarchyLevel> make_mg_base(const ImplicitTopologySnapshot& source,const AnalysisBudget& budget) {
    return detail::build_level(budget,[&](auto& w){return detail::BaseBuilder(source,w).run();});
}
Result<HierarchyLevel> coarsen_material_topology(const HierarchyLevel& previous,const CartesianGrid3& target,
    const MGCoarseningOptions& options) {
    return detail::build_level(options.budget,[&](auto& w){return detail::CoarseningBuilder(previous,target,options,w).run();});
}
Result<HierarchyLevel> coarsen_material_topology(const HierarchyLevel& previous,const CylindricalGridView& target,
    const MGCoarseningOptions& options) {
    return detail::coarsen_cylindrical(previous,target,options);
}
Result<HierarchyLevel> coarsen_material_topology(const HierarchyLevel& previous,const CylindricalBinaryGridView& target,
    const MGCoarseningOptions& options) {
    return detail::coarsen_cylindrical(previous,target,options);
}
}

// 2026-12-26 19:08 +0800 | Kunpeng Zhong | edit (Codex-assisted)
