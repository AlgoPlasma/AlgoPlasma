#include "eb/sampled_sdf.hpp"

#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
#include <unistd.h>

namespace {

int g_failures = 0;

void check(bool condition, const std::string& message) {
  if (!condition) {
    std::cerr << "FAIL: " << message << '\n';
    ++g_failures;
  }
}

template <typename Callable>
void expect_throw(Callable&& callable, const std::string& message) {
  bool threw = false;
  try {
    callable();
  } catch (const std::exception&) {
    threw = true;
  }
  check(threw, message);
}

std::vector<unsigned char> payload_bytes(const std::vector<float>& values) {
  std::vector<unsigned char> bytes(values.size() * 4);
  for (std::size_t i = 0; i < values.size(); ++i) {
    std::uint32_t bits = 0;
    std::memcpy(&bits, &values[i], sizeof(bits));
    for (int byte = 0; byte < 4; ++byte) {
      bytes[4 * i + static_cast<std::size_t>(byte)] =
          static_cast<unsigned char>((bits >> (8 * byte)) & 0xffu);
    }
  }
  return bytes;
}

void write_file(const std::filesystem::path& path, const std::string& header,
                const std::vector<unsigned char>& payload) {
  std::ofstream out(path, std::ios::binary | std::ios::trunc);
  if (!out) throw std::runtime_error("cannot write " + path.string());
  out.write(header.data(), static_cast<std::streamsize>(header.size()));
  if (!payload.empty()) {
    out.write(reinterpret_cast<const char*>(payload.data()),
              static_cast<std::streamsize>(payload.size()));
  }
  if (!out) throw std::runtime_error("failed writing " + path.string());
}

std::string header_text(std::int64_t nx, std::int64_t ny, std::int64_t nz,
                        const std::array<double, 3>& origin,
                        const std::array<double, 3>& spacing,
                        const std::string& magic = "EB_SDF_V1") {
  std::ostringstream header;
  header.imbue(std::locale::classic());
  header << std::setprecision(17);
  header << magic << '\n' << nx << ' ' << ny << ' ' << nz << '\n'
         << origin[0] << ' ' << origin[1] << ' ' << origin[2] << '\n'
         << spacing[0] << ' ' << spacing[1] << ' ' << spacing[2] << '\n';
  return header.str();
}

double affine(double x, double y, double z) {
  // Multi-affine: trilinear interpolation reproduces it exactly on every
  // interior point and every node, including the final layer.
  return 1.5 + 2.1 * x - 0.7 * y + 3.2 * z + 0.11 * x * y - 0.07 * y * z +
         0.05 * x * z + 0.02 * x * y * z;
}

struct Fixture {
  std::int64_t nx = 5;
  std::int64_t ny = 4;
  std::int64_t nz = 3;
  std::array<double, 3> origin{-0.8, 0.2, 1.3};
  std::array<double, 3> spacing{0.07, 0.11, 0.19};
  std::vector<float> values;

  Fixture() {
    values.resize(static_cast<std::size_t>(nx * ny * nz));
    for (std::int64_t k = 0; k < nz; ++k) {
      for (std::int64_t j = 0; j < ny; ++j) {
        for (std::int64_t i = 0; i < nx; ++i) {
          const double x = origin[0] + static_cast<double>(i) * spacing[0];
          const double y = origin[1] + static_cast<double>(j) * spacing[1];
          const double z = origin[2] + static_cast<double>(k) * spacing[2];
          values[static_cast<std::size_t>((k * ny + j) * nx + i)] =
              static_cast<float>(affine(x, y, z));
        }
      }
    }
  }

