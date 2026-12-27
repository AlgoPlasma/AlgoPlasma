// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <algoplasma/geometry/cylindrical_ml.hpp>
#include <algoplasma/geometry/material_connectivity.hpp>
#include <type_traits>
#include <variant>

namespace algoplasma::geometry::implicit {

/// Inclusive total degrees of unnormalised physical integrals.
struct MomentDegrees {
    unsigned volume=3,area=3,normal=2;
};
struct MomentRequest {
    std::optional<MomentDegrees> xyz=MomentDegrees{};
    std::optional<MomentDegrees> rz;
    double tolerance=5e-11; ///< Dimensionless local error target, not a rigorous bound.
    unsigned maximum_depth=12;
    std::size_t maximum_leaves=32768; ///< Per physical integration patch.
    std::size_t maximum_points=1u<<24;
    std::size_t maximum_bytes=512u<<20; ///< Budget for moment arrays and index records.
};

/// Work since the start of this preparation. A level in an ML stack
/// records a cumulative snapshot, including the finer layers already built.
struct MomentReport {
    std::size_t integrated_faces=0,inherited_faces=0,inherited_volumes=0;
    std::size_t mapping_points=0,subdivisions=0,recurrence_solves=0;
    std::size_t storage_bytes=0,peak_bytes=0;
    double maximum_estimated_error=0;
};

namespace detail {
struct MomentBlock;
struct MomentTensor;
struct MomentTable;
struct MomentStack;
struct MomentAccess;
}

/// D=3 uses fixed Cartesian axes. D=2 uses (r,z), including the physical angular extent.
template<std::size_t D> class VolumeMoments {
public:
    std::array<double,D> center()const noexcept;
    /// Integral of (x-center)^alpha, in metres to the power 3+|alpha|.
    Result<double> at(std::array<unsigned,D> alpha)const;
private:
    std::shared_ptr<const detail::MomentBlock> data_;
    std::shared_ptr<const detail::MomentTensor> tensor_;
    std::array<std::size_t,3> position_{};
    std::array<double,D> center_{};
    explicit VolumeMoments(std::shared_ptr<const detail::MomentBlock> b):data_(std::move(b)){}
    friend struct detail::MomentAccess;
};

template<std::size_t D> class FaceMoments {
public:
    std::array<double,D> center()const noexcept;
    /// Scalar surface integral, in metres to the power 2+|alpha|.
    Result<double> area(std::array<unsigned,D> alpha)const;
    /// Reference-oriented vector integral. Components are XYZ or pointwise (r,phi,z).
    Result<std::array<double,3>> normal(std::array<unsigned,D> alpha)const;
private:
    std::shared_ptr<const detail::MomentBlock> data_;
    std::shared_ptr<const detail::MomentTensor> tensor_;
    std::array<std::size_t,3> position_{};
    std::array<double,D> center_{};
    int axis_=-1;
    explicit FaceMoments(std::shared_ptr<const detail::MomentBlock> b):data_(std::move(b)){}
    friend struct detail::MomentAccess;
};

/// Immutable owning result. Compact keys and formal face rows are local to topology().
template<class Graph> class PreparedMoments {
    static constexpr bool compact=std::is_same_v<Graph,MaterialConnectivity>;
    static constexpr bool layer=std::is_same_v<Graph,HierarchyLevel>;
public:
    using Body=std::conditional_t<compact,FragmentAddress,
               std::conditional_t<layer,HierarchyFragmentId,ImplicitFragmentId>>;
    using Face=std::conditional_t<compact,ConnectivityFaceKey,
               std::conditional_t<layer,std::size_t,ImplicitFaceId>>;
    const Graph& topology()const noexcept{return graph_;}
    const MomentReport& report()const noexcept;
    const MomentRequest& request()const noexcept;
    Result<VolumeMoments<3>> volume(Body)const;
    Result<VolumeMoments<2>> rz_volume(Body)const;
    Result<FaceMoments<3>> face(Face)const;
    Result<FaceMoments<2>> rz_face(Face)const;
    template<class G=Graph,std::enable_if_t<std::is_same_v<G,HierarchyLevel>,int> =0>
    Result<FaceMoments<3>> face_at(std::size_t row)const{return face(row);}
private:
    Graph graph_;
    std::shared_ptr<const detail::MomentTable> table_;
    PreparedMoments(Graph graph,std::shared_ptr<const detail::MomentTable> t)
        :graph_(std::move(graph)),table_(std::move(t)){}
    friend struct detail::MomentAccess;
};

using LayerMoments=PreparedMoments<HierarchyLevel>;

/// Owns formal ML levels and a separate row space for actual active connections.
template<class Stack> class PreparedHierarchy {
public:
    const Stack& topology()const noexcept{return graph_;}
    const MomentReport& report()const noexcept;
    Result<LayerMoments> level(unsigned ml)const;
    Result<FaceMoments<3>> interface_piece(std::size_t row)const;
    Result<FaceMoments<2>> rz_interface_piece(std::size_t row)const;
    /// Accept an active material index origin from this hierarchy.
    using Origin=std::variant<ImplicitFaceId,std::size_t>;
    Result<FaceMoments<3>> active_face(const Origin&)const;
    Result<FaceMoments<2>> rz_active_face(const Origin&)const;
private:
    Stack graph_;
    std::shared_ptr<const detail::MomentStack> table_;
    PreparedHierarchy(Stack graph,std::shared_ptr<const detail::MomentStack> t)
        :graph_(std::move(graph)),table_(std::move(t)){}
    friend struct detail::MomentAccess;
};

/// Prepare the entire request or return diagnostics. No implicit functions are evaluated.
Result<PreparedMoments<MaterialConnectivity>> prepare_moments(const MaterialConnectivity&,const MomentRequest& = {});
Result<PreparedMoments<ImplicitTopologySnapshot>> prepare_moments(const ImplicitTopologySnapshot&,const MomentRequest& = {});
Result<LayerMoments> prepare_moments(const HierarchyLevel&,const MomentRequest& = {});
Result<PreparedHierarchy<CartesianMLHierarchy>> prepare_moments(const CartesianMLHierarchy&,const MomentRequest& = {});
Result<PreparedHierarchy<CylindricalMLHierarchy>> prepare_moments(const CylindricalMLHierarchy&,const MomentRequest& = {});
Result<PreparedHierarchy<MLMaterialTopology>> prepare_moments(const MLMaterialTopology&,const MomentRequest& = {});
Result<PreparedHierarchy<CylindricalMLMaterialTopology>> prepare_moments(const CylindricalMLMaterialTopology&,const MomentRequest& = {});
/// Bind a prepared snapshot to its MG0 graph, or aggregate from the immediate MG source.
Result<LayerMoments> prepare_moments(const PreparedMoments<ImplicitTopologySnapshot>&,const HierarchyLevel&);
Result<LayerMoments> prepare_moments(const LayerMoments&,const HierarchyLevel&);

} // namespace algoplasma::geometry::implicit

// 2026-12-25 18:15 +0800 | Kunpeng Zhong | create (Codex-assisted)
