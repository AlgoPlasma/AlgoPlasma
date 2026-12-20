// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "material_connectivity_detail.hpp"
#include "ordered_root_relation_algebra.hpp"
#include <cstdint>
#include <gmpxx.h>
#include <variant>

namespace algoplasma::geometry::implicit::detail {
namespace quad {
struct Quadratic {
    root_relation::Q constant=0;
    std::array<root_relation::Q,3> linear{},square{};
};
std::optional<Quadratic> decode(const root_relation::Fraction&,const root_relation::Lowering&);
using Byte=std::uint8_t;
constexpr std::size_t width=8;
constexpr int negative=-1,positive=-2;

// A mixed simplex contributes one connected open part of each sign and
// one EB patch. Corner masks address strict signs, patch masks address
// tetrahedra. The artificial diagonals never become physical faces.
struct EnvelopeParts {
    std::array<Byte,3> count{};
    std::array<std::array<Byte,8>,3> masks{};
    std::array<std::array<Byte,2>,6> anchors{};
    std::array<Byte,2> triangles{};
    template<class Visitor> void components(unsigned s,Visitor f)const{
        for(unsigned i=0;i<count[s];++i){
            Byte members=masks[s][i],first=0;
            while(!(members&(1u<<first)))++first;
            f(first,members);
        }
    }
    std::array<Byte,2> anchors_for(Byte part)const{return anchors[part];}
    unsigned pieces(Byte members)const{
        if(!triangles[0])return 1;
        return unsigned(bool(members&triangles[0]))+unsigned(bool(members&triangles[1]));
    }
};
template<class Visit> void simplices(unsigned origin,Visit visit){
    // Six chains from one corner to its opposite in a Cartesian cell.
    for(unsigned first:{1u,2u,4u})for(unsigned last:{1u,2u,4u})if(first!=last){
        const auto end=origin^7u;
        visit(Byte((1u<<origin)|(1u<<(origin^first))|(1u<<(end^last))|(1u<<end)));
    }
}

struct EnvelopeCut {
    static constexpr Byte split=7; // owner indices are the eight physical corners
    static constexpr Byte monotone=4,vertex_zero=5,unproved=6;
    Byte minus,diagonal;
    EnvelopeParts parts(unsigned fixed=0,unsigned high=0)const;
};

template<class Code> struct EnvelopeTable {
    struct Range {Code low,high;};
    struct Sample {
        Range range;
        Code value[2];
        bool turning;
    };
    struct Leaf {
        std::array<std::vector<Sample>,3> cells;
        std::array<std::vector<Range>,3> blocks;
    };
    bool maximum=false;
    std::vector<Leaf> leaves;
    std::array<std::vector<Code>,3> curvature;
    int classify(const LocalIndex&,bool block)const;
    EnvelopeCut cut(const LocalIndex&)const;
    std::size_t range_cost()const;
    std::size_t cut_cost()const;
};
using Envelope=std::variant<EnvelopeTable<std::int64_t>,EnvelopeTable<mpz_class>>;
std::optional<Envelope> lower_envelope(const CheckedDefinition&,const SourceId&,
                                     const ExactGridDescriptor&,root_relation::Algebra&,std::vector<Quadratic>&);
} // namespace quad
} // namespace algoplasma::geometry::implicit::detail

// 2026-12-18 12:09 +0800 | Kunpeng Zhong | create (Codex-assisted)

// 2026-12-18 12:11 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-18 12:18 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 01:46 +0800 | Kunpeng Zhong | edit (Codex-assisted)
