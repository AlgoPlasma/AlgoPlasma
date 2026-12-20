// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "coupled_fiber_mosaic.hpp"

namespace algoplasma::geometry::implicit::detail {

struct CoupledFiberProjection {
    AlgebraicSelection selection;
    std::size_t first_body; ///< Offset of this selection's native components in bodies.
};

struct CoupledFiberBody {
    std::size_t host; ///< One of the actual cells in hosts.
    unsigned phase; ///< Original p/q signs --, -+, +-, ++.
    std::size_t component; ///< Component of this host and phase's strict projection.
    MaterialId material;
};

struct CoupledFiberFace {
    FaceRole role;
    std::optional<SourceId> source;
    std::optional<GridFaceKey> grid_face;
    std::array<std::optional<std::size_t>,2> bodies; ///< Negative/positive source or grid side.
    std::size_t strip;
    std::vector<std::size_t> strata; ///< Local strata in the actual strip named above.
};

struct CoupledFiberIncidence {
    std::size_t face,body;
    unsigned side;
    int sigma;
};

/// Internal topology for physical root cells with certified local profile/axial windows.
/// A source-q patch projects to an open area, while a source-p or transverse
/// grid patch has open x fibers over a line in the owning partition.
struct CoupledFiberTopology {
    CoupledSectionProof proof;
    ExactGridDescriptor grid;
    CoupledFiberMosaic mosaic;
    std::vector<CellKey> hosts;
    std::vector<std::array<std::optional<CoupledFiberProjection>,4>> projections;
    std::vector<CoupledFiberBody> bodies;
    std::vector<CoupledFiberFace> faces;
    std::vector<CoupledFiberIncidence> incidences;
    AnalysisConsumption consumption;

    const AlgebraicPartition& partition(std::size_t strip)const{return mosaic.strips[strip].partition;}
    std::size_t window_for_host(std::size_t host)const{
        const auto& index=hosts[host].index;
        const auto& first=grid.original.first_cell;
        const auto profile=proof.axes[1],axial=proof.axes[2];
        const auto columns=mosaic.shape[1];
        return static_cast<std::size_t>(index[profile]-first[profile])*columns+
            (columns>1?static_cast<std::size_t>(index[axial]-first[axial]):0);
    }
    std::size_t projected_id(std::size_t strip,std::size_t local)const{return *mosaic.strips[strip].canonical[local];}
    const StratifiedCell& projected_stratum(std::size_t global)const{
        const auto& address=mosaic.representatives[global];return partition(address.strip).strata()[address.stratum];
    }
};

Result<CoupledFiberTopology> build_coupled_fiber_topology_with_work(CoupledSectionProof,ExactGridDescriptor,
    const MaterialTopologyLimits&,AnalysisWork&);

} // namespace algoplasma::geometry::implicit::detail

// 2026-12-04 17:23 +08:00 | Kunpeng Zhong | create (Codex-assisted)

// 2026-12-04 18:52 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 19:35 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 20:17 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 21:00 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
