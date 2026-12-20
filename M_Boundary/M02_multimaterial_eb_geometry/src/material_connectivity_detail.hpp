// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/material_connectivity.hpp>
#include "section_sweep_detail.hpp"
#include <map>

namespace algoplasma::geometry::implicit::detail {
using LocalIndex=std::array<std::size_t,3>;
struct QuadraticConnectivity;
namespace convex {struct Geometry;}
struct ConnectivityCell {
    // Single-body cells address the material dictionary directly.
    std::size_t first=0,count=0;
    unsigned char derived=0,special=0;
};
struct SectionFace {
    FaceRole role;
    std::array<std::size_t,2> local{};
    bool reversed=false;
    std::size_t surface=0;
    std::vector<std::size_t> patches;
};
struct SectionSurface {
    bool independent;
    std::array<std::size_t,2> labels;
    std::vector<SurfaceTag> tags;
};
using SectionFaceKey=std::pair<LocalIndex,int>;
struct SectionRuns {
    int axis=0;
    std::optional<std::size_t> aligned;
    std::vector<std::size_t> cells,knots;
    std::vector<std::size_t> cell_repeats,knot_repeats;
    ExactGridDescriptor representatives(const ExactGridDescriptor&,const SeparableSectionProof&,
                                        const IndependentSectionAxis*,AnalysisWork&);
};
struct ConnectivityData {
    ExactGridDescriptor grid;
    bool uniform=false;
    SectionRuns runs;
    ConnectivityStatistics stats;
    std::vector<ConnectivityCell> cells;
    std::vector<MaterialQuery> labels;
    std::vector<SectionSurface> surfaces;
    std::vector<std::size_t> multiple;
    std::map<std::size_t,std::vector<std::vector<SweepVolumeAtom>>> volumes;
    std::map<SectionFaceKey,std::vector<SectionFace>> exceptions;
    std::shared_ptr<const SectionSweepGeometry> geometry;
    std::shared_ptr<const QuadraticConnectivity> quadratic;
    std::shared_ptr<const convex::Geometry> convex;
    std::size_t row(LocalIndex)const;
    LocalIndex index(std::size_t)const;
    LocalIndex checked(ConnectivityIndex)const;
    struct FaceSlot {LocalIndex key;bool implicit;};
    // In a repeated axial run, a wall has its own representative knot.
    // Read the mask on that knot's incident side, even at a physical cell
    // whose volume was compressed into a different representative.
    FaceSlot face_slot(const LocalIndex& p,LocalIndex rep,unsigned char mask,int axis,bool high)const{
        if(!uniform&&axis==runs.axis){
            rep[axis]=runs.knots[p[axis]+high];
            auto adjacent=rep;
            adjacent[axis]-=high;
            if(!convex)mask=cells[row(adjacent)].derived;
        }else if(high)++rep[axis];
        return {rep,bool(mask&(1u<<(2*axis+high)))};
    }
};

std::shared_ptr<const ConnectivityData> build_connectivity(const CheckedDefinition&,
    const MaterialTopologyRequest&,AnalysisWork&);
void count_connectivity_face(ConnectivityData&,const MaterialTopologyLimits&,
                             const LocalIndex&,int axis,FaceRole,bool derived);
struct ConnectivityAssembly {
    ConnectivityData& data;
    AnalysisWork& work;
    const MaterialTopologyLimits& limits;
    // Bit a certifies possible omission on a wall normal to axis a.
    std::vector<unsigned char> strict;
    std::vector<std::size_t> body_labels,body_local;
    using Owners=std::array<std::optional<std::size_t>,2>;
    void fragment(const MaterialQuery&,std::size_t local);
    void classify(const SectionSweepGeometry&);
    bool derive(const SectionSweepGeometry&,FaceRole,const std::optional<GridFaceKey>&,const Owners&);
    void collect(const SectionSweepGeometry&,FaceRole,const std::optional<GridFaceKey>&,const Owners&,
                 const std::vector<std::size_t>&);
    void finish(std::shared_ptr<SectionSweepGeometry>);
};
void assemble_connectivity(std::shared_ptr<const SeparableSectionProof>,SectionGrid,ExactGridDescriptor,
    const ImplicitTopologyRequest&,const MaterialTopologyRequest&,AnalysisWork&,
    std::optional<IndependentSectionAxis>,std::optional<SectionMaterials>,ConnectivityData&);
} // namespace algoplasma::geometry::implicit::detail

// 2026-12-17 15:44 +0800 | Kunpeng Zhong | create (Codex-assisted)
// 2026-12-17 15:54 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-17 15:58 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-17 16:25 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-19 23:22 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-19 23:51 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-19 23:56 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 01:54 +0800 | Kunpeng Zhong | edit (Codex-assisted)
