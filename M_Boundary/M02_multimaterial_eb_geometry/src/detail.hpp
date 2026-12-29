// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/exact_adapter.hpp>
#include <map>
#include <set>
#include <stdexcept>
namespace algoplasma::geometry {
struct Failure : std::runtime_error {
    Diagnostic diagnostic;
    Failure(std::string code, std::string msg, std::string where)
      : std::runtime_error(msg), diagnostic{std::move(code),std::move(msg),std::move(where)} {}
};
inline void fail(std::string code,std::string msg,std::string where) { throw Failure(std::move(code),std::move(msg),std::move(where)); }
template<class T> Result<T> bad(const Failure& e) { return {std::nullopt,{e.diagnostic}}; }
template<class T> Result<T> good(T x) { return {std::move(x),{}}; }
struct EvalExact { Exact value; std::vector<ActiveBranch> active; };
struct PreparedGeometry::Impl {
    explicit Impl(CheckedDefinition d) : definition(std::move(d)) {}
    CheckedDefinition definition;
    int dimension=0;
    double theta_start=0, theta_width=0;
    std::vector<AffineSupport> affine;
    std::map<std::string,std::size_t> source_index, partition_index, affine_index;
    std::map<std::string,MaterialId> material_by_region;
    std::map<std::string,std::set<std::string>> descendant_regions;
    EvalExact eval(const std::string&,const std::vector<Exact>&) const;
    Classification classify(const std::vector<Exact>&) const;
    void point_check(const std::vector<Exact>&) const;
};
inline Sign sign_of(const Exact& x) { return x<0?Sign::Negative:x>0?Sign::Positive:Sign::Zero; }
std::vector<Exact> exact_point(const std::vector<std::string>&);
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
