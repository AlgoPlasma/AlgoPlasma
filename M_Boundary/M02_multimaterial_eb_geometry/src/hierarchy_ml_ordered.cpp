// SPDX-License-Identifier: GPL-3.0-only
#include "hierarchy_ml_regular_detail.hpp"
#include "ordered_grid_detail.hpp"

namespace algoplasma::geometry::implicit::detail {
namespace {
using geometry_internal::Work;
using finite_internal::native_decimal;
void require(bool ok,const char* code,const char* why,const MLInterfaceJoin& join){
    if(!ok)fail(code,why,join.location);
}

// A full ordered proof has two distinct interior roots over the entire
// transverse box. A side parallel to those fibers has exactly three open
// strips. Match the original signs on each strip in addition to the material.
constexpr auto strip_count=std::tuple_size<decltype(OrderedLayer::signs)>::value+1;
using Strips=std::array<const MLInterfaceDonor*,strip_count>;
struct Strip {
    const OrderedRootContext& cell;
    const OrderedPlane& plane;
    std::size_t layer;
    const FullOrderedFaceAddress& face;
    std::optional<std::size_t> cell_row;
};
constexpr auto unsupported="ML_INTERFACE_SUPPORT_UNSUPPORTED";
Strip inspect(const MLInterfaceJoin& join,const MLInterfaceSide& side,Work& w){
    w.node();
    const auto finite=side.donor.face();
    const auto* ref=ordered_face(FiniteAccess::geometry(finite));
    const auto* full=ref?std::get_if<FullOrderedFaceAddress>(&ref->address):nullptr;
    require(full&&full->owner&&full->index<full->owner->faces.size()&&finite.piece_count()==1,
        unsupported,"a complete ordered contact needs its single native finite strip",join);
    const auto& owner=*full->owner;
    const auto& id=side.original_face;
    require(id.valid()&&owner.identity&&(id.namespace_key()==owner.identity.get()||*id.namespace_key()==*owner.identity),
        "ML_INTERFACE_ADDRESS","ordered donor ID must belong to its native graph",join);
    const auto& face=owner.faces[full->index];
    const auto sigma=side.donor_grid_sigma;
    const auto slot=sigma>0?0u:1u;
    require((sigma==1||sigma==-1)&&side.sigma==sigma&&face.layers[slot]&&!face.layers[1-slot],
        "ML_INTERFACE_DIRECTION","ordered donor must retain the physical outward occurrence",join);
    require(face.plane&&*face.plane<owner.planes.size()&&!face.source&&face.area&&face.selection&&
        face.selection->completeness()==LineCompleteness::Complete&&face.selection->components().size()==1,
        unsupported,"a layer must own one complete connected open strip",join);
    const auto& plane=owner.planes[*face.plane];
    const auto& chart=plane.chart;
    const auto* key=finite.grid_face();
    require(key&&*key==plane.grid_face&&key->axis==join.axis&&chart.normal_axis==join.axis&&
        chart.axes==face.area->axes()&&native_decimal(chart.fixed,w)==join.plane,
        "ML_INTERFACE_PLANE","strip chart must lie on its own host face",join);
    const auto ordinal=*face.layers[slot];
    std::optional<std::size_t> row;
    const OrderedRootContext* cell=&owner;
    if(owner.grid){
        row=ordinal/strip_count;
        require(*row<owner.grid->cells.size(),"ML_INTERFACE_FRAGMENT","missing ordered cell",join);
        const auto& published=owner.grid->published;
        require(id.ordinal()<published.size()&&published[id.ordinal()].geometry==full->index&&
            published[id.ordinal()].role==FaceRole::PhysicalExterior&&published[id.ordinal()].cell==row,
            "ML_INTERFACE_ADDRESS","published face must refer to this exterior strip and cell",join);
        cell=owner.grid->cells[*row].geometry.get();
    }else require(id.ordinal()==full->index,"ML_INTERFACE_ADDRESS","ordered face ordinal mismatch",join);
    const auto layer=row?ordinal%strip_count:ordinal;
    require(cell&&cell->axis!=join.axis&&cell->sources.size()==strip_count-1&&cell->order_proof&&
        cell->layers.size()==strip_count&&layer<cell->layers.size(),unsupported,
        "strip requires two fully ordered roots along a tangential axis",join);
    const auto& host=cell->cell;
    require(host.grid==key->grid&&host.version==key->version&&ml_same_layer(host.layer,key->layer)&&
        key->fixed_index==host.index[join.axis]+(sigma>0)&&
        native_decimal((sigma>0?cell->upper:cell->lower)[join.axis],w)==join.plane,
        "ML_INTERFACE_FRAGMENT","strip must bound its actual volume",join);
    for(int axis=0,t=0;axis<3;++axis)if(axis!=join.axis){
        w.comparison();
        require(chart.axes[t]==axis&&key->tangent_index[t]==host.index[axis]&&
            chart.lower[t]==cell->lower[axis]&&chart.upper[t]==cell->upper[axis],
            "ML_INTERFACE_BOUNDS","strip and volume must share the entire tangential interval",join);
        ++t;
    }
    return {*cell,plane,layer,*full,row};
}
void same_order(const MLInterfaceJoin& join,const Strip& a,const Strip& b,Work& w){
    w.comparison();
    const auto& p=a.cell;
    const auto& q=b.cell;
    require(&SupportAccess::definition(p.definition)==&SupportAccess::definition(q.definition)&&
        p.axis==q.axis&&p.height_order==q.height_order&&a.layer==b.layer&&
        p.layers[a.layer].signs==q.layers[b.layer].signs,
        "ML_INTERFACE_MATERIAL","ordered restrictions disagree on the actual original layer",join);
    for(std::size_t i=0;i<p.sources.size();++i){
        w.comparison();
        require(p.sources[i].id==q.sources[i].id&&p.sources[i].increasing==q.sources[i].increasing,
            "ML_INTERFACE_MATERIAL","original ordered source or orientation differs",join);
    }
}
Strip bind(const CheckedDefinition& def,const MLInterfaceJoin& join,const MLInterfaceDonor& donor,
    const MLInterfaceRectangle& bounds,int sigma,Work& w){
    const auto strip=inspect(join,donor.side,w);
    const auto& cell=strip.cell;
    const auto& label=cell.layers[strip.layer].interpretation.query;
    require(&SupportAccess::definition(cell.definition)==&SupportAccess::definition(def)&&
        label.state==MaterialState::Interior&&label.material==donor.material&&donor.side.sigma==sigma,
        "ML_INTERFACE_MATERIAL","ordered donor has incompatible labels or orientation",join);
    const auto* volume=donor.original_volume?
        std::get_if<OrderedVolumeRef>(&ImplicitTopologyAccess::get(*donor.original_volume).support):nullptr;
    const auto* address=volume?std::get_if<FullOrderedVolumeAddress>(&volume->address):nullptr;
    require(address&&address->owner==strip.face.owner&&address->cell==strip.cell_row&&address->layer==strip.layer&&
        donor.original_volume->scope().cell==cell.cell,"ML_INTERFACE_FRAGMENT",
        "ordered occurrence and actual volume must have the same native owner and layer",join);
    const auto& chart=strip.plane.chart;
    for(std::size_t t=0;t<2;++t){
        w.comparison();
        require(native_decimal(chart.lower[t],w)==bounds[0][t]&&native_decimal(chart.upper[t],w)==bounds[1][t],
            "ML_INTERFACE_BOUNDS","ordered donor does not occupy the required host rectangle",join);
    }
    return strip;
}
} // namespace

bool ordered_ml_face(const GeometricFaceRef& geometry)noexcept{
    const auto* ref=ordered_face(geometry);
    return ref&&std::holds_alternative<FullOrderedFaceAddress>(ref->address);
}
bool ordered_ml_contains_patch(const MLInterfaceJoin& join,const MLInterfacePiece& parent,
    const MLInterfacePiece& child,Work& w){
    const auto read=[&](const MLInterfacePiece& p){
        const auto* g=p.geometry.native_support();
        require(g&&g->finite_support().same_owner(p.sides[1].donor.face()),
            unsupported,"an inherited strip must retain its complete fine donor",join);
        return inspect(join,p.sides[1],w);
    };
    const auto p=read(parent),c=read(child);
    if(p.layer!=c.layer)return false;
    same_order(join,p,c,w);
    for(std::size_t t=0;t<2;++t){
        w.comparison();
        if(native_decimal(c.plane.chart.lower[t],w)<native_decimal(p.plane.chart.lower[t],w)||
           native_decimal(c.plane.chart.upper[t],w)>native_decimal(p.plane.chart.upper[t],w))return false;
    }
    return true;
}
std::vector<MLInterfacePiece> join_ordered_ml_interface(const CheckedDefinition& def,
    const MLInterfaceJoin& join,const MLGrid& fine,Work& w,const MLInterfaceRectangle* restriction){
    const auto tiling=ml_fine_tiling(join,fine,restriction,w);
    const auto sigma=join.coarse.front().side.sigma;
    Strips coarse{};
    std::array<std::optional<Strip>,strip_count> proof;
    require(join.coarse.size()==coarse.size()&&join.fine.size()==w.product(tiling.count,coarse.size()),
        "ML_INTERFACE_COVERAGE","every participating rectangle needs a complete set of strips",join);
    const OrderedRootContext* host=nullptr;
    for(const auto& donor:join.coarse){
        const auto strip=bind(def,join,donor,join.rectangle,sigma,w);
        require(!coarse[strip.layer]&&(!host||host==&strip.cell),"ML_INTERFACE_COVERAGE",
            "each ordered coarse layer must occur once on one host",join);
        host=&strip.cell;
        coarse[strip.layer]=&donor;
        proof[strip.layer].emplace(strip);
    }
    struct Tile{Strips strips{};const OrderedRootContext* host=nullptr;};
    std::map<std::array<std::int64_t,2>,Tile> tiles;
    for(const auto& donor:join.fine){
        w.node();
        require(ml_same_layer(donor.side.active.layer,fine.declaration->layer),
            "ML_INTERFACE_LAYER","active ordered donor must belong to the host fine layer",join);
        const auto window=ml_fine_rectangle(join,fine,tiling,donor);
        const auto strip=bind(def,join,donor,window,-sigma,w);
        const auto& index=strip.plane.grid_face.tangent_index;
        auto found=tiles.find(index);
        if(found==tiles.end()){
            w.record(1+strip_count);
            found=tiles.emplace(index,Tile{}).first;
        }
        auto& tile=found->second;
        require(!tile.strips[strip.layer]&&(!tile.host||tile.host==&strip.cell),"ML_INTERFACE_COVERAGE",
            "each ordered fine layer must occur once on its actual tile",join);
        tile.host=&strip.cell;
        tile.strips[strip.layer]=&donor;
        same_order(join,*proof[strip.layer],strip,w);
    }
    require(tiles.size()==tiling.count,"ML_INTERFACE_COVERAGE","incomplete ordered rectangle coverage",join);
    std::vector<MLInterfacePiece> result;
    for(const auto& entry:tiles)for(std::size_t i=0;i<coarse.size();++i){
        const auto* strip=entry.second.strips[i];
        require(strip&&strip->material==coarse[i]->material,"ML_INTERFACE_COVERAGE",
            "matching complete strips require the same original material",join);
        // The same strict signs on the same physical plane cut out the
        // entire child strip. No chord approximation or point probe is used.
        w.record();
        auto support=HierarchyFaceSupportAccess::native(strip->side.donor.face().original_geometry());
        result.push_back({{coarse[i]->side,strip->side},std::move(support)});
    }
    return result;
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-12-20 01:13 +0800 | Kunpeng Zhong | create (Codex-assisted)

// 2026-12-20 01:15 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 01:24 +0800 | Kunpeng Zhong | edit (Codex-assisted)
