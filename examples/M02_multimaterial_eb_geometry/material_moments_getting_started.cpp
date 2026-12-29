// SPDX-License-Identifier: GPL-3.0-only
#include <algoplasma/geometry/moments.hpp>
#include <cmath>
#include <iostream>
#include <stdexcept>

using namespace algoplasma::geometry::implicit;

template<class T> T checked(algoplasma::geometry::Result<T> r) {
    if (!r) {
        const auto& d = r.diagnostics.front();
        throw std::runtime_error(d.code + " " + d.location + " " + d.message);
    }
    return std::move(*r.value);
}

// One consumer of the polynomial p(x,y,z) = x^2. Shift each row to the
// origin using its own centre. The reference normal points out of plasma.
int main() try {
    Input input;
    input.functions = {{{"f"}, "x*x+y*y+z*z-1/4"}};
    input.materials = {{"plasma"}, {"wall"}};
    input.rules = {{{"inside"}, {"plasma"}, "f<0"}, {{"outside"}, {"wall"}, "f>0"}};
    MaterialTopologyRequest request;
    request.grid.id = "octant";
    request.grid.version = "grid1";
    for (auto& axis : request.grid.edges) axis = {"0", "1"};
    request.geometry_version = "geometry1";
    request.version = "graph1";
    request.budget.maximum_records = 33554432;
    request.budget.maximum_nodes = 16777216;
    request.budget.maximum_comparisons = 8388608;
    request.budget.maximum_evaluations = 4194304;
    auto graph = checked(build_material_topology(checked(check(std::move(input))), request, ConnectivityOnly{}));
    MomentRequest degrees;
    degrees.xyz = MomentDegrees{2, 2, 1};
    const auto geometry = checked(prepare_moments(graph, degrees));

    double volume = 0, average = 0, area = 0, trace = 0, flux = 0;
    const auto bodies = geometry.topology().fragments_at({});
    for (std::size_t i = 0; i < bodies.size(); ++i) {
        if (bodies[i].material.value != "plasma") continue;
        const auto v = checked(geometry.volume(bodies[i].address));
        const double c = v.center()[0];
        volume += checked(v.at({}));
        average += checked(v.at({2,0,0})) + 2*c*checked(v.at({1,0,0})) + c*c*checked(v.at({}));
    }
    average /= volume;
    geometry.topology().for_each_face([&](const auto& face) {
        if (face.role != algoplasma::geometry::FaceRole::MaterialInterface) return;
        const auto s = checked(geometry.face(face.key));
        const double c = s.center()[0];
        area += checked(s.area({}));
        trace += checked(s.area({2,0,0})) + 2*c*checked(s.area({1,0,0})) + c*c*checked(s.area({}));
        flux += 2*(checked(s.normal({1,0,0}))[0] + c*checked(s.normal({}))[0]);
    });
    std::cout << "volume=" << volume << " area=" << area << " average_x2=" << average
              << " trace_x2=" << trace << " gradient_flux=" << flux << '\n';
    const double pi = std::acos(-1.);
    return std::abs(volume-pi/48) < 1e-11 && std::abs(area-pi/8) < 1e-11 &&
           std::abs(average-1./20) < 1e-11 && std::abs(trace-pi/96) < 1e-11 &&
           std::abs(flux-pi/24) < 1e-11 ? 0 : 1;
} catch (const std::exception& ex) {
    std::cerr << ex.what() << '\n';
    return 2;
}

// 2026-12-25 16:49 +0800 | Kunpeng Zhong | create (Codex-assisted)
