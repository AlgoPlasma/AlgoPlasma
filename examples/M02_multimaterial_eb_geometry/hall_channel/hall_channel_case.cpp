// SPDX-License-Identifier: GPL-3.0-only
#include "hall_geometry.hpp"
#include <algoplasma/geometry/material_connectivity.hpp>
#include <nlohmann/json.hpp>
#include <algorithm>
#include <array>
#include <charconv>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace g = algoplasma::geometry;
namespace eb = g::implicit;
using json = nlohmann::json;

template<class T> T take(g::Result<T> result) {
    if (!result) {
        for (const auto& d : result.diagnostics) std::cerr << d.code << ": " << d.message << '\n';
        throw std::runtime_error("M02 call failed");
    }
    return std::move(*result.value);
}

int integer(std::string_view arg, int minimum) {
    int n = 0;
    const auto end = arg.data() + arg.size();
    const auto parsed = std::from_chars(arg.data(), end, n);
    if (parsed.ec != std::errc{} || parsed.ptr != end || n < minimum)
        throw std::runtime_error("expected a positive cell count or a nonnegative cell index");
    return n;
}

// Form mesh coordinates in SI from integer millimetres. Exact tangencies depend
// on the decimal supplied to M02. Round repeating decimals to 18 places.
std::string edge_metres(int lo_mm, int i, int n) {
    const std::int64_t numerator = std::int64_t{lo_mm} * (n-i) + 70LL * i;
    if (numerator == 0) return "0";
    const std::int64_t denominator = 1000LL * n;
    std::int64_t remainder = numerator < 0 ? -numerator : numerator;
    std::int64_t fraction = 0;
    int places = 0;
    while (remainder && places < 18) {
        remainder *= 10;
        fraction = 10 * fraction + remainder / denominator;
        remainder %= denominator;
        ++places;
    }
    if (2 * remainder >= denominator) ++fraction;
    auto digits = std::to_string(fraction);
    digits.insert(0, places - digits.size(), '0');
    return (numerator < 0 ? "-0." : "0.") + digits;
}

char material(eb::Workspace& ws, const eb::Box& point) {
    const auto q = take(ws.query(point));
    if (q.material.material) return q.material.material->value == "plasma" ? 'p' : 'w';
    return q.functions.front().sign == eb::Sign::Zero ? '0' : '?';
}

// Display pixels use the continuous point-query API, independently of the physical mesh.
json section(eb::Workspace& ws, bool xy, double at) {
    const int width = 100, height = xy ? 100 : 50;
    std::vector<std::string> rows(height, std::string(width, '?'));
    for (int j = 0; j < height; ++j) {
        for (int i = 0; i < width; ++i) {
            const double x = -.070 + .140 * (i + .5) / width;
            const double y = xy ? -.070 + .140 * (j + .5) / height : at;
            const double z = xy ? at : .070 * (j + .5) / height;
            rows[j][i] = material(ws, eb::binary_point({x, y, z}));
        }
    }
    return {{"plane", xy ? "xy" : "xz"}, {"at_m", at}, {"rows", rows}};
}

json topology(const eb::CheckedDefinition& definition, const eb::MaterialTopologyRequest& req) {
    const auto outcome = take(eb::build_material_topology(definition, req));
    json result = {{"graph", nullptr}, {"diagnostics", json::array()}};
    for (const auto& failure : outcome.failures) {
        for (const auto& d : failure.diagnostics) {
            result["diagnostics"].push_back({{"stage",failure.stage}, {"code",d.code}, {"message",d.message}});
            std::cerr << req.grid.id << " / " << d.code << ": " << d.message << '\n';
        }
    }
    if (!outcome.snapshot) return result;

    // Preserve each native fragment and each two-sided face, including distinct openings.
    const auto& graph = *outcome.snapshot;
    auto& data = result["graph"] = {{"fragments",json::array()}, {"links",json::array()}};
    for (const auto& f : graph.fragments())
        data["fragments"].push_back({{"id",f.id.ordinal()}, {"cell",take(graph.cell(f.cell))->cell.index}, {"material",f.material.value}});
    for (const auto& f : graph.faces()) {
        const auto &left = f.sides[0].fragment, &right = f.sides[1].fragment;
        if (left && right) data["links"].push_back({{"face",f.id.ordinal()}, {"ends",{left->ordinal(),right->ordinal()}},
                                                    {"eb",f.role == g::FaceRole::MaterialInterface}});
    }
    return result;
}

