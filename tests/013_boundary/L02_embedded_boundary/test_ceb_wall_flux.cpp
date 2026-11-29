// Focused regression for the opt-in weighted Kerkhof CEB wall-flux stencil.
//
// The slanted geometry below is the reference fixture used by the weighted
// LumiPIC Cartesian EB operator regression (test_quadratic_wall_flux.cpp):
// axes x={0,0.07,0.16,0.31,0.55,0.90}, z={0,0.06,0.17,0.33,0.52,0.80}, one
// triangular cut column (ix=2,iz=2) and the physical wall from (0.31,0.17) to
// (0.16,0.33).  Its owner is sample 12 at the cut-component area centroid;
// sample ids are the reference one-component layout ids iz*5+ix.  The
// connected list is the nearest-first, same-layer gas sample order (ten
// samples; the reference selection has eleven gas-side anchors including the
// owner).  The manufactured potential is the same cubic as the reference:
//
//   u = Vw + d * (a1 + a2*d + a3*d^2 + b1*s + b2*s^2 + b3*s*d)
//
// with Vw=0.37, a1=2.1, a2=-1.3, a3=0.55, b1=0.9, b2=-1.7, b3=0.6.  The
// exact segment-average outward normal derivative is -(a1 + b2*L^2/12).

#include "eb/eb_ceb_wall_flux.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <iterator>
#include <string>
#include <utility>
#include <vector>

