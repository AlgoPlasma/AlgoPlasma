// SPDX-License-Identifier: Apache-2.0
// 2026-12-17 02:04 +08:00 | Yingjie Chen | Codex-assisted
// 2026-12-17 02:17 +08:00 | Yingjie Chen | Codex-assisted
#pragma once

#include <array>
#include <cstdint>
#include <random>
#include <vector>

namespace xe {
inline constexpr double pi = 3.14159265358979323846;
inline constexpr double mass = 2.1801714e-25, weight = 1e11, dt = 0.2e-6, dx = 50e-6;
inline constexpr int seed = 341291;

// All inventory and crossing diagnostics use the same half-open bands (m).
inline constexpr double slab_lo = .035, slab_hi = .040;
inline constexpr std::array<double, 4> band_edges{.025, .035, .050, .060};
inline int plume_band(double r, double z) {
    if (z < slab_lo || z >= slab_hi) return -1;
    if (r >= band_edges[0] && r < band_edges[1]) return 0;
    if (r >= band_edges[2] && r < band_edges[3]) return 1;
    return -1;
}

void check_band_visits();

struct Particle {
    double r, z;                      // m
    std::array<double, 3> velocity;    // (r, theta, z), m/s
    int cell;                         // global collision cell k * nr + i
    double entered = 0;               // entry time into current plume band, s
};

struct ImpactStats {
    std::int64_t hits{};
    double before{}, after{};
};

struct VisitStats {
    std::int64_t entries{}, departures{};
    double residence_s{};  // sum over visits ending in the window
};

// Local sums in m/s. Multiply by mass * weight to obtain axial impulse.
struct Budget {
    std::int64_t injected{}, escaped{}, crossings{}, inward{};
    double injected_vz{};
    std::array<double, 3> outlet_vz{}; // downstream, radial, upstream
    // Incident vz < 0, then >= 0. Wall order follows Face in transport.cpp.
    std::array<std::array<ImpactStats, 6>, 2> walls{};
    std::array<VisitStats, 2> bands{}; // inner, outer
};

// Each MPI rank owns a rectangular tile of complete collision cells. Particle
// exchange precedes local collisions, so the neutral test needs no guard cells.
class Transport {
public:
    explicit Transport(int block = 10);
    double volume(int i) const; // full annulus at radial collision index i, m^3
    void advance(int step);     // one-based step, including migration and supply

    const int block, nr;
    std::vector<Particle> particles;
    Budget budget;

private:
    void locate(Particle& p) const;
    void migrate();
    std::array<double, 3> diffuse(int normal, double sign);
    double uniform() { return std::generate_canonical<double, 53>(rng); }

    int rank{};
    std::mt19937_64 rng;
    double low{}, high{}, supply{}, carry{};
    std::vector<int> owner;
};
} // namespace xe
