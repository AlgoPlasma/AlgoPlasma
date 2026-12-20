// SPDX-License-Identifier: GPL-3.0-only
#include <algoplasma/geometry/material_connectivity.hpp>
#include <iostream>
#include <string_view>

using namespace algoplasma::geometry::implicit;

namespace {
void diagnostics(const std::vector<algoplasma::geometry::Diagnostic>& entries) {
    for (const auto& entry : entries)
        std::cerr << entry.code << " (" << entry.location << "): " << entry.message << "\n";
}

// The compact graph provides cell-local material labels and face incidences.
int sphere(const CheckedDefinition& definition, const MaterialTopologyRequest& request) {
    const auto built = build_material_topology(definition, request, ConnectivityOnly{});
    if (!built) { diagnostics(built.diagnostics); return 2; }

    const auto& graph = *built.value;
    const auto bodies = graph.fragments_at(request.grid.first_cell);
    std::size_t embedded = 0;
    graph.for_each_face([&](const auto& face) {
        embedded += face.role == algoplasma::geometry::FaceRole::MaterialInterface;
    });
    std::size_t plasma = 0, wall = 0;
    for (std::size_t i = 0; i < bodies.size(); ++i) {
        std::size_t uses = 0;
        graph.for_each_incident(bodies[i].address, [&](const auto&, unsigned) { ++uses; });
        if (bodies[i].material.value == "plasma") plasma = uses;
        if (bodies[i].material.value == "wall") wall = uses;
        std::cout << "material=" << bodies[i].material.value << " incidences=" << uses << '\n';
    }
    const auto& stats = graph.statistics();
    std::cout << "physical_cells=" << stats.cells << " fragments=" << stats.fragments
              << " eb_faces=" << embedded << " faces=" << stats.faces
              << " incidences=" << stats.incidences << '\n';
    // The spherical octant meets three walls. The outside meets all six.
    return stats.cells == 1 && stats.fragments == 2 && bodies.size() == 2 && embedded == 1 &&
        stats.faces == 10 && stats.incidences == 11 && plasma == 4 && wall == 7 ? 0 : 4;
}

// The double-cap case uses the full snapshot for a surface cutting both z caps.
int double_cap(const CheckedDefinition& definition, const MaterialTopologyRequest& request) {
    const auto built = build_material_topology(definition, request);
    if (!built) { diagnostics(built.diagnostics); return 2; }
    if (!built.value->snapshot) {
        // An incomplete outcome preserves the stage, physical cell and cause.
        for (const auto& failure : built.value->failures) {
            std::cerr << failure.stage;
            if (failure.cell) for (const auto index : failure.cell->index) std::cerr << ' ' << index;
            std::cerr << '\n';
            diagnostics(failure.diagnostics);
        }
        return 3;
    }
    const auto& graph = *built.value->snapshot;
    std::size_t embedded = 0;
    for (const auto& face : graph.faces())
        embedded += face.role == algoplasma::geometry::FaceRole::MaterialInterface;
    std::cout << "physical_cells=" << graph.cells().size() << " fragments=" << graph.fragments().size()
              << " eb_faces=" << embedded << " faces=" << graph.faces().size()
              << " incidences=" << graph.incidences().size() << '\n';
    return graph.cells().size() == 1 && graph.fragments().size() == 2 && embedded == 1 &&
        graph.faces().size() == 11 && graph.incidences().size() == 12 ? 0 : 4;
}

} // namespace

int main(int argc, char** argv) {
    const bool caps = argc == 2 && std::string_view(argv[1]) == "double-cap";
    if (argc != 1 && !caps) {
        std::cerr << "usage: material_topology_getting_started [double-cap]\n";
        return 1;
    }

    // Both examples use the same strict material rules on one Cartesian cell.
    Input input;
    input.functions = {{{"f"}, caps ? "z+exp(x*x+y*y)-5/4" : "x*x+y*y+z*z-1/4"}};
    input.materials = {{"plasma"}, {"wall"}};
    input.rules = {{{"inside"}, {"plasma"}, "f<0"},
                   {{"outside"}, {"wall"}, "f>0"}};
    const auto definition = check(std::move(input));
    if (!definition) { diagnostics(definition.diagnostics); return 1; }

    MaterialTopologyRequest request;
    request.grid.id = caps ? "double-cap" : "sphere";
    request.grid.version = "grid1";
    request.grid.edges = {{{"0", "1"}, {"0", "1"}, {"0", caps ? ".125" : "1"}}};
    request.geometry_version = "geometry1";
    request.version = "graph1";
    // Refinement depth and work limit the analysis inside the single physical
    // cell. The published faces do not include the internal analysis seams.
    request.maximum_local_depth = 3;
    request.budget.maximum_nodes = 16777216;
    request.budget.maximum_records = 33554432;
    request.budget.maximum_evaluations = 4194304;
    request.budget.maximum_comparisons = 8388608;
    request.budget.maximum_traces = 32768;
    request.budget.maximum_location_calls = 2097152;
    request.budget.line.maximum_refinement_steps = 256;
    return caps ? double_cap(*definition.value, request) : sphere(*definition.value, request);
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 14:33 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 17:34 +0800 | Kunpeng Zhong | edit (Codex-assisted)
