// SPDX-License-Identifier: GPL-3.0-only
#include "gallery_output.hpp"
#include <algoplasma/geometry/line_partition.hpp>
#include <gmpxx.h>
#include <nlohmann/json.hpp>
#include <iostream>

namespace gallery {
using json = nlohmann::json;
using algoplasma::geometry::FaceRole;

void write_four(const eb::CheckedDefinition& definition, const eb::ImplicitTopologySnapshot& graph,
                const eb::AnalysisBudget& budget) {
    json fragments = json::array(), faces = json::array(), columns = json::array();
    for (const auto& body : graph.fragments()) {
        const auto* cell = checked(graph.cell(body.cell));
        fragments.push_back({{"id",body.id.ordinal()}, {"cell",cell->cell.index[0]}, {"material",body.material.value}});
    }
    std::vector<const eb::ImplicitFaceRecord*> openings;
    for (const auto& face : graph.faces()) {
        const auto& a = face.sides[0].fragment;
        const auto& b = face.sides[1].fragment;
        if (!a || !b) continue;
        if (face.role == FaceRole::OrdinaryChannel) openings.push_back(&face);
        faces.push_back({{"id",face.id.ordinal()}, {"ends",{a->ordinal(),b->ordinal()}},
                         {"role",face.role == FaceRole::OrdinaryChannel ? "opening" : "eb"}});
    }

    // On the shared face x = 15/32, ask M02 for the two source roots in each vertical line.
    // Use a rational witness strictly between consecutive root enclosures to identify the opening.
    constexpr int n = 64;
    for (int i = 0; i <= n; ++i) {
        const auto y = std::to_string(i) + "/64";
        const double display_y = static_cast<double>(i) / n;
        eb::LineRequest line{{{"p"},{"q"}}, {2,{".46875",std::to_string(display_y),"0"},"0","1"}, {}};
        const auto partition = checked(eb::partition_line(definition, line));
        if (partition.completeness() != eb::LineCompleteness::Complete || partition.roots().size() != 2)
            throw std::runtime_error("Expected two resolved roots on this sample line");
        mpq_class low = 0;
        json heights = json::object(), bands = json::array();
        for (std::size_t j = 0; j <= partition.roots().size(); ++j) {
            mpq_class high = 1, next = 1;
            if (j < partition.roots().size()) {
                const auto& root = partition.roots()[j];
                const auto location = checked(root.support.locate("1e-12"));
                if (!location.target_reached || root.sources.size() != 1)
                    throw std::runtime_error("A display root needs one identified source and a narrow enclosure");
                high = mpq_class(location.lower); next = mpq_class(location.upper);
                const mpq_class centre = (high+next)/2;
                heights[root.sources.front().source.value] = centre.get_d();
            }
            if (low >= high) throw std::runtime_error("Source enclosures do not leave a strict interval");
            const mpq_class mid = (low+high)/2;
            const eb::ExactPhysicalPoint point{eb::Coordinates::XYZ, {"15/32",y,mid.get_str()}};
            const eb::ImplicitFaceRecord* owner = nullptr;
            for (const auto* face : openings) {
                const auto hit = checked(face->geometry.query(point, budget));
                if (hit.state != eb::GeometryQueryState::Complete || !hit.location)
                    throw std::runtime_error("Incomplete finite face query");
                if (*hit.location == eb::FacePointState::Outside) continue;
                if (owner) throw std::runtime_error("Two openings claim the same sample");
                owner = face;
            }
            if (!owner) throw std::runtime_error("Missing opening on the shared face");
            bands.push_back(owner->id.ordinal());
            low = next;
        }
        columns.push_back({{"y",display_y}, {"roots",heights}, {"openings_bottom_to_top",bands}});
    }
    std::cout << json{{"fragments",fragments}, {"faces",faces}, {"columns",columns}}.dump() << '\n';
}
}

// 2026-12-07 12:20 +08:00 | Kunpeng Zhong | create (Codex-assisted)

// 2026-12-20 17:30 +0800 | Kunpeng Zhong | edit (Codex-assisted)
