#include "eb/sampled_sdf.hpp"

#include <algorithm>
#include <cerrno>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <fcntl.h>
#include <limits>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <string_view>
#include <system_error>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

namespace eb {
namespace {

constexpr std::size_t kMaxHeaderBytes = 4096;
constexpr double kRoundoffFactor = 64.0;

static_assert(sizeof(float) == 4, "EB_SDF_V1 requires binary32 float samples");
static_assert(std::numeric_limits<float>::is_iec559,
              "EB_SDF_V1 requires IEEE-754 float32 samples");

bool host_is_little_endian() {
  const std::uint16_t value = 1;
  unsigned char bytes[2] = {0, 0};
  std::memcpy(bytes, &value, sizeof(value));
  return bytes[0] == 1;
}

std::string error_prefix(const std::string& path) {
  return "EB_SDF_V1 file '" + path + "': ";
}

std::string_view next_header_line(std::string_view& rest, std::size_t line_number,
                                  const std::string& path) {
  const std::size_t newline = rest.find('\n');
  if (newline == std::string_view::npos) {
    throw std::runtime_error(error_prefix(path) + "missing LF terminator after "
                             "header line " + std::to_string(line_number));
  }
  const std::string_view line = rest.substr(0, newline);
  if (line.size() > kMaxHeaderBytes) {
    throw std::runtime_error(error_prefix(path) + "header line " +
                             std::to_string(line_number) + " is too long");
  }
  for (const unsigned char character : line) {
    if (character == '\t') continue;
    if (character < 0x20 || character > 0x7e) {
      throw std::runtime_error(error_prefix(path) + "header line " +
                               std::to_string(line_number) +
                               " is not printable ASCII (CR/LF/control bytes "
                               "are rejected)");
    }
  }
  rest.remove_prefix(newline + 1);
  return line;
}

void require_no_extra_tokens(std::istringstream& stream, const std::string& path,
                             std::size_t line_number) {
  stream >> std::ws;
  if (!stream.eof()) {
    throw std::runtime_error(error_prefix(path) + "unexpected token on header line " +
                             std::to_string(line_number));
  }
}

std::array<std::int64_t, 3> parse_dimensions(std::string_view line,
                                             const std::string& path) {
  std::istringstream stream{std::string(line)};
  stream.imbue(std::locale::classic());
  std::array<std::int64_t, 3> dimensions{0, 0, 0};
  for (std::int64_t& dimension : dimensions) {
    long long value = 0;
    if (!(stream >> value)) {
      throw std::runtime_error(error_prefix(path) +
                               "cannot parse nx ny nz as three integers");
    }
    if (value < 2) {
      throw std::runtime_error(error_prefix(path) +
                               "every SDF dimension must be at least 2");
    }
    dimension = static_cast<std::int64_t>(value);
  }
  require_no_extra_tokens(stream, path, 2);
  return dimensions;
}

std::array<double, 3> parse_real_triplet(std::string_view line,
                                         const std::string& path,
                                         std::size_t line_number,
                                         const char* description) {
  std::istringstream stream{std::string(line)};
  stream.imbue(std::locale::classic());
  std::array<double, 3> values{0.0, 0.0, 0.0};
  for (double& value : values) {
    if (!(stream >> value)) {
      throw std::runtime_error(error_prefix(path) + "cannot parse " + description);
    }
  }
  require_no_extra_tokens(stream, path, line_number);
  return values;
}

}  // namespace

struct SampledSdf::MappedFile {
  int fd = -1;
  void* data = nullptr;
  std::size_t size = 0;

