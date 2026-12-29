// SPDX-License-Identifier: GPL-3.0-only
#include "moment_cases.hpp"
#include <set>

using namespace moment_cases;

int main() try {
    // One cell on either side of x=0. Only the right cell is cut by z=0.
    Input input;
    input.functions = {{{"p"}, "x"}, {{"q"}, "z"}};
    input.materials = {{"A"}, {"B"}, {"C"}};
    input.rules = {{{"a"}, {"A"}, "p<0"}, {{"b"}, {"B"}, "p>0&&q>0"}, {{"c"}, {"C"}, "p>0&&q<0"}};
    auto request = cube();
    request.grid.edges = {{{"-1","0","1"}, {"-1","1"}, {"-1","1"}}};
    const auto graph = snapshot(build_material_topology(take(check(input)), request));
    expect(graph.fragments().size() == 3, "expected exactly three material bodies");

    const auto point = [](const char* z) {
        return ExactPhysicalPoint{Coordinates::XYZ, {"0", "1/3", z}};
    };
    std::set<std::size_t> interfaces;
    std::set<std::set<std::string>> pairs;
    for (const auto& face : graph.faces()) {
        if (face.role != g::FaceRole::MaterialInterface) continue;
        interfaces.insert(face.id.ordinal());
        std::set<std::string> names;
        for (const auto& side : face.sides)
            names.insert(take(graph.fragment(side.fragment.value()))->material.value);
        pairs.insert(names);
        if (!names.count("A")) continue;
        const bool upper = names.count("B");
        const auto support = face.geometry.shared_support();
        expect(support && take(support->query(point(upper ? "1/2" : "-1/2"), request.budget)).location
                         == FacePointState::Interior, "wrong shared half");
        expect(take(support->query(point(upper ? "-1/2" : "1/2"), request.budget)).location
               == FacePointState::Outside, "shared face leaks across the junction");
        expect(face.sides[0].sigma == -face.sides[1].sigma, "inconsistent incidence signs");
    }
    expect(interfaces.size() == 3 && pairs == std::set<std::set<std::string>>{{"A","B"},{"A","C"},{"B","C"}},
           "each material pair needs a distinct interface");
    for (const auto& edge : graph.features()) {
        if (edge.dimension != 1 || !take(edge.geometry.query(point("0"), request.budget)).hit) continue;
        std::set<std::size_t> incident;
        for (auto id : edge.faces) if (interfaces.count(id.ordinal())) incident.insert(id.ordinal());
        if (incident == interfaces && edge.fragments.size() == 3) return 0;
    }
    throw std::runtime_error("missing triple line");
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}

// 2026-12-27 15:04 +0800 | Kunpeng Zhong | edit (Codex-assisted)
