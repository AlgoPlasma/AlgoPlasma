#include "eb/eb_ceb.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

namespace eb::parallel {
namespace {

constexpr std::uint64_t kFnvOffset = 0xcbf29ce484222325ULL;
constexpr std::uint64_t kFnvPrime = 0x100000001b3ULL;
constexpr std::size_t kHeaderBaseSize = 458;
constexpr std::size_t kHeaderFingerprintOffset = 512;
constexpr std::size_t kHeaderEmbeddedOffset = 520;
constexpr std::uint64_t kMaxLabelBytes = 1ULL << 20;

double interval_rounding_tolerance(double lo, double hi) {
  const double scale = std::max({std::abs(lo), std::abs(hi),
                                 std::abs(hi - lo)});
  return 256.0 * std::numeric_limits<double>::epsilon() * scale;
}

static_assert(sizeof(double) == 8, "CEB packets require binary64 doubles");
static_assert(std::numeric_limits<double>::is_iec559,
              "CEB packets require IEEE-754 binary64");

[[noreturn]] void fail(const std::string& what) {
  throw std::runtime_error("ceb_geometry: " + what);
}

void require(bool ok, const std::string& what) {
  if (!ok) fail(what);
}

bool checked_mul(std::uint64_t a, std::uint64_t b, std::uint64_t& out) {
  if (a != 0 && b > std::numeric_limits<std::uint64_t>::max() / a) return false;
  out = a * b;
  return true;
}

bool checked_add(std::uint64_t a, std::uint64_t b, std::uint64_t& out) {
  if (a > std::numeric_limits<std::uint64_t>::max() - b) return false;
  out = a + b;
  return true;
}

bool finite(double value) { return std::isfinite(value); }

class Reader {
 public:
  Reader(const std::uint8_t* begin, std::size_t size, std::string label)
      : begin_(begin), p_(begin), end_(begin + size), label_(std::move(label)) {}

  std::size_t offset() const { return static_cast<std::size_t>(p_ - begin_); }
  std::size_t remaining() const { return static_cast<std::size_t>(end_ - p_); }

  void skip(std::size_t bytes) {
    require(remaining() >= bytes, label_ + " truncated");
    p_ += bytes;
  }

  std::uint32_t u32() {
    require(remaining() >= 4, label_ + " truncated u32");
    const std::uint32_t value =
        static_cast<std::uint32_t>(p_[0]) |
        (static_cast<std::uint32_t>(p_[1]) << 8) |
        (static_cast<std::uint32_t>(p_[2]) << 16) |
        (static_cast<std::uint32_t>(p_[3]) << 24);
    p_ += 4;
    return value;
  }

  std::int32_t i32() {
    return static_cast<std::int32_t>(u32());
  }

  std::uint64_t u64() {
    require(remaining() >= 8, label_ + " truncated u64");
    std::uint64_t value = 0;
    for (int byte = 7; byte >= 0; --byte) {
      value = (value << 8) | static_cast<std::uint64_t>(p_[byte]);
    }
    p_ += 8;
    return value;
  }

  double f64() {
    const std::uint64_t bits = u64();
    double value = 0.0;
    std::memcpy(&value, &bits, sizeof(value));
    return value;
  }

  std::string bytes(std::size_t count) {
    require(remaining() >= count, label_ + " truncated string");
    std::string value(reinterpret_cast<const char*>(p_), count);
    p_ += count;
    return value;
  }