  ~MappedFile() {
    if (data != nullptr) {
      ::munmap(data, size);
      data = nullptr;
    }
    if (fd >= 0) {
      ::close(fd);
      fd = -1;
    }
  }
};

SampledSdf::SampledSdf(const std::string& path) : path_(path) {
  if (!host_is_little_endian()) {
    throw std::runtime_error(
        error_prefix(path) +
        "the payload is little-endian float32 but this host is not little-endian");
  }

  file_ = std::make_unique<MappedFile>();
  int open_flags = O_RDONLY;
#ifdef O_CLOEXEC
  open_flags |= O_CLOEXEC;
#endif
  file_->fd = ::open(path.c_str(), open_flags);
  if (file_->fd < 0) {
    throw std::system_error(errno, std::generic_category(),
                            "cannot open SDF file '" + path + "'");
  }
  struct stat status {};
  if (::fstat(file_->fd, &status) != 0) {
    throw std::system_error(errno, std::generic_category(),
                            "cannot stat SDF file '" + path + "'");
  }
  if (!S_ISREG(status.st_mode)) {
    throw std::runtime_error(error_prefix(path) + "not a regular file");
  }
  if (status.st_size <= 0) {
    throw std::runtime_error(error_prefix(path) + "empty file");
  }
  if (static_cast<std::uintmax_t>(status.st_size) >
      static_cast<std::uintmax_t>(std::numeric_limits<std::size_t>::max())) {
    throw std::runtime_error(error_prefix(path) + "file is too large to map");
  }
  file_->size = static_cast<std::size_t>(status.st_size);
  file_->data = ::mmap(nullptr, file_->size, PROT_READ, MAP_PRIVATE, file_->fd, 0);
  if (file_->data == MAP_FAILED) {
    file_->data = nullptr;
    throw std::system_error(errno, std::generic_category(),
                            "cannot mmap SDF file '" + path + "'");
  }

  const std::string_view prefix(static_cast<const char*>(file_->data),
                                std::min<std::size_t>(file_->size,
                                                      kMaxHeaderBytes));
  std::string_view rest = prefix;
  const std::string_view magic = next_header_line(rest, 1, path);
  if (magic != "EB_SDF_V1") {
    throw std::runtime_error(error_prefix(path) +
                             "line 1 must be exactly EB_SDF_V1");
  }
  const std::array<std::int64_t, 3> dimensions =
      parse_dimensions(next_header_line(rest, 2, path), path);
  const std::array<double, 3> origin =
      parse_real_triplet(next_header_line(rest, 3, path), path, 3, "ox oy oz");
  const std::array<double, 3> spacing =
      parse_real_triplet(next_header_line(rest, 4, path), path, 4, "dx dy dz");
  header_bytes_ = static_cast<std::uint64_t>(prefix.size() - rest.size());

  nx_ = dimensions[0];
  ny_ = dimensions[1];
  nz_ = dimensions[2];
  const std::array<std::uint64_t, 3> counts{
      static_cast<std::uint64_t>(nx_), static_cast<std::uint64_t>(ny_),
      static_cast<std::uint64_t>(nz_)};
  const std::uint64_t uint64_max = std::numeric_limits<std::uint64_t>::max();
  if (counts[0] > uint64_max / counts[1]) {
    throw std::runtime_error(error_prefix(path) + "nx*ny overflows uint64_t");
  }
  const std::uint64_t xy = counts[0] * counts[1];
  if (xy > uint64_max / counts[2]) {
    throw std::runtime_error(error_prefix(path) + "nx*ny*nz overflows uint64_t");
  }
  sample_count_ = xy * counts[2];
  if (sample_count_ > uint64_max / 4) {
    throw std::runtime_error(error_prefix(path) + "sample payload length overflows");
  }
  payload_bytes_ = sample_count_ * 4;

  for (int axis = 0; axis < 3; ++axis) {
    if (!std::isfinite(origin[axis])) {
      throw std::runtime_error(error_prefix(path) + "origin must be finite");
    }
    if (!std::isfinite(spacing[axis]) || !(spacing[axis] > 0.0)) {
      throw std::runtime_error(error_prefix(path) +
                               "spacing must be positive and finite");
    }
    origin_[axis] = origin[axis];
    spacing_[axis] = spacing[axis];
    const double extent =
        static_cast<double>(dimensions[axis] - 1) * spacing[axis];
    upper_[axis] = origin[axis] + extent;
    if (!std::isfinite(upper_[axis]) || !(upper_[axis] > origin_[axis])) {
      throw std::runtime_error(error_prefix(path) +
                               "sampled upper bound must be finite and above the "
                               "origin");
    }
  }

  if (header_bytes_ > uint64_max - payload_bytes_) {
    throw std::runtime_error(error_prefix(path) + "file length overflows uint64_t");
  }
  const std::uint64_t expected_size = header_bytes_ + payload_bytes_;
  if (static_cast<std::uint64_t>(file_->size) != expected_size) {
    throw std::runtime_error(
        error_prefix(path) + "payload length mismatch: header says " +
        std::to_string(payload_bytes_) + " payload bytes after a " +
        std::to_string(header_bytes_) + "-byte header (expected " +
        std::to_string(expected_size) + " bytes), file has " +
        std::to_string(file_->size) + " bytes");
  }
  payload_ = static_cast<const unsigned char*>(file_->data) + header_bytes_;
}

SampledSdf::~SampledSdf() = default;

std::shared_ptr<const SampledSdf> SampledSdf::open(const std::string& path) {
  return std::make_shared<SampledSdf>(path);
}

float SampledSdf::raw_sample(std::uint64_t offset) const {
  std::uint32_t bits = 0;
  std::memcpy(&bits, payload_ + 4 * offset, sizeof(bits));
  float value = 0.0f;
  std::memcpy(&value, &bits, sizeof(value));
  return value;
}

double SampledSdf::sample(std::uint64_t i, std::uint64_t j,
                          std::uint64_t k) const {
  const std::uint64_t offset =
      (k * static_cast<std::uint64_t>(ny_) + j) *
          static_cast<std::uint64_t>(nx_) +
      i;
  return static_cast<double>(raw_sample(offset));
}

bool SampledSdf::axis_grid_coordinate(int axis, double coordinate,
                                      double& grid) const {
  const std::array<std::int64_t, 3> dimensions{nx_, ny_, nz_};
  const double last = static_cast<double>(dimensions[axis] - 1);
  grid = (coordinate - origin_[axis]) / spacing_[axis];
  if (!std::isfinite(grid)) return false;
  const double tolerance =
      kRoundoffFactor * std::numeric_limits<double>::epsilon() *
      std::max(1.0, last);
  if (grid < -tolerance || grid > last + tolerance) return false;
  grid = std::clamp(grid, 0.0, last);
  return true;
}

double SampledSdf::level(double x, double y, double z) const {
  const std::array<double, 3> coordinate{x, y, z};
  const std::array<std::int64_t, 3> dimensions{nx_, ny_, nz_};
  std::array<std::uint64_t, 3> lower{0, 0, 0};
  std::array<double, 3> fraction{0.0, 0.0, 0.0};
  static constexpr const char* axis_name[3] = {"x", "y", "z"};
  for (int axis = 0; axis < 3; ++axis) {
    if (!std::isfinite(coordinate[axis])) {
      throw std::invalid_argument(
          "SampledSdf query coordinate is not finite (axis " +
          std::string(axis_name[axis]) + ")");
    }
    double grid = 0.0;
    if (!axis_grid_coordinate(axis, coordinate[axis], grid)) {
      if (!std::isfinite(grid)) {
        throw std::invalid_argument(
            "SampledSdf query cannot be mapped to grid coordinates (axis " +
            std::string(axis_name[axis]) + ")");
      }
      const double last = static_cast<double>(dimensions[axis] - 1);
      std::ostringstream message;
      message.imbue(std::locale::classic());
      message << "SampledSdf query is outside the sampled data domain on axis "
              << axis_name[axis] << ": coordinate " << coordinate[axis]
              << " gives grid index " << grid << ", valid range [0, " << last
              << "] (file '" << path_ << "')";
      throw std::out_of_range(message.str());
    }
    if (grid <= 0.0) {
      lower[axis] = 0;
      fraction[axis] = 0.0;
      continue;
    }
    if (grid >= static_cast<double>(dimensions[axis] - 1)) {
      lower[axis] = static_cast<std::uint64_t>(dimensions[axis] - 2);
      fraction[axis] = 1.0;
      continue;
    }
    const std::int64_t cell = static_cast<std::int64_t>(std::floor(grid));
    lower[axis] = static_cast<std::uint64_t>(cell);
    fraction[axis] = grid - static_cast<double>(cell);
  }

  const std::uint64_t i = lower[0];
  const std::uint64_t j = lower[1];
  const std::uint64_t k = lower[2];
  const double fx = fraction[0];
  const double fy = fraction[1];
  const double fz = fraction[2];
  const double gx = 1.0 - fx;
  const double gy = 1.0 - fy;
  const double gz = 1.0 - fz;
  double value = 0.0;
  value += gx * gy * gz * sample(i, j, k);
  value += fx * gy * gz * sample(i + 1, j, k);
  value += gx * fy * gz * sample(i, j + 1, k);
  value += fx * fy * gz * sample(i + 1, j + 1, k);
  value += gx * gy * fz * sample(i, j, k + 1);
  value += fx * gy * fz * sample(i + 1, j, k + 1);
  value += gx * fy * fz * sample(i, j + 1, k + 1);
  value += fx * fy * fz * sample(i + 1, j + 1, k + 1);
  if (!std::isfinite(value)) {
    throw std::runtime_error("SampledSdf interpolation produced a non-finite value "
                             "near file '" + path_ + "'");
  }
  return value;
}

bool SampledSdf::covers(const Point& lo, const Point& hi) const {
  for (int axis = 0; axis < 3; ++axis) {
    if (lo[axis] > hi[axis]) return false;
    double lo_grid = 0.0;
    double hi_grid = 0.0;
    if (!axis_grid_coordinate(axis, lo[axis], lo_grid) ||
        !axis_grid_coordinate(axis, hi[axis], hi_grid)) {
      return false;
    }
  }
  return true;
}

void SampledSdf::require_coverage(const Point& lo, const Point& hi) const {
  if (covers(lo, hi)) return;
  std::ostringstream message;
  message.imbue(std::locale::classic());
  message << "SDF file '" << path_ << "' does not cover the required box ["
          << lo[0] << ", " << lo[1] << ", " << lo[2] << "] - [" << hi[0] << ", "
          << hi[1] << ", " << hi[2] << "]; sampled box is [" << origin_[0]
          << ", " << origin_[1] << ", " << origin_[2] << "] - [" << upper_[0]
          << ", " << upper_[1] << ", " << upper_[2] << "]";
  throw std::invalid_argument(message.str());
}

void SampledSdf::validate_values() const {
  for (std::uint64_t offset = 0; offset < sample_count_; ++offset) {
    if (std::isfinite(static_cast<double>(raw_sample(offset)))) continue;
    const std::uint64_t i = offset % static_cast<std::uint64_t>(nx_);
    const std::uint64_t j =
        (offset / static_cast<std::uint64_t>(nx_)) %
        static_cast<std::uint64_t>(ny_);
    const std::uint64_t k =
        offset / (static_cast<std::uint64_t>(nx_) *
                  static_cast<std::uint64_t>(ny_));
    std::ostringstream message;
    message << "non-finite SDF sample at index (" << i << ", " << j << ", "
            << k << ") of file '" << path_ << "'";
    throw std::runtime_error(message.str());
  }
}

}  // namespace eb

// L02 contribution history (Git author dates; edit times include timezone).
// 2026-11-15 22:19 +08:00 | Zhe Liu | git c67a98f
// 2026-11-29 14:20 +08:00 | Zhe Liu | edit (Codex-assisted)
