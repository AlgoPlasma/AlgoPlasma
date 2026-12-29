// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/topology_support.hpp>
#include <map>
#include <stdexcept>
namespace algoplasma::geometry {
struct TopologyStorage {
    TopologyStorage(PreparedGeometry g) : geometry(std::move(g)) {}
    PreparedGeometry geometry;
    std::string version, grid_version, path;
    GeometryKind kind = GeometryKind::Cartesian2;
    TopologyPurpose purpose = TopologyPurpose::FormalLayer;
    LayerKey layer;
    CellId root_cell;
    std::vector<CellRecord> cells;
    std::vector<FragmentRecord> fragments;
    std::vector<FaceRecord> faces;
    std::vector<IncidenceRecord> incidences;
    std::vector<FeatureRecord> features;
    std::vector<ConvexSupport2> volume_supports;
    std::vector<FaceSupport2> face_supports;
    std::vector<FeatureSupport2> feature_supports;
    std::vector<Box2> boxes;
    std::vector<FragmentParent> fragment_parents;
    std::vector<FaceParent> face_parents;
    BuildStatistics stats;
    std::shared_ptr<const TopologyStorage> parent; ///< Complete source supports and existing entities.
    std::size_t parent_cell = 0;
};
namespace topology_detail {
struct Failure : std::runtime_error {
    Diagnostic diagnostic;
    Failure(std::string code,std::string message,std::string location)
        :std::runtime_error(message),diagnostic{std::move(code),std::move(message),std::move(location)}{}
};
[[noreturn]] inline void fail(const std::string& c,const std::string& m,const std::string& l) {throw Failure(c,m,l);}
template<class T> T take(Result<T> result) {
    if(!result) {const auto& d=result.diagnostics.front();fail(d.code,d.message,d.location);}
    return std::move(*result.value);
}
template<class T> Result<T> bad(const Failure& f){return {std::nullopt,{f.diagnostic}};}
std::string point_key(const Point2&);
std::string polygon_key(const std::vector<Point2>&);
std::string packed(const std::string&);
struct Piece {
    ConvexSupport2 support;
    std::optional<FragmentParent> parent;
};
struct Edge {
    Point2 a,b;
    std::size_t first;
    std::optional<std::size_t> second;
};
struct CellWork {
    Box2 box;
    std::vector<Piece> pieces;
    std::vector<Edge> edges;
    std::vector<std::size_t> component;
};
/// Full CGAL arrangement. Parent input means restriction of complete existing convex supports.
CellWork partition_cell(const PreparedGeometry&,const Box2&,const TopologyBudget&,
                        const std::vector<Piece>* parent = nullptr,
                        const std::vector<FaceSupport2>* constraints = nullptr);
/// Prove positive-length common-edge channels first, then Boost components, then parent consistency.
/// Public only inside this private adapter so tests can inject contradictory inherited labels.
void connect_fragments(CellWork&);
std::shared_ptr<TopologyStorage> assemble(PreparedGeometry,std::vector<CellWork>,
    const std::vector<CellId>&,std::string,std::string,LayerKey,TopologyPurpose,
    std::shared_ptr<const TopologyStorage> = {},std::size_t = 0);
void validate_storage(const TopologyStorage&);
std::shared_ptr<TopologyStorage> subdivide_storage(std::shared_ptr<const TopologyStorage>,std::size_t,const SubdivisionRequest&);
} // namespace topology_detail
} // namespace algoplasma::geometry

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
