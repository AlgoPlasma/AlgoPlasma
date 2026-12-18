// SPDX-License-Identifier: Apache-2.0
// 2026-12-17 02:04 +08:00 | Yingjie Chen | Codex-assisted
// 2026-12-17 02:17 +08:00 | Yingjie Chen | Codex-assisted
// Neutral-only annular Xe validation, adapted from Yingjie Chen's cold-flow runs.
#include "collisions.hpp"

#include <mpi.h>
#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
namespace fs = std::filesystem;
using namespace xe;
constexpr int stride = 250;
constexpr double impulse = mass * weight * 1e9; // summed vz to nN s

std::ofstream csv(const fs::path& file, const char* header) {
    std::ofstream out;
    out.exceptions(std::ios::badbit | std::ios::failbit);
    out.open(file);
    out << std::setprecision(17) << header << '\n';
    return out;
}

double sum(double value) {
    double total;
    MPI_Allreduce(&value, &total, 1, MPI_DOUBLE, MPI_SUM, MPI_COMM_WORLD);
    return total;
}

struct Inventory {
    std::int64_t count{}, channel{};
    double vz{};
    std::array<std::int64_t, 2> bands{};
};

Inventory inventory(const Transport& gas) {
    double vz = 0;
    std::int64_t channel = 0;
    std::array<std::int64_t, 2> bands{};
    for (const auto& p : gas.particles) {
        if (p.z < 0.025 && p.r < 0.050) ++channel;
        const int band = plume_band(p.r, p.z);
        if (band >= 0) ++bands[band];
        vz += p.velocity[2];
    }
    return {static_cast<std::int64_t>(sum(gas.particles.size())),
            static_cast<std::int64_t>(sum(channel)), sum(vz),
            {static_cast<std::int64_t>(sum(bands[0])), static_cast<std::int64_t>(sum(bands[1]))}};
}

// Pool unit counts and signed axial velocity sums before dividing by cell
// volume or population. Each particle belongs to exactly one rank.
struct Grid {
    explicit Grid(int n) : values(2 * n * n), nr(n) {}
    std::vector<double> values;
    int nr;

    void sample(const Transport& gas) {
        for (const auto& p : gas.particles) {
            values.at(2 * p.cell) += 1;
            values.at(2 * p.cell + 1) += p.velocity[2];
        }
    }

    void write(const fs::path& path, int rank) const {
        std::vector<double> total(values.size());
        MPI_Reduce(values.data(), total.data(), static_cast<int>(values.size()),
                   MPI_DOUBLE, MPI_SUM, 0, MPI_COMM_WORLD);
        if (rank != 0) return;
        auto out = csv(path / "grid.csv", "ir,iz,count,sum_vz");
        for (int j = 0; j < nr * nr; ++j)
            out << j % nr << ',' << j / nr << ',' << total[2*j] << ',' << total[2*j+1] << '\n';
        out.close();
    }
};

void diagnostics(const fs::path& path, int rank, const Budget& b,
                 Inventory start, Inventory end, double duration) {
    std::ofstream walls;
    if (rank == 0) walls = csv(path / "walls.csv", "face,incident,hits,before_nNs,after_nNs");
    constexpr const char* faces[] = {"anode", "channel_inner", "channel_outer",
                                     "lip_inner", "lip_outer", "back"};
    double wall = 0;
    for (int sign = 0; sign < 2; ++sign) {
        for (int i = 0; i < 6; ++i) {
            const auto& w = b.walls[sign][i];
            const double hits = sum(w.hits), before = sum(w.before), after = sum(w.after);
            wall += (after - before) * impulse;
            if (rank == 0)
                walls << faces[i] << ',' << (sign ? "forward" : "reverse") << ','
                      << hits << ',' << before * impulse << ',' << after * impulse << '\n';
        }
    }
    const double source = sum(b.injected_vz) * impulse, stored = (end.vz - start.vz) * impulse;
    const double downstream = sum(b.outlet_vz[0]) * impulse, radial = sum(b.outlet_vz[1]) * impulse;
    const double upstream = sum(b.outlet_vz[2]) * impulse;
    const double residual = source + wall - stored - downstream - radial - upstream;
    if (!(std::abs(residual) < 1e-7))
        throw std::runtime_error("Axial impulse imbalance (nN s): " + std::to_string(residual));
    const double crossings = sum(b.crossings), inward = sum(b.inward);
    const double flow = (sum(b.injected) - (end.channel - start.channel)) * mass * weight * 1e6 / duration;
    std::ofstream bands;
    if (rank == 0) {
        walls.close();
        auto out = csv(path / "budget.csv", "source_nNs,wall_nNs,stored_change_nNs,downstream_nNs,"
                       "radial_nNs,upstream_nNs,residual_nNs,exit_crossings,inward,net_channel_mg_s");
        out << source << ',' << wall << ',' << stored << ',' << downstream << ',' << radial << ','
            << upstream << ',' << residual << ',' << crossings << ',' << inward << ',' << flow << '\n';
        out.close();
        bands = csv(path / "bands.csv", "band,initial,entries,departures,final,residence_sum_s");
    }
    for (int i = 0; i < 2; ++i) {
        const auto& v = b.bands[i];
        const double entries = sum(v.entries), departures = sum(v.departures), time = sum(v.residence_s);
        if (start.bands[i] + entries - departures != end.bands[i] || !std::isfinite(time) || time < 0)
            throw std::runtime_error("Inconsistent plume band visits");
        if (rank == 0)
            bands << (i ? "outer" : "inner") << ',' << start.bands[i] << ',' << entries << ','
                  << departures << ',' << end.bands[i] << ',' << time << '\n';
    }
    if (rank == 0) bands.close();
}

