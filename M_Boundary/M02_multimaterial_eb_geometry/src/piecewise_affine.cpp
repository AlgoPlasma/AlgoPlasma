// SPDX-License-Identifier: GPL-3.0-only
#include "piecewise_affine_detail.hpp"
#include "piecewise_envelope.hpp"
#include "planar_affine_detail.hpp"
#include "cartesian_cell_detail.hpp"
#include <algorithm>
#include <limits>
namespace algoplasma::geometry::implicit::detail {
struct PiecewiseAffineData {
    CheckedDefinition definition;PiecewiseAffineRequest request;std::size_t root;
    std::array<std::string,3> lower,upper;
    std::vector<PiecewiseAffineCandidate> candidates;
    PiecewiseAffineStatistics statistics;
    int envelope;
};
const CheckedDefinition& PiecewiseAffineRef::definition()const noexcept{return data_->definition;}
const SourceId& PiecewiseAffineRef::source()const noexcept{return data_->request.source;}
std::size_t PiecewiseAffineRef::root_node()const noexcept{return data_->root;}
const std::array<std::string,3>& PiecewiseAffineRef::lower()const noexcept{return data_->lower;}
const std::array<std::string,3>& PiecewiseAffineRef::upper()const noexcept{return data_->upper;}
const PiecewiseAffineLimits& PiecewiseAffineRef::limits()const noexcept{return data_->request.limits;}
const std::vector<PiecewiseAffineCandidate>& PiecewiseAffineRef::candidates()const noexcept{return data_->candidates;}
const PiecewiseAffineStatistics& PiecewiseAffineRef::statistics()const noexcept{return data_->statistics;}
namespace {
using Coeff=std::array<Rational,4>;
struct Need {Diagnostic diagnostic;};
Rational canonical_rational(const std::string& token,std::size_t bits){
    // Internal canonical values are not original SI decimal tokens. Bound the
    // allocation by derived bits before GMP parsing, then check actual bits.
    // bits/3+2 safely exceeds the decimal digits of any bits-bit integer.
    const auto slash=token.find('/');const auto digits=bits/3+2;
    auto integer=[&](std::size_t begin,std::size_t end){
        if(begin<end&&(token[begin]=='-'||token[begin]=='+'))++begin;
        if(begin==end||end-begin>digits)return false;
        for(auto i=begin;i<end;++i)if(token[i]<'0'||token[i]>'9')return false;
        return true;
    };
    if(token.size()>2*digits+3||!integer(0,slash==std::string::npos?token.size():slash)||
       (slash!=std::string::npos&&(!integer(slash+1,token.size())||token.find('/',slash+1)!=std::string::npos)))
        fail("PWA_CANONICAL_NUMBER","canonical rational exceeds bounded integer syntax or digit limit","piecewise affine query");
    charge_record();Rational out;
    if(mpq_set_str(out.get_mp(),token.c_str(),10)!=0||mpz_sgn(mpq_denref(out.get_mp()))==0)
        fail("PWA_CANONICAL_NUMBER","canonical rational has invalid syntax or zero denominator","piecewise affine query");
    if(affine_bits(out)>bits)fail("PWA_COEFFICIENT_BITS","canonical rational exceeds its actual bit allowance","piecewise affine query");
    mpq_canonicalize(out.get_mp());
    return out;
}
void gate(AnalysisWork& w){
    if(w.failure)fail(w.failure->code,w.failure->message,w.failure->location);
    if(w.shared)(void)remaining_resource(w,AnalysisResource::Nodes);
}
void latch(AnalysisWork& w,const Diagnostic& d){if(!w.failure)w.failure=d;}
void room(std::size_t current,std::size_t extra,std::size_t maximum,const char* code){
    if(current>maximum||extra>maximum-current)fail(code,"piecewise affine structural limit exceeded before allocation","piecewise affine");
}
std::size_t product_size(std::size_t a,std::size_t c,std::size_t cap){
    if(c&&a>cap/c)fail("PWA_CANDIDATE_LIMIT","candidate product exceeds the bound before multiplication or allocation","piecewise affine");
    return a*c;
}
Affine3Coefficients saved(const Coeff& a){
    Affine3Coefficients out;charge_record(4);for(int i=0;i<4;++i)out[i]=text(a[i]);return out;
}
Coeff read(const Affine3Coefficients& a,std::size_t bits){
    Coeff out;charge_record(4);for(int i=0;i<4;++i){charge_node();out[i]=canonical_rational(a[i],bits);}return out;
}
Coeff add(const Coeff& a,const Coeff& c,int sign,std::size_t bits){
    Coeff out;charge_record(4);for(int i=0;i<4;++i){charge_node();out[i]=affine_add(a[i],sign>0?c[i]:-c[i],bits);}return out;
}
Coeff scale(const Coeff& a,const Rational& q,std::size_t bits){
    Coeff out;charge_record(4);for(int i=0;i<4;++i){charge_node();out[i]=affine_mul(a[i],q,bits);}return out;
}
Rational value(const Coeff& a,const std::array<Rational,3>& p,std::size_t bits){
    auto out=a[3];for(int i=0;i<3;++i){charge_node();out=affine_add(out,affine_mul(a[i],p[i],bits),bits);}return out;
}
struct Piece {
    Coeff coefficient;
    std::vector<PiecewiseConstraint> constraints;
    std::vector<PiecewiseChoice> choices;
    int envelope=0; // +1 upper, -1 lower, 0 no such certificate
};
}
std::size_t piecewise_affine_product_bound(std::size_t a,std::size_t c,std::size_t cap){
    charge_node();return product_size(a,c,cap);
}
class PiecewiseAffineBuilder {
public:
    PiecewiseAffineBuilder(const CheckedDefinition& d,const PiecewiseAffineRequest& r,AnalysisWork& w,
        std::array<std::string,3> lo,std::array<std::string,3> hi)
        :definition_(d),request_(r),work_(w),d_(SupportAccess::definition(d)),
         lower_(std::move(lo)),upper_(std::move(hi)){
        statistics_.ast_nodes=d_.nodes.size();
    }
    static int envelope(const PiecewiseAffineRef& ref)noexcept{return ref.data_->envelope;}
    PiecewiseAffineRef run(std::size_t root){
        std::vector<unsigned> path;auto compiled=node(root,path);
        std::vector<PiecewiseAffineCandidate> out;reserve(out,compiled.size());
        const auto sense=compiled.empty()?0:compiled.front().envelope;
        for(auto& p:compiled){
            charge_node();
            if(!retain(p))continue;
            charge_record();
            out.push_back({saved(p.coefficient),std::move(p.constraints),std::move(p.choices)});
        }
        if(out.empty())fail("PWA_COVERAGE_INVARIANT","closed box lost every affine candidate","piecewise affine");
        charge_record(3);auto data=std::make_shared<const PiecewiseAffineData>(PiecewiseAffineData{
            definition_,request_,root,std::move(lower_),std::move(upper_),std::move(out),statistics_,sense});
        return PiecewiseAffineRef(std::move(data));
    }
private:
    const CheckedDefinition& definition_;const PiecewiseAffineRequest& request_;AnalysisWork& work_;const Definition& d_;
    std::array<std::string,3> lower_,upper_;PiecewiseAffineStatistics statistics_;
    std::map<std::size_t,Rational> constants_;
    std::optional<std::array<std::array<Rational,3>,2>> box_;
    // A weak guard may disappear only if its most favourable vertex
    // violates it strictly. Keep all endpoint and whole-face ties.
    bool impossible(const Coeff& guard,bool less){
        if(!box_){
            box_.emplace();
            for(int i=0;i<3;++i){
                (*box_)[0][i]=canonical_rational(lower_[i],bits());
                (*box_)[1][i]=canonical_rational(upper_[i],bits());
            }
        }
        Rational extreme=guard[3];
        for(int i=0;i<3;++i){
            charge_node();charge_comparison();
            if(guard[i]==0)continue;
            const auto& x=(*box_)[(guard[i]<0)==less][i];
            if(affine_bits(guard[i])+affine_bits(x)+affine_bits(extreme)+2>bits())return false;
            extreme=affine_add(extreme,affine_mul(guard[i],x,bits()),bits());
        }
        charge_comparison();
        return less?extreme>0:extreme<0;
    }
    // Fourier-Motzkin projection of weak inequalities on this closed box.
    // A positive constant certifies infeasibility. Stop the optional proof
    // on growth or arithmetic limits and keep the original candidate.
    bool excludes(const std::vector<Coeff>& guards,std::size_t reverse){
        constexpr std::size_t limit=64;
        charge_record(5*(guards.size()+6));
        std::vector<Coeff> rows;
        rows.reserve(guards.size()+6);
        rows.insert(rows.end(),guards.begin(),guards.end());
        if(reverse<guards.size())for(auto& x:rows[reverse])x=-x;
        for(unsigned i=0;i<3;++i){
            Coeff a{},b{};
            a[i]=-1;a[3]=(*box_)[0][i];
            b[i]=1;b[3]=-(*box_)[1][i];
            rows.push_back(std::move(a));rows.push_back(std::move(b));
        }
        for(unsigned axis=0;axis<3;++axis){
            std::size_t p=0,n=0;
            for(const auto& r:rows){
                charge_node();charge_comparison();charge_comparison();
                p+=r[axis]>0;n+=r[axis]<0;
            }
            const auto size=rows.size()-p-n+p*n;
            if(size>limit)return false;
            charge_record(5*size);
            std::vector<Coeff> out;
            out.reserve(size);
            for(const auto& a:rows){
                charge_node();
                if(a[axis]==0)out.push_back(a);
                if(a[axis]<=0)continue;
                for(const auto& b:rows){
                    charge_node();
                    if(b[axis]>=0)continue;
                    Coeff c{};
                    bool constant=true;
                    for(unsigned i=axis+1;i<4;++i){
                        if(affine_bits(a[axis])+affine_bits(b[i])+affine_bits(b[axis])+affine_bits(a[i])+4>bits())
                            return false;
                        c[i]=affine_add(affine_mul(a[axis],b[i],bits()),affine_mul(-b[axis],a[i],bits()),bits());
                        if(i!=3&&c[i]!=0)constant=false;
                    }
                    if(constant){
                        charge_comparison();
                        if(c[3]>0)return true;
                    }else out.push_back(std::move(c));
                }
            }
            rows.swap(out);
        }
        return false;
    }
    bool retain(Piece& p){
        auto& constraints=p.constraints;
        if(!p.envelope||constraints.size()<3||constraints.size()>12||!box_)return true;
        std::vector<Coeff> guards;
        charge_record(5*constraints.size());
        guards.reserve(constraints.size());
        for(const auto& constraint:constraints){
            Coeff c;
            for(unsigned i=0;i<4;++i){
                c[i]=canonical_rational(constraint.coefficients[i],bits());
                if(constraint.relation==PiecewiseRelation::GreaterEqualZero)c[i]=-c[i];
            }
            guards.push_back(std::move(c));
        }
        if(excludes(guards,guards.size()))return false;
        // Test the closed opposite of each guard against the remaining
        // ones. Erase sequentially so two equivalent guards cannot each
        // rely on the other. Any possible equality retains both origins.
        for(std::size_t i=guards.size();i-->0;){
            if(!excludes(guards,i))continue;
            guards.erase(guards.begin()+i);
            constraints.erase(constraints.begin()+i);
        }
        return true;
    }
    // For max(A,B), where A and B are upper envelopes, a winning A_i
    // needs its own selection path and A_i >= B_j for every j. Choices
    // internal to a losing subtree cannot influence this occurrence.
    // The reversed inequalities prove the lower envelope in the same way.
    std::vector<Piece> merge(std::size_t id,const Node& n,const std::vector<unsigned>& path,
            const std::vector<Piece>& a,const std::vector<Piece>& b,int sense){
        std::vector<Piece> out;
        reserve(out,a.size()+b.size());
        for(unsigned alt=0;alt<2;++alt)for(const auto& p:alt?b:a){
            const auto& other=alt?a:b;
            Piece x;
            copy_piece(x,p,nullptr,other.size(),1);
            x.coefficient=p.coefficient;
            x.envelope=sense;
            const bool less=(sense<0)==(alt==0);
            const auto relation=less?PiecewiseRelation::LessEqualZero:PiecewiseRelation::GreaterEqualZero;
            bool active=true;
            for(const auto& q:other){
                charge_node();
                const auto g=alt?add(q.coefficient,p.coefficient,-1,bits()):add(p.coefficient,q.coefficient,-1,bits());
                if(impossible(g,less)){active=false;break;}
                charge_record(path.size());
                x.constraints.push_back({saved(g),relation,id,path});
                ++statistics_.constraints_created;
            }
            if(!active)continue;
            charge_record(path.size());charge_record(3);
            x.choices.push_back({id,alt?n.b:n.a,sense>0?"max":"min",n.location,1,alt,path});
            ++statistics_.choices_created;
            out.push_back(std::move(x));
        }
        return out;
    }
    std::size_t bits()const{return request_.limits.coefficient_bits;}
    template<class T>void reserve(std::vector<T>& v,std::size_t n){
        room(0,n,request_.limits.candidates,"PWA_CANDIDATE_LIMIT");charge_record(n);v.reserve(n);
        statistics_.peak_candidates=std::max(statistics_.peak_candidates,n);
    }
    [[noreturn]]void unsupported(const Node& n,const char* why){throw Need{{"PWA_EXPRESSION_UNSUPPORTED",why,n.location}};}
    void copy_piece(Piece& out,const Piece& a,const Piece* c=nullptr,std::size_t guards=0,std::size_t choices=0){
        const auto ng=a.constraints.size(),nc=c?c->constraints.size():0;
        room(ng,nc,request_.limits.constraints,"PWA_CONSTRAINT_LIMIT");room(ng+nc,guards,request_.limits.constraints,"PWA_CONSTRAINT_LIMIT");
        const auto na=a.choices.size(),nb=c?c->choices.size():0;
        room(na,nb,request_.limits.choices,"PWA_CHOICE_LIMIT");room(na+nb,choices,request_.limits.choices,"PWA_CHOICE_LIMIT");
        charge_record(5);charge_record(ng+nc+guards);charge_record(na+nb+choices);
        out.constraints.reserve(ng+nc+guards);out.choices.reserve(na+nb+choices);
        auto append=[&](const Piece& p){
            for(const auto& g:p.constraints){charge_record(4);charge_record(g.occurrence.size());out.constraints.push_back(g);}
            for(const auto& q:p.choices){charge_record(2);charge_record(q.occurrence.size());out.choices.push_back(q);}
        };append(a);if(c)append(*c);++statistics_.candidates_created;
    }
    void choice(Piece& p,std::size_t id,const Node& n,const std::vector<unsigned>& path,
        const Coeff& g,PiecewiseRelation relation,unsigned alternative,std::size_t operand,int factor){
        charge_record(path.size());charge_record(path.size());charge_record(3);
        p.constraints.push_back({saved(g),relation,id,path});
        p.choices.push_back({id,operand,n.op==Op::Abs?"abs":n.op==Op::Min?"min":"max",n.location,factor,alternative,path});
        ++statistics_.constraints_created;++statistics_.choices_created;
    }
    Rational exact_constant(std::size_t id){
        auto found=constants_.find(id);if(found!=constants_.end())return found->second;
        charge_node();const auto& n=d_.nodes[id];if(!n.constant)unsupported(n,"operand is not a certified coordinate-independent rational constant");
        Rational out;
        if(n.op==Op::Number)out=original_rational(n.token,bits());
        else if(n.op==Op::Reference)out=exact_constant(n.a);
        else if(n.op==Op::Negate)out=-exact_constant(n.a);
        else if(n.op==Op::Abs){out=exact_constant(n.a);if(out<0)out=-out;}
        else if(n.op==Op::Add||n.op==Op::Subtract)out=affine_add(exact_constant(n.a),n.op==Op::Add?exact_constant(n.b):-exact_constant(n.b),bits());
        else if(n.op==Op::Multiply)out=affine_mul(exact_constant(n.a),exact_constant(n.b),bits());
        else if(n.op==Op::Divide){auto divisor=exact_constant(n.b);if(divisor==0)fail("PWA_CONSTANT_DIVISOR","original constant divisor is zero",n.location);out=affine_div(exact_constant(n.a),divisor,bits());}
        else if(n.op==Op::Min||n.op==Op::Max){auto a=exact_constant(n.a),c=exact_constant(n.b);out=n.op==Op::Min?std::min(a,c):std::max(a,c);}
        else if(n.op==Op::Power)out=power(exact_constant(n.a),exact_constant(n.b),n);
        else unsupported(n,"constant operation is outside the exact rational piecewise-affine grammar");
        charge_record();constants_.emplace(id,out);return out;
    }
    void supported_constant_power(const Rational& exponent,const Node& n){
        if(mpz_cmp_ui(mpq_denref(exponent.get_mp()),1)!=0||exponent<-32||exponent>32)
            unsupported(n,"constant power requires a bounded integer exponent in [-32,32]");
    }
    Rational power(Rational base,const Rational& exponent,const Node& n){
        supported_constant_power(exponent,n);
        const long k=mpz_get_si(mpq_numref(exponent.get_mp()));
        if(base==0&&k<0)fail("PWA_CONSTANT_DIVISOR","negative power has a zero original base",n.location);
        Rational out(1);for(long i=0;i<std::abs(k);++i){charge_node();out=affine_mul(out,base,bits());}
        return k<0?affine_div(Rational(1),out,bits()):out;
    }
    std::vector<Piece> child(std::size_t id,std::vector<unsigned>& path,unsigned slot){
        charge_record();path.push_back(slot);auto out=node(id,path);path.pop_back();return out;
    }
    std::vector<Piece> node(std::size_t id,std::vector<unsigned>& path){
        gate(work_);charge_node();++statistics_.expanded_nodes;const auto& n=d_.nodes.at(id);
        if(n.op==Op::Number||n.op==Op::Coordinate){
            std::vector<Piece> out;reserve(out,1);Piece p;charge_record(5);
            if(n.op==Op::Number)p.coefficient[3]=original_rational(n.token,bits());else p.coefficient[n.coordinate]=1;
            ++statistics_.candidates_created;out.push_back(std::move(p));return out;
        }
        if(n.op==Op::Pi||n.op==Op::Sin||n.op==Op::Cos||n.op==Op::Tan||n.op==Op::Exp||n.op==Op::Log||n.op==Op::Sqrt)
            unsupported(n,"operation has no general rational piecewise-affine proof in this slice");
        // The whole original domain has already passed. Structural grammar
        // applicability precedes child expansion, so a small candidate budget
        // cannot turn an unsupported product into a stopped resource failure.
        std::optional<Rational> scalar;bool constant_left=false;
        if(n.op==Op::Multiply){
            if(d_.nodes[n.a].constant){scalar=exact_constant(n.a);constant_left=true;}
            else if(d_.nodes[n.b].constant)scalar=exact_constant(n.b);
            else unsupported(n,"multiplication requires a proved coordinate-independent scalar operand");
        }else if(n.op==Op::Divide){
            if(!d_.nodes[n.b].constant)unsupported(n,"division requires a proved exact nonzero constant divisor");
            auto divisor=exact_constant(n.b);if(divisor==0)fail("PWA_CONSTANT_DIVISOR","original constant divisor is zero",n.location);
            scalar=affine_div(Rational(1),divisor,bits());
        }
        std::optional<Rational> exponent;
        if(n.op==Op::Power){
            exponent=exact_constant(n.b);
            if(*exponent!=0&&*exponent!=1){
                if(!d_.nodes[n.a].constant)unsupported(n,"nonconstant powers other than zero or one are not affine");
                supported_constant_power(*exponent,n);
            }
        }
        auto a=child(n.a,path,0);
        if(n.op==Op::Reference)return a;
        if(n.op==Op::Negate){
            for(auto& p:a){p.coefficient=scale(p.coefficient,Rational(-1),bits());p.envelope=-p.envelope;}
            return a;
        }
        if(n.op==Op::Abs){
            std::vector<Piece> out;reserve(out,piecewise_affine_product_bound(a.size(),2,request_.limits.candidates));
            for(const auto& p:a)for(unsigned alt=0;alt<2;++alt){
                if(impossible(p.coefficient,alt==0))continue;
                Piece q;copy_piece(q,p,nullptr,1,1);q.coefficient=scale(p.coefficient,Rational(alt?1:-1),bits());
                if(a.size()==1)q.envelope=1;
                choice(q,id,n,path,p.coefficient,alt?PiecewiseRelation::GreaterEqualZero:PiecewiseRelation::LessEqualZero,alt,n.a,alt?1:-1);out.push_back(std::move(q));
            }return out;
        }
        auto c=child(n.b,path,1);
        const bool compare=n.op==Op::Min||n.op==Op::Max;
        if(compare){
            const int sense=n.op==Op::Max?1:-1;
            if((a.size()==1||a.front().envelope==sense)&&(c.size()==1||c.front().envelope==sense))
                return merge(id,n,path,a,c,sense);
        }
        const auto count=piecewise_affine_product_bound(a.size(),c.size(),request_.limits.candidates);
        std::vector<Piece> out;reserve(out,compare?piecewise_affine_product_bound(count,2,request_.limits.candidates):count);
        for(const auto& p:a)for(const auto& q:c){
            const unsigned alternatives=compare?2:1;
            for(unsigned alt=0;alt<alternatives;++alt){
                Piece x;copy_piece(x,p,&q,compare?1:0,compare?1:0);
                if(n.op==Op::Add||n.op==Op::Subtract){
                    const int sign=n.op==Op::Add?1:-1;
                    x.coefficient=add(p.coefficient,q.coefficient,sign,bits());
                    if(c.size()==1)x.envelope=p.envelope;
                    else if(a.size()==1)x.envelope=sign*q.envelope;
                }else if(n.op==Op::Multiply||n.op==Op::Divide){
                    x.coefficient=scale(constant_left?q.coefficient:p.coefficient,*scalar,bits());
                    x.envelope=CORE::sign(*scalar)*(constant_left?q.envelope:p.envelope);
                }
                else if(n.op==Op::Power){
                    if(*exponent==1)x.coefficient=p.coefficient;
                    else{x.coefficient[3]=*exponent==0?Rational(1):power(exact_constant(n.a),*exponent,n);}
                }else if(compare){
                    x.coefficient=alt?q.coefficient:p.coefficient;auto g=add(p.coefficient,q.coefficient,-1,bits());
                    const bool less=(n.op==Op::Min)==(alt==0);
                    choice(x,id,n,path,g,less?PiecewiseRelation::LessEqualZero:PiecewiseRelation::GreaterEqualZero,alt,alt?n.b:n.a,1);
                }else unsupported(n,"unsupported exact piecewise-affine operation");
                out.push_back(std::move(x));
            }
        }return out;
    }
};
int envelope_sense(const PiecewiseAffineRef& proof)noexcept{
    return PiecewiseAffineBuilder::envelope(proof);
}
PiecewiseAffineOutcome piecewise_affine_with_work(const CheckedDefinition& d,const PiecewiseAffineRequest& r,AnalysisWork& work){
    const auto before=work.used;PiecewiseAffineOutcome out;
    try{
        gate(work);AnalysisScope scope(work);charge_node();
        if(d.input().coordinates!=Coordinates::XYZ)throw Need{{"PWA_COORDINATES_UNSUPPORTED","piecewise affine proof requires XYZ coordinates","piecewise affine"}};
        if(!r.limits.candidates||!r.limits.constraints||!r.limits.choices||!r.limits.coefficient_bits||r.limits.coefficient_bits>8192)
            fail("PWA_LIMITS","private structural limits must be positive and coefficient bits at most 8192","piecewise affine");
        const auto& original=SupportAccess::definition(d);auto source=original.functions.find(r.source.value);
        if(source==original.functions.end())fail("PWA_SOURCE","requested original source is not declared","piecewise affine");
        std::array<std::string,3> lo,hi;charge_record(6);
        for(int i=0;i<3;++i){charge_node();auto a=original_rational(r.lower[i],r.limits.coefficient_bits),c=original_rational(r.upper[i],r.limits.coefficient_bits);if(a>c)fail("PWA_BOX","closed box lower exceeds upper","piecewise affine");lo[i]=text(a);hi[i]=text(c);}
        // Meter the immutable numerical constants, jets and range traversal
        // scratch before the existing original-domain evaluator allocates them.
        for(int i=0;i<4;++i)charge_record(original.nodes.size());
        auto prepared=prepare(d);if(!prepared){const auto& e=prepared.diagnostics.front();fail(e.code,e.message,e.location);}
        auto range=cell_range(*prepared.value,r.source,r.lower,r.upper);
        if(range.domain!=Domain::Valid){
            out.state=range.domain==Domain::Invalid?PiecewiseAffineState::InvalidDomain:PiecewiseAffineState::UnresolvedDomain;
            if(range.diagnostics.empty())fail("PWA_ORIGINAL_DOMAIN","original source is not valid on the complete closed box","piecewise affine");
            const auto& e=range.diagnostics.front();fail(e.code,e.message,e.location);
        }
        PiecewiseAffineBuilder builder(d,r,work,std::move(lo),std::move(hi));out.proof=builder.run(original.roots[source->second]);
        gate(work);out.state=PiecewiseAffineState::CandidateCoverage;
    }catch(const Need& n){out.state=PiecewiseAffineState::NotApplicable;out.diagnostics.push_back(n.diagnostic);}
    catch(const Failure& e){latch(work,e.diagnostic);out.proof.reset();out.diagnostics.push_back(*work.failure);}
    catch(const std::exception& e){latch(work,{"PWA_EXCEPTION",e.what(),"piecewise affine"});out.proof.reset();out.diagnostics.push_back(*work.failure);}
    out.consumption=difference(work.used,before);return out;
}
PiecewiseAffinePointOutcome piecewise_affine_query_with_work(const PiecewiseAffineRef& proof,const std::array<std::string,3>& point,
    AnalysisWork& work,const CheckedDefinition* owner,const SourceId* source){
    const auto before=work.used;PiecewiseAffinePointOutcome out;
    try{
        gate(work);AnalysisScope scope(work);charge_location();
        if((owner && &SupportAccess::definition(*owner)!=&SupportAccess::definition(proof.definition()))||(source&&*source!=proof.source()))
            fail("PWA_OWNER","consumer binding differs from the actual original source snapshot","piecewise affine query");
        std::array<Rational,3> coordinates;charge_record(3);const auto bits=proof.limits().coefficient_bits;
        for(int i=0;i<3;++i){charge_node();coordinates[i]=point[i].find('/')==std::string::npos?original_rational(point[i],bits):canonical_rational(point[i],bits);}
        for(int i=0;i<3;++i){charge_comparison();if(coordinates[i]<canonical_rational(proof.lower()[i],bits)||coordinates[i]>canonical_rational(proof.upper()[i],bits)){out.state=PiecewisePointState::Outside;out.consumption=difference(work.used,before);return out;}}
        std::optional<Rational> common;
        for(std::size_t i=0;i<proof.candidates().size();++i){
            charge_node();const auto& candidate=proof.candidates()[i];bool active=true;
            for(const auto& guard:candidate.constraints){
                auto v=value(read(guard.coefficients,bits),coordinates,bits);charge_comparison();
                if((guard.relation==PiecewiseRelation::LessEqualZero&&v>0)||(guard.relation==PiecewiseRelation::GreaterEqualZero&&v<0)){active=false;break;}
            }
            if(!active)continue;
            auto v=value(read(candidate.coefficients,bits),coordinates,bits);charge_comparison();
            if(common&&*common!=v)fail("PWA_VALUE_INVARIANT","activated complete-root candidates disagree","piecewise affine query");
            common=std::move(v);charge_record();out.active.push_back(i);
        }
        if(!common)fail("PWA_COVERAGE_INVARIANT","in-box point has no activated original candidate","piecewise affine query");
        charge_record();out.value=text(*common);out.state=PiecewisePointState::Value;
    }catch(const Failure& e){latch(work,e.diagnostic);out.state=PiecewisePointState::Unresolved;out.value.reset();out.active.clear();out.diagnostics.push_back(*work.failure);}
    catch(const std::exception& e){latch(work,{"PWA_QUERY_EXCEPTION",e.what(),"piecewise affine query"});out.value.reset();out.active.clear();out.diagnostics.push_back(*work.failure);}
    out.consumption=difference(work.used,before);return out;
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-12-26 19:28 +0800 | Kunpeng Zhong | edit (Codex-assisted)
