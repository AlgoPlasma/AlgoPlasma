// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "finite_geometry_detail.hpp"
#include <algoplasma/geometry/implicit_topology.hpp>

namespace algoplasma::geometry::implicit {struct CylindricalBinaryGridView;}

namespace algoplasma::geometry::implicit::detail {

struct CylindricalGrid;
struct CylindricalCell;
struct CylindricalGridRequest;
CylindricalGridRequest read_cylindrical_grid(const CylindricalGridView&,const MaterialTopologyLimits&);
CylindricalGridRequest read_cylindrical_grid(const CylindricalBinaryGridView&,const MaterialTopologyLimits&);
const CylindricalGrid& cylindrical_host_grid(const CylindricalSkeleton&) noexcept;
FragmentCellScope cylindrical_host_cell_scope(const CylindricalGrid&,const CylindricalCell&);
const CheckedDefinition& cylindrical_definition(const CylindricalSkeleton&) noexcept;
bool cylindrical_material_axis(const CylindricalSkeleton&) noexcept;
std::size_t cylindrical_face_piece_count(const CylindricalFaceRef&) noexcept;
std::size_t cylindrical_face_source_count(const CylindricalFaceRef&,std::size_t piece) noexcept;
const SourceId& cylindrical_face_source(const CylindricalFaceRef&,std::size_t piece,std::size_t slot) noexcept;
int cylindrical_source_to_face(const CylindricalFaceRef&,std::size_t piece) noexcept;
bool cylindrical_face_embedded(const CylindricalFaceRef&) noexcept;
std::size_t cylindrical_original_use_count(const CylindricalFaceRef&) noexcept;
FiniteBoundaryOccurrenceRef cylindrical_original_use(const FiniteFaceSupportRef&,const CylindricalFaceRef&,std::size_t);
inline FiniteBoundaryOccurrenceRef cylindrical_native_use(const FiniteFaceSupportRef& face,std::size_t index) {
    return FiniteAccess::occurrence(face,4,0,index);
}
std::size_t cylindrical_internal_feature_count(const CylindricalFaceRef&) noexcept;
std::shared_ptr<const CylindricalFeatureRef> cylindrical_internal_feature(const CylindricalFaceRef&,std::size_t);
std::shared_ptr<const CylindricalFeatureRef> cylindrical_use_feature(const CylindricalFaceRef&,std::size_t);
int cylindrical_use_dimension(const CylindricalFaceRef&,std::size_t) noexcept;
int cylindrical_use_direction(const CylindricalFaceRef&,std::size_t) noexcept;
bool cylindrical_feature_closed(const CylindricalFeatureRef&) noexcept;
std::string cylindrical_feature_key(const std::string& prefix,std::size_t index,int dimension);

using geometry_internal::P3;
Result<FragmentPointQuery> cylindrical_volume_at(const CylindricalVolumeRef&,const P3&,Coordinates,AnalysisWork&);
P3 cylindrical_query_coordinates(const PhysicalPoint&,geometry_internal::Work&);
inline P3 cylindrical_query_coordinates(const ExactPhysicalPoint& point,geometry_internal::Work& w) {
    return geometry_internal::parse_physical_coordinates(point,w);
}
Result<FragmentPointQuery> cylindrical_volume_query(const CylindricalVolumeRef&,const PhysicalPoint&,AnalysisWork&);
Result<FragmentPointQuery> cylindrical_volume_query(const CylindricalVolumeRef&,const ExactPhysicalPoint&,const AnalysisBudget&);
Result<PiecewiseFeatureQuery> cylindrical_feature_query(const CylindricalFeatureRef&,const ExactPhysicalPoint&,const AnalysisBudget&);
Result<BoundaryPosition> cylindrical_vertex_position(const CylindricalFeatureRef&,const std::string&,const AnalysisBudget&);
Result<FiniteFaceQuery> cylindrical_face_query(const FiniteFaceSupportRef&,const CylindricalFaceRef&,const P3&,Coordinates,AnalysisWork&);
Result<FiniteSourceQuery> cylindrical_source_query(const SourceSupportRef&,const CylindricalFaceRef&,const P3&,Coordinates,AnalysisWork&);
Result<FiniteOriginalNormalQuery> cylindrical_original_normals(const FiniteFaceSupportRef&,const CylindricalFaceRef&,
    const P3&,Coordinates,const NormalQueryRequest&,AnalysisWork&);
Result<FaceNormalQuery> cylindrical_reference_normals(const FiniteFaceDirectionRef&,const CylindricalFaceRef&,
    const P3&,Coordinates,const NormalQueryRequest&,AnalysisWork&);

template<class Out,class Point,class Function>
Result<Out> cylindrical_public_query(const Point& p,AnalysisWork& work,Function&& query) {
    const auto before=work.used;
    try {
        if(geometry_internal::stopped(work))return success(finite_internal::stopped<Out>(work,before));
        NumericExecutionScope numeric;
        AnalysisScope scope(work);
        geometry_internal::Ledger ledger(work);
        if(p.coordinates!=Coordinates::XYZ&&!cylindrical_coordinates(p.coordinates))
            fail("CYLINDRICAL_POINT_COORDINATES","requires physical XYZ or (r, phi, z)","point");
        auto result=query(cylindrical_query_coordinates(p,ledger.w),work);
        if(result)result.value->consumption=difference(work.used,before);
        return result;
    }catch(const support_internal::InputError& e){return {std::nullopt,{e.diagnostic}};}
    catch(const Failure& e){
        if(is_numeric_environment_failure(e.diagnostic)||!work.failure)return failure<Out>(e);
        return success(finite_internal::stopped<Out>(work,before));
    }
}
template<class Out,class Point,class Function>
Result<Out> cylindrical_public_query(const Point& p,const AnalysisBudget& budget,Function&& query) {
    AnalysisWork work{budget,{}};
    return cylindrical_public_query<Out>(p,work,std::forward<Function>(query));
}
}

// 2026-12-02 20:35 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 20:45 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 23:50 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 00:08 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 00:15 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
