// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/implicit.hpp>

namespace algoplasma::geometry::implicit {
/// Original source coordinates. The active entry of fixed is ignored.
struct LineBinding {
    int axis=0;
    std::array<std::string,3> fixed{"0","0","0"};
    std::string lower,upper;
};
struct LineBudget {
    std::size_t maximum_depth=8,maximum_nodes=4096,maximum_evaluations=32768;
    std::size_t maximum_roots=2048,maximum_degree=32,maximum_coefficient_bits=4096;
    std::size_t maximum_refinement_steps=128;
    unsigned location_relative_bits=24;
};
struct LineConsumption {
    std::size_t nodes=0,evaluations=0,refinement_steps=0;
};
enum class SupportRoute { Polynomial, TrigonometricProduct, GeneralInterval, Unsupported };
namespace detail { struct RestrictedData; struct RootData; }
/// Immutable source/AST provenance and exact original bindings; no numerical scratch objects.
class RestrictedSource {
public:
    const SourceId& source() const noexcept;
    const LineBinding& binding() const noexcept;
    SupportRoute route() const noexcept;
    const std::vector<Diagnostic>& diagnostics() const noexcept;
private:
    explicit RestrictedSource(std::shared_ptr<const detail::RestrictedData> p):data_(std::move(p)){}
    std::shared_ptr<const detail::RestrictedData> data_;
    friend struct detail::SupportAccess;
};
Result<RestrictedSource> restrict_source(const CheckedDefinition&,const SourceId&,
                                       LineBinding,const LineBudget& = {});
struct RootLocation {
    Bounds enclosure;
    /// Exact rational enclosure (integer or numerator/positive-denominator).
    std::string lower,upper;
    bool target_reached=false;
    std::size_t steps=0,evaluations=0;
    std::vector<Diagnostic> diagnostics;
};
struct RootScope {
    Bounds enclosure; ///< Outward binary64 enclosure; uniqueness refers to the exact endpoints below.
    std::string lower,upper;
    bool certified=false; ///< False in a Partial result when original-source uniqueness is unproved.
    std::vector<SourceId> sources; ///< Participating original sources; evidence is usable only when certified.
};
/// Reconstructible immutable evidence, never a shared CORE lazy root object.
class RootSupport {
public:
    Result<RootLocation> locate(const std::string& maximum_width,
                               std::size_t maximum_steps=128) const;
    const std::string& method() const noexcept;
    const RootScope& uniqueness_scope() const noexcept;
private:
    explicit RootSupport(std::shared_ptr<const detail::RootData> p):data_(std::move(p)){}
    std::shared_ptr<const detail::RootData> data_;
    friend struct detail::SupportAccess;
};
enum class RootOrder { Less, Equal, Greater, Unresolved };
Result<RootOrder> compare_roots(const RootSupport&,const RootSupport&,
                               std::size_t maximum_steps=128);
} // namespace algoplasma::geometry::implicit

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