namespace {

using eb::parallel::CebPhysicalSegment;
using eb::parallel::CebVec2;
using eb::parallel::CebWallFluxStencil;
using eb::parallel::WallSampleXZ;
using eb::parallel::build_ceb_wall_flux_stencil;

[[noreturn]] void fail(const std::string& message) {
  std::fprintf(stderr, "test_ceb_wall_flux: %s\n", message.c_str());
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

double dot(const CebVec2& a, const CebVec2& b) {
  return a.x * b.x + a.z * b.z;
}

struct Manufactured {
  double Vw = 0.37;
  double a1 = 2.1, a2 = -1.3, a3 = 0.55;
  double b1 = 0.9, b2 = -1.7, b3 = 0.6;
  CebVec2 mid{};
  CebVec2 tangent{};
  CebVec2 into_gas{};
  double length = 0.0;

  explicit Manufactured(const CebPhysicalSegment& wall) {
    mid = {0.5 * (wall.a.x + wall.b.x), 0.5 * (wall.a.z + wall.b.z)};
    const double dx = wall.b.x - wall.a.x;
    const double dz = wall.b.z - wall.a.z;
    length = std::hypot(dx, dz);
    check(length > 0.0 && finite(length), "bad test wall length");
    tangent = {dx / length, dz / length};
    const double normal_length =
        std::hypot(wall.normal_out.x, wall.normal_out.z);
    check(normal_length > 0.0, "bad test wall normal");
    into_gas = {-wall.normal_out.x / normal_length,
                -wall.normal_out.z / normal_length};
  }

  double value(const CebVec2& point) const {
    const double s = dot({point.x - mid.x, point.z - mid.z}, tangent);
    const double d = dot({point.x - mid.x, point.z - mid.z}, into_gas);
    return Vw + d * (a1 + a2 * d + a3 * d * d + b1 * s + b2 * s * s +
                     b3 * s * d);
  }

  double exact_derivative() const {
    return -(a1 + b2 * length * length / 12.0);
  }
};

CebPhysicalSegment reference_slanted_wall() {
  CebPhysicalSegment wall;
  wall.a = {0.31, 0.17};
  wall.b = {0.16, 0.33};
  const double length = wall.length();
  const CebVec2 edge{wall.b.x - wall.a.x, wall.b.z - wall.a.z};
  wall.normal_out = {edge.z / length, -edge.x / length};
  return wall;
}

CebPhysicalSegment aligned_wall() {
  CebPhysicalSegment wall;
  wall.a = {0.31, 0.17};
  wall.b = {0.31, 0.33};
  wall.normal_out = {1.0, 0.0};  // into the solid, gas is to the left
  return wall;
}

CebVec2 reference_anchor(int ix, int iz) {
  static const double x[] = {0.0, 0.07, 0.16, 0.31, 0.55, 0.90};
  static const double z[] = {0.0, 0.06, 0.17, 0.33, 0.52, 0.80};
  if (ix == 2 && iz == 2) {
    return {(2.0 * x[2] + x[3]) / 3.0, (2.0 * z[2] + z[3]) / 3.0};
  }
  return {0.5 * (x[ix] + x[ix + 1]), 0.5 * (z[iz] + z[iz + 1])};
}

WallSampleXZ reference_sample(int ix, int iz) {
  return {static_cast<std::int64_t>(iz * 5 + ix), reference_anchor(ix, iz)};
}

const CebVec2& sample_position(std::int64_t id, const WallSampleXZ& owner,
                               const std::vector<WallSampleXZ>& connected) {
  if (id == owner.id) return owner.position;
  for (const WallSampleXZ& sample : connected) {
    if (sample.id == id) return sample.position;
  }
  fail("stencil returned an unknown sample id");
}

void check_layout(const CebWallFluxStencil& stencil, std::size_t expected_size) {
  check(stencil.cell_coefficients.size() == expected_size,
        "unexpected cell coefficient count");
  check(finite(stencil.wall_coefficient), "non-finite wall coefficient");
  double sum = stencil.wall_coefficient;
  for (std::size_t i = 0; i < stencil.cell_coefficients.size(); ++i) {
    const auto& [id, coefficient] = stencil.cell_coefficients[i];
    check(id >= 0, "negative cell id");
    check(finite(coefficient), "non-finite cell coefficient");
    if (i > 0) {
      check(stencil.cell_coefficients[i - 1].first < id,
            "cell ids are not strictly increasing");
    }
    sum += coefficient;
  }
  // A constant potential has zero normal derivative.
  check(std::abs(sum) <=
            1.0e-12 * std::max(1.0, std::abs(stencil.wall_coefficient)),
        "constant-field cancellation failed");
}

double stencil_derivative(const CebWallFluxStencil& stencil,
                          const WallSampleXZ& owner,
                          const std::vector<WallSampleXZ>& connected,
                          const Manufactured& exact) {
  double result = stencil.wall_coefficient * exact.Vw;
  for (const auto& [id, coefficient] : stencil.cell_coefficients) {
    result += coefficient * exact.value(sample_position(id, owner, connected));
  }
  return result;
}

// Integrated floating-mask matrix coefficients from the weighted Kerkhof
// regression dated 2026-11-19. Compare against the L02 derivative stencil
// after scaling by -epsilon*A, with epsilon=0.73 and A=wall.length()
// for the 2-D test with unit y depth.
struct GoldenCoefficient {
  std::int64_t id;
  double integrated_coefficient;
};

const GoldenCoefficient kSlantedGolden[] = {
    {0, 0.29532274890360677},   {1, -0.26451785246929654},
    {2, 0.039940616435210401},  {3, 0.092446005216273372},
    {5, -0.19383269014350404},  {6, -0.40266175657207465},
    {7, 0.41919473367631094},   {10, -0.027133561487299274},
    {11, 0.32728733497481138},  {12, 4.9058841854012307},
    {15, 0.19161125584349817}};
constexpr double kSlantedGoldenWall = -5.3835410197787681;
constexpr double kKerkhofIntegratedFlux = 0.33512218971959024;
constexpr double kAnalyticIntegratedFlux = 0.33512218971959068;

void check_slanted_golden(const CebWallFluxStencil& stencil,
                          const CebPhysicalSegment& wall) {
  check(std::size(kSlantedGolden) == stencil.cell_coefficients.size(),
        "golden coefficient count mismatch");
  const double scale = -0.73 * wall.length();
  check(close(stencil.wall_coefficient * scale, kSlantedGoldenWall, 2.0e-12,
              1.0e-12),
        "golden wall coefficient mismatch");
  for (std::size_t i = 0; i < std::size(kSlantedGolden); ++i) {
    const auto& [id, coefficient] = stencil.cell_coefficients[i];
    const GoldenCoefficient& golden = kSlantedGolden[i];
    check(id == golden.id, "golden coefficient id mismatch");
    check(close(coefficient * scale, golden.integrated_coefficient, 2.0e-12,
                1.0e-12),
          "golden integrated cell coefficient mismatch");
  }
}

void check_slanted_integrated_flux(const CebWallFluxStencil& stencil,
                                   const CebPhysicalSegment& wall,
                                   const WallSampleXZ& owner,
                                   const std::vector<WallSampleXZ>& connected,
                                   const Manufactured& exact) {
  const double scale = -0.73 * wall.length();
  double integrated_flux = stencil.wall_coefficient * scale * exact.Vw;
  for (const auto& [id, coefficient] : stencil.cell_coefficients) {
    const CebVec2& position = sample_position(id, owner, connected);
    integrated_flux += coefficient * scale * exact.value(position);
  }
  std::printf(
      "slanted integrated flux: L02=%.17g kerkhof=%.17g analytic=%.17g\n",
      integrated_flux, kKerkhofIntegratedFlux, kAnalyticIntegratedFlux);
  check(close(integrated_flux, kKerkhofIntegratedFlux, 2.0e-12, 1.0e-12),
        "integrated flux does not match the Kerkhof mask_flux reference");
  check(close(integrated_flux, kAnalyticIntegratedFlux, 2.0e-12, 1.0e-12),
        "integrated flux does not match the analytic integral");
}

void check_cubic_integral(const CebWallFluxStencil& stencil,
                          const WallSampleXZ& owner,
                          const std::vector<WallSampleXZ>& connected,
                          const Manufactured& exact,
                          const std::string& label) {
  const double derivative =
      stencil_derivative(stencil, owner, connected, exact);
  const double expected = exact.exact_derivative();
  std::printf("%s: stencil=%.17g exact=%.17g\n", label.c_str(), derivative,
              expected);
  check(std::abs(exact.b2 * exact.length * exact.length / 12.0) > 1.0e-4,
        "quadratic tangential moment is not exercised");
  check(close(derivative, expected, 2.0e-9, 1.0e-11),
        label + ": manufactured cubic integral mismatch");
}

void test_reference_slanted() {
  const CebPhysicalSegment wall = reference_slanted_wall();
  const Manufactured exact(wall);
  const WallSampleXZ owner = reference_sample(2, 2);
  // Nearest-first gas-side selection in the reference operator's original
  // order, with the owner removed.  Total samples including the owner: 11.
  const std::vector<WallSampleXZ> connected = {
      reference_sample(2, 1), reference_sample(1, 2), reference_sample(2, 0),
      reference_sample(1, 1), reference_sample(0, 2), reference_sample(1, 0),
      reference_sample(3, 0), reference_sample(0, 1), reference_sample(0, 3),
      reference_sample(0, 0)};
  const double h = std::sqrt((0.31 - 0.16) * (0.33 - 0.17));
  const auto stencil =
      build_ceb_wall_flux_stencil(wall, h, owner, connected);
  check(stencil.has_value(), "slanted reference stencil was rejected");
  check_layout(*stencil, connected.size() + 1);
  check_slanted_golden(*stencil, wall);
  check_cubic_integral(*stencil, owner, connected, exact, "slanted");
  check_slanted_integrated_flux(*stencil, wall, owner, connected, exact);
}

void test_aligned() {
  const CebPhysicalSegment wall = aligned_wall();
  const Manufactured exact(wall);
  const WallSampleXZ owner{100, {0.27, 0.25}};
  const std::vector<WallSampleXZ> connected = {
      {101, {0.27, 0.21}}, {102, {0.27, 0.29}}, {103, {0.23, 0.25}},
      {104, {0.23, 0.21}}, {105, {0.23, 0.29}}, {106, {0.19, 0.25}},
      {107, {0.19, 0.21}}, {108, {0.19, 0.29}}, {109, {0.15, 0.25}},
      {110, {0.15, 0.21}}};
  const double h = 0.15491933384829668;
  const auto stencil =
      build_ceb_wall_flux_stencil(wall, h, owner, connected);
  check(stencil.has_value(), "aligned stencil was rejected");
  check_layout(*stencil, connected.size() + 1);
  check_cubic_integral(*stencil, owner, connected, exact, "aligned");
}

void test_rejections() {
  const CebPhysicalSegment wall = reference_slanted_wall();
  const WallSampleXZ owner = reference_sample(2, 2);
  const std::vector<WallSampleXZ> connected = {
      reference_sample(2, 1), reference_sample(1, 2), reference_sample(2, 0),
      reference_sample(1, 1), reference_sample(0, 2), reference_sample(1, 0),
      reference_sample(3, 0), reference_sample(0, 1), reference_sample(0, 3),
      reference_sample(0, 0)};
  const double h = std::sqrt((0.31 - 0.16) * (0.33 - 0.17));

  // Five total samples is below the six-moment minimum.
  std::vector<WallSampleXZ> too_few(connected.begin(), connected.begin() + 4);
  check(!build_ceb_wall_flux_stencil(wall, h, owner, too_few).has_value(),
        "insufficient samples were accepted");

  // Ten distinct samples, but all at the owner's normal distance: the six
  // scaled moments cannot reach rank six.
  const Manufactured exact(wall);
  const CebVec2 tangent = exact.tangent;
  std::vector<WallSampleXZ> collinear;
  for (int i = 0; i < 10; ++i) {
    const double t = -0.09 + 0.018 * static_cast<double>(i);
    collinear.push_back({200 + i, {owner.position.x + t * tangent.x,
                                   owner.position.z + t * tangent.z}});
  }
  check(!build_ceb_wall_flux_stencil(wall, h, owner, collinear).has_value(),
        "rank-deficient samples were accepted");

  // Repeated ids, including a duplicate of the owner, are invalid.
  std::vector<WallSampleXZ> duplicate = connected;
  duplicate[0].id = owner.id;
  check(!build_ceb_wall_flux_stencil(wall, h, owner, duplicate).has_value(),
        "duplicate sample id was accepted");

  // A sample on the solid side of the wall is invalid.
  std::vector<WallSampleXZ> off_gas = connected;
  off_gas[0].position = {0.40, 0.40};
  check(!build_ceb_wall_flux_stencil(wall, h, owner, off_gas).has_value(),
        "off-gas sample was accepted");

  // More than twelve total samples exceeds the local bandwidth contract.
  std::vector<WallSampleXZ> too_many = connected;
  too_many.push_back({300, {0.035, 0.115}});
  too_many.push_back({301, {0.035, 0.029999999999999999}});
  check(!build_ceb_wall_flux_stencil(wall, h, owner, too_many).has_value(),
        "oversized sample set was accepted");

  // A wall whose reported outward normal is not perpendicular is unusable.
  CebPhysicalSegment skewed = wall;
  skewed.normal_out = {0.0, 1.0};
  check(!build_ceb_wall_flux_stencil(skewed, h, owner, connected).has_value(),
        "non-perpendicular wall normal was accepted");

  // Degenerate wall geometry is rejected before any fit.
  CebPhysicalSegment point_wall = wall;
  point_wall.b = point_wall.a;
  check(!build_ceb_wall_flux_stencil(point_wall, h, owner, connected)
             .has_value(),
        "zero-length wall was accepted");
}

}  // namespace

int main() {
  test_reference_slanted();
  test_aligned();
  test_rejections();
  std::printf("test_ceb_wall_flux: OK\n");
  return 0;
}

// L02 contribution history (Git author dates; edit times include timezone).
// 2026-11-29 14:20 +08:00 | Zhe Liu | edit (Codex-assisted)
