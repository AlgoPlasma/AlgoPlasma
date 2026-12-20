// SPDX-License-Identifier: GPL-3.0-only
#include "cylindrical_channel_proof.hpp"
#include "cylindrical_aligned_detail.hpp"
#include "cylindrical_numeric_detail.hpp"
#include "implicit_logic_detail.hpp"
#include "planar_affine_detail.hpp"
#include <algorithm>

namespace algoplasma::geometry::implicit::detail {
namespace {
constexpr std::size_t coefficient_bits=4096;
constexpr std::size_t maximum_jet_candidates=32;
Rational add(const Rational& a,const Rational& b){return affine_add(a,b,coefficient_bits);}
Rational mul(const Rational& a,const Rational& b){return affine_mul(a,b,coefficient_bits);}
Rational div(const Rational& a,const Rational& b){return affine_div(a,b,coefficient_bits);}
int rational_sign(const Rational& a){return mpq_sgn(a.get_mp());}
struct Affine {
    CylindricalRZPoint slopes{};
    Rational offset=0;
    bool constant()const{return slopes[0]==0&&slopes[1]==0;}
    Rational value(const CylindricalRZPoint& p)const{
        return add(add(mul(slopes[0],p[0]),mul(slopes[1],p[1])),offset);
    }
};
enum class ScalarOp { Affine,RadialSquare,Transform,Product,Abs,Min,Max };
struct ScalarNode {
    ScalarOp op;
    std::size_t original,a=0,b=0;
    Affine affine;
    Rational scale=1;
};
enum class SignOp { Constant,Threshold,Negate,Product,Min,Max };
struct SignNode {
    SignOp op;
    std::size_t a=0,b=0;
    int multiplier=1;
    Rational knot=0;
};
Rational radial_square_derivative(const ScalarNode& s,const Rational& radius){
    return mul(mul(2,s.scale),radius);
}
Rational radial_square_value(const ScalarNode& s,const Rational& radius){
    return add(mul(s.scale,mul(radius,radius)),s.affine.offset);
}
struct RuleSource {
    SourceId id;
    std::size_t scalar,condition;
};
}

struct CylindricalRZProgram {
    CylindricalRZPoint lower,upper;
    std::vector<ScalarNode> scalars;
    std::vector<SignNode> signs;
    std::vector<RuleSource> sources;
    std::map<std::pair<std::size_t,Rational>,std::size_t> comparisons;
};

namespace {
[[noreturn]] void relay(const Diagnostic& d){fail(d.code,d.message,d.location);}
class Compiler {
public:
    Compiler(const Definition& ast,const CylindricalRZPoint& lower,const CylindricalRZPoint& upper,
        const CylindricalGrid* host):ast(ast),host(host){
        charge_record(ast.nodes.size()+1);
        scalar_ids.resize(ast.nodes.size());
        program=std::make_shared<CylindricalRZProgram>();
        program->lower=lower;program->upper=upper;
    }
    void add_source(const SourceId& id,const CylindricalAlignedLaw* law=nullptr){
        const auto root=ast.roots.at(ast.functions.at(id.value));
        const auto scalar=law?append({ScalarOp::RadialSquare,root,0,0,{{},law->intercept},law->slope}):lower(root);
        const auto condition=compare_to(scalar,0);
        charge_record();
        program->sources.push_back({id,scalar,condition});
    }
    std::shared_ptr<CylindricalRZProgram> program;
    std::array<std::vector<Rational>,2> knots;
private:
    const Definition& ast;
    const CylindricalGrid* host;
    std::vector<std::optional<std::size_t>> scalar_ids;

