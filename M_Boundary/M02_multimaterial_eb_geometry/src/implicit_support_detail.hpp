// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "implicit_detail.hpp"
#include "analysis_budget_detail.hpp"
#include <algoplasma/geometry/implicit_support.hpp>
#include <CGAL/CORE_arithmetic_kernel.h>
#include <CGAL/Algebraic_kernel_d_1.h>
#ifndef CGAL_HAS_THREADS
#error "Independent CORE contexts require CGAL thread-local memory pools"
#endif

namespace algoplasma::geometry::implicit::detail {
using Rational=CORE::BigRat;
using Integer=CORE::BigInt;
using Kernel=CGAL::Algebraic_kernel_d_1<Integer>;
using Polynomial=Kernel::Polynomial_1;
using Algebraic=Kernel::Algebraic_real_1;
using Poly=std::vector<Rational>;
struct FactorDescription {
    enum class Kind { Polynomial, Sin, Cos } kind=Kind::Polynomial;
    std::vector<std::string> coefficients;
    std::string a,b;
    unsigned power=1;
};
struct RestrictedData {
    CheckedDefinition definition;
    SourceId source;
    LineBinding binding;
    LineBudget budget;
    SupportRoute route=SupportRoute::GeneralInterval;
    std::string scale="1";
    std::vector<FactorDescription> factors;
    bool zero=false;
    std::vector<Diagnostic> diagnostics;
};
struct RootData {
    struct ScopeEvidence { std::shared_ptr<const RestrictedData> source; RootScope scope; };
    std::string method;
    RootScope scope;
    std::vector<std::string> coefficients;
    std::size_t ordinal=0;
    std::string rational;
    std::shared_ptr<const RestrictedData> source;
    std::shared_ptr<const RestrictedData> provenance;
    std::vector<ScopeEvidence> scope_evidence;
    Bounds bracket;
};
struct SupportAccess {
    static const Definition& definition(const CheckedDefinition& d){return *d.data_;}
    static CheckedDefinition geometry_view(std::shared_ptr<const Definition> d){return CheckedDefinition(std::move(d));}
    static const RestrictedData& get(const RestrictedSource& s){return *s.data_;}
    static std::shared_ptr<const RestrictedData> owned(const RestrictedSource& s){return s.data_;}
    static const RootData& get(const RootSupport& s){return *s.data_;}
    static RootSupport root(RootData d){return RootSupport(std::make_shared<const RootData>(std::move(d)));}
    static RestrictedSource source(RestrictedData d){return RestrictedSource(std::make_shared<const RestrictedData>(std::move(d)));}
};
struct IsolatedRoot { RootSupport support; std::optional<unsigned> multiplicity; };
struct KnownRoots { std::vector<IsolatedRoot> roots; bool zero=false; std::string unresolved; };
Rational original_rational(const std::string&,std::size_t bits);
std::string text(const Rational&);
std::string text(const Integer&);
Bounds outward(const Rational&,const Rational&);
Rational binary(double);
Polynomial polynomial(const std::vector<std::string>&,std::size_t bits=4096);
std::vector<std::pair<Algebraic,int>> solve(const std::vector<std::string>&);
KnownRoots isolate_known(const RestrictedSource&,LineConsumption&);
Result<FunctionRange> evaluate(const RestrictedSource&,Bounds,LineConsumption&,std::size_t maximum);
Sign sign_at(const RestrictedSource&,const std::string& rational,LineConsumption&,std::size_t maximum);
std::optional<RestrictedSource> point_structure(const RestrictedSource&,const std::string& rational);
RootSupport monotone_root(const RestrictedSource&,Bounds,int lower_sign,int upper_sign);
RootSupport rational_root(const Rational&,const std::string&,Bounds);
std::optional<std::string> witness(const RootSupport* lower,const RootSupport* upper,
                                 const LineBinding&,const LineBudget&,LineConsumption&);
std::string relative_width(const LineBinding&,unsigned bits);
std::string original_coordinate(const std::string&);
std::string binary_coordinate(double);
RootSupport coordinate_root(const std::string&,const std::string&,Bounds);
RootSupport sourced_root(RootSupport,const RestrictedSource&);
RootOrder compare_locations(const RootLocation&,const RootLocation&);
Result<RootSupport> intersect_supports(const RootSupport&,const RootSupport&);
RootLocation scoped_location(RootLocation,const RootScope&,const std::string& width);
} // namespace algoplasma::geometry::implicit::detail

// 2026-12-26 16:49 +0800 | Kunpeng Zhong | edit (Codex-assisted)
