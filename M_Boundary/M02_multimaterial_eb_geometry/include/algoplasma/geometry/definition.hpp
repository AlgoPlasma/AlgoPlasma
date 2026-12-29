// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace algoplasma::geometry {
/// String-valued, type-separated declaration identifier; any nonempty string is legal.
template<class Tag> struct Id {
    std::string value;
    friend bool operator==(const Id& a, const Id& b) { return a.value == b.value; }
    friend bool operator!=(const Id& a, const Id& b) { return !(a == b); }
    friend bool operator<(const Id& a, const Id& b) { return a.value < b.value; }
};
struct SourceTag; struct UseTag; struct RegionIdTag; struct MaterialIdTag; struct SurfaceIdTag;
using SourceId = Id<SourceTag>;
using SplitUseId = Id<UseTag>;
using RegionTag = Id<RegionIdTag>;
using MaterialId = Id<MaterialIdTag>;
using SurfaceTag = Id<SurfaceIdTag>;
/// Stable diagnostic code, human-readable message, and declaration path or ID.
struct Diagnostic { std::string code, message, location; };
/// Checked operation result. Failure has no value and at least one diagnostic.
/// Allocation failures and unexpected system/backend exceptions are not converted.
template<class T> struct Result {
    std::optional<T> value;
    std::vector<Diagnostic> diagnostics;
    explicit operator bool() const noexcept { return value.has_value(); }
};
enum class Coordinates { Unspecified, Cartesian2, Cartesian3, CylindricalRZ };
struct CoordinateInput {
    Coordinates kind = Coordinates::Unspecified;
    std::string length_unit;
    std::string angle_unit;
    std::optional<bool> full_circle; ///< RZ requires an explicit true/false declaration.
    std::string theta_start, theta_width;
};
enum class Operation { Affine, Minimum, Maximum, Negate };
struct SourceInput {
    SourceId id;
    Operation operation = Operation::Affine;
    std::vector<std::string> coefficients; ///< Exact dimensionless affine coefficients.
    std::string offset; ///< Exact affine offset, in the declared length unit.
    std::vector<SourceId> operands;
};
struct RegionInput { RegionTag id; MaterialId material; };
struct PartitionInput {
    SplitUseId id;
    std::optional<RegionTag> region;
    std::optional<SourceId> source;
    std::optional<SplitUseId> negative, positive;
};
/// Surface selector on a split-use; all supplied side selectors must match.
struct SurfaceInput {
    SurfaceTag id;
    SplitUseId use;
    std::optional<RegionTag> negative_region, positive_region;
    std::optional<MaterialId> negative_material, positive_material;
};
struct DefinitionInput {
    int schema_version = 1;
    CoordinateInput coordinates;
    std::vector<MaterialId> materials;
    std::vector<RegionInput> regions;
    std::vector<SourceInput> sources;
    SplitUseId root;
    std::vector<PartitionInput> partition;
    std::vector<SurfaceInput> surfaces;
};
/// Immutable owned declaration, independent of parser/caller storage.
/// Normalized affine offsets use metres; angle strings retain the declared rad/deg unit.
class CheckedDefinition {
public:
    /// Borrowed normalized declaration, valid while this object or a copy survives.
    const DefinitionInput& input() const noexcept { return *input_; }
    /// Borrowed original declaration, preserving units and exact input strings.
    const DefinitionInput& declared_input() const noexcept { return *declared_; }
private:
    CheckedDefinition(DefinitionInput input, DefinitionInput declared)
        : input_(std::make_shared<const DefinitionInput>(std::move(input))),
          declared_(std::make_shared<const DefinitionInput>(std::move(declared))) {}
    std::shared_ptr<const DefinitionInput> input_, declared_;
    friend Result<CheckedDefinition> normalize_validate(DefinitionInput input);
};
/// Parse strict schema-v1 JSON; rejects duplicate keys, unknown fields, and wrong types.
/// @param text Complete JSON document. Numeric geometry data must be strings.
/// @return Owned declaration or syntax/schema diagnostics; semantic validation is separate.
Result<DefinitionInput> parse_json(const std::string& text);
/// Read a UTF-8 JSON document; FILE_IO or parser diagnostics include the file path.
Result<DefinitionInput> read_json_file(const std::string& path);
/// Validate references, DAG/tree shape, selectors, coordinate capabilities and numeric budgets.
/// @param input Declaration by value; affine b is converted exactly from m/cm/mm to SI metres.
/// @return Owned checked declaration; failure carries no partially normalized definition.
/// RZ requires actual angular domain in rad/deg. Positive width must remain positive in double.
Result<CheckedDefinition> normalize_validate(DefinitionInput input);
} // namespace algoplasma::geometry

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