 private:
  const std::uint8_t* begin_ = nullptr;
  const std::uint8_t* p_ = nullptr;
  const std::uint8_t* end_ = nullptr;
  std::string label_;
};

std::string fixed_string(std::string value) {
  const std::size_t zero = value.find('\0');
  if (zero != std::string::npos) value.resize(zero);
  return value;
}

std::uint64_t read_u64_at(const std::uint8_t* p) {
  std::uint64_t value = 0;
  for (int byte = 7; byte >= 0; --byte) {
    value = (value << 8) | static_cast<std::uint64_t>(p[byte]);
  }
  return value;
}

std::uint64_t compute_body_fingerprint(const std::uint8_t* data, std::size_t header_size,
                               std::size_t size) {
  std::uint64_t value = kFnvOffset;
  for (std::size_t i = header_size; i < size; ++i) {
    value = (value ^ static_cast<std::uint64_t>(data[i])) * kFnvPrime;
  }
  return value;
}

bool close_coordinate(double a, double b) {
  const double scale = std::max({1.0, std::abs(a), std::abs(b)});
  return std::abs(a - b) <= 1.0e-12 * scale;
}

struct RawColumn {
  int ix = 0;
  int iz = 0;
  std::uint32_t comp_off = 0;
  std::uint32_t comp_count = 0;
  std::uint32_t flags = 0;
  double cell_area = 0.0;
  double gas_area = 0.0;
  double cx = 0.0;
  double cz = 0.0;
};

struct RawComponent {
  std::uint32_t column = 0;
  std::uint32_t local_id = 0;
  std::uint32_t ring_off = 0;
  std::uint32_t ring_count = 0;
  std::uint32_t eb_off = 0;
  std::uint32_t eb_count = 0;
  std::uint32_t xlo_off = 0;
  std::uint32_t xlo_count = 0;
  std::uint32_t xhi_off = 0;
  std::uint32_t xhi_count = 0;
  std::uint32_t zlo_off = 0;
  std::uint32_t zlo_count = 0;
  std::uint32_t zhi_off = 0;
  std::uint32_t zhi_count = 0;
  std::uint32_t flags = 0;
  double area = 0.0;
  double cx = 0.0;
  double cz = 0.0;
};

struct RawRing {
  std::uint32_t point_off = 0;
  std::uint32_t point_count = 0;
  std::uint32_t component = 0;
  std::uint32_t is_hole = 0;
};

struct RawFace {
  double s0 = 0.0;
  double s1 = 0.0;
  std::uint32_t component = 0;
};

struct RawEb {
  double ax = 0.0;
  double az = 0.0;
  double bx = 0.0;
  double bz = 0.0;
  double nx = 0.0;
  double nz = 0.0;
  std::uint32_t component = 0;
  std::int32_t surface_id = 0;
};

struct RawPhysical {
  double ax = 0.0;
  double az = 0.0;
  double bx = 0.0;
  double bz = 0.0;
  double nx = 0.0;
  double nz = 0.0;
  std::int32_t surface_id = 0;
};

}  // namespace

double CebSegment::length() const {
  return std::hypot(b.x - a.x, b.z - a.z);
}

CebVec2 CebSegment::centroid() const {
  return {0.5 * (a.x + b.x), 0.5 * (a.z + b.z)};
}

double CebPhysicalSegment::length() const {
  return std::hypot(b.x - a.x, b.z - a.z);
}

CebVec2 CebPhysicalSegment::centroid() const {
  return {0.5 * (a.x + b.x), 0.5 * (a.z + b.z)};
}

void CebAxes::validate() const {
  for (int axis = 0; axis < 3; ++axis) {
    require(cells[axis] >= 1, "axis has no cells");
    require(faces[axis].size() == static_cast<std::size_t>(cells[axis]) + 1,
            "axis face count mismatch");
    for (std::size_t i = 0; i < faces[axis].size(); ++i) {
      require(finite(faces[axis][i]), "axis has a non-finite face coordinate");
      if (i > 0) {
        require(faces[axis][i] > faces[axis][i - 1],
                "axis face coordinates are not strictly increasing");
      }
    }
  }
}

int CebAxes::locate_axis(int axis, double value) const {
  require(axis >= 0 && axis < 3, "axis index out of range");
  const auto& f = faces[axis];
  if (!(value >= f.front() && value <= f.back())) return -1;
  const auto it = std::upper_bound(f.begin(), f.end(), value);
  if (it == f.begin()) return 0;
  int index = static_cast<int>(it - f.begin()) - 1;
  if (index >= cells[axis]) index = cells[axis] - 1;
  return index;
}

std::array<int, 3> CebAxes::locate(const CebVec3& p) const {
  return {locate_axis(0, p.x), locate_axis(1, p.y), locate_axis(2, p.z)};
}

CebVec3 CebAxes::cell_lower(int ix, int iy, int iz) const {
  return {faces[0][ix], faces[1][iy], faces[2][iz]};
}

CebVec3 CebAxes::cell_upper(int ix, int iy, int iz) const {
  return {faces[0][ix + 1], faces[1][iy + 1], faces[2][iz + 1]};
}

CebVec3 CebAxes::cell_center(int ix, int iy, int iz) const {
  const CebVec3 lo = cell_lower(ix, iy, iz);
  const CebVec3 hi = cell_upper(ix, iy, iz);
  return {0.5 * (lo.x + hi.x), 0.5 * (lo.y + hi.y), 0.5 * (lo.z + hi.z)};
}

double CebAxes::cell_volume(int ix, int iy, int iz) const {
  return (faces[0][ix + 1] - faces[0][ix]) *
         (faces[1][iy + 1] - faces[1][iy]) *
         (faces[2][iz + 1] - faces[2][iz]);
}

double CebAxes::cell_area_xz(int ix, int iz) const {
  return (faces[0][ix + 1] - faces[0][ix]) *
         (faces[2][iz + 1] - faces[2][iz]);
}

bool CebAxes::contains(const CebVec3& p, double tol) const {
  return p.x >= faces[0].front() - tol && p.x <= faces[0].back() + tol &&
         p.y >= faces[1].front() - tol && p.y <= faces[1].back() + tol &&
         p.z >= faces[2].front() - tol && p.z <= faces[2].back() + tol;
}

CebGeometry CebGeometry::load(const std::string& path) {
  std::ifstream in(path, std::ios::binary);
  require(in.good(), "cannot open packet: " + path);
  in.seekg(0, std::ios::end);
  const std::streamoff length = in.tellg();
  require(length > 0, "empty packet");
  require(static_cast<std::uint64_t>(length) <=
              static_cast<std::uint64_t>(std::numeric_limits<std::size_t>::max()),
          "packet is too large for this platform");
  in.seekg(0, std::ios::beg);
  std::vector<std::uint8_t> bytes(static_cast<std::size_t>(length));
  in.read(reinterpret_cast<char*>(bytes.data()), length);
  require(in.gcount() == length, "failed reading packet (short read)");

  require(bytes.size() >= 16, "packet is shorter than its fixed prefix");
  Reader prefix(bytes.data(), bytes.size(), "packet");
  const std::string magic = prefix.bytes(8);
  const std::uint32_t version = prefix.u32();
  const std::uint32_t header_size = prefix.u32();
  require(version >= 1 && version <= 3, "unsupported packet version");
  require(magic.size() == 8 && magic[7] == static_cast<char>('0' + version) &&
              magic.compare(0, 7, "CARTEB0") == 0,
          "bad packet magic or version mismatch");
  require(header_size >= kHeaderBaseSize, "packet header is too short");
  require(header_size <= bytes.size(), "packet header exceeds the file");
  if (version >= 2) {
    require(header_size >= kHeaderFingerprintOffset + 8,
            "v2 header lacks its body fingerprint slot");
  }
  if (version >= 3) {
    require(header_size >= kHeaderEmbeddedOffset + 4,
            "v3 header lacks its embedded-mask slot");
  }

  Reader h(bytes.data(), header_size, "packet header");
  h.skip(16);
  const std::uint64_t nx64 = h.u64();
  const std::uint64_t ny64 = h.u64();
  const std::uint64_t nz64 = h.u64();
  const std::uint64_t n_cols64 = h.u64();
  const std::uint64_t n_comps64 = h.u64();
  const std::uint64_t n_rings64 = h.u64();
  const std::uint64_t n_ring_points64 = h.u64();
  const std::uint64_t n_faces64 = h.u64();
  const std::uint64_t n_eb64 = h.u64();
  const std::uint64_t n_surfaces64 = h.u64();
  const std::uint64_t expected_covered64 = h.u64();
  const std::uint64_t expected_cut64 = h.u64();
  const std::uint64_t expected_multi64 = h.u64();
  const std::uint32_t mask_mode = h.u32();
  (void)h.u32();  // flags
  const std::uint32_t triangles = h.u32();
  const std::uint32_t tetrahedra = h.u32();
  const std::uint64_t physical_count64 = h.u64();
  const double x0 = h.f64();
  const double x1 = h.f64();
  const double y0 = h.f64();
  const double y1 = h.f64();
  const double z0 = h.f64();
  const double z1 = h.f64();
  CebMaskSpec mask;
  mask.x0 = h.f64();
  mask.x1 = h.f64();
  mask.y0 = h.f64();
  mask.y1 = h.f64();
  mask.plane_z = h.f64();
  require(mask_mode <= static_cast<std::uint32_t>(CebMaskMode::Grounded),
          "invalid mask mode");
  mask.mode = static_cast<CebMaskMode>(mask_mode);
  const double union_area = h.f64();
  const double union_perimeter = h.f64();
  const double gas_area = h.f64();
  const double gas_volume = h.f64();
  const double domain_area = h.f64();
  const double domain_volume = h.f64();
  const double target_area = h.f64();
  const double target_volume = h.f64();
  require(finite(x0) && finite(x1) && finite(y0) && finite(y1) &&
              finite(z0) && finite(z1),
          "packet domain bounds are not finite");
  require(finite(mask.x0) && finite(mask.x1) && finite(mask.y0) &&
              finite(mask.y1) && finite(mask.plane_z),
          "packet mask metadata is not finite");
  require(finite(union_area) && finite(union_perimeter) && finite(gas_area) &&
              finite(gas_volume) && finite(domain_area) &&
              finite(domain_volume) && union_area >= 0.0 &&
              union_perimeter >= 0.0 && gas_area >= 0.0 && gas_volume >= 0.0 &&
              domain_area >= 0.0 && domain_volume >= 0.0,
          "packet audit metadata is invalid");
  require(h.remaining() >= 65 + 65 + 32, "packet header is missing provenance");
  const std::string source_sha = fixed_string(h.bytes(65));
  const std::string axes_sha = fixed_string(h.bytes(65));
  const std::string script_version = fixed_string(h.bytes(32));
  require(triangles == 0 && tetrahedra == 0,
          "packet contains triangle/tetrahedron metadata");
  require(version >= 2 || physical_count64 == 0,
          "invalid legacy physical-boundary count");
  if (version >= 3) {
    require(header_size >= kHeaderEmbeddedOffset + 4,
            "v3 header lacks its embedded-mask slot");
    Reader extension(bytes.data() + kHeaderEmbeddedOffset, 4, "v3 extension");
    mask.embedded_surface_id = extension.i32();
    require(mask.embedded() && mask.has_electrode() &&
                x0 <= mask.x0 && mask.x1 <= x1 &&
                mask.y0 == y0 && mask.y1 == y1 &&
                z0 < mask.plane_z && mask.plane_z < z1,
            "invalid embedded mask metadata");
    require(target_area > 0.0 && finite(target_area) && target_volume > 0.0 &&
                finite(target_volume),
            "invalid embedded geometry audit targets");
  }

  require(nx64 >= 1 && nx64 <= static_cast<std::uint64_t>(std::numeric_limits<int>::max()) &&
              ny64 >= 1 && ny64 <= static_cast<std::uint64_t>(std::numeric_limits<int>::max()) &&
              nz64 >= 1 && nz64 <= static_cast<std::uint64_t>(std::numeric_limits<int>::max()),
          "unreasonable packet cell dimensions");
  const int nx = static_cast<int>(nx64);
  const int ny = static_cast<int>(ny64);
  const int nz = static_cast<int>(nz64);
  std::uint64_t expected_columns = 0;
  require(checked_mul(nx64, nz64, expected_columns) &&
              n_cols64 == expected_columns,
          "column count does not match the full x-z grid");
  const std::uint64_t max_u32 = std::numeric_limits<std::uint32_t>::max();
  require(n_cols64 <= max_u32 && n_comps64 <= max_u32 &&
              n_rings64 <= max_u32 && n_ring_points64 <= max_u32 &&
              n_faces64 <= max_u32 && n_eb64 <= max_u32 &&
              n_surfaces64 <= max_u32 && physical_count64 <= max_u32,
          "packet count exceeds 32-bit index space");

  const std::uint64_t body_size = bytes.size() - header_size;
  std::uint64_t required = 0;
  auto require_records = [&](std::uint64_t count, std::uint64_t record_bytes,
                             const char* what) {
    std::uint64_t bytes_needed = 0;
    require(checked_mul(count, record_bytes, bytes_needed),
            std::string("size overflow in ") + what);
    require(checked_add(required, bytes_needed, required),
            std::string("size overflow in ") + what);
  };
  require_records(nx64 + ny64 + nz64 + 3, 8, "axes");
  require_records(n_surfaces64, 8, "surface records");
  require_records(n_cols64, 56, "column records");
  require_records(n_comps64, 88, "component records");
  require_records(n_rings64, 16, "ring records");
  require_records(n_ring_points64, 16, "ring points");
  require_records(n_faces64, 24, "face intervals");
  require_records(n_eb64, 56, "EB segments");
  if (version >= 2) require_records(physical_count64, 56, "physical boundary");
  require(required <= body_size, "packet body is too short for declared counts");

  CebGeometry g;
  g.source_path_ = path;
  g.packet_version_ = version;
  g.packet_bytes_ = bytes.size();
  g.body_fingerprint_ =
      compute_body_fingerprint(bytes.data(), header_size, bytes.size());
  if (version >= 2) {
    const std::uint64_t stored =
        read_u64_at(bytes.data() + kHeaderFingerprintOffset);
    require(stored == g.body_fingerprint_,
            "body fingerprint mismatch (corrupt or truncated body)");
    g.has_stored_body_fingerprint_ = true;
    g.stored_body_fingerprint_ = stored;
  }
  g.source_sha256_ = source_sha;
  g.axes_sha256_ = axes_sha;
  g.script_version_ = script_version;
  g.mask_ = mask;
  g.union_area_2d_ = union_area;
  g.union_perimeter_ = union_perimeter;
  g.gas_area_2d_ = gas_area;
  g.gas_volume_ = gas_volume;
  g.domain_area_2d_ = domain_area;
  g.domain_volume_ = domain_volume;
  g.target_gas_area_2d_ = target_area;
  g.target_gas_volume_ = target_volume;
  g.axes_.cells = {nx, ny, nz};

  Reader r(bytes.data() + header_size, static_cast<std::size_t>(body_size),
           "packet body");
  for (int axis = 0; axis < 3; ++axis) {
    auto& faces = g.axes_.faces[axis];
    faces.resize(static_cast<std::size_t>(g.axes_.cells[axis]) + 1);
    for (double& value : faces) value = r.f64();
  }
  g.axes_.validate();
  require(close_coordinate(g.axes_.faces[0].front(), x0) &&
              close_coordinate(g.axes_.faces[0].back(), x1) &&
              close_coordinate(g.axes_.faces[1].front(), y0) &&
              close_coordinate(g.axes_.faces[1].back(), y1) &&
              close_coordinate(g.axes_.faces[2].front(), z0) &&
              close_coordinate(g.axes_.faces[2].back(), z1),
          "axis endpoints disagree with the packet domain bounds");

  const std::size_t n_surfaces = static_cast<std::size_t>(n_surfaces64);
  g.surfaces_.resize(n_surfaces);
  std::unordered_set<int> surface_ids;
  for (std::size_t i = 0; i < n_surfaces; ++i) {
    CebSurfaceInfo surface;
    surface.id = r.i32();
    const std::uint32_t label_bytes = r.u32();
    require(label_bytes <= kMaxLabelBytes, "surface label is unreasonably large");
    require(label_bytes <= r.remaining(), "truncated surface label");
    surface.label = r.bytes(label_bytes);
    require(surface_ids.insert(surface.id).second,
            "duplicate surface identifier");
    g.surfaces_[i] = std::move(surface);
  }

  const std::size_t n_cols = static_cast<std::size_t>(n_cols64);
  std::vector<RawColumn> raw_columns(n_cols);
  for (std::size_t i = 0; i < n_cols; ++i) {
    RawColumn& c = raw_columns[i];
    const std::uint32_t ix = r.u32();
    const std::uint32_t iz = r.u32();
    require(ix < static_cast<std::uint32_t>(nx) &&
                iz < static_cast<std::uint32_t>(nz),
            "column index out of range");
    require(ix == static_cast<std::uint32_t>(i % static_cast<std::size_t>(nx)) &&
                iz == static_cast<std::uint32_t>(i / static_cast<std::size_t>(nx)),
            "columns are not in x-fastest full-grid order");
    c.ix = static_cast<int>(ix);
    c.iz = static_cast<int>(iz);
    c.comp_off = r.u32();
    c.comp_count = r.u32();
    c.flags = r.u32();
    (void)r.u32();  // reserved
    c.cell_area = r.f64();
    c.gas_area = r.f64();
    c.cx = r.f64();
    c.cz = r.f64();
    std::uint64_t comp_end = 0;
    require((c.flags & ~0x0fU) == 0U, "unknown column flags");
    require(checked_add(c.comp_off, c.comp_count, comp_end) &&
                comp_end <= n_comps64,
            "column component range out of range");
    require(finite(c.cell_area) && c.cell_area > 0.0,
            "column cell area must be finite and positive");
    require(finite(c.gas_area) && c.gas_area >= 0.0 &&
                c.gas_area <= c.cell_area * (1.0 + 1.0e-9),
            "column gas area is invalid");
    require(finite(c.cx) && finite(c.cz), "column centroid is not finite");
  }

  const std::size_t n_comps = static_cast<std::size_t>(n_comps64);
  std::vector<RawComponent> raw_components(n_comps);
  for (std::size_t i = 0; i < n_comps; ++i) {
    RawComponent& c = raw_components[i];
    c.column = r.u32();
    c.local_id = r.u32();
    c.ring_off = r.u32();
    c.ring_count = r.u32();
    c.eb_off = r.u32();
    c.eb_count = r.u32();
    c.xlo_off = r.u32();
    c.xlo_count = r.u32();
    c.xhi_off = r.u32();
    c.xhi_count = r.u32();
    c.zlo_off = r.u32();
    c.zlo_count = r.u32();
    c.zhi_off = r.u32();
    c.zhi_count = r.u32();
    c.flags = r.u32();
    (void)r.u32();  // reserved
    c.area = r.f64();
    c.cx = r.f64();
    c.cz = r.f64();
    require((c.flags & ~0x07U) == 0U, "unknown component flags");
    require(c.column < n_cols64, "component column out of range");
    require(c.local_id < raw_columns[c.column].comp_count,
            "component local id out of range");
    auto range_ok = [](std::uint32_t offset, std::uint32_t count,
                       std::uint64_t limit) {
      std::uint64_t end = 0;
      return checked_add(offset, count, end) && end <= limit;
    };
    require(range_ok(c.ring_off, c.ring_count, n_rings64),
            "component ring range out of range");
    require(range_ok(c.eb_off, c.eb_count, n_eb64),
            "component EB range out of range");
    require(range_ok(c.xlo_off, c.xlo_count, n_faces64) &&
                range_ok(c.xhi_off, c.xhi_count, n_faces64) &&
                range_ok(c.zlo_off, c.zlo_count, n_faces64) &&
                range_ok(c.zhi_off, c.zhi_count, n_faces64),
            "component face interval range out of range");
    require(finite(c.area) && c.area > 0.0,
            "component area must be finite and positive");
    require(finite(c.cx) && finite(c.cz), "component centroid is not finite");
    if ((c.flags & 1U) == 0U) {
      require(c.ring_count >= 1, "cut component has no rings");
    }
  }

  const std::size_t n_rings = static_cast<std::size_t>(n_rings64);
  std::vector<RawRing> raw_rings(n_rings);
  for (std::size_t i = 0; i < n_rings; ++i) {
    RawRing& ring = raw_rings[i];
    ring.point_off = r.u32();
    ring.point_count = r.u32();
    ring.component = r.u32();
    ring.is_hole = r.u32();
    std::uint64_t point_end = 0;
    require(checked_add(ring.point_off, ring.point_count, point_end) &&
                point_end <= n_ring_points64,
            "ring point range out of range");
    require(ring.component < n_comps64, "ring component out of range");
    require(ring.point_count >= 3, "ring has fewer than 3 points");
    require(ring.is_hole <= 1U, "invalid ring hole flag");
  }

  const std::size_t n_ring_points = static_cast<std::size_t>(n_ring_points64);
  std::vector<CebVec2> ring_points(n_ring_points);
  for (CebVec2& point : ring_points) {
    point.x = r.f64();
    point.z = r.f64();
    require(finite(point.x) && finite(point.z), "ring point is not finite");
  }

  const std::size_t n_faces = static_cast<std::size_t>(n_faces64);
  std::vector<RawFace> raw_faces(n_faces);
  for (std::size_t i = 0; i < n_faces; ++i) {
    RawFace& f = raw_faces[i];
    f.s0 = r.f64();
    f.s1 = r.f64();
    f.component = r.u32();
    (void)r.u32();  // reserved
    require(finite(f.s0) && finite(f.s1) && f.s1 > f.s0,
            "invalid face interval");
    require(f.component < n_comps64, "face interval component out of range");
  }

  const std::size_t n_eb = static_cast<std::size_t>(n_eb64);
  std::vector<RawEb> raw_eb(n_eb);
  for (std::size_t i = 0; i < n_eb; ++i) {
    RawEb& e = raw_eb[i];
    e.ax = r.f64();
    e.az = r.f64();
    e.bx = r.f64();
    e.bz = r.f64();
    e.nx = r.f64();
    e.nz = r.f64();
    e.component = r.u32();
    e.surface_id = r.i32();
    require(finite(e.ax) && finite(e.az) && finite(e.bx) && finite(e.bz) &&
                finite(e.nx) && finite(e.nz),
            "EB segment has a non-finite value");
    require(e.component < n_comps64, "EB component out of range");
    require(std::hypot(e.bx - e.ax, e.bz - e.az) > 0.0,
            "EB segment has zero length");
    require(std::hypot(e.nx, e.nz) > 1.0e-14, "EB segment has no normal");
  }

  const std::size_t physical_count = static_cast<std::size_t>(physical_count64);
  std::vector<RawPhysical> raw_physical;
  if (version >= 2) {
    raw_physical.resize(physical_count);
    for (std::size_t i = 0; i < physical_count; ++i) {
      RawPhysical& e = raw_physical[i];
      e.ax = r.f64();
      e.az = r.f64();
      e.bx = r.f64();
      e.bz = r.f64();
      e.nx = r.f64();
      e.nz = r.f64();
      e.surface_id = r.i32();
      (void)r.u32();  // reserved
      require(finite(e.ax) && finite(e.az) && finite(e.bx) && finite(e.bz) &&
                  finite(e.nx) && finite(e.nz),
              "physical boundary segment has a non-finite value");
      require(std::hypot(e.bx - e.ax, e.bz - e.az) > 0.0,
              "physical boundary segment has zero length");
      require(std::abs(std::hypot(e.nx, e.nz) - 1.0) <= 1.0e-12,
              "physical boundary normal is not unit length");
    }
  }
  require(r.remaining() == 0, "trailing bytes in packet body");

  // Validate every offset-owned array against its declared parent before any
  // component object is built.  This keeps malformed offsets from reaching
  // the detailed accessors even for regular/full-cell components.
  for (std::size_t gid = 0; gid < n_comps; ++gid) {
    const RawComponent& component = raw_components[gid];
    const RawColumn& parent = raw_columns[component.column];
    auto check_side_range = [&](std::uint32_t offset, std::uint32_t count,
                                int axis, int cell_index) {
      const double lo = g.axes_.faces[axis][cell_index];
      const double hi = g.axes_.faces[axis][cell_index + 1];
      const double tolerance = interval_rounding_tolerance(lo, hi);
      for (std::uint32_t k = 0; k < count; ++k) {
        const RawFace& face = raw_faces[offset + k];
        require(face.s0 >= lo - tolerance && face.s1 <= hi + tolerance,
                "face interval materially outside its cell face");
      }
    };
    check_side_range(component.xlo_off, component.xlo_count, 2, parent.iz);
    check_side_range(component.xhi_off, component.xhi_count, 2, parent.iz);
    check_side_range(component.zlo_off, component.zlo_count, 0, parent.ix);
    check_side_range(component.zhi_off, component.zhi_count, 0, parent.ix);
    for (std::uint32_t k = 0; k < component.ring_count; ++k) {
      require(raw_rings[component.ring_off + k].component == gid,
              "ring owner does not match its component");
    }
    for (std::uint32_t k = 0; k < component.eb_count; ++k) {
      require(raw_eb[component.eb_off + k].component == gid,
              "EB owner does not match its component");
    }
    const std::array<std::pair<std::uint32_t, std::uint32_t>, 4> sides{{
        {component.xlo_off, component.xlo_count},
        {component.xhi_off, component.xhi_count},
        {component.zlo_off, component.zlo_count},
        {component.zhi_off, component.zhi_count},
    }};
    for (const auto& side : sides) {
      for (std::uint32_t k = 0; k < side.second; ++k) {
        require(raw_faces[side.first + k].component == gid,
                "face interval owner does not match its component");
      }
    }
  }

  g.columns_.resize(n_cols);
  std::uint64_t expected_component_offset = 0;
  std::uint64_t covered_count = 0;
  std::uint64_t cut_count = 0;
  std::uint64_t multi_count = 0;
  for (std::size_t i = 0; i < n_cols; ++i) {
    const RawColumn& raw = raw_columns[i];
    require(raw.comp_off == expected_component_offset,
            "components are not ordered by column");
    expected_component_offset += raw.comp_count;
    CebColumn& column = g.columns_[i];
    column.ix = raw.ix;
    column.iz = raw.iz;
    column.cell_area = raw.cell_area;
    column.gas_area = raw.gas_area;
    column.cx = raw.cx;
    column.cz = raw.cz;
    column.covered = (raw.flags & 1U) != 0U;
    column.cut = (raw.flags & 2U) != 0U;
    column.regular = (raw.flags & 4U) != 0U;
    column.multi_component = (raw.flags & 8U) != 0U;
    covered_count += column.covered ? 1 : 0;
    cut_count += column.cut ? 1 : 0;
    multi_count += column.multi_component ? 1 : 0;
    column.component_ids.reserve(raw.comp_count);
    for (std::uint32_t local = 0; local < raw.comp_count; ++local) {
      const std::uint64_t gid = raw.comp_off + local;
      const RawComponent& component = raw_components[gid];
      require(component.column == i, "component column index mismatch");
      require(component.local_id == local, "component local id mismatch");
      column.component_ids.push_back(static_cast<std::uint32_t>(gid));
    }
  }
  require(expected_component_offset == n_comps64,
          "component offsets do not cover all components");
  require(covered_count == expected_covered64,
          "covered-column count disagrees with the header");
  require(cut_count == expected_cut64,
          "cut-column count disagrees with the header");
  require(multi_count == expected_multi64,
          "multi-component-column count disagrees with the header");

  g.components_.reserve(n_comps);
  for (std::size_t gid = 0; gid < n_comps; ++gid) {
    const RawComponent& raw = raw_components[gid];
    CebComponent component;
    component.column = static_cast<int>(raw.column);
    component.local_id = static_cast<int>(raw.local_id);
    component.area = raw.area;
    component.cx = raw.cx;
    component.cz = raw.cz;
    component.regular_full_cell = (raw.flags & 1U) != 0U;
    component.has_holes = (raw.flags & 2U) != 0U;
    const CebColumn& column = g.columns_[raw.column];
    const double xlo = g.axes_.faces[0][column.ix];
    const double xhi = g.axes_.faces[0][column.ix + 1];
    const double zlo = g.axes_.faces[2][column.iz];
    const double zhi = g.axes_.faces[2][column.iz + 1];
    if (component.regular_full_cell) {
      component.outer = {{xlo, zlo}, {xhi, zlo}, {xhi, zhi}, {xlo, zhi}};
      CebFaceInterval x_face;
      x_face.s0 = zlo;
      x_face.s1 = zhi;
      component.xlo = {x_face};
      component.xhi = {x_face};
      CebFaceInterval z_face;
      z_face.s0 = xlo;
      z_face.s1 = xhi;
      component.zlo = {z_face};
      component.zhi = {z_face};
    } else {
      bool have_outer = false;
      for (std::uint32_t r_index = 0; r_index < raw.ring_count; ++r_index) {
        const RawRing& ring = raw_rings[raw.ring_off + r_index];
        require(ring.component == gid, "ring component mismatch");
        std::vector<CebVec2> points(
            ring_points.begin() + ring.point_off,
            ring_points.begin() + ring.point_off + ring.point_count);
        if (ring.is_hole == 0U) {
          require(!have_outer, "multiple outer rings in one component");
          component.outer = std::move(points);
          have_outer = true;
        } else {
          component.holes.push_back(std::move(points));
        }
      }
      require(have_outer, "missing outer ring in a cut component");
      auto load_faces = [&](std::uint32_t offset, std::uint32_t count,
                            std::vector<CebFaceInterval>& dst) {
        dst.reserve(count);
        for (std::uint32_t k = 0; k < count; ++k) {
          const RawFace& face = raw_faces[offset + k];
          require(face.component == gid, "face interval component mismatch");
          dst.push_back(CebFaceInterval{face.s0, face.s1});
        }
      };
      load_faces(raw.xlo_off, raw.xlo_count, component.xlo);
      load_faces(raw.xhi_off, raw.xhi_count, component.xhi);
      load_faces(raw.zlo_off, raw.zlo_count, component.zlo);
      load_faces(raw.zhi_off, raw.zhi_count, component.zhi);
    }
    for (std::uint32_t e_index = 0; e_index < raw.eb_count; ++e_index) {
      const RawEb& source = raw_eb[raw.eb_off + e_index];
      require(source.component == gid, "EB component mismatch");
      if (!g.surfaces_.empty()) {
        require(surface_ids.count(source.surface_id) != 0,
                "EB segment references an unknown surface id");
      }
      CebSegment segment;
      segment.a = {source.ax, source.az};
      segment.b = {source.bx, source.bz};
      const double magnitude = std::hypot(source.nx, source.nz);
      segment.normal_out = {source.nx / magnitude, source.nz / magnitude};
      segment.surface_id = source.surface_id;
      component.eb.push_back(segment);
    }
    g.components_.push_back(std::move(component));
  }

  if (version >= 2) {
    g.physical_boundary_.reserve(physical_count);
    bool physical_has_embedded = false;
    for (const RawPhysical& source : raw_physical) {
      if (!g.surfaces_.empty()) {
        require(surface_ids.count(source.surface_id) != 0,
                "physical boundary references an unknown surface id");
      }
      CebPhysicalSegment segment;
      segment.a = {source.ax, source.az};
      segment.b = {source.bx, source.bz};
      segment.normal_out = {source.nx, source.nz};
      segment.surface_id = source.surface_id;
      g.physical_boundary_.push_back(segment);
      if (g.is_embedded_mask_surface(segment.surface_id)) {
        physical_has_embedded = true;
      }
    }
    if (g.mask_.embedded()) {
      std::size_t matching_surfaces = 0;
      for (const CebSurfaceInfo& surface : g.surfaces_) {
        if (g.is_embedded_mask_surface(surface.id)) ++matching_surfaces;
      }
      require(matching_surfaces == 1,
              "embedded mask must have exactly one surface label");
      require(physical_has_embedded,
              "embedded mask has no physical boundary segment");
    }
  }

  return g;
}

const CebColumn& CebGeometry::column(int ix, int iz) const {
  require(ix >= 0 && ix < nx() && iz >= 0 && iz < nz(),
          "column index out of range");
  return columns_[static_cast<std::size_t>(iz) * static_cast<std::size_t>(nx()) +
                  static_cast<std::size_t>(ix)];
}

const CebColumn& CebGeometry::column_linear(std::size_t index) const {
  require(index < columns_.size(), "linear column index out of range");
  return columns_[index];
}

const CebComponent& CebGeometry::component(std::uint32_t gid) const {
  require(static_cast<std::size_t>(gid) < components_.size(),
          "global component index out of range");
  return components_[gid];
}

const CebComponent& CebGeometry::component(int ix, int iz, int local_id) const {
  const CebColumn& c = column(ix, iz);
  require(local_id >= 0 &&
              static_cast<std::size_t>(local_id) < c.component_ids.size(),
          "local component index out of range");
  return components_[c.component_ids[static_cast<std::size_t>(local_id)]];
}

}  // namespace eb::parallel

// L02 contribution history (Git author dates; edit times include timezone).
// 2026-11-15 22:19 +08:00 | Zhe Liu | git c67a98f
// 2026-11-29 14:20 +08:00 | Zhe Liu | edit (Codex-assisted)
