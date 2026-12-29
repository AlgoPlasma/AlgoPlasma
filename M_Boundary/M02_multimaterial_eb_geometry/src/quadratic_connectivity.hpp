// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "material_connectivity_detail.hpp"

namespace algoplasma::geometry::implicit::detail {
/// A single owner indexes the label directly. Multiple owners are ordered
/// by source sign, then by their first monotone subbox. first is the number
/// of negative owners in that case.
struct QuadraticCellView {std::size_t first,count;};
bool try_quadratic_connectivity(const CheckedDefinition&,const SourceId&,
    const MaterialTopologyRequest&,ConnectivityData&,AnalysisWork&);
QuadraticCellView quadratic_cell(const QuadraticConnectivity&,LocalIndex);
void walk_quadratic(const ConnectivityData&,const FragmentAddress*,void*,
                    void(*)(void*,const ConnectivityFace&,unsigned));
}

// 2026-12-17 16:25 +0800 | Kunpeng Zhong | create (Codex-assisted)
