// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "rectilinear_geometry.hpp"
#include "piecewise_affine_detail.hpp"

namespace algoplasma::geometry::implicit::detail::rectilinear {
using geometry_internal::Q;
using geometry_internal::Work;
struct Axis {
    std::vector<Q> knots;
    std::vector<std::size_t> host; // Physical host of each refined interval.
    std::vector<std::size_t> sector; // Event-sector index, independent of mesh refinements.
};
struct Evidence {
    std::vector<SourceEvidence> signs;
    std::optional<std::size_t> label;
};
struct Branch {
    enum Kind {Leaf,Minimum,Maximum,Reverse} kind=Leaf;
    std::size_t a=0,b=0;
    std::optional<PiecewiseAffineRef> proof;
    unsigned directions=0;
    std::map<LocalIndex,int> signs;
};
struct Formula {SourceId id;std::size_t root;};
struct Partition {
    std::array<Axis,3> axes;
    std::vector<Branch> branches;
    std::vector<Formula> sources;
    std::vector<MaterialQuery> labels;
    std::map<LocalIndex,Evidence> cache;
    bool refine(const CheckedDefinition&,const std::vector<SourceId>&,const ExactGridDescriptor&,Work&);
    LocalIndex host(LocalIndex)const;
    const Evidence& interior(LocalIndex,const CheckedDefinition&,Work&);
    Evidence& classify(LocalIndex,int axis,Work&);
};
/// No result may escape if ownership or a zero seam remains unproved.
struct Uncertified {};
}

// 2026-12-26 17:13 +0800 | Kunpeng Zhong | create (Codex-assisted)
