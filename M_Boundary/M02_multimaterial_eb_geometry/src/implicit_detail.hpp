// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/implicit.hpp>
#include "numeric_execution.hpp"
#include <ibex.h>
#include <map>
#include <set>
#include <stdexcept>

namespace algoplasma::geometry::implicit::detail {
constexpr bool cylindrical_coordinates(Coordinates coordinates) noexcept {
    return coordinates == Coordinates::RPhiZ || coordinates == Coordinates::RThetaZ;
}
struct Failure : std::runtime_error {
    Diagnostic diagnostic;
    Failure(std::string code,std::string message,std::string location)
      :std::runtime_error(message),diagnostic{std::move(code),std::move(message),std::move(location)}{}
};
[[noreturn]] inline void fail(std::string code,std::string message,std::string location) {
    throw Failure(std::move(code),std::move(message),std::move(location));
}
template<class T> Result<T> failure(const Failure& e) {return {std::nullopt,{e.diagnostic}};}
template<class T> Result<T> success(T value) {return {std::move(value),{}};}
enum class Op { Number,Pi,Coordinate,Reference,Negate,Add,Subtract,Multiply,Divide,Power,
                Sin,Cos,Tan,Exp,Log,Sqrt,Abs,Min,Max };
struct Node {
    Op op=Op::Number;
    std::size_t a=0,b=0,offset=0,depth=1;
    int coordinate=0;
    std::string token,location;
    bool constant=true;
};
enum class Logic { Negative,Positive,And,Or,Not };
struct RuleNode {
    Logic op=Logic::Negative;
    std::size_t a=0,b=0,depth=1,offset=0;
    std::string location;
};
struct SignedFieldOwner {
    CheckedDefinition original;
    SourceId source;
    Box domain;
};
struct Definition {
    Input input;
    std::vector<Node> nodes;
    std::vector<std::size_t> roots,rule_roots;
    std::vector<RuleNode> logic;
    std::vector<std::vector<Token>> rule_tokens;
    std::map<std::string,std::size_t> functions;
    std::vector<SourceRecord> records;
    // Only a private geometric view has a parent. The original checked
    // definition owns no view, so this relation cannot form a cycle.
    std::shared_ptr<const SignedFieldOwner> signed_field;
};
void compile(Definition& definition);
void validate_static(const Definition& definition);
ibex::Interval decimal(const std::string& token,const std::string& location);
ibex::Interval pi();
bool finite(const ibex::Interval& value);
/// Validated private callers still check execution-environment failures.
Bounds checked_decimal_bounds(const std::string& token);
struct Prepared {
    std::shared_ptr<const Definition> definition;
    std::vector<ibex::Interval> constants; ///< Only literal/pi entries are read during evaluation.
    std::vector<bool> squared_products; ///< Indexed by AST node; marks products of the same operand.
};
struct Jet {
    Domain domain=Domain::Valid;
    ibex::Interval value{0};
    std::array<ibex::Interval,3> derivative{ibex::Interval(0),ibex::Interval(0),ibex::Interval(0)};
    bool differentiable=true,nonsmooth=false;
    bool branch_candidate=false;
    bool suppress_branch_descent=false; ///< Proven constant power result; original operand domains were checked.
    std::vector<Diagnostic> diagnostics;
};
struct Workspace {
    explicit Workspace(std::shared_ptr<const Prepared> prepared):prepared(std::move(prepared)){}
    std::shared_ptr<const Prepared> prepared;
    std::vector<Jet> values;
    void evaluate(const Box& box);
    FunctionRange range(std::size_t function) const;
    MaterialQuery classify() const;
};
} // namespace algoplasma::geometry::implicit::detail

// 2026-12-26 18:29 +0800 | Kunpeng Zhong | edit (Codex-assisted)
