// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/cylindrical_ml.hpp>
#include <memory>
#include <string_view>
#include <variant>

namespace algoplasma::geometry::implicit {
namespace detail { struct CylindricalActiveMaterialInterfaceIndexAccess; }

struct CylindricalActiveMaterialSide {
    HierarchyFragmentAddress active;
    MaterialId material;
    int sigma; ///< Outward sign relative to the finite face reference direction.
};

/// One bounded EB between two actual active material bodies.
struct CylindricalActiveMaterialFace {
    std::array<CylindricalActiveMaterialSide,2> sides;
    GeometricFaceRef geometry;
    FiniteFaceDirectionRef direction;
    std::vector<SurfaceTag> surface_tags;
    /// An original active snapshot face ID, or the row in hierarchy().interface_pieces().
    std::variant<ImplicitFaceId,std::size_t> origin;

    Result<OutwardNormalQuery> outward_normals(std::size_t side,const ExactPhysicalPoint&,NormalQueryRequest={})const;
};

/// Shared immutable index of the active material interfaces of one hierarchy.
class CylindricalActiveMaterialInterfaceIndex {
public:
    const CylindricalMLHierarchy& hierarchy()const noexcept;
    const std::vector<CylindricalActiveMaterialFace>& faces()const noexcept;
    const AnalysisConsumption& consumption()const noexcept;
    /// Rows in faces() for an unordered pair and, if supplied, a matching surface tag.
    /// The reference is valid while an index handle owns these rows.
    const std::vector<std::size_t>& select(const MaterialId&,const MaterialId&,
        std::optional<std::string_view> tag={})const noexcept;
private:
    struct Data;
    explicit CylindricalActiveMaterialInterfaceIndex(std::shared_ptr<const Data> data)noexcept:data_(std::move(data)){}
    std::shared_ptr<const Data> data_;
    friend struct detail::CylindricalActiveMaterialInterfaceIndexAccess;
};

/// Index the published active EB faces without evaluating the original functions.
Result<CylindricalActiveMaterialInterfaceIndex> build_active_material_interface_index(
    const CylindricalMLHierarchy&,const AnalysisBudget& = {});
}

// 2026-12-05 15:00 +08:00 | Kunpeng Zhong | create (Codex-assisted)