    [[noreturn]] void unsupported(const Node& n,const char* reason)const{
        fail("CYLINDRICAL_RZ_EXPRESSION",reason,n.location);
    }
    std::size_t unreferenced(std::size_t i)const{
        while(ast.nodes[i].op==Op::Reference){charge_node();i=ast.nodes[i].a;}
        return i;
    }
    int cartesian_coordinate(std::size_t i)const{
        const auto& n=ast.nodes[unreferenced(i)];
        return n.op==Op::Coordinate?n.coordinate:-1;
    }
    int cartesian_square(std::size_t i)const{
        const auto& n=ast.nodes[unreferenced(i)];
        if(n.op!=Op::Multiply&&n.op!=Op::Power)return -1;
        const int coordinate=cartesian_coordinate(n.a);
        if(coordinate<0||coordinate>1)return -1;
        if(n.op==Op::Multiply)return cartesian_coordinate(n.b)==coordinate?coordinate:-1;
        const auto& exponent=ast.nodes[unreferenced(n.b)];
        if(exponent.op==Op::Number&&original_rational(exponent.token,coefficient_bits)==2)
            return coordinate;
        return -1;
    }
    bool is_cartesian_radius(const Node& outer)const{
        if(ast.input.coordinates!=Coordinates::XYZ||outer.op!=Op::Sqrt)return false;
        const auto& sum=ast.nodes[unreferenced(outer.a)];
        if(sum.op!=Op::Add)return false;
        const int a=cartesian_square(sum.a),b=cartesian_square(sum.b);
        return a>=0&&b>=0&&a!=b;
    }
    std::optional<Rational> constant(std::size_t i)const{
        const auto& s=program->scalars[i];
        if(s.op==ScalarOp::Affine&&s.affine.constant())return s.affine.offset;
        return std::nullopt;
    }
    std::size_t append(ScalarNode s){
        charge_record();
        program->scalars.push_back(std::move(s));
        return program->scalars.size()-1;
    }
    std::size_t affine(std::size_t i,Affine a){
        return append({ScalarOp::Affine,i,0,0,std::move(a)});
    }
    std::size_t transform(std::size_t i,std::size_t a,const Rational& scale,const Rational& offset){
        const auto& child=program->scalars[a];
        if(scale==0)return affine(i,{{},offset}); // The original operand was already certified.
        if(child.op==ScalarOp::Affine){
            return affine(i,{{mul(child.affine.slopes[0],scale),mul(child.affine.slopes[1],scale)},
                add(mul(child.affine.offset,scale),offset)});
        }
        return append({ScalarOp::Transform,i,a,0,{{},offset},scale});
    }
    std::size_t binary(std::size_t i,const Node& n,std::size_t a,std::size_t b){
        const auto va=constant(a),vb=constant(b);
        switch(n.op){
        case Op::Add:case Op::Subtract:{
            const Rational factor=n.op==Op::Add?1:-1;
            const auto& first=program->scalars[a];
            const auto& second=program->scalars[b];
            if(first.op==ScalarOp::Affine&&second.op==ScalarOp::Affine){
                const auto& l=first.affine;const auto& r=second.affine;
                return affine(i,{{add(l.slopes[0],mul(factor,r.slopes[0])),
                    add(l.slopes[1],mul(factor,r.slopes[1]))},add(l.offset,mul(factor,r.offset))});
            }
            if(va)return transform(i,b,factor,*va);
            if(vb)return transform(i,a,1,mul(factor,*vb));
            break;
        }
        case Op::Multiply:
            if(va)return transform(i,b,*va,0);
            if(vb)return transform(i,a,*vb,0);
            return append({ScalarOp::Product,i,a,b,{}});
        case Op::Divide:
            if(vb&&*vb!=0)return transform(i,a,div(1,*vb),0);
            unsupported(n,"RZ division requires a proved nonzero constant denominator over the original domain");
        case Op::Power:
            if(vb&&ast.nodes[n.b].constant){
                if(*vb==0)return affine(i,{{},1});
                if(*vb==1)return a;
                if(*vb==2){
                    if(va)return affine(i,{{},mul(*va,*va)});
                    return append({ScalarOp::Product,i,a,a,{}});
                }
            }
            break;
        case Op::Min:case Op::Max:
            if(va&&vb)return affine(i,{{},n.op==Op::Min?std::min(*va,*vb):std::max(*va,*vb)});
            return append({n.op==Op::Min?ScalarOp::Min:ScalarOp::Max,i,a,b,{}});
        default:break;
        }
        unsupported(n,"original RZ expression is outside the proved threshold operations");
    }
    std::size_t lower(std::size_t i){
        charge_node();
        if(scalar_ids[i])return *scalar_ids[i];
        const auto result=lower_node(i);
        scalar_ids[i]=result;
        return result;
    }
    std::size_t lower_node(std::size_t i){
        const auto& n=ast.nodes[i];
        if(n.op==Op::Number)return affine(i,{{},original_rational(n.token,coefficient_bits)});
        if(is_cartesian_radius(n))return affine(i,{{1,0},0});
        switch(n.op){
        case Op::Coordinate:
            if(n.coordinate==2)return affine(i,{{0,1},0});
            if(n.coordinate==0&&cylindrical_coordinates(ast.input.coordinates))return affine(i,{{1,0},0});
            unsupported(n,"coordinate is not proved axisymmetric in the original RZ domain");
        case Op::Reference:return lower(n.a);
        case Op::Negate:return transform(i,lower(n.a),-1,0);
        case Op::Abs:{
            const auto a=lower(n.a);
            const auto value=constant(a);
            if(value)return affine(i,{{},*value<0?-*value:*value});
            return append({ScalarOp::Abs,i,a,0,{}});
        }
        case Op::Add:case Op::Subtract:case Op::Multiply:case Op::Divide:
        case Op::Min:case Op::Max:case Op::Power:{
            const auto a=lower(n.a),b=lower(n.b);
            return binary(i,n,a,b);
        }
        default:unsupported(n,"original operation has no proved axisymmetric RZ domain");
        }
    }
    std::size_t append(SignNode s){
        charge_record();
        program->signs.push_back(std::move(s));
        return program->signs.size()-1;
    }
    std::size_t ensure_positive(std::size_t condition,int multiplier){
        return multiplier<0?append({SignOp::Negate,condition}):condition;
    }
    std::size_t compare_affine(const ScalarNode& s,const Rational& threshold){
        const auto& a=s.affine;
        if(a.constant())return append({SignOp::Constant,0,0,rational_sign(add(a.offset,-threshold))});
        if(a.slopes[0]!=0&&a.slopes[1]!=0){
            auto low=program->lower,high=program->upper;
            for(std::size_t i=0;i<2;++i)if(a.slopes[i]<0)std::swap(low[i],high[i]);
            if(a.value(low)>threshold)return append({SignOp::Constant,0,0,1});
            if(a.value(high)<threshold)return append({SignOp::Constant,0,0,-1});
            unsupported(ast.nodes[s.original],"an active affine threshold requires a single RZ axis");
        }
        const std::size_t axis=a.slopes[0]==0?1:0;
        const auto knot=div(add(threshold,-a.offset),a.slopes[axis]);
        const auto orientation=rational_sign(a.slopes[axis]);
        if(knot<program->lower[axis])return append({SignOp::Constant,0,0,orientation});
        if(knot>program->upper[axis])return append({SignOp::Constant,0,0,-orientation});
        charge_record();
        knots[axis].push_back(knot);
        return append({SignOp::Threshold,axis,0,orientation,knot});
    }
    std::size_t compare_radial_square(const ScalarNode& s,const Rational& threshold){
        const auto square=div(add(threshold,-s.affine.offset),s.scale);
        const int orientation=rational_sign(s.scale);
        const auto& lower=program->lower[0];
        const auto& upper=program->upper[0];
        charge_comparison();charge_comparison();
        if(square<mul(lower,lower))return append({SignOp::Constant,0,0,orientation});
        if(square>mul(upper,upper))return append({SignOp::Constant,0,0,-orientation});
        charge_node();
        auto root=cylindrical_exact_sqrt(square);
        if(!root){
            const auto& radii=host->radial_edges;
            const auto next=std::upper_bound(radii.begin(),radii.end(),square,[](const auto& square,const auto& radius){
                charge_comparison();
                return square<mul(radius,radius);
            });
            const auto offset=static_cast<std::int64_t>(next-radii.begin()-1);
            const auto& request=host->request;
            fail("CYLINDRICAL_RZ_RADIUS_EXACT","the original squared-radius zero in this host ring has no exact rational radius",
                request.id+"/"+request.version+"/ML"+std::to_string(request.layer.ml)+"/radial/"+
                std::to_string(request.first_cell[0]+offset)+"/"+ast.nodes[s.original].location);
        }
        charge_record();
        knots[0].push_back(*root);
        return append({SignOp::Threshold,0,0,orientation,std::move(*root)});
    }
    std::size_t compare_to(std::size_t i,const Rational& threshold){
        charge_node();
        const auto key=std::make_pair(i,threshold);
        const auto found=program->comparisons.find(key);
        if(found!=program->comparisons.end())return found->second;
        const auto result=compare_node(program->scalars[i],threshold);
        charge_record();
        program->comparisons.emplace(key,result);
        return result;
    }
    std::size_t compare_node(const ScalarNode& s,const Rational& threshold){
        switch(s.op){
        case ScalarOp::Affine:return compare_affine(s,threshold);
        case ScalarOp::RadialSquare:return compare_radial_square(s,threshold);
        case ScalarOp::Transform:
            return ensure_positive(compare_to(s.a,div(add(threshold,-s.affine.offset),s.scale)),rational_sign(s.scale));
        case ScalarOp::Abs:{
            if(threshold<0)return append({SignOp::Constant,0,0,1});
            const auto a=compare_to(s.a,threshold);
            const auto b=ensure_positive(compare_to(s.a,-threshold),-1);
            return append({SignOp::Max,a,b});
        }
        case ScalarOp::Product:{
            if(threshold!=0)unsupported(ast.nodes[s.original],"a nonconstant product is proved only for comparison to zero");
            const auto a=compare_to(s.a,0),b=compare_to(s.b,0);
            return append({SignOp::Product,a,b});
        }
        case ScalarOp::Min:case ScalarOp::Max:{
            const auto a=compare_to(s.a,threshold),b=compare_to(s.b,threshold);
            return append({s.op==ScalarOp::Min?SignOp::Min:SignOp::Max,a,b});
        }
        }
        unsupported(ast.nodes[s.original],"unknown RZ threshold operation");
    }
};

void check_point(const CylindricalRZProgram& program,const CylindricalRZPoint& p){
    charge_location();
    for(std::size_t i=0;i<2;++i){
        if(p[i]<program.lower[i]||p[i]>program.upper[i])
            fail("CYLINDRICAL_RZ_POINT","point lies outside the proved RZ domain",i==0?"radius":"height");
    }
}
std::vector<int> evaluate_signs(const CylindricalRZProgram& program,const CylindricalRZPoint& p){
    charge_record(program.signs.size());
    std::vector<int> values;
    values.reserve(program.signs.size());
    for(const auto& s:program.signs){
        charge_node();
        switch(s.op){
        case SignOp::Constant:values.push_back(s.multiplier);break;
        case SignOp::Threshold:{
            charge_comparison();
            const int order=mpq_cmp(p[s.a].get_mp(),s.knot.get_mp());
            values.push_back(s.multiplier*((order>0)-(order<0)));
            break;
        }
        case SignOp::Negate:values.push_back(-values[s.a]);break;
        case SignOp::Product:values.push_back(values[s.a]*values[s.b]);break;
        case SignOp::Min:values.push_back(std::min(values[s.a],values[s.b]));break;
        case SignOp::Max:values.push_back(std::max(values[s.a],values[s.b]));break;
        }
    }
    return values;
}

const RuleSource& source_root(const CylindricalRZProgram& program,const SourceId& source){
    const auto& roots=program.sources;
    const auto found=std::find_if(roots.begin(),roots.end(),[&](const auto& root){charge_node();return root.id==source;});
    if(found==roots.end())fail("CYLINDRICAL_RZ_SOURCE","source is outside the proved RZ material rules",source.value);
    return *found;
}

class RegularFacet {
public:
    RegularFacet(const CylindricalRZProgram& program,const std::vector<int>& signs,const CylindricalRZPoint& point,std::size_t axis)
        :program(program),signs(signs),point(point),axis(axis){}
    // The partition fixes the sign of every scalar comparison used by this
    // recursion on the entire open facet. Min/Max ties compare the signs of
    // directional derivatives from the same normal-side approach. Signs
    // suffice to know whether the selected first-order term is strictly
    // nonzero, without freely combining unrelated original branches.
    template<class Number,class Coefficient,class Nonzero>
    Number first_order(std::size_t i,const Rational& threshold,int approach,const Coefficient& coefficient,
                       const Nonzero& nonzero)const{
        charge_node();
        const auto& s=program.scalars[i];
        const auto next=[&](std::size_t child,const Rational& value){
            return first_order<Number>(child,value,approach,coefficient,nonzero);
        };
        const auto multiply=[](const Number& a,const Number& b){
            if constexpr(std::is_same_v<Number,int>)return a*b;
            else return mul(a,b);
        };
        switch(s.op){
        case ScalarOp::Affine:
            return approach*coefficient(s.affine.slopes[axis]);
        case ScalarOp::RadialSquare:
            return axis==0?approach*coefficient(radial_square_derivative(s,point[0])):Number(0);
        case ScalarOp::Transform:
            return multiply(coefficient(s.scale),next(s.a,div(add(threshold,-s.affine.offset),s.scale)));
        case ScalarOp::Abs:{
            if(threshold==0){
                const auto a=next(s.a,0);
                return a<0?-a:a;
            }
            return sign_of(s.a,threshold)==0?next(s.a,threshold):-next(s.a,-threshold);
        }
        case ScalarOp::Product:{
            const auto sa=sign_of(s.a,0),sb=sign_of(s.b,0);
            if(sa==0&&sb!=0)return multiply(nonzero(s.b,sb),next(s.a,0));
            if(sb==0&&sa!=0)return multiply(nonzero(s.a,sa),next(s.b,0));
            return 0;
        }
        case ScalarOp::Min:case ScalarOp::Max:{
            const auto sa=sign_of(s.a,threshold),sb=sign_of(s.b,threshold);
            if(sa!=0)return next(s.b,threshold);
            if(sb!=0)return next(s.a,threshold);
            const auto a=next(s.a,threshold),b=next(s.b,threshold);
            return s.op==ScalarOp::Min?std::min(a,b):std::max(a,b);
        }
        }
        return 0;
    }
private:
    const CylindricalRZProgram& program;
    const std::vector<int>& signs;
    const CylindricalRZPoint& point;
    std::size_t axis;
    int sign_of(std::size_t i,const Rational& threshold)const{
        charge_comparison();
        return signs.at(program.comparisons.at({i,cylindrical_rational_value(threshold)}));
    }
};

class JetEvaluator {
public:
    JetEvaluator(const Definition& ast,const CylindricalRZProgram& program,const CylindricalRZPoint& point)
        :ast(ast),program(program),point(point){
        charge_record(program.scalars.size());
        jets.resize(program.scalars.size());
    }
    const CylindricalRZJet& get(std::size_t i){
        charge_node();
        if(!jets[i])jets[i]=evaluate(program.scalars[i]);
        return *jets[i];
    }
private:
    const Definition& ast;
    const CylindricalRZProgram& program;
    const CylindricalRZPoint& point;
    std::vector<std::optional<CylindricalRZJet>> jets;

