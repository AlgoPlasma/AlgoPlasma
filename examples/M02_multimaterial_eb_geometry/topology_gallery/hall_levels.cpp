// SPDX-License-Identifier: GPL-3.0-only
#include "../hall_channel/hall_geometry.hpp"
#include "gallery_output.hpp"
#include <iostream>

namespace eb = algoplasma::geometry::implicit;
using gallery::checked;

int main() try {
    // Original Hall channel in SI units. The whole cylindrical domain is r <= 70 mm.
    eb::Input input;
    input.coordinates = eb::Coordinates::RPhiZ;
    input.parameters = hall_channel::parameters();
    input.functions = {{{"f"}, hall_channel::expression(input.coordinates)}};
    input.materials = {{"plasma"}, {"wall"}};
    input.rules = {{{"gas"}, {"plasma"}, "f<0"}, {{"solid"}, {"wall"}, "f>0"}};
    const auto definition = checked(eb::check(input));

    // The host owns these edges. Each level halves the angular and axial step inside a parent cell.
    const std::vector<std::string> r{"0", ".035", ".050", ".070"};
    const std::vector<std::string> z0{"0", ".025", ".070"};
    const std::vector<std::string> z1{"0", ".0125", ".025", ".0475", ".070"};
    const std::vector<std::string> z2{"0", ".00625", ".0125", ".01875", ".025", ".03625", ".0475", ".05875", ".070"};
    const std::vector<eb::CylindricalGridView> grids{
        {"Hall", "0", {0,0}, r, z0, eb::FullTurnUniformSectors{4}},
        {"Hall", "1", {1,0}, r, z1, eb::FullTurnUniformSectors{8}},
        {"Hall", "2", {2,0}, r, z2, eb::FullTurnUniformSectors{16}}};

    // ML1 covers z = 0..25 mm. ML2 covers the upper half of that band, z = 12.5..25 mm.
    auto band = [&](int sectors, int first_z, int end_z) {
        std::vector<eb::FineCellPresence> cells;
        for (int i = 0; i < static_cast<int>(r.size()) - 1; ++i)
            for (int j = 0; j < sectors; ++j)
                for (int k = first_z; k < end_z; ++k) cells.push_back({{i,j,k}, true});
        return cells;
    };
    const auto ml1 = band(8, 0, 2), ml2 = band(16, 2, 4);
    const std::vector<eb::CylindricalMLCoverageView> coverage{{{1,2,2}, ml1}, {{1,2,2}, ml2}};
    eb::MaterialTopologyOptions options;
    options.geometry_version = "hall-v3"; options.version = "gallery";
    options.budget.maximum_nodes = options.budget.maximum_comparisons = 1u << 21;
    options.budget.maximum_records = 1u << 24;
    options.budget.maximum_evaluations = 12000;
    const auto hierarchy = checked(eb::build_ml_material_topology(definition, grids, coverage, options));

    // Coarsen ML0 into one MG cell using the already built graph.
    const std::vector<std::string> extent{"0", ".070"};
    const eb::CylindricalGridView target{"Hall MG", "1", {0,1}, extent, extent, eb::FullTurnUniformSectors{1}};
    eb::MGCoarseningOptions step{{3,4,2}, "one cell", options.budget, options.limits};
    step.budget.maximum_evaluations = 0;
    const auto coarse = checked(eb::coarsen_material_topology(*checked(hierarchy.level(0)), target, step));
    gallery::write_hall(hierarchy, grids, coarse);
} catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }

// 2026-12-07 12:20 +08:00 | Kunpeng Zhong | create (Codex-assisted)
// 2026-12-07 12:26 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-17 13:23 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-17 13:56 +0800 | Kunpeng Zhong | edit (Codex-assisted)
