// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/implicit_topology.hpp>

namespace algoplasma::geometry::implicit {
namespace detail { struct ConnectivityData; }

/// Explicitly request material connectivity without the full edge/point inventory.
struct ConnectivityOnly {};
using ConnectivityIndex = std::array<std::int64_t,3>;

/// Logical address within ONE graph. Cell indices include grid.first_cell.
struct FragmentAddress {
    ConnectivityIndex cell;
    std::size_t local;
};
struct ConnectivityFragment {
    FragmentAddress address;
    const MaterialId& material;
    const std::vector<RegionTag>& region_tags;
};

/// Borrowed view. Keep a handle to the original snapshot alive.
class CellFragments {
public:
    std::size_t size() const noexcept { return count_; }
    ConnectivityFragment operator[](std::size_t local) const;
private:
    friend class MaterialConnectivity;
    CellFragments(const detail::ConnectivityData*,ConnectivityIndex,std::size_t,std::size_t);
    const detail::ConnectivityData* data_;
    ConnectivityIndex cell_;
    std::size_t first_,count_;
};

/// Unique within this graph. For a grid face, anchor[axis] is the fixed
/// knot index. For an in-cell EB, axis == 3 and anchor is the cell index.
struct ConnectivityFaceKey {
    ConnectivityIndex anchor;
    int axis;
    std::size_t local;
};
struct ConnectivityFace {
    ConnectivityFaceKey key;
    FaceRole role;
    /// Negative/positive side respectively. Outward signs +1 and -1.
    /// Empty only on the exterior. A source gradient takes precedence
    /// over the grid direction even when an EB lies on a grid plane.
    std::array<std::optional<FragmentAddress>,2> sides;
    const SourceId* source;
    const std::vector<SurfaceTag>& surface_tags;
};
struct ConnectivityStatistics {
    std::size_t cells=0,fragments=0,faces=0,incidences=0;
    std::size_t template_cells=0,stored_faces=0,derived_faces=0;
    AnalysisConsumption work{};
};

/// One hit on the closed physical support. Join key to the same graph's
/// face visitor for the two oriented sides and tags. An ordinary grid
/// face has no source and its reference direction is +key.axis.
/// On an EB, keep each supported one-sided direction in source orientation.
struct ConnectivityFaceHit {
    ConnectivityFaceKey key;
    std::optional<SourceId> source;
    std::vector<FiniteNormalValue> reference_normals;
};

/// Owning values for one physical point. Local indices and face keys are
/// scoped to the queried graph. A point outside the cell has no hits.
struct ConnectivityPoint {
    ConnectivityIndex cell{};
    bool on_cell_boundary=false;
    std::vector<std::size_t> fragments;
    std::vector<ConnectivityFaceHit> faces;
    AnalysisConsumption consumption;
};

/// Immutable topology. Indices are graph-local, never full snapshot IDs.
/// A visitor's face reference is valid only during the call. Its labels
/// are borrowed from the snapshot. Traversal creates no face arrays.
class MaterialConnectivity {
public:
    const CartesianGrid3& grid() const noexcept;
    const ConnectivityStatistics& statistics() const noexcept;
    /// Throws std::out_of_range for an invalid physical cell or local row.
    CellFragments fragments_at(ConnectivityIndex cell) const;
    /// Return all incident closed volumes and finite faces in this cell.
    /// Use exact XYZ coordinates. A failed proof returns diagnostics, never
    /// a partial list. Closure membership at a crease does not imply an opening.
    Result<ConnectivityPoint> locate(ConnectivityIndex cell,const ExactPhysicalPoint&,
                                     NormalQueryRequest={}) const;
    /// Calls visit(face) exactly once per actual face, including exterior.
    template<class Visitor> void for_each_face(Visitor&& visit) const {
        auto call=[&](const ConnectivityFace& face,unsigned){visit(face);};
        walk(nullptr,&call,invoke<decltype(call)>);
    }
    /// Calls visit(face,side) once per incidence, retaining multiple openings.
    template<class Visitor> void for_each_incident(FragmentAddress body,Visitor&& visit) const {
        auto call=[&](const ConnectivityFace& face,unsigned side){visit(face,side);};
        walk(&body,&call,invoke<decltype(call)>);
    }
private:
    friend Result<MaterialConnectivity> build_material_topology(
        const CheckedDefinition&,const MaterialTopologyRequest&,ConnectivityOnly);
    explicit MaterialConnectivity(std::shared_ptr<const detail::ConnectivityData>);
    std::shared_ptr<const detail::ConnectivityData> data_;
    using Callback=void(*)(void*,const ConnectivityFace&,unsigned);
    template<class T> static void invoke(void* visitor,const ConnectivityFace& face,unsigned side){
        (*static_cast<T*>(visitor))(face,side);
    }
    void walk(const FragmentAddress*,void*,Callback) const;
};

/// Full nonperiodic Cartesian3 domains with a strict whole-block material
/// certificate, a certified separable section, a regular additive quadratic,
/// or a certified min/max envelope with one common positive definite
/// quadratic part. Exact branch partitions can include cross terms and
/// affine absolute values. This certificate needs strict vertex signs on
/// its auxiliary simplices. Quadratic paths require all three axes and
/// distinct materials. An envelope retains the original source. This
/// view has no curve or point IDs and does not define a normal at a crease.
/// Active axial cuts must be inside the domain, with or without an interior knot.
/// Unsupported geometry or insufficient budget returns diagnostics and no graph.
/// The two-argument build_material_topology has its own support restrictions.
Result<MaterialConnectivity> build_material_topology(
    const CheckedDefinition&,const MaterialTopologyRequest&,ConnectivityOnly);
} // namespace algoplasma::geometry::implicit

// 2026-12-17 15:44 +0800 | Kunpeng Zhong | create (Codex-assisted)
// 2026-12-17 15:54 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-17 16:25 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-18 12:19 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-19 23:57 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 01:41 +0800 | Kunpeng Zhong | edit (Codex-assisted)
