// SPDX-License-Identifier: GPL-3.0-only
#include "gallery_output.hpp"
#include <nlohmann/json.hpp>
#include <cmath>
#include <iostream>
#include <map>

namespace gallery {
using json = nlohmann::json;
using algoplasma::geometry::FaceRole;

namespace {
// Every chosen length in this example is an integer number of micrometres.
long micrometres(const std::string& metres) { return std::lround(std::stod(metres) * 1e6); }

struct Tile {
    long r0, r1, z0, z1, sector, sectors;
};
Tile tile(const eb::CylindricalGridView& grid, const eb::HierarchyCellRecord& cell) {
    const auto& ijk = cell.key.index;
    const auto& r = grid.radial_edges;
    const auto& z = grid.axial_edges;
    return {micrometres(r.at(ijk[0])), micrometres(r.at(ijk[0]+1)),
            micrometres(z.at(ijk[2])), micrometres(z.at(ijk[2]+1)), ijk[1],
            static_cast<long>(std::get<eb::FullTurnUniformSectors>(grid.angular).sectors)};
}
}

void write_hall(const eb::CylindricalMLHierarchy& h, const std::vector<eb::CylindricalGridView>& grids,
                const eb::HierarchyLevel& coarse) {
    json cells = json::array(), faces = json::array(), mg_bodies = json::array();
    std::map<std::string, std::pair<unsigned,std::size_t>> active_roots;
    for (const auto& grid : grids) {
        const auto* level = checked(h.level(grid.layer.ml));
        for (const auto& cell : level->cells()) {
            if (cell.covered) continue;
            // Radial grid edges coincide with both walls, so each active cell is pure here.
            if (cell.fragments.size() != 1) throw std::runtime_error("Expected one material in each aligned Hall cell");
            const auto* body = checked(level->fragment(cell.fragments.front()));
            if (body->roots.size() != 1 || !active_roots.emplace(body->roots.front().volume.key(),
                    std::make_pair(grid.layer.ml,body->id.ordinal())).second)
                throw std::runtime_error("Expected a unique original volume for each active cell");
            const auto t = tile(grid, cell);
            cells.push_back({{"level", grid.layer.ml}, {"id", body->id.ordinal()}, {"material", body->material.value},
                             {"r_um", {t.r0,t.r1}}, {"z_um", {t.z0,t.z1}}, {"sector", t.sector}, {"sectors", t.sectors}});
        }
    }
    for (const auto& face : h.interface_pieces()) {
        std::array<Tile,2> tiles;
        json ends = json::array();
        for (int i = 0; i < 2; ++i) {
            const auto& address = face.sides[i].active;
            const auto* level = checked(h.level(address.layer.ml));
            const auto* body = checked(level->fragment(address.fragment));
            tiles[i] = tile(grids.at(address.layer.ml), level->cells().at(body->cell));
            ends.push_back({{"level",address.layer.ml}, {"id",body->id.ordinal()}, {"material",body->material.value},
                            {"sigma",face.sides[i].original.sigma}});
        }
        const auto& t = tiles[1];
        const long z = t.z0 == tiles[0].z1 ? t.z0 : t.z1;
        if (z != tiles[0].z0 && z != tiles[0].z1) throw std::runtime_error("Expected a shared axial face");
        // Verify the annular sector against the actual finite support. The angle is in radians.
        eb::ExactPhysicalPoint middle{eb::Coordinates::RPhiZ, {
            std::to_string(t.r0+t.r1)+"/2000000", std::to_string(314159*(2*t.sector+1))+"/"+std::to_string(100000*t.sectors),
            std::to_string(z)+"/1000000"}};
        const auto hit = checked(face.geometry.query(middle));
        if (hit.state != eb::GeometryQueryState::Complete || hit.location != eb::FacePointState::Interior)
            throw std::runtime_error("The fine sector midpoint is outside its reported opening");
        json via = json::array();
        for (const auto& step : checked(h.intermediate_sources(faces.size()))) via.push_back(step.inherited.layer.ml);
        faces.push_back({{"id",faces.size()}, {"role",face.role == FaceRole::MaterialInterface ? "eb" : "opening"},
                         {"r_um",{t.r0,t.r1}}, {"z_um",z}, {"sector",t.sector}, {"sectors",t.sectors},
                         {"ends",ends}, {"intermediate",via}});
    }
    for (const auto& body : coarse.fragments()) {
        json roots = json::array();
        for (const auto& root : body.roots) roots.push_back(active_roots.at(root.volume.key()));
        mg_bodies.push_back({{"id",body.id.ordinal()}, {"material",body.material.value}, {"active_roots",roots}});
    }
    std::cout << json{{"cells",cells}, {"interfaces",faces}, {"mg_bodies",mg_bodies},
                      {"mg_cell_count",coarse.cells().size()}, {"mg_evaluations",coarse.consumption().evaluations}}.dump() << '\n';
}
}

int main() try {
    const auto hall = gallery::hall_levels();
    gallery::write_hall(hall.hierarchy, hall.grids, hall.coarse);
} catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }

// 2026-12-27 14:57 +0800 | Kunpeng Zhong | edit (Codex-assisted)
