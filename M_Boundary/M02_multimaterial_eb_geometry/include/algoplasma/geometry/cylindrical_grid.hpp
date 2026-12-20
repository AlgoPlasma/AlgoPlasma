// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/implicit_topology.hpp>

namespace algoplasma::geometry::implicit {

/// Read-only SI grid edges owned by the caller. The view must remain valid while constructing.
class BinaryGridEdgesView {
public:
    BinaryGridEdgesView(const float* values,std::size_t size) noexcept:data_(values),size_(size){}
    BinaryGridEdgesView(const double* values,std::size_t size) noexcept:data_(values),size_(size){}
    BinaryGridEdgesView(const std::vector<float>& values) noexcept:BinaryGridEdgesView(values.data(),values.size()){}
    BinaryGridEdgesView(const std::vector<double>& values) noexcept:BinaryGridEdgesView(values.data(),values.size()){}

    std::size_t size() const noexcept{return size_;}
    bool has_data() const noexcept{return std::visit([](const auto* values){return values!=nullptr;},data_);}
    double operator[](std::size_t index) const noexcept {
        return std::visit([index](const auto* values){return static_cast<double>(values[index]);},data_);
    }
private:
    std::variant<const float*,const double*> data_;
    std::size_t size_;
};

/// Explicit external angular layout in binary SI radians.
struct CylindricalBinaryAngularEdges {
    BinaryGridEdgesView radians;
    bool periodic=false;
};

/// Same physical layout as CylindricalGridView with native floating-point edges.
/// Each finite value enters the exact geometry as its represented binary rational.
struct CylindricalBinaryGridView {
    std::string id,version;
    LayerKey layer;
    BinaryGridEdgesView radial_edges,axial_edges;
    std::variant<FullTurnUniformSectors,CylindricalBinaryAngularEdges> angular;
    std::array<std::int64_t,3> first_cell{};
    bool halo=false;
};

/// Cylindrical fragment scope bounds on binary radial/axial axes use exact rational strings.
Result<ImplicitTopologyOutcome> build_material_topology(
    const CheckedDefinition&,const CylindricalBinaryGridView&,const MaterialTopologyOptions&);

} // namespace algoplasma::geometry::implicit

// 2026-12-02 20:38 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
