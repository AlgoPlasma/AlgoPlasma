// SPDX-License-Identifier: GPL-3.0-only
#include "detail.hpp"
#include <CGAL/intersections.h>
#include <boost/variant/get.hpp>
#include <algorithm>
#include <cctype>
#include <optional>
#include <sstream>

namespace algoplasma::geometry {
namespace {
Exact integer(const std::string& s) {
    if(s.empty())fail("EXACT_NUMBER","empty integer","numeric");
    std::size_t i=0;bool negative=false;
    if(s[i]=='+'||s[i]=='-') {negative=s[i]=='-';++i;}
    if(i==s.size())fail("EXACT_NUMBER","integer requires digits","numeric");
    Exact x=0;
    for(;i<s.size();++i) {if(s[i]<'0'||s[i]>'9')fail("EXACT_NUMBER","invalid integer digit","numeric");x=x*10+(s[i]-'0');if(i%32==0)(void)CGAL::exact(x);}
    return negative?-x:x;
}
const AffineSupport& support(const PreparedGeometry& g,const SourceId& id) {
    const auto& all=ExactAccess::affine_supports(g);
    auto it=std::find_if(all.begin(),all.end(),[&](const auto& a){return a.source==id;});
    if(it==all.end())fail("AFFINE_CAPABILITY","operation requires a declared affine source",id.value);
    return *it;
}
bool nonconstant(const AffineSupport& a) {for(const auto& x:a.coefficients)if(x!=0)return true;return false;}
bool same_support(const AffineSupport& a,const AffineSupport& b) {
    std::vector<Exact> x=a.coefficients,y=b.coefficients;x.push_back(a.offset);y.push_back(b.offset);
    std::size_t pivot=0;while(pivot<x.size()&&x[pivot]==0)++pivot;
    if(pivot==x.size()||y[pivot]==0)return false;
    for(std::size_t i=0;i<x.size();++i)if(x[i]*y[pivot]!=y[i]*x[pivot])return false;
    return true;
}
}
Result<Exact> exact_number(const std::string& text) {
    try {
        if(text.empty()||text.size()>8192)fail("EXACT_NUMBER","expected a bounded nonempty exact numeric string","numeric");
        auto slash=text.find('/');Exact value;
        if(slash!=std::string::npos) {
            if(text.find('/',slash+1)!=std::string::npos)fail("EXACT_NUMBER","rational syntax is integer/integer","numeric");
            auto den=integer(text.substr(slash+1));if(den==0)fail("EXACT_NUMBER","zero rational denominator","numeric");
            value=integer(text.substr(0,slash))/den;
        } else {
            auto e=text.find_first_of("eE");auto mantissa=text.substr(0,e);int exponent=0;
            if(e!=std::string::npos) {
                auto s=text.substr(e+1);std::size_t i=0;bool minus=false;
                if(!s.empty()&&(s[0]=='+'||s[0]=='-')) {minus=s[0]=='-';++i;}
                if(i==s.size())fail("EXACT_NUMBER","exponent requires digits","numeric");
                for(;i<s.size();++i) {
                    if(s[i]<'0'||s[i]>'9'||exponent>4096)fail("EXACT_NUMBER","invalid or excessive exponent","numeric");
                    exponent=exponent*10+(s[i]-'0');
                }
                if(exponent>4096)fail("EXACT_NUMBER","exponent budget is 4096","numeric");
                if(minus)exponent=-exponent;
            }
            bool negative=false;std::size_t i=0;
            if(!mantissa.empty()&&(mantissa[0]=='+'||mantissa[0]=='-')) {negative=mantissa[0]=='-';++i;}
            std::string digits;int fractional=0;bool dot=false;
            for(;i<mantissa.size();++i) {
                char ch=mantissa[i];if(ch=='.'&&!dot){dot=true;continue;}
                if(ch<'0'||ch>'9')fail("EXACT_NUMBER","expected decimal, scientific notation or integer rational","numeric");
                digits+=ch;if(dot)++fractional;
            }
            if(digits.empty()||digits.size()>4096)fail("EXACT_NUMBER","numeric digit budget is 4096","numeric");
            value=integer(digits);int power=exponent-fractional;
            if(std::abs(power)>8192)fail("EXACT_NUMBER","numeric power budget exceeded","numeric");
            Exact ten=1;for(int n=0;n<std::abs(power);++n){ten*=10;if(n%32==0)(void)CGAL::exact(ten);}
            value=power>=0?value*ten:value/ten;if(negative)value=-value;
        }
        // Resolve initial strings now. Lazy objects remain private to this preparation/context.
        (void)CGAL::exact(value);
        auto canonical=exact_string(value);auto slash_canonical=canonical.find('/');
        auto numerator=canonical.substr(canonical[0]=='-'?1:0,slash_canonical==std::string::npos?std::string::npos:slash_canonical-(canonical[0]=='-'?1:0));
        auto denominator=slash_canonical==std::string::npos?std::string("1"):canonical.substr(slash_canonical+1);
        if(canonical.size()>8192||numerator.size()>4096||denominator.size()>4096)
            fail("EXACT_NUMBER","canonical rational exceeds the 4096-digit component / 8192-character input budget","numeric");
        return good(value);
    } catch(const Failure& e){return bad<Exact>(e);}
}
std::string exact_string(const Exact& x) {std::ostringstream s;s<<CGAL::exact(x);return s.str();}
std::vector<Exact> exact_point(const std::vector<std::string>& p) {
    std::vector<Exact> out;for(std::size_t i=0;i<p.size();++i) {
        auto v=exact_number(p[i]);if(!v) {auto e=v.diagnostics.front();fail(e.code,e.message,"point/"+std::to_string(i));}out.push_back(*v.value);
    }return out;
}
const std::vector<AffineSupport>& ExactAccess::affine_supports(const PreparedGeometry& g) {return g.impl_->affine;}
Result<Evaluation> ExactAccess::evaluate(const PreparedGeometry& g,const SourceId& id,const std::vector<Exact>& p) {
    try {g.impl_->point_check(p);auto e=g.impl_->eval(id.value,p);return good(Evaluation{sign_of(e.value),std::move(e.active)});}
    catch(const Failure& e){return bad<Evaluation>(e);}
}
Result<Classification> ExactAccess::classify(const PreparedGeometry& g,const std::vector<Exact>& p) {
    try {g.impl_->point_check(p);return good(g.impl_->classify(p));}catch(const Failure& e){return bad<Classification>(e);}
}
Result<ExactRange> ExactAccess::affine_range(const PreparedGeometry& g,const SourceId& id,const std::vector<Exact>& lo,const std::vector<Exact>& hi) {
    try {
        g.impl_->point_check(lo);g.impl_->point_check(hi);const auto& a=support(g,id);ExactRange out{a.offset,a.offset};
        for(std::size_t i=0;i<lo.size();++i) {
            if(lo[i]>hi[i])fail("INVALID_BOX","lower bound exceeds upper bound",id.value);
            auto left=a.coefficients[i]*lo[i],right=a.coefficients[i]*hi[i];
            out.lower+=(left<right?left:right);out.upper+=(left<right?right:left);
        }return good(out);
    }catch(const Failure& e){return bad<ExactRange>(e);}
}
Result<LineBoxIntersection> ExactAccess::intersect_line_box(const PreparedGeometry& g,const SourceId& id,const Box2& b) {
    try {
        if(g.impl_->dimension!=2)fail("INTERSECTION_CAPABILITY","line/box intersection is 2D only",id.value);
        g.impl_->point_check({b.x0,b.y0});g.impl_->point_check({b.x1,b.y1});
        if(b.x0>=b.x1||b.y0>=b.y1)fail("INVALID_BOX","closed box must have strictly positive extents",id.value);
        const auto& a=support(g,id);if(!nonconstant(a))fail("NO_REGULAR_SUPPORT","constant source has no line support",id.value);
        ExactKernel::Line_2 line(a.coefficients[0],a.coefficients[1],a.offset);
        ExactKernel::Iso_rectangle_2 rect(b.x0,b.y0,b.x1,b.y1);
        LineBoxIntersection out{LineBoxIntersection::Kind::Empty,id,{}};
        auto intersection=CGAL::intersection(line,rect);
        if(intersection) {
            if(auto p=boost::get<Point2>(&*intersection)) {out.kind=LineBoxIntersection::Kind::Point;out.points.push_back(*p);}
            else if(auto s=boost::get<ExactKernel::Segment_2>(&*intersection)) {
                auto p=s->source(),q=s->target();
                if(CGAL::compare_xy(p,q)==CGAL::LARGER)std::swap(p,q);
                out.points={p};if(p==q)out.kind=LineBoxIntersection::Kind::Point;
                else {out.points.push_back(q);out.kind=LineBoxIntersection::Kind::Segment;}
            } else fail("BACKEND_RESULT","unsupported line/box intersection result",id.value);
        }
        return good(std::move(out));
    } catch(const Failure& e){return bad<LineBoxIntersection>(e);}
}
namespace {
bool same_side(const RegionSide& a,const RegionSide& b) {
    return a.region==b.region&&a.material==b.material;
}
// An affine leaf on p+t(q-p) is exactly value+t*slope. Lexicographic comparison
// therefore selects the expression's branches for all sufficiently small t>0.
// This evaluator is separate from point-value ties used by evaluate()/normal().
struct GermExact { Exact value,slope;std::vector<ActiveBranch> active; };
int compare_germs(const GermExact& a,const GermExact& b) {
    if(a.value<b.value)return -1;
    if(a.value>b.value)return 1;
    return a.slope<b.slope?-1:a.slope>b.slope?1:0;
}
void canonicalize_germ(std::vector<ActiveBranch>& active) {
    std::sort(active.begin(),active.end(),[](const auto& a,const auto& b){return a.source==b.source?a.orientation<b.orientation:a.source<b.source;});
    active.erase(std::unique(active.begin(),active.end(),[](const auto& a,const auto& b){return a.source==b.source&&a.orientation==b.orientation;}),active.end());
}
class GermEvaluator {
    const PreparedGeometry::Impl& impl;
    std::vector<Exact> origin,direction;
    std::vector<std::optional<GermExact>> memo;
    const GermExact& compute(std::size_t i) {
        if(memo[i])return *memo[i];
        const auto& s=impl.definition.input().sources[i];GermExact out;
        if(s.operation==Operation::Affine) {
            const auto& a=impl.affine[impl.affine_index.at(s.id.value)];out.value=a.offset;out.slope=0;
            for(std::size_t k=0;k<origin.size();++k) {out.value+=a.coefficients[k]*origin[k];out.slope+=a.coefficients[k]*direction[k];}
            out.active={{s.id,1}};
        } else if(s.operation==Operation::Negate) {
            out=compute(impl.source_index.at(s.operands[0].value));out.value=-out.value;out.slope=-out.slope;
            for(auto& branch:out.active)branch.orientation=-branch.orientation;
        } else {
            out=compute(impl.source_index.at(s.operands[0].value));
            for(std::size_t k=1;k<s.operands.size();++k) {
                const auto& next=compute(impl.source_index.at(s.operands[k].value));auto order=compare_germs(next,out);
                bool replace=s.operation==Operation::Minimum?order<0:order>0;
                if(replace)out=next;
                else if(order==0)out.active.insert(out.active.end(),next.active.begin(),next.active.end());
            }
        }
        canonicalize_germ(out.active);memo[i]=std::move(out);return *memo[i];
    }
public:
    GermEvaluator(const PreparedGeometry::Impl& impl_in,const Point2& p,const Point2& q)
      : impl(impl_in),origin{p.x(),p.y()},direction{q.x()-p.x(),q.y()-p.y()},memo(impl.definition.input().sources.size()) {}
    const GermExact& evaluate(const SourceId& id) {return compute(impl.source_index.at(id.value));}
};
bool realizes_germ_path(const PreparedGeometry::Impl& impl,GermEvaluator& evaluator,const std::vector<SplitUseId>& path) {
    for(std::size_t i=0;i+1<path.size();++i) {
        const auto& node=impl.definition.input().partition[impl.partition_index.at(path[i].value)];
        const auto& germ=evaluator.evaluate(*node.source);auto sign=sign_of(germ.value==0?germ.slope:germ.value);
        bool negative=node.negative&&path[i+1]==*node.negative;
        if(sign!=(negative?Sign::Negative:Sign::Positive))return false;
    }
    return true;
}
struct InterfaceContext {
    Point2 point;
    Classification boundary;
    std::vector<const AffineSupport*> supports;
};
InterfaceContext interface_context(const PreparedGeometry& g,const PreparedGeometry::Impl& impl,
    const Point2& p,const std::vector<SourceId>& support_sources,const RegionSide& first,const RegionSide& second) {
        impl.point_check({p.x(),p.y()});
        for(const auto& side:{first,second}) {
            auto m=impl.material_by_region.find(side.region.value);
            if(m==impl.material_by_region.end()||m->second!=side.material)
                fail("REGION_MATERIAL","provided region/material pair is not declared",side.region.value);
        }
        std::vector<const AffineSupport*> supports;
        for(const auto& id:support_sources) {
            const auto& a=support(g,id);if(!nonconstant(a))fail("NO_REGULAR_SUPPORT","constant source cannot support an interface",id.value);
            if(a.coefficients[0]*p.x()+a.coefficients[1]*p.y()+a.offset!=0)
                fail("SUPPORT_POINT","point is not on the supplied exact support",id.value);
            supports.push_back(&a);
        }
        return {p,impl.classify({p.x(),p.y()}),std::move(supports)};
}
std::vector<std::vector<SplitUseId>> side_paths(const Classification& c,const RegionSide& side) {
    std::vector<std::vector<SplitUseId>> paths;
    for(std::size_t i=0;i<c.candidates.size();++i)
        if(same_side(c.candidates[i],side))paths.push_back(c.candidate_paths[i]);
    return paths;
}
std::vector<SplitUseId> realized_path(const PreparedGeometry::Impl& impl,const InterfaceContext& context,
                                    const InterfaceSideEvidence& evidence) {
    impl.point_check({evidence.interior_point.x(),evidence.interior_point.y()});
    auto interior=impl.classify({evidence.interior_point.x(),evidence.interior_point.y()});
    if(!interior.zero_splits.empty()||interior.candidates.size()!=1||
       interior.candidate_paths.size()!=1||!same_side(interior.candidates.front(),evidence.side))
        fail("SIDE_INTERIOR","witness must strictly classify to the provided unique region/material leaf",evidence.side.region.value);
    const auto& path=interior.candidate_paths.front();
    auto candidates=side_paths(context.boundary,evidence.side);
    if(std::find(candidates.begin(),candidates.end(),path)==candidates.end())
        fail("SIDE_SCOPE","witness leaf path is not a closure candidate at the interface point",evidence.side.region.value);
    return path;
}
InterfaceResolution resolve_paths(const PreparedGeometry& g,const PreparedGeometry::Impl& impl,
    const InterfaceContext& context,const RegionSide& first,const RegionSide& second,
    const std::vector<SplitUseId>& first_path,const std::vector<SplitUseId>& second_path,
    const Point2* first_witness=nullptr,const Point2* second_witness=nullptr) {
        if(first.material==second.material)return {InterfaceResolution::State::OrdinarySameMaterial,{}};
        InterfaceResolution result{InterfaceResolution::State::Unresolved,{}};
        std::size_t common=0;
        while(common<first_path.size()&&common<second_path.size()&&first_path[common]==second_path[common])++common;
        if(common==0||common==first_path.size()||common==second_path.size())return result;
        const auto& split=first_path[common-1];
        const auto& node=impl.definition.input().partition[impl.partition_index.at(split.value)];
        bool forward=node.negative&&node.positive&&first_path[common]==*node.negative&&second_path[common]==*node.positive;
        bool reverse=node.negative&&node.positive&&second_path[common]==*node.negative&&first_path[common]==*node.positive;
        if(forward==reverse)return result;
        std::optional<GermEvaluator> first_germ,second_germ;
        if(first_witness&&second_witness) {
            first_germ.emplace(impl,context.point,*first_witness);second_germ.emplace(impl,context.point,*second_witness);
            if(!realizes_germ_path(impl,*first_germ,first_path)||!realizes_germ_path(impl,*second_germ,second_path))return result;
        }
        for(const auto& evidence:context.boundary.zero_splits) {
            if(evidence.use!=split)continue;
            std::vector<ActiveBranch> candidates;
            if(first_germ) {
                const auto& one=first_germ->evaluate(evidence.expression);
                const auto& two=second_germ->evaluate(evidence.expression);
                candidates=one.active;candidates.insert(candidates.end(),two.active.begin(),two.active.end());
                canonicalize_germ(candidates);
            } else {
                // One distinct point candidate proves a locally affine expression by
                // continuity of this finite DAG. Multiple candidates need side germs.
                if(evidence.active.size()!=1)continue;
                candidates=evidence.active;
            }
            std::vector<ActiveBranch> active;
            for(const auto& branch:candidates) {
                const auto& a=support(g,branch.source);
                if(!std::any_of(context.supports.begin(),context.supports.end(),[&](auto b){return same_support(a,*b);}))continue;
                if(first_germ) {
                    auto& negative_germ=forward?*first_germ:*second_germ;
                    auto& positive_germ=forward?*second_germ:*first_germ;
                    // Every published branch must point from the actual negative
                    // neighborhood to the positive one, even if active on only one side.
                    auto negative_slope=negative_germ.evaluate(branch.source).slope*branch.orientation;
                    auto positive_slope=positive_germ.evaluate(branch.source).slope*branch.orientation;
                    if(negative_slope>=0||positive_slope<=0)continue;
                }
                active.push_back(branch);
            }
            if(active.empty())continue;
            InterfaceUse use{evidence.use,evidence.expression,forward,forward?first:second,forward?second:first,std::move(active),{}};
            for(const auto& s:impl.definition.input().surfaces) {
                if(s.use!=use.use)continue;
                if(s.negative_region&&*s.negative_region!=use.negative.region)continue;
                if(s.positive_region&&*s.positive_region!=use.positive.region)continue;
                if(s.negative_material&&*s.negative_material!=use.negative.material)continue;
                if(s.positive_material&&*s.positive_material!=use.positive.material)continue;
                use.surfaces.push_back(s.id);
            }
            std::sort(use.surfaces.begin(),use.surfaces.end());
            if(use.surfaces.size()>1)fail("SURFACE_CONFLICT","multiple surface labels match the proved side pair",use.use.value);
            result.uses.push_back(std::move(use));
        }
        if(!result.uses.empty()) {
            std::set<std::string> tags;for(const auto& use:result.uses)for(const auto& s:use.surfaces)tags.insert(s.value);
            if(tags.size()>1)fail("SURFACE_CONFLICT","scoped uses disagree on a physical surface label","interface");
            result.state=InterfaceResolution::State::Resolved;
        }
        return result;
}
}
Result<InterfaceResolution> ExactAccess::resolve_interface(const PreparedGeometry& g,const Point2& p,
    const std::vector<SourceId>& support_sources,const RegionSide& first,const RegionSide& second) {
    try {
        auto context=interface_context(g,*g.impl_,p,support_sources,first,second);
        if(first.material==second.material)return good(InterfaceResolution{InterfaceResolution::State::OrdinarySameMaterial,{}});
        auto first_paths=side_paths(context.boundary,first),second_paths=side_paths(context.boundary,second);
        if(first_paths.size()!=1||second_paths.size()!=1)
            return good(InterfaceResolution{InterfaceResolution::State::Unresolved,{}});
        return good(resolve_paths(g,*g.impl_,context,first,second,first_paths.front(),second_paths.front()));
    }catch(const Failure& e){return bad<InterfaceResolution>(e);}
}
Result<InterfaceResolution> ExactAccess::resolve_interface(const PreparedGeometry& g,const Point2& p,
    const std::vector<SourceId>& support_sources,const InterfaceSideEvidence& first,const InterfaceSideEvidence& second) {
    try {
        auto context=interface_context(g,*g.impl_,p,support_sources,first.side,second.side);
        auto first_path=realized_path(*g.impl_,context,first),second_path=realized_path(*g.impl_,context,second);
        return good(resolve_paths(g,*g.impl_,context,first.side,second.side,first_path,second_path,&first.interior_point,&second.interior_point));
    }catch(const Failure& e){return bad<InterfaceResolution>(e);}
}
} // namespace algoplasma::geometry

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
