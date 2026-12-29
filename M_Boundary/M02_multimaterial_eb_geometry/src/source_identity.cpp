// SPDX-License-Identifier: GPL-3.0-only
#include "boundary_preparation_detail.hpp"
namespace algoplasma::geometry::implicit::detail {
namespace {
struct Encoding {
    std::size_t limit;std::string value;
    void add(const std::string& token){auto n=std::to_string(token.size());auto room=limit-value.size();if(n.size()+1>room||token.size()>room-n.size()-1)fail("BOUNDARY_IDENTITY_BUDGET","identity encoding exceeds its character quota before append","identity");value+=n;value+=':';value+=token;}
    void number(std::size_t n){add(std::to_string(n));}
};
void layer(Encoding& e,const std::string& grid,const std::string& version,LayerKey key){e.add(grid);e.add(version);e.number(key.ml);e.number(key.mg);}
}
std::shared_ptr<const std::string> source_identity(const CheckedDefinition& definition,std::size_t limit){
    if(!limit||limit>4*Limits::document_bytes)fail("BOUNDARY_IDENTITY_BUDGET","identity character quota must be in [1,4194304]","identity");
    Encoding e{limit,{}};const auto& in=definition.input();e.add("implicit-boundary-definition-v1");e.number(in.schema_version);e.number(static_cast<std::size_t>(in.coordinates));e.add(in.length_unit);e.add(in.angle_unit);
    e.number(in.parameters.size());for(const auto& p:in.parameters){e.add(p.name);e.add(p.value);}
    e.number(in.functions.size());for(const auto& p:in.functions){e.add(p.id.value);e.add(p.expression);}
    e.number(in.materials.size());for(const auto& p:in.materials)e.add(p.value);
    e.number(in.rules.size());for(const auto& p:in.rules){e.add(p.region.value);e.add(p.material.value);e.add(p.expression);}
    e.number(in.surfaces.size());for(const auto& p:in.surfaces){e.add(p.tag.value);e.add(p.source.value);e.number(p.negative_material.has_value());if(p.negative_material)e.add(p.negative_material->value);e.number(p.positive_material.has_value());if(p.positive_material)e.add(p.positive_material->value);}
    charge_record();return std::make_shared<const std::string>(std::move(e.value));
}
std::string scalar_address(const LineRequest& r,std::size_t chars,std::size_t bits){
    Encoding e{chars,{}};e.add("closed-original-scalar-v1");e.number(r.sources.size());for(const auto& s:r.sources)e.add(s.value);e.number(r.binding.axis);
    for(int a=0;a<3;++a)if(a!=r.binding.axis)e.add(text(original_rational(r.binding.fixed[a],bits)));
    e.add(text(original_rational(r.binding.lower,bits)));e.add(text(original_rational(r.binding.upper,bits)));return std::move(e.value);
}
std::string edge_address(const GridEdgeKey& k){Encoding e{8192,{}};e.add("edge");layer(e,k.grid,k.version,k.layer);e.number(k.axis);e.add(std::to_string(k.interval_index));for(auto x:k.fixed_index)e.add(std::to_string(x));return std::move(e.value);}
std::string face_address(const GridFaceKey& k){Encoding e{8192,{}};e.add("face");layer(e,k.grid,k.version,k.layer);e.number(k.axis);e.add(std::to_string(k.fixed_index));for(auto x:k.tangent_index)e.add(std::to_string(x));return std::move(e.value);}
std::string cell_address(const CellKey& k){Encoding e{8192,{}};e.add("cell");layer(e,k.grid,k.version,k.layer);for(auto x:k.index)e.add(std::to_string(x));return std::move(e.value);}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
