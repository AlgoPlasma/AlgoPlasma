// SPDX-License-Identifier: Apache-2.0
// 2026-12-17 02:04 +08:00 | Yingjie Chen | Codex-assisted
// 2026-12-17 02:17 +08:00 | Yingjie Chen | Codex-assisted
// Neutral transport adapted from Yingjie Chen's Hall12 cold-flow solver.
#include "transport.hpp"

#include <mpi.h>
#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace xe {
namespace {
constexpr double inner = .035, outer = .050, back = .060, exit_z = .025;
constexpr double extent = .070, nudge = dx * 1e-10;
constexpr int cells = 1400; // location cells along each axis
enum Face { anode, channel_inner, channel_outer, lip_inner, lip_outer, wall_back,
            downstream, radial, upstream, none };
struct Impact {
    Face face = none;
    double fraction = 1;
};

double square(double x) { return x * x; }

Impact first_impact(const Particle& p, double elapsed) {
    Impact hit;
    const auto consider = [&](Face face, double f) {
        if (f >= 0 && f <= 1 && (hit.face == none || f < hit.fraction)) hit = {face, f};
    };
    // During a free segment the radius is hypot(r + x*f, y*f), 0 <= f <= 1.
    const double x = p.velocity[0] * elapsed, y = p.velocity[1] * elapsed;
    const double z = p.velocity[2] * elapsed;
    if (z < 0) {
        const double f0 = -p.z / z;
        if (f0 <= 1) {
            const double r = std::hypot(p.r + x * f0, y * f0);
            consider(r >= back ? upstream : anode, f0);
        }
        if (p.z >= exit_z && p.z + z <= exit_z) {
            const double f = (exit_z - p.z) / z;
            const double a = p.r + x * f, b = y * f;
            const double r = std::hypot(a, b), motion = a * x + b * y;
            // At an edge, test whether the continuation points into the solid.
            if (r < inner || (r == inner && motion < 0)) consider(lip_inner, f);
            if ((r > outer || (r == outer && motion >= 0)) &&
                (r < back || (r == back && motion < 0))) consider(lip_outer, f);
        }
    } else if (z > 0) {
        consider(downstream, (extent - p.z) / z);
    }

    const double reach = std::abs(x) + std::abs(y);
    const double a = x * x + y * y, b = p.r * x;
    const auto cylinder = [&](Face face, double radius, bool inward) {
        if (a == 0 || std::abs(p.r - radius) > reach) return;
        const double c = (p.r - radius) * (p.r + radius);
        const double disc = std::fma(-a, c, b * b);
        double f;
        if (disc > 0) {
            // The smaller root crosses inward. Avoid cancellation near a wall.
            const double q = -b - std::copysign(std::sqrt(disc), b);
            f = inward == !std::signbit(b) ? q / a : c / q;
        } else if (!inward && c == 0 && b == 0) {
            f = 0;
        } else {
            return;
        }
        const double axial = p.z + z * f;
        if (face == radial || (axial >= 0 && axial < exit_z)) consider(face, f);
    };
    cylinder(channel_inner, inner, true);
    cylinder(channel_outer, outer, false);
    cylinder(wall_back, back, true);
    cylinder(radial, extent, false);
    return hit;
}

// Record continuous crossings during one wall-free segment. Each visit is
// counted on entry. Its full duration is credited to the window of departure.
void observe(Particle& p, double start, double span, Budget& budget) {
    const auto [vr, vt, vz] = p.velocity;
    const double end_z = p.z + vz * span;
    if (p.z < exit_z && end_z >= exit_z) {
        const double t = (exit_z - p.z) / vz;
        const double x = p.r + vr * t, y = vt * t, r = std::hypot(x, y);
        if (r >= inner && r < outer) {
            ++budget.crossings;
            if (x * vr + y * vt < 0) ++budget.inward;
        }
    }
    if (span <= 0 || std::max(p.z, end_z) < slab_lo || std::min(p.z, end_z) >= slab_hi)
        return;

    // Split the segment at the two planes and up to two roots per cylinder.
    // Endpoints use the exact inventory convention. Interior crossings use
    // the states on either side so that grazing a surface creates no visit.
    std::array<double, 2 + 2 * band_edges.size()> cuts;
    int count = 0;
    const auto cut = [&](double t) {
        if (t > 0 && t < span) cuts[count++] = t;
    };
    if (vz != 0) {
        cut((slab_lo - p.z) / vz);
        cut((slab_hi - p.z) / vz);
    }
    const double v2 = vr * vr + vt * vt, b = p.r * vr;
    const double reach = span * (std::abs(vr) + std::abs(vt));
    for (double r : band_edges) {
        if (v2 == 0 || std::abs(p.r - r) > reach) continue;
        const double c = (p.r - r) * (p.r + r);
        const double disc = std::fma(-v2, c, b * b);
        if (disc <= 0) continue;
        const double q = -b - std::copysign(std::sqrt(disc), b);
        cut(q / v2);
        cut(c / q);
    }
    std::sort(cuts.begin(), cuts.begin() + count);
    int current = plume_band(p.r, p.z);
    const auto move_to = [&](double t, double sample) {
        const double r = std::sqrt(square(p.r + vr * sample) + square(vt * sample));
        const int next = plume_band(r, p.z + vz * sample);
        if (next == current) return;
        if (current >= 0) {
            auto& v = budget.bands[current];
            ++v.departures;
            v.residence_s += (start + t) - p.entered;
        }
        if (next >= 0) {
            ++budget.bands[next].entries;
            p.entered = start + t;
        }
        current = next;
    };
    double last = 0;
    for (int i = 0; i <= count; ++i) {
        const double t = i < count ? cuts[i] : span;
        if (t > last) move_to(last, .5 * (last + t));
        last = t;
    }
    move_to(span, span);
}

void drift(Particle& p, double span) {
    // A Cartesian straight line continues through r = 0. Reproject the
    // transverse velocity onto the new cylindrical basis at the end.
    auto& v = p.velocity;
    const double x = p.r + v[0] * span, y = v[1] * span;
    p.r = std::sqrt(x * x + y * y);
    p.z += v[2] * span;
    if (p.r > 0) {
        const double c = x / p.r, s = y / p.r;
        const double vt = -s * v[0] + c * v[1];
        v[0] = c * v[0] + s * v[1];
        v[1] = vt;
    }
}
} // namespace

