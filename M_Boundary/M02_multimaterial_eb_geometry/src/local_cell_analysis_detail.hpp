// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "local_cell_analysis.hpp"
#include "finite_geometry_detail.hpp"

namespace algoplasma::geometry::implicit::detail::local_cell_internal {
struct ObservedFailure { std::vector<Diagnostic> diagnostics; };

void account_text(const std::string&);
void account_grid(const CartesianGrid3&);
ExactGridDescriptor validate_physical_root(const CheckedDefinition&,const FaceAssemblyRequest&,const CellKey&,AnalysisWork&,
    bool require_two_declared_materials=true);
void analyze(const CheckedDefinition&,const FaceAssemblyRequest&,LocalCellAnalysisAttempt&,AnalysisWork&,std::size_t* calls=nullptr,
    SingleSourceMaterialQuota* =nullptr);
std::string midpoint(const geometry_internal::Q&,const geometry_internal::Q&,geometry_internal::Work&);
std::string private_grid_name(const ExactGridDescriptor&,const CellKey&,const std::string& geometry_version,const std::string& purpose);
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
