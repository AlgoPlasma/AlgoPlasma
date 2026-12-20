// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/definition.hpp>
#include <array>
#include <cstddef>
#include <memory>

namespace algoplasma::geometry::implicit {
/// Source coordinates only; no background mesh or topology is constructed.
enum class Coordinates { XYZ, RThetaZ, RPhiZ };
struct Parameter { std::string name, value; }; ///< value is an original decimal token.
struct Function { SourceId id; std::string expression; };
struct Rule { RegionTag region; MaterialId material; std::string expression; };
/// Declaration only, not evidence that an actual material interface exists.
struct Surface {
    SurfaceTag tag;
    SourceId source;
    std::optional<MaterialId> negative_material, positive_material;
};
struct Input {
    int schema_version = 2;
    Coordinates coordinates = Coordinates::XYZ;
    std::string length_unit = "m", angle_unit = "rad";
    std::vector<Parameter> parameters;
    std::vector<Function> functions;
    std::vector<MaterialId> materials;
    std::vector<Rule> rules;
    std::vector<Surface> surfaces;
};
/// Budgets are input protection, independent of any future topology depth.
struct Limits {
    static constexpr std::size_t document_bytes=1048576, expression_bytes=16384;
    static constexpr std::size_t tokens_per_expression=4096, ast_depth=128;
    static constexpr std::size_t active_parse_frames=256;
    static constexpr std::size_t total_nodes=32768, declarations=1024, numeric_bytes=256;
    static constexpr int maximum_integer_power=1024;
    static constexpr int maximum_decimal_exponent=100000;
};
struct Token { std::string text; std::size_t offset=0; }; ///< Byte offset within its expression.
struct SourceRecord {
    SourceId source;
    std::vector<Token> tokens;
    std::vector<std::string> dependencies; ///< In first-use order, parameters and named functions.
};
namespace detail { struct Definition; struct Prepared; struct Workspace; struct SupportAccess; }
class CheckedDefinition {
public:
    const Input& input() const noexcept;
    const std::vector<SourceRecord>& sources() const noexcept;
    /// Identity is snapshot-local. No cross-run digest or global version is claimed.
private:
    explicit CheckedDefinition(std::shared_ptr<const detail::Definition> data):data_(std::move(data)){}
    std::shared_ptr<const detail::Definition> data_;
    friend Result<CheckedDefinition> check(Input);
    friend Result<class Prepared> prepare(const CheckedDefinition&);
    friend struct detail::SupportAccess;
};
Result<Input> parse_json(const std::string& text);
Result<Input> read_json_file(const std::string& path);
/// Owns strings, compiles bounded expression/rule DAGs and validates SI/declarations.
/// Powers bind more tightly than unary minus and associate right: -x^2=-(x^2).
/// Functions: sin cos tan exp log sqrt abs min max pow; integer powers [-1024,1024].
Result<CheckedDefinition> check(Input input);

/// Finite, closed, outward enclosure in source coordinates, not a tolerance band.
struct Bounds { double lower=0, upper=0; };
using Box = std::array<Bounds,3>;
/// Decimal conversion uses MPFR directed rounding; binary64 input means that exact binary value.
Result<Bounds> decimal_bounds(const std::string& token);
Result<Box> decimal_point(const std::array<std::string,3>& coordinates);
Result<Box> decimal_box(const std::array<std::string,3>& lower,
                        const std::array<std::string,3>& upper);
Box binary_point(const std::array<double,3>& point);
enum class Domain { Valid, Invalid, Unresolved };
enum class Sign { Negative, Positive, Zero, Unresolved };
enum class Smoothness { Smooth, NonsmoothCandidate, DerivativeUnavailable };
/// Candidate AST branch, not an effective face, unique normal or topological entity.
struct CandidateBranch { std::size_t operand=0; int factor=1; };
struct BranchCandidate {
    std::size_t node=0; ///< Snapshot-local AST identity.
    std::string operation, location;
    std::vector<CandidateBranch> alternatives;
};
struct FunctionRange {
    SourceId source;
    Domain domain=Domain::Unresolved;
    std::optional<Bounds> value;
    /// Smooth partials in SOURCE coordinates; for nonsmooth candidates this is
    /// the hull of candidate branch derivatives, not a classical derivative claim.
    std::optional<std::array<Bounds,3>> derivative;
    Sign sign=Sign::Unresolved;
    Smoothness smoothness=Smoothness::DerivativeUnavailable;
    std::vector<BranchCandidate> branches;
    std::vector<Diagnostic> diagnostics;
};
enum class MaterialState { Interior, BoundaryCandidate, InsufficientEvidence, RuleOverlap, RuleGap, IllegalQuery };
struct MaterialQuery {
    MaterialState state=MaterialState::InsufficientEvidence;
    std::optional<MaterialId> material;
    std::vector<RegionTag> confirmed_regions;
    std::vector<SourceId> zero_sources, unresolved_sources;
    std::vector<Diagnostic> diagnostics;
};
struct Query {
    std::vector<FunctionRange> functions; ///< Declaration order, independently report domain failures.
    MaterialQuery material;
};
/// Move-only, explicitly independent mutable scratch storage. Do not share one workspace concurrently.
class Workspace {
public:
    ~Workspace();
    Workspace(Workspace&&) noexcept;
    Workspace& operator=(Workspace&&) noexcept;
    Workspace(const Workspace&)=delete;
    Workspace& operator=(const Workspace&)=delete;
    Result<FunctionRange> evaluate(const SourceId& source,const Box& box);
    Result<Query> query(const Box& box);
private:
    explicit Workspace(std::unique_ptr<detail::Workspace> data);
    std::unique_ptr<detail::Workspace> data_;
    friend class Prepared;
};
class Prepared {
public:
    /// New mutable numerical objects on every call; the definition and constants remain immutable.
    Workspace make_workspace() const;
    const Input& input() const noexcept;
private:
    explicit Prepared(std::shared_ptr<const detail::Prepared> data):data_(std::move(data)){}
    std::shared_ptr<const detail::Prepared> data_;
    friend Result<Prepared> prepare(const CheckedDefinition&);
};
/// Constants retain original decimal/pi provenance. No simplification discards operand domains.
/// a^0=1 when a is defined (including 0^0); an undefined base remains undefined.
/// Noninteger/variable powers require a provably strictly positive base and use exp(b*log(a)).
/// When a nonpositive base meets an exponent whose integrality is unproved,
/// POWER_CAPABILITY/Unresolved reports missing evidence, not a proven invalid domain.
/// RPhiZ and legacy RThetaZ queries use radius, angle in radians, and height.
/// Radius must be nonnegative. Axis physical gradients and periodic compatibility are not proved.
Result<Prepared> prepare(const CheckedDefinition& definition);
} // namespace algoplasma::geometry::implicit

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 20:35 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
