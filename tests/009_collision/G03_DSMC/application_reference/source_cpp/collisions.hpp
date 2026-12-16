// SPDX-License-Identifier: Apache-2.0
// 2026-12-17 01:59 +08:00 | Yingjie Chen | Codex-assisted
// 2026-12-17 02:17 +08:00 | Yingjie Chen | Codex-assisted
// 2026-12-17 02:18 +08:00 | Yingjie Chen | Codex-assisted
#pragma once

#include "transport.hpp"
#include "calibration.hpp"
#include "collision_kernel.hpp"

#include <mpi.h>
#include <array>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <numeric>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace xe {
namespace dsmc = algoplasma::dsmc;

// The transport step already assigns the full annular cell and brings every
// velocity into the same local (r, theta, z) basis before passing it to G03.
class Collisions {
public:
    Collisions(const Transport& mesh, const std::string& model) : mesh_(mesh) {
        if (model == "FM") return;
        constexpr double temperature = 273.15, diameter = 5.65e-10, omega = 0.85, alpha = 1.44;
        dsmc::ElasticModelParameters p{dsmc::ElasticModel::VSS, diameter, temperature, omega, alpha};
        if (model == "HS" || model == "VHS") {
            const double mu = dsmc::reference_viscosity(mass, diameter, temperature, omega, alpha);
            p.type = model == "HS" ? dsmc::ElasticModel::HS : dsmc::ElasticModel::VHS;
            p.omega = model == "HS" ? 0.5 : omega;
            p.alpha = 1.0;
            p.diameter_ref_m = dsmc::reference_diameter(mass, mu, temperature, p.omega, p.alpha);
        } else if (model != "VSS") {
            throw std::invalid_argument("Expected FM, HS, VHS or VSS");
        }
        model_.emplace(dsmc::Species{0, "Xe", mass, 0}, weight, p);
        members_.resize(mesh.nr * mesh.nr);
    }

    std::uint64_t candidates{}, accepted{};

    void apply(std::vector<Particle>& particles, std::int64_t step, bool sample) {
        if (!model_) return;
        // Stable within-cell order gives each random pair index the same meaning
        // as in the reference run. Only this rank's occupied cells need a visit.
        occupied_.clear();
        for (std::size_t i = 0; i < particles.size(); ++i) {
            const int cell = particles[i].cell;
            auto& list = members_.at(cell);
            if (list.empty()) occupied_.push_back(cell);
            list.push_back(i);
        }
        // The original cold-flow calculation used negative step keys and
        // one-based global cell IDs, independent of the local MPI partition.
        const dsmc::StepContext context{dt, static_cast<std::uint64_t>(-step), seed, 0};
        dsmc::StepOptions options;
        options.record_events = sample;
        for (const int cell : occupied_) {
            auto& list = members_[cell];
            if (list.size() >= 2) {
                const auto id = static_cast<dsmc::CellId>(cell + 1);
                const double volume = mesh_.volume(cell % mesh_.nr);
                snapshot_.resize(list.size());
                for (std::size_t i = 0; i < list.size(); ++i) {
                    const auto& v = particles[list[i]].velocity;
                    snapshot_[i] = {i, id, {v[0], v[1], v[2]}, {}, list[i]};
                }
                dsmc::StepReport report;
                const auto stats = dsmc::detail::collide_cell(
                    snapshot_, {id, volume}, *model_, context, options, report);
                candidates += stats.candidates;
                accepted += stats.accepted;
                if (sample) {
                    if (report.events_truncated || report.events.size() != stats.accepted)
                        throw std::runtime_error("Incomplete G03 collision-event record");
                    const int region = region_of(cell);
                    pairs_[region] += stats.accepted;
                    if (region < plotted)
                        for (const auto& event : report.events) record(region, event);
                }
                if (stats.accepted) {
                    for (const auto& p : snapshot_) {
                        const auto& v = p.velocity_mps;
                        particles[p.source_index].velocity = {v.x, v.y, v.z};
                    }
                }
            }
            list.clear();
        }
    }

