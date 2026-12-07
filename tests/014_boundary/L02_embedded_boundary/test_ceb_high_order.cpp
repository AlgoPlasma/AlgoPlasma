// Focused regression for the opt-in high-order CEB stencils.
//
// The tests are manufactured: a cubic transverse field for an internal face,
// a cubic field vanishing on a rotated Dirichlet wall, a cubic cell integral
// over an outer ring with a hole, and a quartic field on a nonuniform axis.
// They also exercise the sign convention, shared-face reuse, and every
// documented nullopt fallback.

#include "eb/eb_ceb_high_order.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

namespace {

using eb::parallel::CebAxisStencils;
using eb::parallel::CebComponent;
using eb::parallel::CebPhysicalSegment;
using eb::parallel::CebVec2;
using eb::parallel::CebWallPlane;
using eb::parallel::CebWeights;
using eb::parallel::WallSampleXZ;
using eb::parallel::build_ceb_cubic_cell_integral;
using eb::parallel::build_ceb_cubic_face_flux;
using eb::parallel::build_ceb_quartic_axis;

[[noreturn]] void fail(const std::string& message) {
  std::fprintf(stderr, "test_ceb_high_order: %s\n", message.c_str());
  std::fflush(stderr);
  std::exit(1);
}

void check(bool condition, const std::string& message) {
  if (!condition) fail(message);
}

bool close(double a, double b, double relative, double absolute = 0.0) {
  return std::abs(a - b) <=
         absolute + relative * std::max(std::abs(a), std::abs(b));
}

bool finite(double value) { return std::isfinite(value); }

template <typename Field>
double apply_weights(const CebWeights& weights,
                     const std::vector<WallSampleXZ>& samples,
                     const Field& field) {
  double result = 0.0;
  for (const auto& [id, coefficient] : weights) {
    bool found = false;
    for (const WallSampleXZ& sample : samples) {
      if (sample.id == id) {
        result += coefficient * field(sample.position.x, sample.position.z);
        found = true;
        break;
      }
    }
    check(found, "stencil returned an unknown sample id");
  }
  return result;
}

void check_row(const CebWeights& row, std::size_t expected_size,
               const std::string& label) {
  check(row.size() == expected_size, label + ": unexpected row size");
  for (std::size_t i = 0; i < row.size(); ++i) {
    check(row[i].first >= 0, label + ": negative sample id");
    check(finite(row[i].second), label + ": non-finite coefficient");
    if (i > 0) {
      check(row[i - 1].first < row[i].first, label + ": ids not increasing");
    }
  }
}

// ---------------------------------------------------------------------------
// Internal/shared face: cubic moments and the opposite-side sign convention.

double face_field(double x, double z) {
  return 0.7 + 1.3 * x - 0.9 * z + 0.4 * x * x + 0.25 * x * z -
         0.35 * z * z + 0.15 * x * x * x - 0.2 * x * x * z +
         0.1 * x * z * z + 0.3 * z * z * z;
}

double face_field_dx(double x, double z) {
  return 1.3 + 0.8 * x + 0.25 * z + 0.45 * x * x - 0.4 * x * z +
         0.1 * z * z;
}

CebPhysicalSegment internal_face() {
  CebPhysicalSegment face;
  face.a = {0.5, -0.35};
  face.b = {0.5, 0.35};
  face.normal_out = {1.0, 0.0};
  return face;
}

std::vector<WallSampleXZ> face_samples() {
  std::vector<WallSampleXZ> samples;
  samples.reserve(16);
  std::int64_t id = 0;
  for (int ix = 0; ix < 4; ++ix) {
    const double x = 0.2 + 0.2 * static_cast<double>(ix);
    for (int iz = 0; iz < 4; ++iz) {
      const double z = -0.3 + 0.2 * static_cast<double>(iz);
      samples.push_back({id++, {x, z}});
    }
  }
  return samples;
}

CebWeights face_initial() { return {{2, 1.0}, {14, -1.0}}; }

void test_internal_face() {
  const CebPhysicalSegment face = internal_face();
  const std::vector<WallSampleXZ> samples = face_samples();
  const double h = 0.35;
  const auto stencil =
      build_ceb_cubic_face_flux(face, h, samples, {}, face_initial());
  check(stencil.has_value(), "valid internal face stencil was rejected");
  check_row(*stencil, samples.size(), "internal face");

  const double a = 0.35;
  const double expected =
      -(1.8125 * (2.0 * a) + 0.1 * (2.0 * a * a * a / 3.0));
  const double flux = apply_weights(*stencil, samples, face_field);
  std::printf("internal face flux: stencil=%.17g exact=%.17g\n", flux,
              expected);
  check(close(flux, expected, 2.0e-10, 1.0e-12),
        "internal face cubic moment mismatch");

  // A shared face is reconstructed once; the host applies the same row with
  // the opposite sign.  Rebuilding the opposite normal must give that sign.
  CebPhysicalSegment opposite = face;
  opposite.normal_out = {-1.0, 0.0};
  const auto opposite_stencil =
      build_ceb_cubic_face_flux(opposite, h, samples, {}, face_initial());
  check(opposite_stencil.has_value(), "opposite face was rejected");
  const double opposite_flux =
      apply_weights(*opposite_stencil, samples, face_field);
  check(close(opposite_flux, -expected, 2.0e-10, 1.0e-12),
        "shared-face opposite sign mismatch");

  // A constant potential has zero integrated normal derivative.
  const double constant = apply_weights(
      *stencil, samples, [](double, double) { return 1.0; });
  check(std::abs(constant) <= 1.0e-12, "constant face flux is not zero");
}

// ---------------------------------------------------------------------------
// Rotated homogeneous Dirichlet face.  The field is D(x) * q(s), with D the
// signed distance to the wall and q a quadratic along the wall tangent.

struct RotatedField {
  CebVec2 mid{};
  CebVec2 normal{};
  CebVec2 tangent{};
  double length = 0.0;