    void reserve_candidate(const CylindricalRZJet& out,std::size_t original,std::size_t record_count)const{
        if(out.derivatives.size()>=maximum_jet_candidates)
            fail("CYLINDRICAL_RZ_BRANCH_LIMIT","too many original RZ derivative candidates",ast.nodes[original].location);
        charge_record(1+record_count);
    }
    void append(CylindricalRZJet& out,const CylindricalRZJet& in,const Rational& scale,
                const ScalarNode& owner,std::optional<CylindricalRZBranch> branch={})const{
        for(const auto& derivative:in.derivatives){
            reserve_candidate(out,owner.original,derivative.original_branches.size()+branch.has_value());
            auto branches=derivative.original_branches;
            if(branch)branches.push_back(*branch);
            out.derivatives.push_back({{mul(derivative.gradient[0],scale),mul(derivative.gradient[1],scale)},std::move(branches)});
        }
    }
    CylindricalRZJet product(const CylindricalRZJet& a,const CylindricalRZJet& b,const ScalarNode& s)const{
        CylindricalRZJet out{mul(a.value,b.value),{}};
        if(a.value==0&&b.value==0){
            reserve_candidate(out,s.original,0);
            out.derivatives.push_back({{},{}});
        }else if(a.value==0){
            append(out,a,b.value,s);
        }else if(b.value==0){
            append(out,b,a.value,s);
        }else if(s.a==s.b){
            append(out,a,mul(2,a.value),s);
        }else{
            for(const auto& first:a.derivatives)for(const auto& second:b.derivatives){
                reserve_candidate(out,s.original,first.original_branches.size()+second.original_branches.size());
                auto branches=first.original_branches;
                branches.insert(branches.end(),second.original_branches.begin(),second.original_branches.end());
                out.derivatives.push_back({{add(mul(b.value,first.gradient[0]),mul(a.value,second.gradient[0])),
                    add(mul(b.value,first.gradient[1]),mul(a.value,second.gradient[1]))},std::move(branches)});
            }
        }
        return out;
    }
    CylindricalRZJet evaluate(const ScalarNode& s){
        if(s.op==ScalarOp::Affine){
            charge_record();
            const CylindricalRZPoint slopes{cylindrical_rational_value(s.affine.slopes[0]),cylindrical_rational_value(s.affine.slopes[1])};
            return {s.affine.value(point),{{slopes,{}}}};
        }
        if(s.op==ScalarOp::RadialSquare){
            charge_record();
            return {radial_square_value(s,point[0]),{{{radial_square_derivative(s,point[0]),Rational(0)},{}}}};
        }
        const auto& a=get(s.a);
        const auto& original=ast.nodes[s.original];
        if(s.op==ScalarOp::Transform){
            CylindricalRZJet out{add(mul(a.value,s.scale),s.affine.offset),{}};
            append(out,a,s.scale,s);
            return out;
        }
        if(s.op==ScalarOp::Abs){
            CylindricalRZJet out{a.value<0?-a.value:a.value,{}};
            if(a.value>=0)append(out,a,1,s,CylindricalRZBranch{s.original,original.a,1});
            if(a.value<=0)append(out,a,-1,s,CylindricalRZBranch{s.original,original.a,-1});
            return out;
        }
        const auto& b=get(s.b);
        if(s.op==ScalarOp::Product)return product(a,b,s);
        charge_comparison();
        const bool use_a=s.op==ScalarOp::Min?a.value<=b.value:a.value>=b.value;
        const bool use_b=s.op==ScalarOp::Min?b.value<=a.value:b.value>=a.value;
        CylindricalRZJet out{use_a?a.value:b.value,{}};
        if(use_a)append(out,a,1,s,CylindricalRZBranch{s.original,original.a,1});
        if(use_b)append(out,b,1,s,CylindricalRZBranch{s.original,original.b,1});
        return out;
    }
};

class ScalarValues {
public:
    ScalarValues(const CylindricalRZProgram& program,const CylindricalRZPoint& point)
        :program(program),point(point){
        charge_record(program.scalars.size());
        evaluated.resize(program.scalars.size());
    }
    const Rational& get(std::size_t i){
        charge_node();
        if(!evaluated[i])evaluated[i]=evaluate(program.scalars[i]);
        return *evaluated[i];
    }
private:
    const CylindricalRZProgram& program;
    const CylindricalRZPoint& point;
    std::vector<std::optional<Rational>> evaluated;
    Rational evaluate(const ScalarNode& s){
        if(s.op==ScalarOp::Affine)return s.affine.value(point);
        if(s.op==ScalarOp::RadialSquare)return radial_square_value(s,point[0]);
        const auto& a=get(s.a);
        if(s.op==ScalarOp::Transform)return add(mul(a,s.scale),s.affine.offset);
        if(s.op==ScalarOp::Abs)return a<0?-a:a;
        const auto& b=get(s.b);
        if(s.op==ScalarOp::Product)return mul(a,b);
        charge_comparison();
        return s.op==ScalarOp::Min?std::min(a,b):std::max(a,b);
    }
};
}

Result<CylindricalRZProof> prove_cylindrical_rz_with_work(const CheckedDefinition& definition,
    const CylindricalRZPoint& lower,const CylindricalRZPoint& upper,AnalysisWork& work,const CylindricalGrid* radial_square_host,
    CylindricalCapProbe* cap_probe){
    if(cap_probe)cap_probe->possible=false;
    try{
        AnalysisScope scope(work);
        if(work.failure)relay(*work.failure);
        if(lower[0]<0||lower[0]>=upper[0]||lower[1]>=upper[1])
            fail("CYLINDRICAL_RZ_DOMAIN","proof needs a finite positive-area RZ rectangle with nonnegative radius","cylindrical RZ domain");
        auto relevant=rule_sources_with_work(definition,work);
        if(!relevant)relay(relevant.diagnostics.front());
        if(!relevant.value->complete)relay(relevant.value->diagnostics.front());
        const auto& sources=relevant.value->sources;
        using Laws=std::vector<std::optional<CylindricalAlignedLaw>>;
        const auto compile=[&](const Laws& laws){
            Compiler compiler(SupportAccess::definition(definition),lower,upper,radial_square_host);
            for(std::size_t i=0;i<sources.size();++i)
                compiler.add_source(sources[i],i<laws.size()&&laws[i]?&*laws[i]:nullptr);
            for(auto& knots:compiler.knots){
                std::sort(knots.begin(),knots.end(),[](const auto& a,const auto& b){charge_comparison();return a<b;});
                knots.erase(std::unique(knots.begin(),knots.end(),[](const auto& a,const auto& b){charge_comparison();return a==b;}),knots.end());
            }
            return CylindricalRZProof{definition,std::move(compiler.knots),std::move(compiler.program)};
        };
        try{
            return success(compile({}));
        }catch(const Failure& e){
            if(!radial_square_host||work.failure||e.diagnostic.code!="CYLINDRICAL_RZ_EXPRESSION")throw;
            // A fresh compiler keeps any partially lowered conditions out of
            // the certified threshold partition. Both attempts use this ledger.
            charge_record(sources.size());
            Laws laws(sources.size());
            bool admits=false;
            for(std::size_t i=0;i<sources.size();++i){
                const auto proved=cylindrical_aligned_law_with_work(definition,sources[i],work,
                    sources.size()==1?cap_probe:nullptr);
                if(!proved)relay(proved.diagnostics.front());
                if(*proved.value&&(*proved.value)->variable==CylindricalAlignedVariable::RadiusSquared){
                    laws[i]=*proved.value;
                    admits=true;
                }
            }
            if(!admits)throw;
            return success(compile(laws));
        }
    }catch(const Failure& e){return failure<CylindricalRZProof>(e);}
}

Result<CylindricalRZPointEvidence> cylindrical_rz_point_with_work(const CylindricalRZProof& proof,
    const CylindricalRZPoint& point,AnalysisWork& work){
    try{
        AnalysisScope scope(work);
        if(work.failure)relay(*work.failure);
        check_point(*proof.program,point);
        charge_evaluation();
        const auto signs=evaluate_signs(*proof.program,point);
        const auto& sources=proof.program->sources;
        charge_record(sources.size());
        std::vector<SourceEvidence> evidence;
        evidence.reserve(sources.size());
        for(const auto& source:sources){
            const auto sign=signs[source.condition];
            evidence.push_back({source.id,sign==0?Sign::Zero:sign<0?Sign::Negative:Sign::Positive,Domain::Valid,{}});
        }
        auto material=interpret_with_work(proof.definition,evidence,work);
        if(!material)relay(material.diagnostics.front());
        if(!material.value->complete)relay(material.value->query.diagnostics.front());
        return success(CylindricalRZPointEvidence{std::move(evidence),std::move(material.value->query)});
    }catch(const Failure& e){return failure<CylindricalRZPointEvidence>(e);}
}

Result<CylindricalRZJet> cylindrical_rz_jet_with_work(const CylindricalRZProof& proof,const SourceId& source,
    const CylindricalRZPoint& point,AnalysisWork& work){
    try{
        AnalysisScope scope(work);
        if(work.failure)relay(*work.failure);
        check_point(*proof.program,point);
        charge_evaluation();
        const auto& root=source_root(*proof.program,source);
        JetEvaluator evaluator(SupportAccess::definition(proof.definition),*proof.program,point);
        return success(evaluator.get(root.scalar));
    }catch(const Failure& e){return failure<CylindricalRZJet>(e);}
}

Result<bool> cylindrical_rz_regular_facet_with_work(const CylindricalRZProof& proof,const SourceId& source,
    const CylindricalRZPoint& point,std::size_t axis,int orientation,AnalysisWork& work){
    try{
        AnalysisScope scope(work);
        if(work.failure)relay(*work.failure);
        check_point(*proof.program,point);
        charge_evaluation();
        if(axis>1||(orientation!=1&&orientation!=-1))
            fail("CYLINDRICAL_RZ_FACET","invalid RZ facet orientation",source.value);
        const auto& root=source_root(*proof.program,source);
        const auto signs=evaluate_signs(*proof.program,point);
        const RegularFacet facet(*proof.program,signs,point,axis);
        const auto factor=[](std::size_t,int sign){return sign;};
        return success(signs[root.condition]==0&&facet.first_order<int>(root.scalar,0,-1,rational_sign,factor)==-orientation&&
            facet.first_order<int>(root.scalar,0,1,rational_sign,factor)==orientation);
    }catch(const Failure& e){return failure<bool>(e);}
}

Result<std::array<Rational,2>> cylindrical_rz_axis_limits_with_work(const CylindricalRZProof& proof,const SourceId& source,
    const CylindricalRZPoint& point,const CylindricalRZPoint& witness,std::size_t axis,AnalysisWork& work){
    try{
        AnalysisScope scope(work);
        if(work.failure)relay(*work.failure);
        check_point(*proof.program,point);
        check_point(*proof.program,witness);
        charge_evaluation();
        if(axis>1)fail("CYLINDRICAL_RZ_FACET","invalid RZ derivative axis",source.value);
        const auto& root=source_root(*proof.program,source);
        const auto signs=evaluate_signs(*proof.program,witness);
        if(signs[root.condition]!=0||point[axis]!=witness[axis])
            fail("CYLINDRICAL_RZ_FACET","source limit witness must belong to the same true finite RZ facet",source.value);
        const RegularFacet facet(*proof.program,signs,point,axis);
        ScalarValues values(*proof.program,point);
        const auto coefficient=[](const Rational& value){return cylindrical_rational_value(value);};
        const auto factor=[&](std::size_t i,int){return values.get(i);};
        return success(std::array<Rational,2>{-facet.first_order<Rational>(root.scalar,0,-1,coefficient,factor),
            facet.first_order<Rational>(root.scalar,0,1,coefficient,factor)});
    }catch(const Failure& e){return failure<std::array<Rational,2>>(e);}
}
}

// 2026-12-02 23:41 +08:00 | Kunpeng Zhong | create (Codex-assisted)

// 2026-12-02 23:45 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 23:57 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 00:03 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 22:11 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 17:37 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-16 17:19 +0800 | Kunpeng Zhong | edit (Codex-assisted)
