// SPDX-License-Identifier: GPL-3.0-only
#include "implicit_topology_detail.hpp"
#include "single_source_material_quota.hpp"
#include <algorithm>
namespace algoplasma::geometry::implicit::detail {
namespace {
const MaterialQuery& material(TopologyBuilder& b,Sign sign) {
    auto found=b.materials.find(sign);
    if(found!=b.materials.end()) return found->second;
    b.require(sign==Sign::Negative || sign==Sign::Positive,"TOPOLOGY_REGION_SIGN","actual volume requires a strict source sign");
    auto interpreted=interpret_with_work(b.definition(),{{b.request().boundary.preparation.faces.source,sign,Domain::Valid,{}}},b.work);
    if(!interpreted){rethrow_numeric_environment_failure(interpreted.diagnostics);fail(interpreted.diagnostics.front().code,interpreted.diagnostics.front().message,"material");}
    auto& result=*interpreted.value;
    if(!result.complete || result.query.state!=MaterialState::Interior || !result.query.material) {
        b.location.diagnostics=result.query.diagnostics;
        fail("TOPOLOGY_MATERIAL_EVIDENCE","actual strict volume lacks one complete unambiguous material rule","material");
    }
    charge_record();
    return b.materials.emplace(sign,std::move(result.query)).first->second;
}
ImplicitFragmentId side_fragment(TopologyBuilder& b,const FaceRegionSide& side) {
    charge_node();
    b.require(side.kind==FaceSideKind::Region && side.cell && side.region && side.volume,
        "TOPOLOGY_SIDE_SOURCE","actual side needs its original cell, region and complete volume support");
    auto found=b.regions.find({*side.cell,*side.region});
    b.require(found!=b.regions.end(),"TOPOLOGY_SIDE_REGION","original side region is missing from the formal volume partition");
    const auto& fragment=b.out.fragments.at(found->second);
    const auto& support=*fragment.volume.single_cell_support();
    b.require(support.id()==*side.region && support.sign()==side.sign && side.volume->id()==*side.region && side.volume->sign()==side.sign,
        "TOPOLOGY_SIDE_SIGN","original side and actual target volume disagree on local identity or strict sign");
    const auto& actual=support.request();
    const auto& supplied=side.volume->request();
    b.require(actual.source==supplied.source,"TOPOLOGY_SIDE_SOURCE","side volume belongs to another original source");
    for(int axis=0;axis<3;++axis)
        b.require(same_coordinate(actual.lower[axis],supplied.lower[axis]) && same_coordinate(actual.upper[axis],supplied.upper[axis]),
            "TOPOLOGY_SIDE_SCOPE","side volume belongs to another physical cell scope");
    return fragment.id;
}
void tags(TopologyBuilder& b,ImplicitFaceRecord& face) {
    std::array<SurfaceSideEvidence,2> sides;
    for(std::size_t i=0;i<2;++i) {
        if(face.sides[i].kind==ImplicitSideKind::Fragment) {
            auto material=b.out.fragments.at(face.sides[i].fragment->ordinal()).material;
            sides[i]={SurfaceSideKind::KnownMaterial,std::move(material)};
        } else sides[i]={SurfaceSideKind::Exterior,{}};
    }
    auto selected=surfaces_with_work(b.definition(),*face.direction.source,sides[0],sides[1],b.work);
    if(!selected){rethrow_numeric_environment_failure(selected.diagnostics);fail(selected.diagnostics.front().code,selected.diagnostics.front().message,"surface tags");}
    if(!selected.value->complete) {
        b.location.diagnostics=selected.value->diagnostics;
        fail("TOPOLOGY_MATERIAL_SURFACE","surface declarations remain undecided on actual side evidence","surface tags");
    }
    face.surface_tags=std::move(selected.value->tags);
}
}
void topology_materials(TopologyBuilder& b) {
    const auto& source=b.complex().preparation().assembly().cells();
    charge_record(source.size());
    std::vector<const FaceAssemblyCell*> sorted;
    sorted.reserve(source.size());
    for(const auto& cell:source) sorted.push_back(&cell);
    std::sort(sorted.begin(),sorted.end(),[](auto a,auto c){return a->key<c->key;});
    struct RegionSeed {const FaceAssemblyCell* cell;const CellRegion* region;std::string key;};
    std::vector<RegionSeed> regions;
    for(const auto* cell:sorted) {
        b.location.cell=cell->key;
        charge_node();
        b.require(cell->partition.completeness()==LineCompleteness::Complete,"TOPOLOGY_CELL_PARTIAL","formal cell requires its complete accepted volume partition");
        auto ordinal=b.out.cells.size();
        if(auto single=b.single_source())b.limit(ordinal,single->request.limits.maximum_cells,"TOPOLOGY_CELL_BUDGET");
        charge_record(2);
        b.cells.emplace(cell->key,ordinal);
        b.out.cells.push_back({b.id<ImplicitCellTag>(ordinal),cell_address(cell->key),cell->key,{}});
        for(const auto& region:cell->partition.regions()) {
            b.limit(regions.size(),b.request().maximum_fragments,"TOPOLOGY_FRAGMENT_BUDGET");
            charge_record();
            regions.push_back({cell,&region,b.key({"fragment",cell_address(cell->key),std::to_string(region.id)})});
        }
    }
    std::sort(regions.begin(),regions.end(),[](const auto& a,const auto& c){return a.key<c.key;});
    for(const auto& seed:regions) {
        b.location.cell=seed.cell->key;b.location.region=seed.region->id;
        const auto& region=*seed.region;
        b.require(region.support.id()==region.id && region.support.sign()==region.sign,"TOPOLOGY_VOLUME_SOURCE","local volume must retain its complete actual region source");
        const auto& result=material(b,region.sign);
        auto cell=b.cells.at(seed.cell->key);
        auto id=b.id<ImplicitFragmentTag>(b.out.fragments.size());
        auto support=fragment_volume(b.out.input->identity,seed.cell->key,region.support,b.request().maximum_identity_characters,b.single_source()!=nullptr);
        charge_record(2);charge_record(result.confirmed_regions.size());
        b.regions.emplace(std::make_pair(seed.cell->key,region.id),id.ordinal());
        b.out.fragments.push_back({id,seed.key,b.id<ImplicitCellTag>(cell),*result.material,result.confirmed_regions,std::move(support),region.id,{}});
        b.relation();b.out.cells[cell].fragments.push_back(id);
    }
    if(b.materials.size()==2) {
        const auto& negative=b.materials.at(Sign::Negative).material;
        const auto& positive=b.materials.at(Sign::Positive).material;
        if(negative==positive) fail("TOPOLOGY_SAME_MATERIAL_UNSUPPORTED","an auxiliary same-material zero set needs the later within-cell restoration algorithm","material partition");
    }
}
void topology_faces(TopologyBuilder& b) {
    const auto& source=b.complex().preparation().faces();
    charge_record(source.size());b.face_map.resize(source.size());
    charge_record(source.size());
    std::vector<const GeometricFaceRef*> sorted;
    sorted.reserve(source.size());
    for(const auto& face:source) sorted.push_back(&face);
    std::sort(sorted.begin(),sorted.end(),[](auto a,auto c){return a->key()<c->key();});
    for(const auto* geometry:sorted) {
        b.location.face=geometry->id();
        b.location.cell=geometry->cell()?std::optional<CellKey>(*geometry->cell()):std::nullopt;
        b.location.region.reset();
        charge_node();
        b.limit(b.out.faces.size(),b.request().maximum_faces,"TOPOLOGY_FACE_BUDGET");
        auto id=b.id<ImplicitFaceTag>(b.out.faces.size());
        ImplicitFaceRecord face{id,b.key({"face",geometry->key()}),*geometry,FaceRole::OrdinaryChannel,{},
            {ImplicitFaceSide{ImplicitSideKind::Exterior,{},1},ImplicitFaceSide{ImplicitSideKind::Exterior,{},-1}},{},{},{}};
        if(auto patch=geometry->grid_patch()) {
            face.direction={ImplicitDirectionKind::GridAxis,patch->key().axis,{}};
            for(std::size_t i=0;i<2;++i) {
                const auto& side=patch->sides()[i];
                b.require(side.grid_sigma==(i==0?1:-1),"TOPOLOGY_GRID_ORIENTATION","original side slot must agree with explicit positive-axis incidence");
                if(side.kind==FaceSideKind::Region) face.sides[i]={ImplicitSideKind::Fragment,side_fragment(b,side),side.grid_sigma};
                else face.role=FaceRole::PhysicalExterior;
            }
            if(face.role==FaceRole::OrdinaryChannel) {
                auto a=b.out.fragments.at(face.sides[0].fragment->ordinal()).material;
                auto c=b.out.fragments.at(face.sides[1].fragment->ordinal()).material;
                b.require(a==c,"TOPOLOGY_CHANNEL_MATERIAL","an original strict shared patch must join the same actual material");
            }
        } else if(auto zero=geometry->whole_zero()) {
            auto create=[&]{
                if(b.single_source())charge_record(zero->evidence().source.value.size()+1);
                return ImplicitFaceDirection{ImplicitDirectionKind::SourceGradient,{},zero->evidence().source};
            };
            face.direction=b.quota?b.quota->create_binding(b.work,create):create();
            b.source_binding_materialized();
            face.role=FaceRole::PhysicalExterior;
            std::size_t actual=0;
            for(std::size_t i=0;i<2;++i) {
                const auto& side=zero->sides()[i];
                if(side.kind==FaceSideKind::Exterior) continue;
                b.require(side.sign==Sign::Negative || side.sign==Sign::Positive,"TOPOLOGY_ZERO_SIDE","whole-zero face needs an actual strict material side");
                auto derivative=zero->normal_derivatives()[i];
                b.require(derivative && (derivative->lower>0 || derivative->upper<0),"TOPOLOGY_ZERO_NORMAL","source orientation requires the original strict physical normal partial");
                int sigma=side.sign==Sign::Negative?1:-1;
                b.require(side.grid_sigma*(derivative->lower>0?1:-1)==sigma,"TOPOLOGY_ZERO_ORIENTATION","original physical derivative and source-side orientation disagree");
                auto slot=sigma==1?0:1;
                b.require(face.sides[slot].kind==ImplicitSideKind::Exterior,"TOPOLOGY_ZERO_DUPLICATE","two actual volumes cannot occupy one source side");
                face.sides[slot]={ImplicitSideKind::Fragment,side_fragment(b,side),sigma};
                ++actual;
            }
            b.require(actual>0,"TOPOLOGY_ZERO_EMPTY","whole-zero physical face needs an actual adjacent volume");
            if(actual==2) face.role=FaceRole::MaterialInterface;
            tags(b,face);
        } else if(auto surface=geometry->cell_root()) {
            const auto& cell=*geometry->owning_cell();
            const auto& local=cell.root_surfaces().at(surface->id());
            auto negative=b.regions.find({*geometry->cell(),local.negative_region});
            auto positive=b.regions.find({*geometry->cell(),local.positive_region});
            b.require(negative!=b.regions.end() && positive!=b.regions.end(),"TOPOLOGY_ROOT_REGIONS","root face must map both actual cell regions");
            auto n=b.out.fragments.at(negative->second).id,p=b.out.fragments.at(positive->second).id;
            b.require(b.out.fragments[n.ordinal()].volume.single_cell_support()->sign()==Sign::Negative &&
                b.out.fragments[p.ordinal()].volume.single_cell_support()->sign()==Sign::Positive,
                "TOPOLOGY_ROOT_SIGNS","original root surface must map negative and positive actual volumes");
            face.role=FaceRole::MaterialInterface;
            auto create=[&]{
                if(b.single_source())charge_record(surface->gradient_source().value.size()+1);
                return ImplicitFaceDirection{ImplicitDirectionKind::SourceGradient,{},surface->gradient_source()};
            };
            face.direction=b.quota?b.quota->create_binding(b.work,create):create();
            b.source_binding_materialized();
            face.sides={ImplicitFaceSide{ImplicitSideKind::Fragment,n,1},ImplicitFaceSide{ImplicitSideKind::Fragment,p,-1}};
            tags(b,face);
        } else fail("TOPOLOGY_FACE_UNSUPPORTED","no complete current physical face source","faces");
        if(face.role==FaceRole::MaterialInterface)
            b.require(b.out.fragments[face.sides[0].fragment->ordinal()].material!=b.out.fragments[face.sides[1].fragment->ordinal()].material,
                "TOPOLOGY_INTERFACE_MATERIAL","material interface requires distinct actual materials");
        charge_record();b.face_map.at(geometry->id().value)=id.ordinal();b.out.faces.push_back(std::move(face));
    }
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