  std::string header(const std::string& magic = "EB_SDF_V1") const {
    return header_text(nx, ny, nz, origin, spacing, magic);
  }
};

void test_valid_geometry(const std::filesystem::path& path) {
  Fixture fixture;
  write_file(path, fixture.header(), payload_bytes(fixture.values));
  const auto sdf = eb::SampledSdf::open(path.string());
  check(sdf->nx() == fixture.nx && sdf->ny() == fixture.ny &&
            sdf->nz() == fixture.nz,
        "dimensions are parsed");
  check(sdf->sample_count() == static_cast<std::uint64_t>(fixture.values.size()),
        "sample count");
  check(sdf->payload_bytes() == 4 * sdf->sample_count(), "payload bytes");
  for (int axis = 0; axis < 3; ++axis) {
    check(sdf->origin()[axis] == fixture.origin[axis], "origin parsed");
    check(sdf->spacing()[axis] == fixture.spacing[axis], "spacing parsed");
    const double upper =
        fixture.origin[axis] +
        static_cast<double>((axis == 0 ? fixture.nx : (axis == 1 ? fixture.ny
                                                                 : fixture.nz)) -
                            1) *
            fixture.spacing[axis];
    check(std::abs(sdf->upper()[axis] - upper) <=
              1e-14 * std::max(1.0, std::abs(upper)),
          "inclusive upper bound");
  }

  // Node checks exercise the x-fastest layout and the final layer.  A wrong
  // layout would swap coordinates and fail the multi-affine cross terms.
  for (std::int64_t k = 0; k < fixture.nz; ++k) {
    for (std::int64_t j = 0; j < fixture.ny; ++j) {
      for (std::int64_t i = 0; i < fixture.nx; ++i) {
        const double x = fixture.origin[0] + static_cast<double>(i) * fixture.spacing[0];
        const double y = fixture.origin[1] + static_cast<double>(j) * fixture.spacing[1];
        const double z = fixture.origin[2] + static_cast<double>(k) * fixture.spacing[2];
        const double expected = affine(x, y, z);
        check(std::abs(sdf->level(x, y, z) - expected) < 2e-6,
              "trilinear interpolation at node");
      }
    }
  }

  // Interior probes with independent fractional coordinates.
  const std::array<std::array<double, 3>, 6> fractions{{
      {0.13, 0.27, 0.61}, {0.51, 0.73, 0.19}, {0.99, 0.01, 0.49},
      {0.25, 0.50, 0.75}, {0.80, 0.10, 0.90}, {0.33, 0.66, 0.01}}};
  for (const auto& fraction : fractions) {
    const double x = fixture.origin[0] +
                     fraction[0] * static_cast<double>(fixture.nx - 1) *
                         fixture.spacing[0];
    const double y = fixture.origin[1] +
                     fraction[1] * static_cast<double>(fixture.ny - 1) *
                         fixture.spacing[1];
    const double z = fixture.origin[2] +
                     fraction[2] * static_cast<double>(fixture.nz - 1) *
                         fixture.spacing[2];
    check(std::abs(sdf->level(x, y, z) - affine(x, y, z)) < 3e-6,
          "trilinear interpolation at interior probe");
  }

  // The exact inclusive upper node is valid, and a one-ulp coordinate
  // roundoff outside it is clamped rather than rejected.
  check(std::abs(sdf->level(sdf->upper()[0], sdf->upper()[1], sdf->upper()[2]) -
                 affine(sdf->upper()[0], sdf->upper()[1], sdf->upper()[2])) < 2e-6,
        "upper corner query");
  const double next_x = std::nextafter(sdf->upper()[0],
                                       std::numeric_limits<double>::infinity());
  bool roundoff_ok = true;
  try {
    (void)sdf->level(next_x, sdf->upper()[1], sdf->upper()[2]);
  } catch (const std::exception&) {
    roundoff_ok = false;
  }
  check(roundoff_ok, "one-ulp upper-bound roundoff is accepted");

  bool lower_outside = false;
  try {
    (void)sdf->level(sdf->origin()[0] - 0.5 * fixture.spacing[0], fixture.origin[1],
                     fixture.origin[2]);
  } catch (const std::out_of_range&) {
    lower_outside = true;
  }
  check(lower_outside, "query below the data domain throws out_of_range");
  bool upper_outside = false;
  try {
    (void)sdf->level(sdf->upper()[0] + 0.5 * fixture.spacing[0], sdf->upper()[1],
                     sdf->upper()[2]);
  } catch (const std::out_of_range&) {
    upper_outside = true;
  }
  check(upper_outside, "query above the data domain throws out_of_range");

  check(sdf->covers(sdf->origin(), sdf->upper()), "covers exact sampled box");
  const eb::SampledSdf::Point below{
      sdf->origin()[0] - fixture.spacing[0], sdf->origin()[1], sdf->origin()[2]};
  check(!sdf->covers(below, below), "does not claim coverage below the box");
  expect_throw(
      [&] {
        sdf->require_coverage({fixture.origin[0] - fixture.spacing[0], 0.0, 0.0},
                              {sdf->upper()[0], sdf->upper()[1], sdf->upper()[2]});
      },
      "require_coverage rejects an insufficient box");
  bool valid_values_ok = true;
  try {
    sdf->validate_values();
  } catch (const std::exception&) {
    valid_values_ok = false;
  }
  check(valid_values_ok, "valid payload passes validate_values");
}

void test_origin_roundoff_coverage(const std::filesystem::path& path) {
  constexpr std::int64_t n = 5;
  const std::array<double, 3> origin{-0.5 + 2e-15, -0.5, -0.5};
  const std::array<double, 3> spacing{0.25, 0.25, 0.25};
  std::vector<float> values(static_cast<std::size_t>(n * n * n), 1.0f);
  write_file(path, header_text(n, n, n, origin, spacing), payload_bytes(values));
  const auto sdf = eb::SampledSdf::open(path.string());
  const eb::SampledSdf::Point box_lo{-0.5, -0.5, -0.5};
  const eb::SampledSdf::Point box_hi{0.5, 0.5, 0.5};
  check(sdf->covers(box_lo, box_hi),
        "slightly shifted origin still covers the unit box through grid roundoff");
  bool vertex_ok = true;
  try {
    check(std::abs(sdf->level(box_lo[0], box_lo[1], box_lo[2]) - 1.0) < 1e-6,
          "accepted lower box vertex is queryable");
  } catch (const std::exception&) {
    vertex_ok = false;
  }
  check(vertex_ok, "covers() and level() use the same grid roundoff range");
  const eb::SampledSdf::Point below{box_lo[0] - 0.01, box_lo[1], box_lo[2]};
  check(!sdf->covers(below, box_hi), "real outside point is still rejected");
  expect_throw([&] { (void)sdf->level(below[0], below[1], below[2]); },
               "real outside query still throws");
}

void test_invalid_files(const std::filesystem::path& directory) {
  Fixture fixture;
  const auto payload = payload_bytes(fixture.values);

  expect_throw([&] { (void)eb::SampledSdf::open((directory / "missing.sdf").string()); },
               "missing file is rejected");

  {
    const auto path = directory / "bad_magic.sdf";
    write_file(path, fixture.header("EB_SDF_V2"), payload);
    expect_throw([&] { (void)eb::SampledSdf::open(path.string()); },
                 "bad magic is rejected");
  }
  {
    const auto path = directory / "dim_one.sdf";
    write_file(path, header_text(1, fixture.ny, fixture.nz, fixture.origin,
                                 fixture.spacing),
               payload);
    expect_throw([&] { (void)eb::SampledSdf::open(path.string()); },
                 "dimension below 2 is rejected");
  }
  {
    const auto path = directory / "bad_origin.sdf";
    write_file(path,
               header_text(fixture.nx, fixture.ny, fixture.nz,
                           {std::numeric_limits<double>::quiet_NaN(), 0.0, 0.0},
                           fixture.spacing),
               payload);
    expect_throw([&] { (void)eb::SampledSdf::open(path.string()); },
                 "non-finite origin is rejected");
  }
  {
    const auto path = directory / "bad_spacing.sdf";
    write_file(path,
               header_text(fixture.nx, fixture.ny, fixture.nz, fixture.origin,
                           {0.07, 0.0, 0.19}),
               payload);
    expect_throw([&] { (void)eb::SampledSdf::open(path.string()); },
                 "non-positive spacing is rejected");
  }
  {
    const auto path = directory / "crlf.sdf";
    const std::string header = fixture.header();
    // Keep the original LF after each inserted CR to form CRLF.
    std::string converted;
    converted.reserve(header.size() * 2);
    for (char character : header) {
      if (character == '\n') converted.append("\r\n");
      else converted.push_back(character);
    }
    write_file(path, converted, payload);
    expect_throw([&] { (void)eb::SampledSdf::open(path.string()); },
                 "CRLF header is rejected");
  }
  {
    const auto path = directory / "truncated.sdf";
    std::vector<unsigned char> truncated = payload;
    truncated.resize(truncated.size() - 4);
    write_file(path, fixture.header(), truncated);
    expect_throw([&] { (void)eb::SampledSdf::open(path.string()); },
                 "truncated payload is rejected");
  }
  {
    const auto path = directory / "extra.sdf";
    std::vector<unsigned char> extra = payload;
    extra.push_back(0);
    write_file(path, fixture.header(), extra);
    expect_throw([&] { (void)eb::SampledSdf::open(path.string()); },
                 "extra trailing byte is rejected");
  }
  {
    const auto path = directory / "overflow.sdf";
    write_file(path, header_text(4000000000LL, 4000000000LL, 2, fixture.origin,
                                 fixture.spacing),
               {});
    expect_throw([&] { (void)eb::SampledSdf::open(path.string()); },
                 "dimension product overflow is rejected");
  }
  {
    const auto path = directory / "nan_sample.sdf";
    std::vector<float> values = fixture.values;
    values[static_cast<std::size_t>((1 * fixture.ny + 1) * fixture.nx + 2)] =
        std::numeric_limits<float>::quiet_NaN();
    write_file(path, fixture.header(), payload_bytes(values));
    const auto sdf = eb::SampledSdf::open(path.string());
    expect_throw([&] { sdf->validate_values(); },
                 "validate_values() throws on a NaN sample");
    std::int64_t bx = 2;
    std::int64_t by = 1;
    std::int64_t bz = 1;
    const double x = fixture.origin[0] + static_cast<double>(bx) * fixture.spacing[0];
    const double y = fixture.origin[1] + static_cast<double>(by) * fixture.spacing[1];
    const double z = fixture.origin[2] + static_cast<double>(bz) * fixture.spacing[2];
    expect_throw([&] { (void)sdf->level(x, y, z); },
                 "interpolation through a NaN sample throws");
  }
}

}  // namespace

int main() {
  const std::filesystem::path directory =
      std::filesystem::temp_directory_path() /
      ("eb_sampled_sdf_test_" + std::to_string(static_cast<long long>(::getpid())));
  try {
    std::filesystem::remove_all(directory);
    std::filesystem::create_directories(directory);
    test_valid_geometry(directory / "valid.sdf");
    test_origin_roundoff_coverage(directory / "origin_roundoff.sdf");
    test_invalid_files(directory);
    std::filesystem::remove_all(directory);
  } catch (const std::exception& error) {
    std::cerr << "test_sampled_sdf exception: " << error.what() << '\n';
    std::filesystem::remove_all(directory);
    return 1;
  }
  if (g_failures != 0) {
    std::cerr << "test_sampled_sdf: " << g_failures << " failure(s)\n";
    return 1;
  }
  std::cout << "test_sampled_sdf: OK\n";
  return 0;
}

// L02 contribution history (Git author dates; edit times include timezone).
// 2026-11-15 22:19 +08:00 | Zhe Liu | git c67a98f
// 2026-11-29 14:20 +08:00 | Zhe Liu | edit (Codex-assisted)
