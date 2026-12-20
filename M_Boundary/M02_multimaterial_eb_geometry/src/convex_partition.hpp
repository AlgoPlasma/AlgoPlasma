// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "ordered_root_relation_algebra.hpp"
#include <array>
#include <map>
#include <optional>
#include <vector>

namespace algoplasma::geometry::implicit::detail::convex {
using Q=geometry_internal::Q;
using Point=geometry_internal::P3;
using Matrix=std::array<Point,3>;
using Work=geometry_internal::Work;
using Triangle=std::array<Point,3>;
using Tet=std::array<Point,4>;

struct Form {
    Point linear;
    Q constant;
};
struct Harmonic {
    Q weight,rate,phase; // weight * cos(pi * (rate * coordinate + phase))
};
struct Profiles {
    std::array<std::optional<Harmonic>,3> wave;
    std::optional<unsigned> fold;
    Q center{};
};
struct Field {
    Matrix quadratic{};
    std::vector<Form> terms;
    bool maximum=false;
    std::optional<Profiles> profiles;
};
struct Box {Point lower,upper;};
// A simplex is only a parameter domain. The sign and all finite traces
// in it use the original active branch, never a linear interpolant.
struct Flag {
    Tet corners;
    std::size_t term;
};
struct WallFlag {
    Triangle corners;
    std::size_t owner;
};
struct Vertex {
    Q polynomial; // Exact part. The common profiles cancel between branches.
    int sign;     // Certified sign including the common profiles.
    explicit Vertex(const Q& q):polynomial(q),sign(mpq_sgn(q.mpq())){}
};
struct Cell {
    std::map<Point,Vertex> values;
    std::vector<Flag> flags;
    std::array<std::vector<WallFlag>,6> walls;
};
std::optional<Field> lower(const CheckedDefinition&,const SourceId&,root_relation::Algebra&);
Cell partition(const Field&,const Box&,Work&);
Q polynomial_part(const Field&,std::size_t,const Point&,Work&);
Point gradient(const Field&,std::size_t,const Point&,Work&);
bool contains(const Tet&,const Point&,Work&);
bool contains(const Triangle&,unsigned axis,const Point&,Work&);
} // namespace algoplasma::geometry::implicit::detail::convex

// 2026-12-19 23:50 +0800 | Kunpeng Zhong | create (Codex-assisted)

// 2026-12-19 23:56 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 00:28 +0800 | Kunpeng Zhong | edit (Codex-assisted)
