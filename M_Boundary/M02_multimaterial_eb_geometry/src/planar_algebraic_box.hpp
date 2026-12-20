// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "planar_algebraic_detail.hpp"

namespace algoplasma::geometry::implicit::detail {
// Only section atlases opt in. Other clients may require native events or
// count native calls as part of the published analysis.
Result<AlgebraicPartition> algebraic_section_with_work(const CheckedDefinition&,AlgebraicRequest,AnalysisWork&);
// One sweep owns one program. Finish and publish the first partition on
// the caller before dispatch. Later boxes read only its plane identities.
class SectionPlaneProof {
public:
    struct First {
        AlgebraicPartition partition;
        AnalysisConsumption before_native;
    };
    Result<First> first(const CheckedDefinition&,AlgebraicRequest,AnalysisWork&);
    Result<std::shared_ptr<AlgebraicData>> prepare(const CheckedDefinition&,AlgebraicRequest,AnalysisWork&)const;
private:
    std::shared_ptr<const AlgebraicData> source_;
    AnalysisConsumption cost_{};
};
// Inconclusive rational proofs still require native construction by the owner.
AlgebraicPartition finish_section_box(std::shared_ptr<AlgebraicData>,AnalysisWork&);
bool certify_strict_box(AlgebraicData&,AnalysisWork&);
}

// 2026-12-17 15:14 +0800 | Kunpeng Zhong | create (Codex-assisted)
// 2026-12-17 17:15 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-17 17:41 +0800 | Kunpeng Zhong | edit (Codex-assisted)