int main(int argc, char** argv) try {
    const bool counts = argc == 5 && std::string_view(argv[4]) == "--connectivity";
    if (argc != 4 && argc != 7 && !counts)
        throw std::runtime_error("usage: hall_channel_case NX NY NZ [I J K | --connectivity]");
    const std::array<int,3> n{integer(argv[1],1), integer(argv[2],1), integer(argv[3],1)};
    eb::Input input;
    input.parameters = hall_channel::parameters();
    input.functions = {{{"f"}, hall_channel::expression(input.coordinates)}};
    input.materials = {{"plasma"}, {"wall"}};
    input.rules = {{{"channel"},{"plasma"},"f<0"}, {{"solid"},{"wall"},"f>0"}};
    const auto definition = take(eb::check(input));
    auto ws = take(eb::prepare(definition)).make_workspace();

    eb::MaterialTopologyRequest req;
    req.grid.id = "hall"; req.grid.version = "1"; req.geometry_version = "3"; req.version = "1";
    if (counts) {
        // Explicit size allowance for this example. Keep the plotting defaults small.
        if (*std::max_element(n.begin(), n.end()) > 256)
            throw std::runtime_error("this example budgets up to 256 cells per axis");
        req.limits.maximum_cells = 256u * 256 * 256;
    }
    std::size_t cells = 1;
    for (int axis = 0; axis < 3; ++axis) {
        if (req.limits.maximum_cells / cells < static_cast<unsigned>(n[axis]))
            throw std::runtime_error("mesh exceeds the M02 request's maximum_cells");
        cells *= n[axis];
        const int lo = axis == 2 ? 0 : -70;
        for (int i = 0; i <= n[axis]; ++i)
            req.grid.edges[axis].push_back(edge_metres(lo, i, n[axis]));
    }
    req.budget.maximum_nodes = 16777216; req.budget.maximum_records = 33554432;
    req.budget.maximum_evaluations = 4194304; req.budget.maximum_comparisons = 8388608;
    req.budget.maximum_traces = 32768; req.budget.maximum_location_calls = 2097152;
    req.budget.line.maximum_refinement_steps = 256;
    if (counts) {
        // Output limits cover real 3D entities. The transverse construction
        // budget scales with the x-y footprint for this fixed geometry.
        const auto m = std::max<std::size_t>(4096, cells);
        const auto a = std::max<std::size_t>(4096, n[0] * n[1]);
        req.limits.maximum_fragments = 16*m; req.limits.maximum_faces = 32*m;
        req.limits.maximum_incidences = 128*m; req.limits.maximum_relations = 2048*a;
        req.limits.maximum_pieces = 256*a; req.limits.maximum_source_bindings = 512*a;
        req.budget.maximum_nodes = 16384*a; req.budget.maximum_records = 32768*a;
        req.budget.maximum_evaluations = req.budget.maximum_location_calls = 1024*a;
        req.budget.maximum_comparisons = 8192*a; req.budget.maximum_traces = 64*a;
        req.budget.maximum_refinement_steps = 1024*a;
        auto graph = take(eb::build_material_topology(definition, req, eb::ConnectivityOnly{}));
        const auto& s = graph.statistics();
        std::size_t openings = 0, interfaces = 0, exterior = 0;
        graph.for_each_face([&](const eb::ConnectivityFace& f) {
            if (f.role == g::FaceRole::OrdinaryChannel) ++openings;
            else if (f.role == g::FaceRole::MaterialInterface) ++interfaces;
            else ++exterior;
        });
        std::cout << json{{"cells", s.cells}, {"fragments", s.fragments}, {"openings", openings},
                          {"eb", interfaces}, {"exterior", exterior}, {"incidences", s.incidences}} << '\n';
        return 0;
    }
    const bool focus_cell = argc == 7;
    // Default local check: the first entire mesh layer above z = 25 mm. Optionally focus on cell I,J,K.
    std::array<int,3> lo{0,0,25*n[2]/70 + 1}, hi{n[0],n[1],lo[2]+1};
    if (focus_cell) {
        for (int a = 0; a < 3; ++a) {
            lo[a] = integer(argv[4+a],0);
            if (lo[a] >= n[a]) throw std::runtime_error("cell index outside the physical mesh");
            hi[a] = lo[a] + 1;
        }
    }
    auto out = topology(definition, req);
    out["shape"] = n;
    out["edges_m"] = req.grid.edges;
    out["expression"] = input.functions.front().expression;
    for (const auto& p : input.parameters) out["parameters_m"][p.name] = p.value;
    if (focus_cell || (out["graph"].is_null() && lo[2] < n[2])) {
        req.grid.id = focus_cell ? "hall-cell" : "hall-outlet-layer";
        for (int a = 0; a < 3; ++a) {
            auto& edges = req.grid.edges[a];
            edges = std::vector<std::string>(edges.begin() + lo[a], edges.begin() + hi[a] + 1);
            req.grid.first_cell[a] = lo[a];
        }
        auto& local = out["local"] = topology(definition, req);
        local["lower"] = lo; local["upper"] = hi;
        local["kind"] = focus_cell ? "cell" : "layer";
    }
    // Check strict interiors independently. At exact EB probes, report the native Zero or unresolved sign.
    struct Probe { const char *x, *y, *z; char expected; };
    for (Probe p : {Probe{"0","0",".01",'w'}, {".04","0",".01",'p'}, {".06","0",".01",'w'},
                    {".064",".064",".01",'w'}, {".07",".07",".01",'w'}, {".07",".07",".05",'p'},
                    {"0","0",".05",'p'}, {".04","0",".025",'p'}, {".035","0",".01",'0'},
                    {".05","0",".01",'0'}, {".06","0",".025",'0'}}) {
        const char got = material(ws, take(eb::decimal_point({p.x,p.y,p.z})));
        out["probes"].push_back({{"xyz_m",{p.x,p.y,p.z}}, {"expected",std::string(1,p.expected)}, {"observed",std::string(1,got)}});
        if (got != p.expected && !(p.expected == '0' && got == '?'))
            throw std::runtime_error("material contradicts an analytical probe");
    }
    const auto middle = [&](int a) {
        const auto& e = req.grid.edges[a];
        return .5 * (std::stod(e.front()) + std::stod(e.back()));
    };
    out["sections"] = {section(ws,true,focus_cell ? middle(2) : .0125), section(ws,true,.045),
                       section(ws,false,focus_cell ? middle(1) : 0)};
    std::cout << out.dump() << '\n';
    const auto& requested = focus_cell ? out.at("local") : out;
    return requested.at("graph").is_null() ? 3 : 0;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

// 2026-12-01 18:22 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-01 18:31 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-01 18:37 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-01 18:39 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-01 19:16 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-01 22:33 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-17 13:23 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-17 13:56 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-17 15:58 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 17:30 +0800 | Kunpeng Zhong | edit (Codex-assisted)
