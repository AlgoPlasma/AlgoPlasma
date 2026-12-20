// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "implicit_support_detail.hpp"
#include <algoplasma/geometry/cartesian_faces.hpp>

namespace algoplasma::geometry::implicit::detail {

enum class CylindricalAxis : int { Radial=0, Angular=1, Axial=2 };

/// Exact unwrapped fraction of one turn, including the upper chart limit.
class CylindricalTurn {
public:
    CylindricalTurn()=default;
    CylindricalTurn(std::size_t numerator,std::size_t denominator);
    std::size_t numerator()const noexcept{return numerator_;}
    std::size_t denominator()const noexcept{return denominator_;}
    CylindricalTurn periodic()const noexcept{return numerator_==denominator_?CylindricalTurn{}:*this;}
    bool operator==(const CylindricalTurn& b)const noexcept{return numerator_==b.numerator_&&denominator_==b.denominator_;}
private:
    std::size_t numerator_=0,denominator_=1;
};

struct CylindricalFrame {
    std::array<Bounds,3> radial,angular;
};
struct CylindricalPoint {
    Rational radius;
    CylindricalTurn turn;
    Rational height;
};
enum class CylindricalLocation { Outside, Interior, Boundary };
struct CylindricalPointLocation {
    CylindricalLocation location=CylindricalLocation::Outside;
    bool on_axis=false,on_periodic_seam=false;
};

struct CylindricalGridRequest {
    std::string id,version;
    LayerKey layer;
    std::vector<std::string> radial_edges,axial_edges;
    std::size_t sectors=0;
    std::array<std::int64_t,3> first_cell{};
    std::size_t maximum_cells=4096,maximum_faces=16384,maximum_incidences=24576,maximum_axis_segments=4096;
    std::vector<double> radial_binary_edges={},axial_binary_edges={};
};
struct CylindricalOccurrence {
    std::size_t cell;
    int sigma;
};
struct CylindricalCell {
    CellKey key;
    std::array<std::size_t,3> offset;
    /// Low then high face in each physical coordinate. An axis has no radial face.
    std::array<std::optional<std::size_t>,6> faces;
    std::optional<std::size_t> axis_segment;
};
struct CylindricalFace {
    GridFaceKey key;
    std::size_t knot;
    std::array<std::size_t,2> tangential_cells;
    /// Slot zero is the low-coordinate cell, including the last sector at the seam.
    std::array<std::optional<CylindricalOccurrence>,2> occurrences;
};
struct CylindricalAxisSegment {
    std::int64_t axial_index;
    std::size_t axial_cell;
};
struct CylindricalGrid {
    CylindricalGridRequest request;
    std::array<std::size_t,3> shape;
    std::vector<Rational> radial_edges,axial_edges;
    std::vector<CylindricalFrame> angular_frames;
    std::vector<CylindricalCell> cells;
    std::vector<CylindricalFace> faces;
    std::vector<CylindricalAxisSegment> axis_segments;
    std::size_t incidence_count=0;
    // Only private angular supports add knots. The host remains uniform.
    std::shared_ptr<const std::vector<CylindricalTurn>> angular_edges{};
    CylindricalTurn turn(std::size_t i)const{
        return angular_edges?angular_edges->at(i):CylindricalTurn(i,shape[1]);
    }
};
struct CylindricalMeasure {
    Rational coefficient;
    bool times_pi=false;
};

struct CylindricalExactPosition {
    std::array<Rational,3> lower,upper;
    bool target_reached=false;
    std::vector<Diagnostic> diagnostics;
};
Result<CylindricalExactPosition> cylindrical_exact_position_with_work(
    const CylindricalPoint&,const Rational& maximum_width,AnalysisWork&);
Result<CylindricalExactPosition> cylindrical_exact_squared_position_with_work(
    const Rational& radius_squared,CylindricalTurn,const Rational& height,const Rational& maximum_width,AnalysisWork&);
std::optional<Rational> cylindrical_exact_sqrt(const Rational&);
Result<CylindricalGrid> build_cylindrical_grid_with_work(const CylindricalGridRequest&,AnalysisWork&);
Result<CylindricalGrid> build_inherited_cylindrical_grid_with_work(const CylindricalGridRequest&,const CylindricalGrid&,AnalysisWork&);
Result<CylindricalFrame> cylindrical_frame_with_work(CylindricalTurn,AnalysisWork&);
/// Exact dyadic component bounds for the actual grid ray at the supplied MPFR precision.
std::array<std::array<Rational,2>,2> cylindrical_turn_enclosure(CylindricalTurn,std::size_t precision,AnalysisWork&);
/// Directed exact dyadic bounds of a nonnegative physical square root.
std::array<Rational,2> cylindrical_sqrt_enclosure(const Rational&,std::size_t precision,AnalysisWork&);
Result<Bounds> cylindrical_radians_with_work(CylindricalTurn,AnalysisWork&);
Result<std::array<Bounds,3>> cylindrical_xyz_with_work(const CylindricalPoint&,AnalysisWork&);
Result<Box> cylindrical_source_point_box_with_work(const CylindricalPoint&,Coordinates,AnalysisWork&);
/// A closed source-coordinate enclosure of the physical cell, including all angular extrema.
Result<Box> cylindrical_cell_box_with_work(const CylindricalGrid&,std::size_t,Coordinates,AnalysisWork&);
Result<CylindricalMeasure> cylindrical_cell_measure_with_work(const CylindricalGrid&,std::size_t,AnalysisWork&);
Result<CylindricalMeasure> cylindrical_face_measure_with_work(const CylindricalGrid&,std::size_t,AnalysisWork&);
Result<Bounds> cylindrical_enclosure_with_work(const CylindricalMeasure&,AnalysisWork&);
Result<CylindricalPointLocation> cylindrical_cell_location_with_work(const CylindricalGrid&,std::size_t,const CylindricalPoint&,AnalysisWork&);
Result<CylindricalPointLocation> cylindrical_face_location_with_work(const CylindricalGrid&,std::size_t,const CylindricalPoint&,AnalysisWork&);
Result<CylindricalPointLocation> cylindrical_axis_location_with_work(const CylindricalGrid&,std::size_t,const CylindricalPoint&,AnalysisWork&);
/// An angular face extends its own direction to its closed axis edge.
Result<std::array<Bounds,3>> cylindrical_face_normal_with_work(const CylindricalGrid&,std::size_t,const CylindricalPoint&,AnalysisWork&);
}

// 2026-12-02 00:14 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 00:20 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 17:32 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 18:31 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 20:45 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 00:15 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-03 12:46 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 18:06 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 18:22 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 00:44 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 00:55 +0800 | Kunpeng Zhong | edit (Codex-assisted)
