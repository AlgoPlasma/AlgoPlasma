// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "implicit_support_detail.hpp"
#include "mother_geometry_detail.hpp"
#include <map>

namespace algoplasma::geometry::implicit::detail::height_profile {
struct Unsupported {};
inline void require_chart(bool condition,const char*) {
    if(!condition)throw Unsupported{};
}
// G.T export. Reduce the retained checked DAG by exact coefficient arithmetic
// once, with no source evaluation. Accept a diagonal quadratic plus a scaled
// exponential of a diagonal quadratic. The map retains only numeric geometry.
struct Form {
    Rational constant=0;
    std::array<Rational,3> linear{},square{};
    Rational amplitude=0;

    bool scalar() const {
        for (int i=0;i<3;++i)
            if (linear[i]!=0 || square[i]!=0) return false;
        return amplitude==0;
    }
    void accumulate(const Form& other,const Rational& scale) {
        constant+=scale*other.constant;
        amplitude+=scale*other.amplitude;
        for (int i=0;i<3;++i) {
            linear[i]+=scale*other.linear[i];
            square[i]+=scale*other.square[i];
        }
    }

    void check_size() const {
        auto check=[](const Rational& value) {
            require_chart(mpz_sizeinbase(mpq_numref(value.get_mp()),2)<=4096 &&
                          mpz_sizeinbase(mpq_denref(value.get_mp()),2)<=4096,
                          "Graph certificate exceeds the exact coefficient limit");
        };
        check(constant);
        check(amplitude);
        for (int i=0;i<3;++i) {
            check(linear[i]);
            check(square[i]);
        }
    }
};

inline Form multiply(const Form& a,const Form& b)
{
    Form result;
    if (a.scalar()) result.accumulate(b,a.constant);
    else if (b.scalar()) result.accumulate(a,b.constant);
    else {
        require_chart(a.amplitude==0 && b.amplitude==0,"Nonconstant graph multiplier");
        result.constant=a.constant*b.constant;
        for (int i=0;i<3;++i) {
            require_chart(a.square[i]==0 && b.square[i]==0,"Unsupported graph degree");
            for (int j=0;j<3;++j)
                require_chart(i==j || a.linear[i]*b.linear[j]==0,"Mixed graph coordinates");
            result.linear[i]=a.constant*b.linear[i]+b.constant*a.linear[i];
            result.square[i]=a.linear[i]*b.linear[i];
        }
    }
    return result;
}

struct GraphProof {
    Form equation,profile;
    SourceId source;
    std::array<Rational,3> lower{},upper{};
};

inline GraphProof graph_proof(const Definition& checked,const SourceId& source)
{
    const auto found=checked.functions.find(source.value);
    require_chart(found!=checked.functions.end(),"Graph source lacks a retained root");
    const auto root=checked.roots.at(found->second);
    // Operands precede their user in the checked DAG. Walk the closure in
    // descending order, then reduce it in ascending order. Unused preceding
    // definitions cost no slots and cannot change admission of this chart.
    std::map<std::size_t,Form> terms;
    terms.try_emplace(root);
    for(auto it=terms.end();it!=terms.begin();){
        const auto& node=checked.nodes.at((--it)->first);
        if (node.op==Op::Number || node.op==Op::Coordinate || node.op==Op::Pi) continue;
        terms.try_emplace(node.a);
        if (node.op==Op::Add || node.op==Op::Subtract || node.op==Op::Multiply ||
            node.op==Op::Divide || node.op==Op::Power) terms.try_emplace(node.b);
        require_chart(terms.size()<=4096,"Height certificate dependency budget");
    }
    std::optional<Form> exponential;
    for(auto& [i,value]:terms){
        const auto& node=checked.nodes[i];
        switch (node.op) {
        case Op::Number: value.constant=original_rational(node.token,4096); break;
        case Op::Coordinate: value.linear.at(node.coordinate)=1; break;
        case Op::Reference: value=terms.at(node.a); break;
        case Op::Negate: value.accumulate(terms.at(node.a),-1); break;
        case Op::Add: case Op::Subtract:
            value=terms.at(node.a);
            value.accumulate(terms.at(node.b),node.op==Op::Add?1:-1);
            break;
        case Op::Multiply: value=multiply(terms.at(node.a),terms.at(node.b)); break;
        case Op::Power:
            require_chart(terms.at(node.b).scalar() && terms.at(node.b).constant==2,
                          "Unsupported graph power");
            value=multiply(terms.at(node.a),terms.at(node.a));
            break;
        case Op::Divide:
            require_chart(terms.at(node.b).scalar() && terms.at(node.b).constant!=0,
                          "Graph requires a constant nonzero divisor");
            value.accumulate(terms.at(node.a),Rational(1)/terms.at(node.b).constant);
            break;
        case Op::Exp:
            require_chart(!exponential && terms.at(node.a).amplitude==0,
                          "Multiple independent height laws");
            exponential=terms.at(node.a);
            value.amplitude=1;
            break;
        default: throw Unsupported{};
        }
        value.check_size();
    }
    const Form& equation=terms.at(root);
    require_chart(exponential && equation.amplitude!=0,"No certified exponential height law");
    return {equation,*exponential,source};
}


// Optional, finite-size proof captured before the immutable mother is published.
// No fallback to the source DAG is available during moment preparation.
inline void retain(MotherGeometryContext& owner){
    const SourceId* source=nullptr;
    for(const auto& face:owner.faces)if(face.source_zero){
        if(source||face.children.empty())return;
        for(const auto id:face.children){
            const auto* piece=owner.source_faces.at(id).cell_root();
            if(!piece||(source&&piece->gradient_source()!=*source))return;
            source=&piece->gradient_source();
        }
    }
    if(!source)return;
    try{
        auto proof=graph_proof(SupportAccess::definition(owner.definition),*source);
        for(int i=0;i<3;++i){
            proof.lower[i]=original_rational(owner.root.lower[i],4096);
            proof.upper[i]=original_rational(owner.root.upper[i],4096);
        }
        owner.height_profile=std::make_shared<const GraphProof>(std::move(proof));
    }catch(const Unsupported&){
        return;
    }catch(const Failure& e){
        if(e.diagnostic.code!="LINE_COEFFICIENT_BUDGET"&&e.diagnostic.code!="LINE_NUMBER")throw;
    }
}
} // namespace algoplasma::geometry::implicit::detail::height_profile

// 2026-12-25 17:02 +0800 | Kunpeng Zhong | create (Codex-assisted)
