// SPDX-License-Identifier: GPL-3.0-only
#include "gallery_output.hpp"
#include <iostream>

namespace eb = algoplasma::geometry::implicit;
using gallery::checked;

int main() try {
    // The plane p and the curved sheet q divide the unit cube into four materials.
    eb::Input input;
    input.functions = {{{"p"}, "z-.5"}, {{"q"}, "x-.5+(y-.5)*(y-.5)/4+(z-.5)/8"}};
    input.materials = {{"A"}, {"B"}, {"C"}, {"D"}};
    input.rules = {{{"minus-minus"}, {"A"}, "p<0&&q<0"}, {{"minus-plus"}, {"B"}, "p<0&&q>0"},
                   {{"plus-minus"},  {"C"}, "p>0&&q<0"}, {{"plus-plus"},  {"D"}, "p>0&&q>0"}};
    const auto definition = checked(eb::check(input));

    // Two physical cells meet at x = 15/32 m. M02 discovers the fragments and openings.
    eb::MaterialTopologyRequest request;
    request.grid.id = "two cells"; request.grid.version = "1";
    request.grid.edges = {{{"0", ".46875", "1"}, {"0", "1"}, {"0", "1"}}};
    request.geometry_version = "two surfaces"; request.version = "gallery";
    request.budget.maximum_nodes = 16384; request.budget.maximum_records = 1048576;
    request.budget.maximum_comparisons = 4096;
    const auto built = checked(eb::build_material_topology(definition, request));
    if (!built.snapshot) {
        for (const auto& f : built.failures)
            for (const auto& d : f.diagnostics) std::cerr << d.code << " at " << d.location << ": " << d.message << '\n';
        return 1;
    }
    gallery::write_four(definition, *built.snapshot, request.budget);
} catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }

// 2026-12-07 12:20 +08:00 | Kunpeng Zhong | create (Codex-assisted)

// 2026-12-20 17:30 +0800 | Kunpeng Zhong | edit (Codex-assisted)