// Exercise a shared endpoint from both sides. Each crossing belongs to
// exactly one of the two steps, including when it falls on the window edge.
void check_band_visits() {
    const auto check = [](double r, double z, double vr, double vz, int band, bool entering) {
        Particle p{r - vr * dt, z - vz * dt, {vr, 0, vz}, 0, 0};
        Budget b;
        for (int i = 0; i < 2; ++i) {
            observe(p, (i + 1) * dt, dt, b);
            drift(p, dt);
            const auto& v = b.bands[band];
            const bool inside = plume_band(p.r, p.z) == band;
            if (static_cast<int>(!entering) + v.entries - v.departures != inside)
                throw std::runtime_error("Plume band endpoint imbalance");
        }
        const auto& v = b.bands[band];
        const double time = entering ? p.entered : v.residence_s;
        if (v.entries != entering || v.departures != !entering || std::abs(time - 2*dt) > 1e-16)
            throw std::runtime_error("Plume band crossing counted at the wrong time");
    };
    for (int i = 0; i < 2; ++i) {
        const double lo = band_edges[2*i], hi = band_edges[2*i+1];
        for (double speed : {-100., 100.}) {
            check((lo+hi)/2, slab_lo, 0, speed, i, speed > 0);
            check((lo+hi)/2, slab_hi, 0, speed, i, speed < 0);
            check(lo, (slab_lo+slab_hi)/2, speed, 0, i, speed > 0);
            check(hi, (slab_lo+slab_hi)/2, speed, 0, i, speed < 0);
        }
    }
}

Transport::Transport(int width) : block(width), nr(width > 0 ? cells / width : 0) {
    if (block != 10 && block != 5) throw std::invalid_argument("Invalid Xe cell width");
    int size, dims[2]{};
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Dims_create(size, 2, dims);
    if (dims[0] > nr || dims[1] > nr) throw std::invalid_argument("Too many Xe ranks");
    rng.seed(seed ^ (0x9e3779b97f4a7c15ULL * (rank + 1)));
    carry = uniform();
    // Cartesian ordering without reordering. Axial rank varies fastest.
    owner.resize(nr * nr);
    for (int tile = 0; tile < size; ++tile) {
        const int r = tile / dims[1], z = tile % dims[1];
        const int left = r * nr / dims[0], right = (r + 1) * nr / dims[0];
        for (int k = z * nr / dims[1]; k < (z + 1) * nr / dims[1]; ++k) {
            std::fill(owner.begin() + k * nr + left, owner.begin() + k * nr + right, tile);
        }
        if (tile != rank || z != 0) continue;
        const double centre = (inner + outer) / 2;
        const double r0 = centre - .015 / 2, r1 = centre + .015 / 2;
        low = std::max(r0, left * block * dx);
        high = std::min(r1, right * block * dx);
        if (high > low) {
            const double fraction = (square(high) - square(low)) / (square(r1) - square(r0));
            supply = 5e-6 * dt * fraction / (mass * weight);
        }
    }
}

double Transport::volume(int i) const {
    const double h = block * dx;
    const double r = (i * block + .5) * dx + .5 * (h - dx);
    return 2 * pi * r * h * h;
}