void run(const std::string& model, bool fine, bool smoke, const fs::path& path, int rank) {
    const int steps = smoke ? 1000 : 25000;
    const int first = smoke ? 500 : 20000; // sample (first, steps]
    if (smoke && rank == 0) check_band_visits();
    Transport gas(fine ? 5 : 10);
    Collisions kernel(gas, model);
    Grid grid(gas.nr);
    const bool trace = fine && model == "VSS";
    std::ofstream metrics;
    if (rank == 0)
        metrics = csv(path / "metrics.csv", "step,injected,escaped,inventory,candidates,accepted,seconds");

    Inventory current{}, start{};
    std::int64_t last_in = 0, last_out = 0;
    std::uint64_t total_accepted = 0, sampled_pairs = 0;
    for (int base = 0; base < steps; base += stride) {
        if (base == first) {
            start = current;
            gas.budget = {};
            last_in = last_out = 0;
        }
        const auto c = kernel.candidates, a = kernel.accepted;
        const double t0 = MPI_Wtime();
        for (int step = base + 1; step <= base + stride; ++step) {
            gas.advance(step);
            kernel.apply(gas.particles, step, trace && step > first);
        }
        const double elapsed = MPI_Wtime() - t0;
        double seconds;
        MPI_Allreduce(&elapsed, &seconds, 1, MPI_DOUBLE, MPI_MAX, MPI_COMM_WORLD);
        const auto injected = static_cast<std::int64_t>(sum(gas.budget.injected - last_in));
        const auto escaped = static_cast<std::int64_t>(sum(gas.budget.escaped - last_out));
        last_in = gas.budget.injected;
        last_out = gas.budget.escaped;
        const auto candidates = static_cast<std::uint64_t>(sum(kernel.candidates - c));
        const auto accepted = static_cast<std::uint64_t>(sum(kernel.accepted - a));
        total_accepted += accepted;
        if (base >= first) sampled_pairs += accepted;
        const auto previous = current.count;
        current = inventory(gas);
        if (injected <= 0 || current.count != previous + injected - escaped ||
            accepted > candidates || (model == "FM" && candidates != 0) || !std::isfinite(current.vz))
            throw std::runtime_error("Invalid particle balance, collision count or velocity");
        if (base >= first && !fine) grid.sample(gas);
        if (rank == 0)
            metrics << base + stride << ',' << injected << ',' << escaped << ',' << current.count
                    << ',' << candidates << ',' << accepted << ',' << seconds << std::endl;
    }
    if (model != "FM" && total_accepted == 0)
        throw std::runtime_error("No accepted collisions");
    diagnostics(path, rank, gas.budget, start, current, (steps - first) * dt);
    if (!fine) grid.write(path, rank);
    if (trace) kernel.write_vdf(path, sampled_pairs);
    if (rank == 0) {
        metrics.close();
        std::cout << "PASS " << model << " " << 70.0 / gas.nr << " mm, " << steps
                  << " steps, " << current.count << " particles, " << total_accepted << " collisions\n";
    }
}
} // namespace

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);
    int rank;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    try {
        if (argc != 5 || (std::string(argv[2]) != "fine" && std::string(argv[2]) != "main") ||
            (std::string(argv[3]) != "all" && std::string(argv[3]) != "smoke"))
            throw std::invalid_argument("usage: xe_flow MODEL main|fine all|smoke OUTPUT_DIR");
        run(argv[1], std::string(argv[2]) == "fine", std::string(argv[3]) == "smoke", argv[4], rank);
    } catch (const std::exception& e) {
        std::cerr << "Rank " << rank << ": " << e.what() << '\n';
        MPI_Abort(MPI_COMM_WORLD, 1);
        return 1;
    }
    MPI_Finalize();
}