  double value(double x, double z) const {
    const CebVec2 delta{x - mid.x, z - mid.z};
    const double distance =
        (mid.x - x) * normal.x + (mid.z - z) * normal.z;
    const double s = delta.x * tangent.x + delta.z * tangent.z;
    return distance * (0.6 + 0.3 * s + 0.45 * s * s);
  }

  double operator()(double x, double z) const { return value(x, z); }

  double expected_flux() const {
    return 0.6 * length + 0.45 * length * length * length / 12.0;
  }
};

void test_rotated_dirichlet_face() {
  const double angle = 0.4;
  const CebVec2 normal{std::cos(angle), std::sin(angle)};
  const CebVec2 tangent{-std::sin(angle), std::cos(angle)};
  const CebVec2 mid{0.35, -0.15};
  const double length = 0.7;

  CebPhysicalSegment face;
  face.a = {mid.x - 0.5 * length * tangent.x,
            mid.z - 0.5 * length * tangent.z};
  face.b = {mid.x + 0.5 * length * tangent.x,
            mid.z + 0.5 * length * tangent.z};
  face.normal_out = normal;
  const CebWallPlane wall{mid, normal};

  std::vector<WallSampleXZ> samples;
  std::int64_t id = 0;
  for (double s : {-0.30, -0.15, 0.0, 0.15, 0.30}) {
    for (double d : {0.06, 0.18, 0.30}) {
      samples.push_back(
          {id++, {mid.x + s * tangent.x - d * normal.x,
                  mid.z + s * tangent.z - d * normal.z}});
    }
  }
  check(samples.size() == 15, "unexpected rotated sample count");

  const auto stencil = build_ceb_cubic_face_flux(
      face, 0.25, samples, {wall}, CebWeights{{0, 0.6}});
  check(stencil.has_value(), "rotated Dirichlet face was rejected");
  check_row(*stencil, samples.size(), "rotated face");

  const RotatedField field{mid, normal, tangent, length};
  const double flux = apply_weights(*stencil, samples, field);
  const double expected = field.expected_flux();
  std::printf("rotated face flux: stencil=%.17g exact=%.17g\n", flux,
              expected);
  check(close(flux, expected, 2.0e-10, 1.0e-12),
        "rotated Dirichlet face cubic moment mismatch");
}

// ---------------------------------------------------------------------------
// Cell integral over a physical outer ring with one CW hole.

double cell_field(double x, double z) {
  return 0.4 + 1.1 * x - 0.7 * z + 0.6 * x * x + 0.2 * x * z -
         0.5 * z * z + 0.3 * x * x * x - 0.25 * x * x * z +
         0.15 * x * z * z + 0.35 * z * z * z;
}

CebComponent cell_component() {
  CebComponent component;
  component.outer = {{0.0, 0.0}, {1.0, 0.0}, {1.0, 1.0}, {0.0, 1.0}};
  component.holes = {
      {{0.25, 0.25}, {0.25, 0.75}, {0.75, 0.75}, {0.75, 0.25}}};
  component.area = 0.75;
  component.has_holes = true;
  return component;
}

std::vector<WallSampleXZ> cell_samples() {
  std::vector<WallSampleXZ> samples;
  samples.reserve(16);
  std::int64_t id = 0;
  for (double x : {0.05, 0.20, 0.80, 0.95}) {
    for (double z : {0.05, 0.20, 0.80, 0.95}) {
      samples.push_back({id++, {x, z}});
    }
  }
  return samples;
}

double monomial_box_integral(int i, int j, double x0, double x1, double z0,
                             double z1) {
  const double x_part =
      (std::pow(x1, i + 1) - std::pow(x0, i + 1)) / static_cast<double>(i + 1);
  const double z_part =
      (std::pow(z1, j + 1) - std::pow(z0, j + 1)) / static_cast<double>(j + 1);
  return x_part * z_part;
}

double cell_expected_cubic_integral() {
  static const std::array<double, 10> coefficients = {
      0.4, -0.7, -0.5, 0.35, 1.1, 0.2, 0.15, 0.6, -0.25, 0.3};
  // Powers match make_powers(3): (0,0),(0,1),(0,2),(0,3),(1,0),(1,1),(1,2),
  // (2,0),(2,1),(3,0).
  static const std::array<std::pair<int, int>, 10> powers = {
      std::pair<int, int>{0, 0}, {0, 1}, {0, 2}, {0, 3}, {1, 0},
      {1, 1}, {1, 2}, {2, 0}, {2, 1}, {3, 0}};
  double result = 0.0;
  for (std::size_t k = 0; k < powers.size(); ++k) {
    const auto [i, j] = powers[k];
    const double outer = monomial_box_integral(i, j, 0.0, 1.0, 0.0, 1.0);
    const double hole =
        monomial_box_integral(i, j, 0.25, 0.75, 0.25, 0.75);
    result += coefficients[k] * (outer - hole);
  }
  return result;
}

void test_cell_integral() {
  const CebComponent component = cell_component();
  const std::vector<WallSampleXZ> samples = cell_samples();
  const CebVec2 origin{0.37, 0.62};
  const double h = 0.3;
  const auto stencil = build_ceb_cubic_cell_integral(
      component, origin, h, samples, {}, CebWeights{{0, 0.75}});
  check(stencil.has_value(), "valid cell stencil was rejected");
  check_row(*stencil, samples.size(), "cell");

  const double volume = apply_weights(
      *stencil, samples, [](double, double) { return 1.0; });
  std::printf("cell volume: stencil=%.17g geometric=%.17g\n", volume,
              component.area);
  check(close(volume, component.area, 1.0e-12, 1.0e-13),
        "cell volume mismatch");

  const double flux = apply_weights(*stencil, samples, cell_field);
  const double expected = cell_expected_cubic_integral();
  std::printf("cell cubic integral: stencil=%.17g exact=%.17g\n", flux,
              expected);
  check(close(flux, expected, 2.0e-10, 1.0e-12),
        "cell cubic moment mismatch");
}

// A tiny triangle translated to O(1) coordinates: the signed area must come
// from relative edges, and the Duffy offsets must be formed relative to the
// expansion origin rather than added to the absolute ring coordinate.
void test_translated_tiny_cell() {
  const double leg = 1.0e-9;
  CebComponent component;
  component.outer = {
      {1.0, 2.0}, {1.0 + leg, 2.0}, {1.0, 2.0 + leg}};
  const CebVec2 base = component.outer[0];
  const CebVec2 e1{component.outer[1].x - base.x,
                   component.outer[1].z - base.z};
  const CebVec2 e2{component.outer[2].x - base.x,
                   component.outer[2].z - base.z};
  const double expected_area =
      0.5 * std::abs(e1.x * e2.z - e1.z * e2.x);
  check(expected_area > 0.0, "translated tiny triangle is degenerate");
  component.area = expected_area;

  const double h =
      std::max(std::hypot(e1.x, e1.z), std::hypot(e2.x, e2.z));
  const CebVec2 origin{1.0 + (e1.x + e2.x) / 3.0,
                       2.0 + (e1.z + e2.z) / 3.0};

  // Fifteen gas-side triangle-lattice points, spaced by one quarter of the
  // stored legs.  They span the cubic basis.
  std::vector<WallSampleXZ> samples;
  samples.reserve(15);
  std::int64_t id = 0;
  for (int i = 0; i <= 4; ++i) {
    for (int j = 0; j <= 4 - i; ++j) {
      const double s = 0.25 * static_cast<double>(i);
      const double t = 0.25 * static_cast<double>(j);
      samples.push_back(
          {id++, {1.0 + s * e1.x + t * e2.x,
                  2.0 + s * e1.z + t * e2.z}});
    }
  }

  const auto stencil = build_ceb_cubic_cell_integral(component, origin, h,
                                                     samples, {}, {});
  check(stencil.has_value(), "translated tiny triangle was rejected");
  check_row(*stencil, samples.size(), "translated tiny cell");

  const double volume = apply_weights(
      *stencil, samples, [](double, double) { return 1.0; });
  const double relative_error =
      std::abs(volume - expected_area) / expected_area;
  std::printf(
      "translated tiny cell area: stencil=%.17g exact=%.17g rel=%.3g\n",
      volume, expected_area, relative_error);
  check(relative_error <= 1.0e-9,
        "translated tiny cell area relative error");
}

// ---------------------------------------------------------------------------
// Nonuniform axis: quartic derivative at faces and quartic cell integrals.

double axis_field(double x) {
  return 0.25 - 1.1 * x + 0.9 * x * x - 0.35 * x * x * x +
         0.12 * x * x * x * x;
}

double axis_derivative(double x) {
  return -1.1 + 1.8 * x - 1.05 * x * x + 0.48 * x * x * x;
}

double axis_antiderivative(double x) {
  return 0.25 * x - 0.55 * x * x + 0.3 * x * x * x -
         0.0875 * x * x * x * x + 0.024 * x * x * x * x * x;
}

double apply_axis_row(const CebWeights& row,
                      const std::vector<double>& sample_values) {
  double result = 0.0;
  for (const auto& [id, coefficient] : row) {
    check(id >= 0 &&
              static_cast<std::size_t>(id) < sample_values.size(),
          "axis stencil returned an invalid column");
    result += coefficient * sample_values[static_cast<std::size_t>(id)];
  }
  return result;
}

void test_nonuniform_axis() {
  const std::vector<double> faces = {0.0, 0.13, 0.31, 0.44, 0.82, 1.27};
  const std::size_t cells = faces.size() - 1;
  const auto stencils = build_ceb_quartic_axis(faces);
  check(stencils.has_value(), "valid nonuniform axis was rejected");
  check(stencils->face_derivative.size() == faces.size(),
        "unexpected face row count");
  check(stencils->cell_integral.size() == cells,
        "unexpected cell row count");

  std::vector<double> sample_values(cells + 2, 0.0);
  sample_values[0] = axis_field(faces.front());
  for (std::size_t i = 1; i <= cells; ++i) {
    sample_values[i] = axis_field(0.5 * (faces[i - 1] + faces[i]));
  }
  sample_values[cells + 1] = axis_field(faces.back());

  for (std::size_t j = 0; j < faces.size(); ++j) {
    check_row(stencils->face_derivative[j], 5, "axis face");
    const double derivative =
        apply_axis_row(stencils->face_derivative[j], sample_values);
    const double expected = axis_derivative(faces[j]);
    check(close(derivative, expected, 2.0e-11, 1.0e-12),
          "axis quartic face derivative mismatch");
  }

  for (std::size_t c = 0; c < cells; ++c) {
    check_row(stencils->cell_integral[c], 5, "axis cell");
    const double integral =
        apply_axis_row(stencils->cell_integral[c], sample_values);
    const double expected = axis_antiderivative(faces[c + 1]) -
                            axis_antiderivative(faces[c]);
    check(close(integral, expected, 2.0e-11, 1.0e-13),
          "axis quartic cell integral mismatch");
  }

  // Constant and linear profiles are reproduced exactly as well.
  std::vector<double> constant_sample(cells + 2, 1.0);
  std::vector<double> linear_sample(cells + 2, 0.0);
  linear_sample[0] = faces.front();
  for (std::size_t i = 1; i <= cells; ++i) {
    linear_sample[i] = 0.5 * (faces[i - 1] + faces[i]);
  }
  linear_sample[cells + 1] = faces.back();
  for (std::size_t j = 0; j < faces.size(); ++j) {
    check(std::abs(apply_axis_row(stencils->face_derivative[j],
                                  constant_sample)) <= 1.0e-13,
          "axis constant derivative is not zero");
  }
  for (std::size_t c = 0; c < cells; ++c) {
    const double integral =
        apply_axis_row(stencils->cell_integral[c], constant_sample);
    check(close(integral, faces[c + 1] - faces[c], 1.0e-13, 1.0e-14),
          "axis constant integral mismatch");
  }

  // The same nonuniform mesh at 1e-4 scale must produce equivalent normalized
  // moments.  Reusing the original quartic sample values makes the scaled
  // reconstruction represent g(x) = phi(x/1e-4), so the physical derivative
  // scales by 1e4 and the cell integral by 1e-4.
  const double unit = 1.0e-4;
  std::vector<double> scaled_faces = faces;
  for (double& coordinate : scaled_faces) coordinate *= unit;
  const auto scaled = build_ceb_quartic_axis(scaled_faces);
  check(scaled.has_value(), "1e-4-scaled nonuniform axis was rejected");
  check(scaled->face_derivative.size() == faces.size() &&
            scaled->cell_integral.size() == cells,
        "unexpected 1e-4-scaled axis row count");
  for (std::size_t j = 0; j < faces.size(); ++j) {
    check_row(scaled->face_derivative[j], 5, "scaled axis face");
    const double derivative =
        apply_axis_row(scaled->face_derivative[j], sample_values);
    const double expected = axis_derivative(faces[j]) / unit;
    check(close(derivative, expected, 2.0e-10, 1.0e-12),
          "1e-4-scaled axis derivative scaling mismatch");
  }
  for (std::size_t c = 0; c < cells; ++c) {
    check_row(scaled->cell_integral[c], 5, "scaled axis cell");
    const double integral =
        apply_axis_row(scaled->cell_integral[c], sample_values);
    const double expected = (axis_antiderivative(faces[c + 1]) -
                             axis_antiderivative(faces[c])) *
                            unit;
    check(close(integral, expected, 2.0e-10, 1.0e-18),
          "1e-4-scaled axis integral scaling mismatch");
  }

  // A four-face axis is the minimum quartic support and must remain valid.
  const auto minimum = build_ceb_quartic_axis({0.0, 0.2, 0.55, 1.0});
  check(minimum.has_value() && minimum->face_derivative.size() == 4 &&
            minimum->cell_integral.size() == 3,
        "minimum-size quartic axis was rejected");
}

// ---------------------------------------------------------------------------
// Rejections.

void test_rejections() {
  const CebPhysicalSegment face = internal_face();
  const std::vector<WallSampleXZ> samples = face_samples();
  const CebWeights initial = face_initial();
  const double h = 0.35;
  check(build_ceb_cubic_face_flux(face, h, samples, {}, initial).has_value(),
        "baseline face unexpectedly rejected");

  std::vector<WallSampleXZ> too_few(samples.begin(), samples.begin() + 3);
  check(!build_ceb_cubic_face_flux(face, h, too_few, {}, {}).has_value(),
        "face with too few samples was accepted");

  std::vector<WallSampleXZ> duplicate = samples;
  duplicate[1].id = duplicate[0].id;
  check(!build_ceb_cubic_face_flux(face, h, duplicate, {}, initial).has_value(),
        "face with duplicate sample ids was accepted");

  check(!build_ceb_cubic_face_flux(face, h, samples, {}, CebWeights{{999, 1.0}})
             .has_value(),
        "face with a missing seed id was accepted");

  std::vector<WallSampleXZ> collinear;
  for (int i = 0; i < 12; ++i) {
    collinear.push_back(
        {static_cast<std::int64_t>(100 + i),
         {0.5, -0.33 + 0.06 * static_cast<double>(i)}});
  }
  check(!build_ceb_cubic_face_flux(face, h, collinear, {}, {}).has_value(),
        "rank-deficient face was accepted");

  CebPhysicalSegment degenerate = face;
  degenerate.b = degenerate.a;
  check(!build_ceb_cubic_face_flux(degenerate, h, samples, {}, initial)
             .has_value(),
        "zero-length face was accepted");

  CebPhysicalSegment skew = face;
  skew.normal_out = {0.6, 0.8};
  check(!build_ceb_cubic_face_flux(skew, h, samples, {}, initial).has_value(),
        "non-perpendicular face normal was accepted");

  check(!build_ceb_cubic_face_flux(face, 0.0, samples, {}, initial).has_value(),
        "zero h was accepted");

  std::vector<WallSampleXZ> nonfinite = samples;
  nonfinite[0].position.x = std::nan("");
  check(!build_ceb_cubic_face_flux(face, h, nonfinite, {}, initial).has_value(),
        "non-finite sample was accepted");

  const std::vector<CebWallPlane> four_walls(
      4, CebWallPlane{{0.5, 0.0}, {1.0, 0.0}});
  check(!build_ceb_cubic_face_flux(face, h, samples, four_walls, initial)
             .has_value(),
        "four zero walls were accepted");

  const CebComponent component = cell_component();
  const std::vector<WallSampleXZ> cell_anchors = cell_samples();
  check(build_ceb_cubic_cell_integral(component, {0.37, 0.62}, 0.3,
                                     cell_anchors, {}, {})
            .has_value(),
        "baseline cell unexpectedly rejected");

  CebComponent bad_ring = component;
  bad_ring.outer = {{0.0, 0.0}, {1.0, 0.0}};
  check(!build_ceb_cubic_cell_integral(bad_ring, {0.5, 0.5}, 0.3,
                                      cell_anchors, {}, {})
             .has_value(),
        "cell with a degenerate outer ring was accepted");

  std::vector<WallSampleXZ> cell_few(cell_anchors.begin(),
                                     cell_anchors.begin() + 3);
  check(!build_ceb_cubic_cell_integral(component, {0.5, 0.5}, 0.3, cell_few,
                                      {}, {})
             .has_value(),
        "cell with too few samples was accepted");

  std::vector<WallSampleXZ> cell_duplicate = cell_anchors;
  cell_duplicate[1].id = cell_duplicate[0].id;
  check(!build_ceb_cubic_cell_integral(component, {0.5, 0.5}, 0.3,
                                      cell_duplicate, {}, {})
             .has_value(),
        "cell with duplicate sample ids was accepted");

  check(!build_ceb_cubic_cell_integral(component, {0.5, 0.5}, 0.3,
                                      cell_anchors, four_walls, {})
             .has_value(),
        "cell with four zero walls was accepted");

  check(!build_ceb_quartic_axis({0.0, 0.2, 0.7}).has_value(),
        "axis with fewer than four faces was accepted");
  check(!build_ceb_quartic_axis({0.0, 0.2, 0.2, 0.7}).has_value(),
        "axis with repeated faces was accepted");
  check(!build_ceb_quartic_axis({0.0, 0.2, 0.1, 0.7}).has_value(),
        "axis with decreasing faces was accepted");
  check(!build_ceb_quartic_axis(
             {0.0, 0.2, std::nan(""), 0.7})
             .has_value(),
        "axis with a non-finite face was accepted");
}

}  // namespace

int main() {
  test_internal_face();
  test_rotated_dirichlet_face();
  test_cell_integral();
  test_translated_tiny_cell();
  test_nonuniform_axis();
  test_rejections();
  std::printf("test_ceb_high_order: OK\n");
  return 0;
}

// L02 contribution history (Git author dates; edit times include timezone).
// 2026-11-29 14:20 +08:00 | Zhe Liu | edit (Codex-assisted)
