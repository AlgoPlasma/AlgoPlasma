// SPDX-License-Identifier: GPL-3.0-only
#include "implicit_feature_contacts.hpp"
#include "implicit_topology_detail.hpp"
#include "compact_topology_signature.hpp"
#include <limits>
#include <memory>
namespace algoplasma::geometry::implicit::detail {
namespace {
void append(std::string& value,const std::string& part,std::size_t maximum,const char* code) {
    auto prefix=std::to_string(part.size());
    if(value.size()>maximum || prefix.size()+1>maximum-value.size() || part.size()>maximum-value.size()-prefix.size()-1)
        fail(code,"formal identity/signature character quota exceeded before append","identity");
    value+=prefix;value+=':';value+=part;
}
}
std::shared_ptr<const std::string> topology_identity(const CheckedDefinition&,const ImplicitTopologyRequest& request,const BoundaryComplex& complex) {
    std::string value;
    auto add=[&](const std::string& part){append(value,part,request.maximum_identity_characters,"TOPOLOGY_IDENTITY_BUDGET");};
    add("implicit-material-topology-v1");add(complex.preparation().definition_key());add(request.version);
    const auto& faces=request.boundary.preparation.faces;
    add(faces.geometry_version);add(faces.source.value);
    const auto& grid=complex.preparation().assembly().descriptor();
    add(grid.original.id);add(grid.original.version);
    add(std::to_string(grid.original.layer.ml));add(std::to_string(grid.original.layer.mg));
    for(int axis=0;axis<3;++axis) {
        add(std::to_string(grid.original.first_cell[axis]));add(std::to_string(grid.exact_edges[axis].size()));
        for(const auto& edge:grid.exact_edges[axis]) add(edge);
    }
    add(faces.preferred_cell_axis?std::to_string(*faces.preferred_cell_axis):"automatic-axis-order");
    charge_record();
    return std::make_shared<const std::string>(std::move(value));
}
namespace {
template<class Add>
void signature_fields(TopologyBuilder& b,const Add& add){
    auto index=[&](const auto& id){add(std::to_string(id.ordinal()));};
    auto count=[&](const auto& entries){add(std::to_string(entries.size()));};
    add(*b.out.input->identity);add(b.complex().signature());
    count(b.out.cells);
    for(const auto& cell:b.out.cells) {
        add("cell");add(cell.key);count(cell.fragments);for(const auto& fragment:cell.fragments) index(fragment);
    }
    count(b.out.fragments);
    for(const auto& fragment:b.out.fragments) {
        add("fragment");add(fragment.key);index(fragment.cell);add(fragment.material.value);add(fragment.volume.key());
        count(fragment.region_tags);for(const auto& tag:fragment.region_tags) add(tag.value);
        count(fragment.incidences);
        for(const auto& incidence:fragment.incidences) index(incidence);
    }
    count(b.out.faces);for(const auto& face:b.out.faces) {
        add("face");add(face.key);add(face.geometry.key());add(std::to_string(static_cast<int>(face.role)));
        add(std::to_string(static_cast<int>(face.direction.kind)));
        add(face.direction.axis?std::to_string(*face.direction.axis):"no-grid-axis");
        add(face.direction.source?face.direction.source->value:"no-gradient-source");
        for(const auto& side:face.sides) {
            add(std::to_string(static_cast<int>(side.kind)));add(std::to_string(side.sigma));
            add(side.fragment?std::to_string(side.fragment->ordinal()):"exterior");
        }
        count(face.surface_tags);for(const auto& tag:face.surface_tags) add(tag.value);
        count(face.edge_uses);for(auto use:face.edge_uses) index(use);
        count(face.point_uses);for(auto use:face.point_uses) index(use);
    }
    count(b.out.features);for(const auto& feature:b.out.features) {
        add("feature");add(feature.key);add(std::to_string(feature.dimension));add(feature.geometry.key());
        count(feature.boundary_features);for(auto id:feature.boundary_features) index(id);
        count(feature.edge_uses);for(auto id:feature.edge_uses) index(id);
        count(feature.point_uses);for(auto id:feature.point_uses) index(id);
        count(feature.faces);for(auto id:feature.faces) index(id);
        count(feature.fragments);for(auto id:feature.fragments) index(id);
    }
    count(b.out.edge_uses);for(const auto& use:b.out.edge_uses) {
        add("edge-use");index(use.face);index(use.feature);
        add(b.complex().face_uses().at(use.original_use->value).occurrence);
    }
    count(b.out.point_uses);for(const auto& use:b.out.point_uses) {
        add("point-use");index(use.face);index(use.feature);add(use.isolated?"isolated":"sector");
        add(b.complex().point_uses().at(use.original_use->value).occurrence);
        count(use.branches);for(auto branch:use.branches) index(branch.use);
    }
    count(b.out.incidences);for(const auto& incidence:b.out.incidences) {
        add("incidence");index(incidence.fragment);index(incidence.face);
        add(std::to_string(incidence.side));add(std::to_string(incidence.sigma));
    }
    append_feature_contacts(b.out,add);
}

// Length-only check for an early caller limit. The normal and large-field
// paths need no second traversal. Do not build or reserve a second string.
bool needs_compact_signature(TopologyBuilder& b){
    std::size_t remaining=CompactTopologySignature::legacy_limit;
    if(b.complex().signature().size()>=remaining)return true;
    bool large=false;
    signature_fields(b,[&](const std::string& part){
        if(large)return;
        const auto prefix=std::to_string(part.size()).size()+1;
        if(prefix>remaining||part.size()>remaining-prefix)large=true;
        else remaining-=prefix+part.size();
    });
    return large;
}
}
void topology_signature(TopologyBuilder& b) {
    constexpr auto error="TOPOLOGY_SIGNATURE_BUDGET";
    using Codec=CompactTopologySignature;
    const auto cap=b.request().maximum_signature_characters;
    auto& signature=b.out.signature;
    std::unique_ptr<Codec> compact;
    const auto exhausted=[&](){b.limit(cap,cap,error);};
    auto add=[&](const std::string& part){
        if(!b.single_source()){
            append(signature,part,cap,error);return;
        }
        const auto digits=std::to_string(part.size());
        const auto prefix=digits.size()+1;
        const auto maximum=std::numeric_limits<std::size_t>::max();
        if(part.size()>maximum/2-prefix)exhausted();
        const auto bytes=part.size()+prefix;
        // The quota limits stored characters. The work budget still covers
        // every original field, including repeated data and length prefixes.
        if(!compact&&bytes>std::min(cap,Codec::legacy_limit)-signature.size()){
            // Only a caller cap below the fixed format boundary can be
            // ambiguous. Preserve v1 failure *before* charging this field.
            if(cap<=Codec::version.size()||
               (bytes<=Codec::legacy_limit-signature.size()&&!needs_compact_signature(b)))exhausted();
            charge_record(sizeof(Codec));
            compact=std::make_unique<Codec>(signature,cap);
            std::string prior;
            signature.swap(prior);
            if(!compact->begin()||!compact->write(prior))exhausted();
        }
        charge_record(2*bytes);
        if(compact){
            if(!compact->write(digits)||!compact->write(":")||!compact->write(part))exhausted();
        }else{
            signature+=digits;signature+=':';signature+=part;
        }
    };
    signature_fields(b,add);
    if(compact&&!compact->finish())exhausted();
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 12:18 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 12:22 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 13:10 +0800 | Kunpeng Zhong | edit (Codex-assisted)
