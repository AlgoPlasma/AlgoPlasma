// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "planar_support_detail.hpp"
#include <algoplasma/geometry/planar_affine.hpp>
namespace algoplasma::geometry::implicit::detail {
struct AffineData {
    CheckedDefinition definition;
    AffineRequest request;
    LineCompleteness completeness=LineCompleteness::Partial;
    std::vector<AffinePlaneEntry> planes;
    std::vector<AffineCoefficients> analyses;
    std::vector<StratifiedCell> strata;
    std::vector<AffineCellSupport> supports;
    std::vector<AffineZeroLayer> zero;
    std::map<std::string,std::size_t> locations;
    AffineConsumption used;
    std::vector<Diagnostic> diagnostics;
};
struct AffineAccess {
    static AffinePartition affine(std::shared_ptr<const AffineData> p){return AffinePartition(std::move(p));}
    static std::shared_ptr<const AffineData> owned(const AffinePartition& p){return p.data_;}
};
std::size_t affine_bits(const Rational&);
Rational affine_add(const Rational&,const Rational&,std::size_t);
Rational affine_mul(const Rational&,const Rational&,std::size_t);
Rational affine_div(const Rational&,const Rational&,std::size_t);
Rational affine_coordinate(const std::string&,std::size_t);
AffineCoefficients prove_affine(const CheckedDefinition&,const AffineRequest&,const PlaneTraceSpec&);
Sign affine_sign(const AffineCoefficients&,const std::array<Rational,2>&,std::size_t);
AffinePointQuery affine_query(const AffineData&,const std::array<std::string,2>&,AnalysisWork&);
Result<AffinePartition> affine_with_work(const CheckedDefinition&,AffineRequest,AnalysisWork&);
Result<AffineSelection> select_with_work(const AffinePartition&,StrictSelector,AnalysisWork&);
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
