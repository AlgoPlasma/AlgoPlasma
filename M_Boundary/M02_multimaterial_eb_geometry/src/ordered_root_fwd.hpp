// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "ordered_clip_fwd.hpp"
#include "transverse_fwd.hpp"
#include "transverse_union_fwd.hpp"
#include "mother_geometry_fwd.hpp"
#include <memory>
#include <cstddef>
#include <optional>
#include <variant>
namespace algoplasma::geometry::implicit::detail {
struct OrderedRootContext;
struct OrderedGridData;
struct FullOrderedFaceAddress {std::shared_ptr<const OrderedRootContext> owner;std::size_t index=0;};
struct FullOrderedVolumeAddress {std::shared_ptr<const OrderedRootContext> owner;std::size_t layer=0;std::optional<std::size_t> cell=std::nullopt;};
struct FullOrderedFeatureAddress {std::shared_ptr<const OrderedRootContext> owner;std::size_t index=0;};
struct OrderedFaceRef {
    std::variant<FullOrderedFaceAddress,ClipFaceAddress,TransverseFaceAddress,TransverseUnionFaceAddress,MotherFaceAddress> address;
    OrderedFaceRef(std::shared_ptr<const OrderedRootContext> p,std::size_t i):address(FullOrderedFaceAddress{std::move(p),i}){}
    explicit OrderedFaceRef(ClipFaceAddress p):address(std::move(p)){}
    explicit OrderedFaceRef(TransverseFaceAddress p):address(std::move(p)){}
    explicit OrderedFaceRef(TransverseUnionFaceAddress p):address(std::move(p)){}
    explicit OrderedFaceRef(MotherFaceAddress p):address(std::move(p)){}
    const MotherFaceAddress* mother()const noexcept{return std::get_if<MotherFaceAddress>(&address);}
    const TransverseUnionFaceAddress* material_union()const noexcept{return std::get_if<TransverseUnionFaceAddress>(&address);}
    const TransverseFaceAddress* transverse()const noexcept{return std::get_if<TransverseFaceAddress>(&address);}
    const FullOrderedFaceAddress& full()const{return std::get<FullOrderedFaceAddress>(address);}
    const ClipFaceAddress* clipped()const noexcept{return std::get_if<ClipFaceAddress>(&address);}
};
struct OrderedVolumeRef {
    std::variant<FullOrderedVolumeAddress,ClipVolumeAddress,TransverseVolumeAddress,TransverseUnionVolumeAddress,MotherVolumeAddress> address;
    OrderedVolumeRef(std::shared_ptr<const OrderedRootContext> p,std::size_t i,std::optional<std::size_t> cell=std::nullopt):address(FullOrderedVolumeAddress{std::move(p),i,cell}){}
    explicit OrderedVolumeRef(ClipVolumeAddress p):address(std::move(p)){}
    explicit OrderedVolumeRef(TransverseVolumeAddress p):address(std::move(p)){}
    explicit OrderedVolumeRef(TransverseUnionVolumeAddress p):address(std::move(p)){}
    explicit OrderedVolumeRef(MotherVolumeAddress p):address(std::move(p)){}
    const MotherVolumeAddress* mother()const noexcept{return std::get_if<MotherVolumeAddress>(&address);}
    const TransverseUnionVolumeAddress* material_union()const noexcept{return std::get_if<TransverseUnionVolumeAddress>(&address);}
    const TransverseVolumeAddress* transverse()const noexcept{return std::get_if<TransverseVolumeAddress>(&address);}
    const FullOrderedVolumeAddress& full()const{return std::get<FullOrderedVolumeAddress>(address);}
    const ClipVolumeAddress* clipped()const noexcept{return std::get_if<ClipVolumeAddress>(&address);}
};
struct OrderedFeatureRef {
    std::variant<FullOrderedFeatureAddress,ClipFeatureAddress,TransverseFeatureAddress,TransverseUnionFeatureAddress,MotherFeatureAddress> address;
    OrderedFeatureRef(std::shared_ptr<const OrderedRootContext> p,std::size_t i):address(FullOrderedFeatureAddress{std::move(p),i}){}
    explicit OrderedFeatureRef(ClipFeatureAddress p):address(std::move(p)){}
    explicit OrderedFeatureRef(TransverseFeatureAddress p):address(std::move(p)){}
    explicit OrderedFeatureRef(TransverseUnionFeatureAddress p):address(std::move(p)){}
    explicit OrderedFeatureRef(MotherFeatureAddress p):address(std::move(p)){}
    const MotherFeatureAddress* mother()const noexcept{return std::get_if<MotherFeatureAddress>(&address);}
    const TransverseUnionFeatureAddress* material_union()const noexcept{return std::get_if<TransverseUnionFeatureAddress>(&address);}
    const TransverseFeatureAddress* transverse()const noexcept{return std::get_if<TransverseFeatureAddress>(&address);}
    const FullOrderedFeatureAddress& full()const{return std::get<FullOrderedFeatureAddress>(address);}
    const ClipFeatureAddress* clipped()const noexcept{return std::get_if<ClipFeatureAddress>(&address);}
};
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