    // All ranks participate. Each accepted pair supplies two velocities per
    // stage, even when one atom participates in multiple events in one step.
    void write_vdf(const std::filesystem::path& dir, std::uint64_t sampled_pairs) const {
        Histogram totals{};
        PairCounts pairs{};
        Moments moments{};
        MPI_Reduce(moments_.data(), moments.data(), static_cast<int>(moments.size()),
                   MPI_DOUBLE, MPI_SUM, 0, MPI_COMM_WORLD);
        MPI_Reduce(hist_.data(), totals.data(), static_cast<int>(totals.size()),
                   MPI_UINT64_T, MPI_SUM, 0, MPI_COMM_WORLD);
        MPI_Reduce(pairs_.data(), pairs.data(), static_cast<int>(pairs.size()),
                   MPI_UINT64_T, MPI_SUM, 0, MPI_COMM_WORLD);
        int rank;
        MPI_Comm_rank(MPI_COMM_WORLD, &rank);
        if (rank != 0) return;
        if (std::accumulate(pairs.begin(), pairs.end(), std::uint64_t{}) != sampled_pairs)
            throw std::runtime_error("Incomplete regional G03 counts");
        // Each row represents one region, stage and component. Compare it
        // against the kernel's count, independently of event binning.
        for (int row = 0; row < plotted * 2 * 3; ++row) {
            const auto begin = totals.begin() + row * bins;
            if (std::accumulate(begin, begin + bins, std::uint64_t{}) != 2 * pairs[row / 6])
                throw std::runtime_error("VDF sample count differs from G03 accepted pairs");
        }
        std::ofstream out;
        out.exceptions(std::ios::badbit | std::ios::failbit);
        out.open(dir / "vdf_pairs.csv");
        out << "region,pairs\n";
        for (std::size_t region = 0; region < pairs.size(); ++region)
            out << region << ',' << pairs[region] << '\n';
        out.close();
        // Raw moments retain the exact sample velocities' contribution to
        // momentum and energy, independent of the 10 m/s bins used for display.
        out.open(dir / "vdf_moments.csv");
        out << "region,stage,component,sum_v_m_s,sum_v2_m2_s2\n" << std::setprecision(17);
        for (int row = 0; row < plotted * 6; ++row)
            out << row / 6 << ',' << row / 3 % 2 << ',' << row % 3 << ','
                << moments[2*row] << ',' << moments[2*row + 1] << '\n';
        out.close();
        out.open(dir / "vdf.csv");
        out << "region,stage,component,bin,count,grid_mm\n";
        std::size_t i = 0;
        for (int region = 0; region < plotted; ++region)
            for (int stage = 0; stage < 2; ++stage)
                for (int component = 0; component < 3; ++component)
                    for (int bin = 0; bin < bins; ++bin)
                        out << region << ',' << stage << ',' << component << ',' << bin
                            << ',' << totals[i++] << ',' << 70.0 / mesh_.nr << '\n';
        out.close();
    }

private:
    static constexpr int bins = 240; // [-1200, 1200) m/s, 10 m/s bins
    static constexpr int plotted = 4;
    using Histogram = std::array<std::uint64_t, plotted * 2 * 3 * bins>;
    using PairCounts = std::array<std::uint64_t, plotted + 1>;
    using Moments = std::array<double, plotted * 2 * 3 * 2>;
    Moments moments_{};
    Histogram hist_{};
    PairCounts pairs_{};
    const Transport& mesh_;
    std::optional<dsmc::DsmcModel> model_;
    std::vector<std::vector<std::size_t>> members_;
    std::vector<int> occupied_;
    std::vector<dsmc::detail::CollisionParticle> snapshot_;

    int region_of(int cell) const {
        const int per_mm = mesh_.nr / 70, r = cell % mesh_.nr, z = cell / mesh_.nr;
        // Channel, plume annulus, inner plume, outer plume. The upstream
        // exterior passage (r >= 60 mm) is outside these four regions.
        if (z < 25 * per_mm) return r >= 60 * per_mm ? plotted : 0;
        return r < 35 * per_mm ? 2 : (r < 50 * per_mm ? 1 : 3);
    }

    void record(int region, const dsmc::EventRecord& event) {
        for (int stage = 0; stage < 2; ++stage) {
            for (auto v : stage == 0 ? event.before : event.after) {
                int row = (2 * region + stage) * 3;
                for (double speed : {v.z, v.x, v.y}) { // axial, radial, azimuthal
                    const double bin = std::floor(speed / 10.0) + bins / 2;
                    if (!(bin >= 0 && bin < bins))
                        throw std::runtime_error("Collision velocity outside VDF range");
                    moments_[2*row] += speed;
                    moments_[2*row+1] += speed * speed;
                    ++hist_[row * bins + static_cast<int>(bin)];
                    ++row;
                }
            }
        }
    }
};
} // namespace xe
