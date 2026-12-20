// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/planar_algebraic.hpp>
#include "planar_affine_detail.hpp"
namespace algoplasma::geometry::implicit::detail {
struct AlgebraicData {
    explicit AlgebraicData(CheckedDefinition d):definition(std::move(d)){}
    CheckedDefinition definition;
    AlgebraicRequest request;
    LineCompleteness completeness=LineCompleteness::Partial;
    std::vector<AlgebraicPlaneEntry> planes;
    std::vector<AlgebraicAnalysis> analyses;
    std::vector<StratifiedCell> strata;
    std::vector<AlgebraicCellSupport> supports;
    std::vector<AlgebraicEvent> events;
    std::vector<AlgebraicZeroLayer> zero;
    AlgebraicConsumption used;
    std::vector<Diagnostic> diagnostics;
};
struct AlgebraicAccess {
    static AlgebraicPartition algebraic(std::shared_ptr<const AlgebraicData> p){return AlgebraicPartition(std::move(p));}
    static std::shared_ptr<const AlgebraicData> owned(const AlgebraicPartition& p){return p.data_;}
};
AlgebraicAnalysis prove_algebraic(const CheckedDefinition&,const AlgebraicRequest&,const PlaneTraceSpec&);
std::string algebraic_polynomial_key(const AlgebraicPolynomial&);
void algebraic_native_build(AlgebraicData&);
AlgebraicPointQuery algebraic_query(const AlgebraicData&,const std::array<std::string,2>&,AnalysisWork&);
AlgebraicPosition algebraic_locate(const AlgebraicData&,std::size_t,const std::optional<std::string>&,
                                  const std::string&,AnalysisWork&);
Result<AlgebraicPartition> algebraic_with_work(const CheckedDefinition&,AlgebraicRequest,AnalysisWork&);
Result<AlgebraicSelection> select_with_work(const AlgebraicPartition&,StrictSelector,AnalysisWork&);
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
