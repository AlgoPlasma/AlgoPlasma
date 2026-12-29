// SPDX-License-Identifier: GPL-3.0-only
#include "../topology_gallery/gallery_output.hpp"
#include <algoplasma/geometry/active_material_interface_index.hpp>
#include <algoplasma/geometry/moments.hpp>
#include <array>
#include <cmath>
#include <iomanip>
#include <iostream>

namespace eb = algoplasma::geometry::implicit;
using gallery::checked;
constexpr unsigned degree = 8;
using Moments = std::array<double, degree + 1>;

// Each row has its own centre. Expand r^p = ((r - c) + c)^p before summing.
template<class Read>
void add_radial(Moments& sum, double c, Read read) {
    Moments local{};
    for (unsigned k = 0; k <= degree; ++k) local[k] = read(k);
    for (unsigned p = 0; p <= degree; ++p) {
        unsigned choose = 1;
        for (unsigned k = 0; k <= p; ++k) {
            sum[p] += choose * std::pow(c, int(p - k)) * local[k];
            choose = choose * (p - k) / (k + 1);
        }
    }
}

int main() try {
    const auto hall = gallery::hall_levels();
    eb::MomentRequest request;
    request.xyz.reset();  // Axisymmetric case. RZ already includes the angular measure.
    request.rz = eb::MomentDegrees{degree, degree, degree};
    const auto ml = checked(eb::prepare_moments(hall.hierarchy, request));
    const auto mg = checked(eb::prepare_moments(checked(ml.level(0)), hall.coarse));

    // One MG cell. Its plasma body includes the channel and the downstream plume.
    Moments volume{}, outlet{}, wall{};
    for (const auto& body : mg.topology().fragments()) {
        if (body.material.value != "plasma") continue;
        const auto v = checked(mg.rz_volume(body.id));
        add_radial(volume, v.center()[0], [&](unsigned k) { return checked(v.at({k, 0})); });
    }

    // At the exit, ML0 meets ML2 directly. Keep only the open annulus.
    const auto& pieces = ml.topology().interface_pieces();
    for (std::size_t i = 0; i < pieces.size(); ++i) {
        const auto& piece = pieces[i];
        if (piece.sides[0].active.layer.ml != 0 || piece.sides[1].active.layer.ml != 2 ||
            piece.role != algoplasma::geometry::FaceRole::OrdinaryChannel) continue;
        const auto f = checked(ml.rz_interface_piece(i));
        add_radial(outlet, f.center()[0], [&](unsigned k) { return checked(f.area({k, 0})); });
    }

    // The plasma-side sign turns each reference normal into an outward normal.
    const auto eb_faces = checked(eb::build_active_material_interface_index(ml.topology()));
    for (auto i : eb_faces.select({"plasma"}, {"wall"})) {
        const auto& face = eb_faces.faces().at(i);
        const auto& plasma = face.sides[face.sides[0].material.value == "plasma" ? 0 : 1];
        const auto f = checked(ml.rz_active_face(face.origin));
        add_radial(wall, f.center()[0], [&](unsigned k) {
            return plasma.sigma * checked(f.normal({k, 0}))[0];  // component n_r
        });
    }

    std::cout << "p,volume,outlet,wall_nr\n" << std::setprecision(17);
    for (unsigned p = 0; p <= degree; ++p)
        std::cout << p << ',' << volume[p] << ',' << outlet[p] << ',' << wall[p] << '\n';
} catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }

// 2026-12-27 15:12 +0800 | Kunpeng Zhong | create (Codex-assisted)
