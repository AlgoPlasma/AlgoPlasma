// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstddef>
#include <memory>
#include <string>
namespace algoplasma::geometry::implicit::detail {
struct MotherGeometryContext;
struct MotherTopologyMapping;
struct MotherFaceAddress {std::shared_ptr<const MotherGeometryContext> owner;std::size_t face=0;};
struct MotherVolumeAddress {std::shared_ptr<const MotherGeometryContext> owner;std::size_t volume=0;};
struct MotherFeatureAddress {std::shared_ptr<const MotherGeometryContext> owner;std::size_t feature=0;};
enum class MotherPurpose {Unspecified,CompleteSourceRoot};
struct MotherTopologyLimits {
    std::size_t fragments=65536,faces=65536,features=131072,incidences=131072;
    std::size_t occurrences=1048576,relations=1048576,pieces=262144;
    std::size_t members=1048576,queue=1048576,proofs=262144;
    std::size_t identity_bytes=4194304,signature_bytes=16777216;
};
struct MotherTopologyRequest {
    MotherPurpose purpose=MotherPurpose::Unspecified;
    std::string version;
    MotherTopologyLimits limits;
};
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
