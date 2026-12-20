// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "material_shared_face_detail.hpp"
#include "piecewise_finite_chart_detail.hpp"
#include "piecewise_geometry_detail.hpp"
namespace algoplasma::geometry::implicit::detail {
struct SharedFaceData {
    SharedFaceRequest request;std::array<SharedFaceCellOwner,2> owners;
    support_internal::Geometry geometry;
    std::array<std::size_t,2> donor_charts{};
    std::vector<SharedC4Origin> origins;
    std::vector<SharedOccurrenceCoverage> coverage;
    std::vector<SharedVertexOrigins> vertex_origins;
    std::vector<SharedPairedCertificate> certificates;
    std::vector<SharedFaceAtom> atoms;std::vector<std::optional<std::size_t>> face_atoms;
    std::vector<SharedFaceGroup> groups;std::vector<SharedBoundaryCycle> cycles;
    std::vector<SharedClosureFact> edges,vertices;
    PiecewiseSupportStatistics statistics;std::string identity;
    SharedFaceData(const SharedFaceRequest& r,const std::array<SharedFaceCellOwner,2>& o):request(r),owners(o){}
};
struct SharedFaceAccess {
    static const SharedFaceData& get(const SharedFaceRef& r){return *r.data_;}
    static SharedFaceRef freeze(std::shared_ptr<const SharedFaceData> p){return SharedFaceRef(std::move(p));}
};
namespace shared_internal {
using namespace support_internal;
void paired_sources(SharedFaceData&,SharedPairedCertificate&,Work&);
void group_shared_face(SharedFaceData&,Work&);
void validate_shared_face(const SharedFaceData&,Work&);
const MaterialId& material(const SharedFaceData&,const SharedComponentAddress&);
std::vector<std::size_t> face_vertices(const ChartRecord&,std::size_t,Work&);
bool same_pair(const std::array<SharedComponentAddress,2>&,const std::array<SharedComponentAddress,2>&);
void dependency(const std::vector<Diagnostic>&);
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