void Transport::locate(Particle& p) const {
    const int i = static_cast<int>(std::floor(p.r / dx));
    const int k = static_cast<int>(std::floor(p.z / dx));
    if (i < 0 || i >= cells || k < 0 || k >= cells ||
        (k < 500 && (i < 700 || (i >= 1000 && i < 1200)))) {
        throw std::runtime_error("Xe particle outside gas region");
    }
    p.cell = (k / block) * nr + i / block;
}

std::array<double, 3> Transport::diffuse(int normal, double sign) {
    // Flux-weighted half-space Maxwellian at the wall and the zero-drift inlet.
    // Keep the original draw order for both tangential and normal components.
    const double sigma = std::sqrt(1.380649e-23 * 300 / mass);
    const auto rayleigh = [&] {
        return sigma * std::sqrt(-2 * std::log(std::max(std::numeric_limits<double>::min(), uniform())));
    };
    const double u = rayleigh(), phi = 2 * pi * uniform();
    const double w = rayleigh(), psi = 2 * pi * uniform();
    std::array<double, 3> v{u * std::cos(phi), u * std::sin(phi), w * std::cos(psi)};
    v[normal] = sign * rayleigh();
    return v;
}

void Transport::advance(int step) {
    const double now = step * dt;
    std::size_t kept = 0;
    for (auto p : particles) {
        double remaining = std::clamp(now - (step - 1) * dt, 0.0, dt);
        for (int bounce = 0; ; ++bounce) {
            if (bounce == 32) throw std::runtime_error("Too many Xe reflections in one step");
            const auto [face, fraction] = first_impact(p, remaining);
            const double span = remaining * fraction;
            observe(p, now - remaining, span, budget);
            drift(p, span);
            if (face == none) {
                locate(p);
                particles[kept++] = p;
                break;
            }
            const double vz = p.velocity[2];
            if (face >= downstream) {
                ++budget.escaped;
                budget.outlet_vz[face - downstream] += vz;
                break;
            }
            if (face == anode || face == lip_inner || face == lip_outer) {
                p.z = face == anode ? nudge : exit_z + nudge;
                p.velocity = diffuse(2, 1);
            } else if (face == channel_outer) {
                p.r = outer - nudge;
                p.velocity = diffuse(0, -1);
            } else {
                p.r = (face == channel_inner ? inner : back) + nudge;
                p.velocity = diffuse(0, 1);
            }
            auto& wall = budget.walls[vz < 0 ? 0 : 1][face];
            ++wall.hits;
            wall.before += vz;
            wall.after += p.velocity[2];
            remaining *= 1 - fraction;
        }
    }
    particles.resize(kept);
    migrate();

    // Each rank carries its fractional share of the annular inlet flux.
    carry += supply;
    const int count = static_cast<int>(carry);
    carry -= count;
    for (int n = 0; n < count; ++n) {
        const double r = std::min(std::nextafter(high, low),
            std::sqrt(square(low) + (square(high) - square(low)) * uniform()));
        Particle p{r, nudge, diffuse(2, 1), 0};
        locate(p);
        particles.push_back(p);
        ++budget.injected;
        budget.injected_vz += p.velocity[2];
    }
}

void Transport::migrate() {
    int size;
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    if (size == 1) return;
    // Each packet contains six doubles. The 5 ms test supplies < 1.2 million
    // particles in total, so MPI counts and displacements fit in an int.
    constexpr int width = 6;
    std::vector<int> send(size), recv(size), from(size), to(size);
    for (const auto& p : particles) {
        const int dest = owner[p.cell];
        if (dest != rank) send[dest] += width;
    }
    MPI_Alltoall(send.data(), 1, MPI_INT, recv.data(), 1, MPI_INT, MPI_COMM_WORLD);
    for (int i = 1; i < size; ++i) {
        from[i] = from[i-1] + send[i-1];
        to[i] = to[i-1] + recv[i-1];
    }
    const int nrecv = to.back() + recv.back();
    std::vector<double> out(std::max(1, from.back() + send.back())), in(std::max(1, nrecv));
    auto cursor = from;
    // Keep local order, then append received particles in sender rank order.
    std::size_t kept = 0;
    for (const auto& p : particles) {
        const int dest = owner[p.cell];
        if (dest == rank) {
            particles[kept++] = p;
        } else {
            const auto& v = p.velocity;
            const std::array<double, width> data{p.r, p.z, v[0], v[1], v[2], p.entered};
            std::copy(data.begin(), data.end(), out.begin() + cursor[dest]);
            cursor[dest] += width;
        }
    }
    particles.resize(kept);
    MPI_Alltoallv(out.data(), send.data(), from.data(), MPI_DOUBLE,
                  in.data(), recv.data(), to.data(), MPI_DOUBLE, MPI_COMM_WORLD);
    for (int j = 0; j < nrecv; j += width) {
        const auto* q = in.data() + j;
        Particle p{q[0], q[1], {q[2], q[3], q[4]}, 0, q[5]};
        locate(p);
        particles.push_back(p);
    }
}
} // namespace xe
