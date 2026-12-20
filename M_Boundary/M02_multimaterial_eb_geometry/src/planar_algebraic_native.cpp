// SPDX-License-Identifier: GPL-3.0-only
#include "planar_algebraic_detail.hpp"
#include "planar_algebraic_lookup.hpp"
#include "algebraic_context.hpp"
#include <CGAL/Arr_naive_point_location.h>
#include <CGAL/Polynomial_traits_d.h>
#include <algorithm>
#include <limits>
#include <boost/variant/get.hpp>
#include <set>
#include <tuple>
namespace algoplasma::geometry::implicit::detail {
namespace {
using Context=AlgebraicContext;
using Traits=Context::Traits;
using NativeArrangement=Context::Arrangement;
using P2=Traits::Polynomial_2;
using P1=CGAL::Polynomial<Integer>;
using A1=Context::Kernel::Algebraic_real_1;
using Point=Traits::Point_2;
using Vertex=NativeArrangement::Vertex_const_handle;
using Halfedge=NativeArrangement::Halfedge_const_handle;
using Face=NativeArrangement::Face_const_handle;
using Curve=Traits::Curve_2;
using Arc=Traits::X_monotone_curve_2;
struct OriginalPolynomial {
    P2 coefficients;
    std::optional<P1> second_axis;
};
struct ArcParameter {
    unsigned axis;
    Rational value;
};
struct KnownCoordinates {
    std::array<const Rational*,2> wall{};
    const ArcParameter* parameter=nullptr;
};
const void* address(Vertex h){return &*h;}
const void* address(Halfedge h){return &*h;}
const void* address(Face h){return &*h;}
class Native {
    AlgebraicData& out;
    Context context;
    NativeArrangement arrangement;
    std::array<Rational,2> lower,upper;
    std::vector<Curve> curves;
    std::vector<OriginalPolynomial> numerators,denominators;
    std::vector<P2> conditions;
    std::vector<Vertex> vertices;
    std::vector<Halfedge> edges;
    std::vector<Face> faces;
    std::map<const void*,std::size_t> vertex_ids,edge_ids,face_ids;
    std::map<const void*,std::array<std::string,2>> face_samples;
public:
    template<class F> decltype(auto) call(F&& f){charge_node();++out.used.native_calls;return f();}
private:
    void derived(const Rational& q)const{if(affine_bits(q)>out.request.maximum_derived_bits)fail("ALGEBRAIC_DERIVED_BUDGET","exact descriptor exceeds derived bit limit","algebraic native");}
    void derived(const Integer& z)const{if(mpz_sizeinbase(z.get_mp(),2)>out.request.maximum_derived_bits)fail("ALGEBRAIC_DERIVED_BUDGET","integer descriptor exceeds derived bit limit","algebraic native");}
    P2 polynomial(const AlgebraicPolynomial& p){
        Integer scale(1);for(const auto& t:p.terms){Rational q(t.coefficient);Integer den(mpq_denref(q.get_mp()));
            if(mpz_sizeinbase(scale.get_mp(),2)+mpz_sizeinbase(den.get_mp(),2)>out.request.maximum_derived_bits)
                fail("ALGEBRAIC_DERIVED_BUDGET","denominator clearing checked before expansion","algebraic native");
            mpz_lcm(scale.get_mp(),scale.get_mp(),den.get_mp());derived(scale);}
        const P2 x(P1(Integer(0),Integer(1))),y(P1(Integer(0)),P1(Integer(1)));P2 result(P1(Integer(0)));
        for(const auto& t:p.terms){Rational q(t.coefficient);Integer coefficient(mpq_numref(q.get_mp()));coefficient*=scale/Integer(mpq_denref(q.get_mp()));derived(coefficient);
            P2 term{P1(coefficient)};for(unsigned i=0;i<t.u;++i)term=term*x;for(unsigned i=0;i<t.v;++i)term=term*y;result=result+term;}
        return result;
    }
    void prepare_axis_polynomial(OriginalPolynomial& original){
        const auto& coefficients=original.coefficients;
        if(coefficients.degree()<=0)return;
        for(int v=0;v<=coefficients.degree();++v){
            charge_node();
            if(coefficients[v].degree()>0)return;
        }
        const auto size=static_cast<std::size_t>(coefficients.degree()+1);
        charge_record(2*size);
        std::vector<Integer> values;values.reserve(size);
        for(int v=0;v<=coefficients.degree();++v)
            values.push_back(coefficients[v].is_zero()?Integer(0):coefficients[v][0]);
        original.second_axis.emplace(values.begin(),values.end());
    }
    AlgebraicPolynomial save(const P2& p){AlgebraicPolynomial saved;
        for(int v=0;v<=p.degree();++v)for(int u=0;u<=p[v].degree();++u)if(p[v][u]!=0){derived(p[v][u]);charge_record();saved.terms.push_back({static_cast<unsigned>(u),static_cast<unsigned>(v),text(p[v][u])});}
        std::sort(saved.terms.begin(),saved.terms.end(),[](const auto& a,const auto& b){return std::tie(a.u,a.v)<std::tie(b.u,b.v);});return saved;}
    std::string carrier_key(const P2& p){
        // Only the installed geometric zero set has this identity. Original
        // numerators, denominators and signs below retain their scalar factors.
        Integer divisor(0);bool first=true,reverse=false;
        for(int v=0;v<=p.degree();++v)for(int u=0;u<=p[v].degree();++u)if(p[v][u]!=0){
            charge_node();derived(p[v][u]);
            if(first){reverse=p[v][u]<0;first=false;}
            mpz_gcd(divisor.get_mp(),divisor.get_mp(),p[v][u].get_mp());derived(divisor);
        }
        if(reverse)divisor=-divisor;
        AlgebraicPolynomial primitive;
        for(int v=0;v<=p.degree();++v)for(int u=0;u<=p[v].degree();++u)if(p[v][u]!=0){
            charge_node();charge_record();Integer coefficient=p[v][u]/divisor;derived(coefficient);
            primitive.terms.push_back({static_cast<unsigned>(u),static_cast<unsigned>(v),text(coefficient)});
        }
        std::sort(primitive.terms.begin(),primitive.terms.end(),[](const auto& a,const auto& b){return std::tie(a.u,a.v)<std::tie(b.u,b.v);});
        // Pay for the temporary key before its string allocation. The two
        // unsigned exponents, length and delimiters take fewer than 64 bytes.
        for(const auto& term:primitive.terms){charge_record(term.coefficient.size());charge_record(64);}
        return algebraic_polynomial_key(primitive);
    }
    struct CarrierShape {std::size_t degree=0,slots=1;};
    CarrierShape carrier_shape(const P2& p){
        std::size_t columns=1;
        for(int v=0;v<=p.degree();++v){
            charge_node();columns=std::max(columns,static_cast<std::size_t>(p[v].degree()+1));
            for(int u=0;u<=p[v].degree();++u){charge_node();derived(p[v][u]);}
        }
        const auto rows=static_cast<std::size_t>(p.degree()+1);
        if(!rows||rows>std::numeric_limits<std::size_t>::max()/columns)
            fail("ALGEBRAIC_DERIVED_BUDGET","carrier coefficient capacity overflows before allocation","algebraic native");
        return {rows+columns-2,rows*columns};
    }
    P2 uncovered_carrier(const P2& p){
        using PolynomialTraits=CGAL::Polynomial_traits_d<P2>;
        charge_record();P2 residual=p;auto shape=carrier_shape(residual);
        for(const auto& curve:curves){
            if(!shape.degree)break;
            // polynomial_2 retains the whole zero set, including vertical
            // components. Its primitive part alone would lose those components.
            charge_record();auto installed=call([&]{return curve.polynomial_2();});carrier_shape(installed);
            const auto maximum_steps=shape.degree;std::size_t steps=0;
            while(shape.degree){
                // Native operations remain opaque calls. Reserve the bounded
                // project result capacity before materializing each polynomial.
                charge_record(shape.slots);
                auto common=call([&]{return typename PolynomialTraits::Gcd_up_to_constant_factor{}(residual,installed);});
                if(!carrier_shape(common).degree)break;
                if(steps++>=maximum_steps)
                    fail("ALGEBRAIC_NATIVE_CARRIER","common-factor removal must terminate within the original carrier degree","algebraic native");
                charge_record(shape.slots);
                auto quotient=call([&]{return typename PolynomialTraits::Integral_division_up_to_constant_factor{}(residual,common);});
                auto next=carrier_shape(quotient);
                if(next.degree>=shape.degree)
                    fail("ALGEBRAIC_NATIVE_CARRIER","exact common-factor quotient must strictly reduce carrier degree","algebraic native");
                // Z(common) is already represented by the installed curve.
                // Repeating the quotient removes multiplicity, never source
                // signs: all original n/d/domain polynomials remain untouched.
                residual=std::move(quotient);shape=next;
            }
        }
        return residual;
    }
    int cmp(const A1& a,const A1& b){return call([&]{return context.kernel().compare_1_object()(a,b);});}
    // A horizontal primitive a*y+b has a single root, even if vertical
    // factors were removed. Degree one guarantees a != 0. Keep the kernel's
    // branch selection for all other fibers and for witness construction.
    static A1 ordinate(const Context::Kernel::Algebraic_real_2& point) {
        const auto law = point.curve().primitive_polynomial_2();
        if (law.degree() == 1 && law[1].degree() == 0 && law[0].degree() == 0)
            return A1(-Rational(law[0][0]) / Rational(law[1][0]));
        return point.y();
    }
    // Strict separation of the isolating bounds avoids recovering y.
    // One call per wall, including equality and the exact fallback.
    CGAL::Comparison_result compare_y(const Context::Kernel::Algebraic_real_2& point, const Rational& wall) {
        return call([&] {
            if (point.upper_bound_y() < wall) return CGAL::SMALLER;
            if (point.lower_bound_y() > wall) return CGAL::LARGER;
            return context.kernel().compare_1_object()(ordinate(point), A1(wall));
        });
    }
    bool inside(const Point& p) {
        // The abscissa is already isolated. Do not recover an ordinate
        // outside the closed rectangle just to classify the point.
        return call([&] {
            const auto left = cmp(p.x(), A1(lower[0]));
            const auto right = cmp(p.x(), A1(upper[0]));
            if (left < 0 || right > 0) return false;
            const auto bottom = compare_y(p.xy(), lower[1]);
            const auto top = compare_y(p.xy(), upper[1]);
            return bottom >= 0 && top <= 0;
        });
    }
    std::vector<RectangleEdge> request_edges(const Point& p,const A1& y){std::vector<RectangleEdge> found;
        for(int axis=0;axis<2;++axis)for(int side=0;side<2;++side)if(cmp(axis?y:p.x(),A1(side?upper[axis]:lower[axis]))==0){charge_record();found.push_back(static_cast<RectangleEdge>(2*axis+side));}
        return found;}
    Rational between(const A1& a,const A1& b){auto q=call([&]{return context.kernel().bound_between_1_object()(a,b);});derived(q);return q;}
    // Keep the rational coordinate chosen on this very arc. A later root
    // enclosure can depend on unrelated refinements in the kernel cache.
    std::pair<Point,ArcParameter> midpoint(const Arc& arc){
        auto a=arc.curve_end(CGAL::ARR_MIN_END),b=arc.curve_end(CGAL::ARR_MAX_END);
        if(arc.is_vertical()){auto y=between(call([&]{return a.y();}),call([&]{return b.y();}));
            // The horizontal carrier is nonzero on the fixed-x fiber.
            auto point=call([&]{auto horizontal=context.kernel().construct_curve_2_object()(polynomial({{{0,1,"1"},{0,0,text(-y)}}}));return Point(a.x(),horizontal,0);});
            return {std::move(point), ArcParameter{1,std::move(y)}};
        }
        auto x=between(a.x(),b.x());
        auto point=call([&]{return Point(A1(x),arc.curve(),arc.arcno());});
        return {std::move(point), ArcParameter{0,std::move(x)}};
    }
    static Rational dyadic(const Integer& index,unsigned bits){
        Rational result(index);
        mpq_div_2exp(result.get_mp(),result.get_mp(),bits);
        return result;
    }
    template<class Compare>
    std::pair<Rational,Rational> dyadic_bounds(const Rational& lower,unsigned bits,Compare compare){
        charge_node();
        Integer scaled(mpq_numref(lower.get_mp())),index;
        mpz_mul_2exp(scaled.get_mp(),scaled.get_mp(),bits);
        mpz_cdiv_q(index.get_mp(),scaled.get_mp(),mpq_denref(lower.get_mp()));
        const auto line=dyadic(index,bits);
        // A half-cell native enclosure contains at most one grid line. Its
        // first candidate is the ceiling of the scaled lower bound. Always
        // compare to it, even for an already exact native enclosure.
        const auto side=call([&]{return compare(line);});
        if(side==CGAL::EQUAL)return {line,line};
        index-=side==CGAL::SMALLER?1:0;
        return {dyadic(index,bits),dyadic(Integer(index+1),bits)};
    }
    CGAL::Sign original_sign(const OriginalPolynomial& original,const Point& p,const A1& y_coordinate,
        const KnownCoordinates& sample){
        const auto& known=sample.wall;
        const auto& polynomial=original.coefficients;
        if(polynomial.is_zero()){
            charge_node();return CGAL::ZERO;
        }
        if(polynomial.degree()==0&&polynomial[0].degree()==0){
            charge_node();return CGAL::sign(polynomial[0][0]);
        }
        const auto x_coordinate=p.x();
        const auto univariate_sign=[&](const P1& law,const A1& coordinate,const Rational* value){
            return call([&]{return value?law.sign_at(*value):context.kernel().sign_at_1_object()(law,coordinate);});
        };
        if(polynomial.degree()==0)return univariate_sign(polynomial[0],x_coordinate,known[0]);
        if(original.second_axis)return univariate_sign(*original.second_axis,y_coordinate,known[1]);
        if(known[0]&&known[1])return original_sign(polynomial,std::array<Rational,2>{*known[0],*known[1]});
        // A certified wall and the complementary arc parameter determine
        // the sample exactly. Replace only the zero predicate. Nonzero values
        // must still pass the original bounded sign proof below.
        const auto* param=sample.parameter;
        if(param && known[1-param->axis]){
            const auto& wall=*known[1-param->axis];
            const auto exact=param->axis==0 ? std::array<Rational,2>{param->value,wall}
                                            : std::array<Rational,2>{wall,param->value};
            if(original_sign(polynomial,exact)==CGAL::ZERO)return CGAL::ZERO;
        } else if(call([&]{return context.kernel().is_zero_at_2_object()(polynomial,p.xy());}))return CGAL::ZERO;
        // Curve_analysis canonicalizes the zero set, including multiplicities
        // and a scalar sign. Its Sign_at_2 must not supply an original AST sign.
        // Evaluate the original polynomial with certified coordinate intervals.
        CGAL::internal::Interval_evaluate_2<P2,Rational> evaluate;
        const auto ceiling=out.request.maximum_derived_bits;
        for(auto bits=std::min<std::size_t>(4,ceiling);bits>0;bits=std::min(2*bits,ceiling)){
            charge_node(); // One project precision round, separate from native atoms.
            // Compare exact real coordinates in one dimension. A two-dimensional
            // comparison against a rational y may install a temporary horizontal
            // curve and insert a cache entry whose cost depends on the seed bounds.
            const auto enclosure=[&](const A1& coordinate,const Rational* value){
                if(value)return std::pair<Rational,Rational>{*value,*value};
                const auto lower=call([&]{
                    return context.kernel().approximate_absolute_1_object()(coordinate,static_cast<int>(bits+1));
                }).first;
                return dyadic_bounds(lower,static_cast<unsigned>(bits),[&](const auto& bound){
                    return context.kernel().compare_1_object()(coordinate,A1(bound));
                });
            };
            const auto x=enclosure(x_coordinate,known[0]),y=enclosure(y_coordinate,known[1]);
            auto value=call([&]{return evaluate(polynomial,CGAL::make_array(x.first,x.second,y.first,y.second));});
            if(value.first>0)return CGAL::POSITIVE;
            if(value.second<0)return CGAL::NEGATIVE;
            if(bits==ceiling)break;
        }
        fail("ALGEBRAIC_SIGN_BUDGET","original nonzero polynomial sign is not certified within coordinate precision limit","algebraic native");
    }
    CGAL::Sign original_sign(const P2& polynomial,const std::array<Rational,2>& exact){
        // The certified rational sample has no isolation error. Evaluate
        // the same original polynomial at singleton intervals instead of
        // asking for a cache-dependent enclosure of a reconstructed point.
        CGAL::internal::Interval_evaluate_2<P2,Rational> evaluate;
        const auto value=call([&]{
            return evaluate(polynomial,CGAL::make_array(exact[0],exact[0],exact[1],exact[1]));
        });
        return CGAL::sign(value.first);
    }
    std::vector<TraceSign> signs(const Point& p,const std::array<Rational,2>* exact,const A1* y,KnownCoordinates known={}){
        const auto sign_at=[&](const OriginalPolynomial& polynomial){
            return exact?original_sign(polynomial.coefficients,*exact):original_sign(polynomial,p,*y,known);
        };
        std::vector<Sign> analysis;
        for(std::size_t i=0;i<numerators.size();++i){auto n=sign_at(numerators[i]);
            auto d=sign_at(denominators[i]);
            if(d==CGAL::ZERO)fail("ALGEBRAIC_ORIGINAL_DOMAIN","original denominator vanishes on closed request","algebraic native");
            charge_record();analysis.push_back(n==CGAL::ZERO?Sign::Zero:(n==d?Sign::Positive:Sign::Negative));}
        for(const auto& condition:conditions){
            const auto zero=exact?original_sign(condition,*exact)==CGAL::ZERO:
                call([&]{return context.kernel().is_zero_at_2_object()(condition,p.xy());});
            if(zero)fail("ALGEBRAIC_ORIGINAL_DOMAIN","original divisor vanishes before cancellation","algebraic native");
        }
        std::vector<TraceSign> result;for(const auto& plane:out.planes){charge_record();result.push_back({plane.spec.key,analysis.at(plane.analysis)});}return result;
    }
    AlgebraicPointSupport save_point(const Point& p){
        AlgebraicPointSupport saved;bool found=false;
        auto choose=[&](const Curve& original){
            auto carrier=call([&]{return context.kernel().construct_curve_2_object()(original.primitive_polynomial_2());});
            auto status=call([&]{return carrier.status_line_at_exact_x(p.x());});if(status.covers_line())return false;
            for(int i=0;i<status.number_of_events();++i){auto candidate=call([&]{return Point(p.x(),carrier,i);});
                if(call([&]{return context.traits().compare_xy_2_object()(p,candidate);})==CGAL::EQUAL){saved.carrier=save(carrier.polynomial_2());saved.fiber_ordinal=static_cast<std::size_t>(i);return true;}}
            return false;
        };
        found=choose(p.curve());if(!found)for(const auto& curve:curves)if(choose(curve)){found=true;break;}
        if(!found)fail("ALGEBRAIC_POINT_CARRIER","point descriptor needs a certified nonzero fiber carrier","algebraic native");
        auto polynomial=p.x().polynomial();for(int i=0;i<=polynomial.degree();++i){derived(polynomial[i]);charge_record();saved.x.polynomial.push_back(text(polynomial[i]));}
        auto a=p.x().low(),b=p.x().high();derived(a);derived(b);saved.x.lower=text(a);saved.x.upper=text(b);return saved;
    }
    std::size_t publish(int dimension,const Point& sample,const std::array<Rational,2>* exact=nullptr,
                        const ArcParameter* parameter=nullptr){
        if(out.strata.size()>=out.request.maximum_entities)fail("ALGEBRAIC_ENTITY_BUDGET","clipped strata exceed output limit","algebraic native");
        const auto y=call([&]{return ordinate(sample.xy());});
        charge_record(2);auto id=out.strata.size();
        AlgebraicCellSupport support;support.stratum=id;support.request_edges=request_edges(sample,y);
        KnownCoordinates known{};
        known.parameter=parameter;
        for(auto edge:support.request_edges){
            const auto side=static_cast<unsigned>(edge);
            const auto axis=side/2;
            known.wall[axis]=side%2?&upper[axis]:&lower[axis];
        }
        StratifiedCell cell;cell.id=id;cell.dimension=dimension;cell.signs=signs(sample,exact,&y,known);
        cell.request_interior=support.request_edges.empty();
        out.strata.push_back(std::move(cell));out.supports.push_back(std::move(support));
        if(dimension==0)++out.used.points;else if(dimension==1)++out.used.arcs;else ++out.used.faces;
        return id;
    }
    void join(std::size_t a,std::size_t b){
        if(std::find(out.strata[a].boundary.begin(),out.strata[a].boundary.end(),b)==out.strata[a].boundary.end()){
            charge_record(2);out.strata[a].boundary.push_back(b);out.strata[b].cofaces.push_back(a);}
    }
    std::vector<AlgebraicDirectedUse> walk(NativeArrangement::Ccb_halfedge_const_circulator first){
        std::vector<AlgebraicDirectedUse> result;auto h=first;do{
            auto found=edge_ids.find(address(Halfedge(h)));if(found==edge_ids.end())fail("ALGEBRAIC_CLIP_INCIDENCE","inside face has an unretained edge","algebraic native");
            auto source=vertex_ids.at(address(h->source()));auto id=found->second;
            charge_record();result.push_back({id,out.supports[id].arc->endpoints[0]==source?1:-1});++h;
        }while(h!=first);
        if(!result.empty()){auto less=[](const auto& a,const auto& b){return std::tie(a.stratum,a.direction)<std::tie(b.stratum,b.direction);};
            std::rotate(result.begin(),std::min_element(result.begin(),result.end(),less),result.end());}return result;
    }
    std::string face_key(const AlgebraicFaceSupport& support){std::string key;
        for(const auto& loop:support.walks){key+='[';for(const auto& use:loop)key+=std::to_string(use.stratum)+','+std::to_string(use.direction)+';';key+=']';}
        key+=':';for(auto point:support.isolated_points)key+=std::to_string(point)+',';return key;
    }
    void gather_samples(){
        std::vector<A1> xs;charge_record(2);xs.push_back(A1(lower[0]));xs.push_back(A1(upper[0]));
        for(auto v:vertices){charge_record();xs.push_back(v->point().x());}
        std::sort(xs.begin(),xs.end(),[&](const auto& a,const auto& b){return cmp(a,b)<0;});
        xs.erase(std::unique(xs.begin(),xs.end(),[&](const auto& a,const auto& b){return cmp(a,b)==0;}),xs.end());
        CGAL::Arr_naive_point_location<NativeArrangement> locator(arrangement);
        for(std::size_t i=1;i<xs.size();++i){auto x=between(xs[i-1],xs[i]);std::vector<A1> ys;charge_record(2);ys.push_back(A1(lower[1]));ys.push_back(A1(upper[1]));
            for(const auto& curve:curves){auto status=call([&]{return curve.status_line_at_exact_x(x);});if(status.covers_line())fail("ALGEBRAIC_SAMPLE_FIBER","sample chosen on a vertical curve","algebraic native");
                for (int j = 0; j < status.number_of_events(); ++j) {
                    const auto point = call([&] { return status.algebraic_real_2(j); });
                    if (compare_y(point, lower[1]) > 0 && compare_y(point, upper[1]) < 0) {
                        charge_record();
                        ys.push_back(point.y());
                    }
                }
            }
            std::sort(ys.begin(),ys.end(),[&](const auto& a,const auto& b){return cmp(a,b)<0;});ys.erase(std::unique(ys.begin(),ys.end(),[&](const auto& a,const auto& b){return cmp(a,b)==0;}),ys.end());
            for(std::size_t j=1;j<ys.size();++j){auto y=between(ys[j-1],ys[j]);auto p=call([&]{return Point(x,y);});auto located=call([&]{return locator.locate(p);});
                const auto* face=boost::get<Face>(&located);if(!face||(*face)->is_unbounded())fail("ALGEBRAIC_FACE_SAMPLE","interior strip sample must locate a bounded face","algebraic native");
                if(!face_samples.count(address(*face))){charge_record(2);faces.push_back(*face);face_samples.emplace(address(*face),std::array<std::string,2>{text(x),text(y)});}}
        }
    }
    void collect_vertices(){
        for(auto v=arrangement.vertices_begin();v!=arrangement.vertices_end();++v)
            if(!v->is_at_open_boundary()&&inside(v->point())){charge_record();vertices.push_back(v);}
        std::sort(vertices.begin(),vertices.end(),[&](Vertex a,Vertex b){
            return call([&]{return context.traits().compare_xy_2_object()(a->point(),b->point());})<0;
        });
    }
public:
    explicit Native(AlgebraicData& data):out(data),arrangement(&context.traits()){
        // The owning NumericExecutionScope/AnalysisScope already exists. Every
        // native object here is destroyed before context, in reverse member order.
        for(int i=0;i<2;++i){lower[i]=original_rational(out.request.lower[i],out.request.maximum_input_bits);upper[i]=original_rational(out.request.upper[i],out.request.maximum_input_bits);}
        std::set<std::string> installed;
        auto install=[&](const P2& p){if(p.degree()<=0&&p[0].degree()<=0)return;auto key=carrier_key(p);if(installed.count(key))return;
            auto residual=uncovered_carrier(p);
            charge_record();installed.insert(key);
            if(residual.degree()<=0&&residual[0].degree()<=0)return;
            auto curve=call([&]{return context.traits().construct_curve_2_object()(residual);});call([&]{CGAL::insert(arrangement,curve);});charge_record();curves.push_back(std::move(curve));};
        for(const auto& analysis:out.analyses){auto n=call([&]{return polynomial(analysis.numerator);}),d=call([&]{return polynomial(analysis.denominator);});
            charge_record(2);numerators.push_back({std::move(n),{}});denominators.push_back({std::move(d),{}});
            install(numerators.back().coefficients);install(denominators.back().coefficients);
            for(const auto& condition:analysis.original_denominators){auto p=call([&]{return polynomial(condition);});charge_record();conditions.push_back(p);install(p);}}
        for(int a=0;a<2;++a)for(int side=0;side<2;++side){AlgebraicPolynomial p;charge_record(2);p.terms={{0,0,text(-(side?upper[a]:lower[a]))},{a==0?1u:0u,a==1?1u:0u,"1"}};install(call([&]{return polynomial(p);}));}
    }
    void build(){
        for(auto* originals:{&numerators,&denominators})for(auto& original:*originals)prepare_axis_polynomial(original);
        if(!call([&]{return arrangement.is_valid();}))fail("ALGEBRAIC_NATIVE_INCIDENCE","native arrangement is invalid","algebraic native");
        collect_vertices();
        for(auto v:vertices){auto id=publish(0,v->point());out.supports[id].point=save_point(v->point());charge_record();vertex_ids.emplace(address(v),id);}
        for(auto h=arrangement.edges_begin();h!=arrangement.edges_end();++h){if(h->source()->is_at_open_boundary()||h->target()->is_at_open_boundary())continue;
            if(vertex_ids.count(address(h->source()))&&vertex_ids.count(address(h->target()))&&inside(midpoint(h->curve()).first)){charge_record();edges.push_back(h);}}
        auto edge_key=[&](Halfedge h){auto a=vertex_ids.at(address(h->source())),b=vertex_ids.at(address(h->target()));if(a>b)std::swap(a,b);
            return std::make_tuple(a,b,algebraic_polynomial_key(save(h->curve().curve().polynomial_2())),h->curve().is_vertical()? -1:h->curve().arcno());};
        std::sort(edges.begin(),edges.end(),[&](Halfedge a,Halfedge b){return edge_key(a)<edge_key(b);});
        for(auto h:edges){
            const auto [point,parameter]=midpoint(h->curve());
            auto id=publish(1,point,nullptr,&parameter);
            auto a=vertex_ids.at(address(h->source())),b=vertex_ids.at(address(h->target()));if(a>b)std::swap(a,b);
            AlgebraicArcSupport support;support.vertical=h->curve().is_vertical();
            support.carrier=save(call([&]{return support.vertical?h->curve().curve().polynomial_2():h->curve().curve().primitive_polynomial_2();}));support.endpoints={a,b};
            if(!support.vertical){support.interior_branch=h->curve().arcno();support.endpoint_branches={h->curve().arcno(CGAL::ARR_MIN_END),h->curve().arcno(CGAL::ARR_MAX_END)};}
            out.supports[id].arc=std::move(support);join(id,a);join(id,b);charge_record(2);edge_ids.emplace(address(h),id);edge_ids.emplace(address(h->twin()),id);}
        gather_samples();
        struct Candidate{Face face;AlgebraicFaceSupport support;std::string key;};std::vector<Candidate> candidates;
        for(auto face:faces){AlgebraicFaceSupport support;support.interior_point=face_samples.at(address(face));
            for(auto c=face->outer_ccbs_begin();c!=face->outer_ccbs_end();++c){charge_record();support.walks.push_back(walk(*c));}
            for(auto c=face->inner_ccbs_begin();c!=face->inner_ccbs_end();++c){charge_record();support.walks.push_back(walk(*c));}
            auto less=[](const auto& a,const auto& b){return std::lexicographical_compare(a.begin(),a.end(),b.begin(),b.end(),[](const auto& x,const auto& y){return std::tie(x.stratum,x.direction)<std::tie(y.stratum,y.direction);});};
            std::sort(support.walks.begin(),support.walks.end(),less);
            for(auto v=face->isolated_vertices_begin();v!=face->isolated_vertices_end();++v){auto found=vertex_ids.find(address(Vertex(v)));if(found!=vertex_ids.end()){charge_record();support.isolated_points.push_back(found->second);}}
            std::sort(support.isolated_points.begin(),support.isolated_points.end());auto key=face_key(support);charge_record();candidates.push_back({face,std::move(support),std::move(key)});}
        std::sort(candidates.begin(),candidates.end(),[](const auto& a,const auto& b){return a.key<b.key;});
        for(auto& candidate:candidates){
            const auto& q=candidate.support.interior_point;
            const std::array<Rational,2> exact{Rational(q[0]),Rational(q[1])};
            const auto p=call([&]{return Point(exact[0],exact[1]);});
            const auto id=publish(2,p,&exact);
            for(const auto& loop:candidate.support.walks)for(const auto& use:loop)join(id,use.stratum);
            for(auto point:candidate.support.isolated_points)join(id,point);
            out.supports[id].face=std::move(candidate.support);charge_record();face_ids.emplace(address(candidate.face),id);}
        for(auto v:vertices){AlgebraicEvent event;event.point=vertex_ids.at(address(v));
            if(v->is_isolated()){auto found=face_ids.find(address(v->face()));if(found!=face_ids.end())event.isolated_face=found->second;}
            else {
                // CGAL's incoming circulator advances clockwise. Reverse it to
                // get outgoing CCW occurrences, preserving high-order contacts.
                std::vector<Halfedge> outgoing;auto first=v->incident_halfedges(),h=first;do{charge_record();outgoing.push_back(h->twin());++h;}while(h!=first);std::reverse(outgoing.begin(),outgoing.end());
                for(auto branch:outgoing){auto found=edge_ids.find(address(branch));if(found==edge_ids.end())continue;auto id=found->second;charge_record(2);
                    event.branches.push_back({id,out.supports[id].arc->endpoints[0]==event.point?1:-1});
                    auto face=face_ids.find(address(branch->face()));event.sectors.push_back({face==face_ids.end()?std::optional<std::size_t>{}:std::optional<std::size_t>{face->second}});}
                if(!event.branches.empty()){std::size_t start=0;for(std::size_t i=1;i<event.branches.size();++i)if(std::tie(event.branches[i].arc,event.branches[i].direction)<std::tie(event.branches[start].arc,event.branches[start].direction))start=i;
                    std::rotate(event.branches.begin(),event.branches.begin()+static_cast<std::ptrdiff_t>(start),event.branches.end());std::rotate(event.sectors.begin(),event.sectors.begin()+static_cast<std::ptrdiff_t>(start),event.sectors.end());}
            }
            charge_record();out.events.push_back(std::move(event));}
        for(auto& cell:out.strata){std::sort(cell.boundary.begin(),cell.boundary.end());std::sort(cell.cofaces.begin(),cell.cofaces.end());}
        // The clipped graph includes the rectangle cycle and every isolated
        // point. Its bounded faces must satisfy the planar Euler identity.
        charge_record(vertices.size());std::vector<std::size_t> parent(vertices.size());for(std::size_t i=0;i<parent.size();++i)parent[i]=i;
        auto root=[&](std::size_t i){while(parent[i]!=i){parent[i]=parent[parent[i]];i=parent[i];}return i;};
        for(auto edge:edges){auto a=root(vertex_ids.at(address(edge->source()))),b=root(vertex_ids.at(address(edge->target())));parent[a]=b;}
        std::size_t components=0;for(std::size_t i=0;i<parent.size();++i)components+=root(i)==i;
        if(vertices.size()+faces.size()!=edges.size()+components)fail("ALGEBRAIC_CLIP_COVERAGE","clipped graph and complete strip faces violate exact planar coverage","algebraic native");
        if(out.used.points!=vertices.size()||out.used.arcs!=edges.size()||out.used.faces!=faces.size())
            fail("ALGEBRAIC_EXPORT_COVERAGE","not all clipped entities were exported","algebraic native");
    }
    AlgebraicPointQuery query(const std::array<std::string,2>& tokens){
        AlgebraicPointQuery result;
        const std::array<Rational,2> q{affine_coordinate(tokens[0],out.request.maximum_derived_bits),
            affine_coordinate(tokens[1],out.request.maximum_derived_bits)};
        for(int a=0;a<2;++a)if(q[a]<lower[a]||q[a]>upper[a]){result.state=StratifiedPointState::Outside;return result;}
        auto p=call([&]{return Point(q[0],q[1]);});CGAL::Arr_naive_point_location<NativeArrangement> locator(arrangement);auto located=call([&]{return locator.locate(p);});
        if(auto v=boost::get<Vertex>(&located))result.stratum=vertex_ids.at(address(*v));
        else if(auto h=boost::get<Halfedge>(&located))result.stratum=edge_ids.at(address(*h));
        else if(auto f=boost::get<Face>(&located))result.stratum=face_ids.at(address(*f));
        if(!result.stratum)fail("ALGEBRAIC_LOCATION","point was not mapped to the clipped stratification","algebraic query");
        const auto& cell=out.strata.at(*result.stratum);result.dimension=cell.dimension;result.signs=signs(p,&q,nullptr);
        result.state=cell.request_interior?StratifiedPointState::InteriorStratum:StratifiedPointState::RequestBoundary;
        for(const auto& z:out.zero){charge_record();result.zero_layers.push_back(z.trace);}return result;
    }
    StratifiedPointQuery query_stratum(const AlgebraicData& certified,const std::array<std::string,2>& tokens){
        StratifiedPointQuery result;
        const std::array<Rational,2> q{affine_coordinate(tokens[0],out.request.maximum_derived_bits),
            affine_coordinate(tokens[1],out.request.maximum_derived_bits)};
        for(int a=0;a<2;++a)if(q[a]<lower[a]||q[a]>upper[a]){result.state=StratifiedPointState::Outside;return result;}
        auto p=call([&]{return Point(q[0],q[1]);});
        CGAL::Arr_naive_point_location<NativeArrangement> locator(arrangement);
        charge_location();
        auto located=call([&]{return locator.locate(p);});
        if(const auto* face=boost::get<Face>(&located)){
            for(const auto& support:certified.supports)if(support.face){
                charge_node();
                const auto& a=support.face->interior_point;
                charge_record(a[0].size()+a[1].size());
                const auto witness=call([&]{return Point(Rational(a[0]),Rational(a[1]));});
                charge_location();
                const auto lookup=call([&]{return locator.locate(witness);});
                if(const auto* hit=boost::get<Face>(&lookup);hit&&*hit==*face){result.stratum=support.stratum;break;}
            }
        }else{
            collect_vertices();
            const auto ordinal=[&](Vertex v){
                const auto at=std::find_if(vertices.begin(),vertices.end(),[&](Vertex other){charge_node();return v==other;});
                if(at==vertices.end())fail("ALGEBRAIC_LOCATION","point is absent from the certified vertex order","algebraic query");
                return static_cast<std::size_t>(at-vertices.begin());
            };
            if(const auto* v=boost::get<Vertex>(&located))result.stratum=ordinal(*v);
            else if(const auto* h=boost::get<Halfedge>(&located)){
                auto a=ordinal((*h)->source()),b=ordinal((*h)->target());if(a>b)std::swap(a,b);
                const auto& curve=(*h)->curve();const auto vertical=curve.is_vertical();
                const auto polynomial=save(call([&]{return vertical?curve.curve().polynomial_2():curve.curve().primitive_polynomial_2();}));
                for(const auto& support:certified.supports)if(support.arc){
                    charge_node();const auto& arc=*support.arc;
                    if(arc.vertical==vertical&&arc.endpoints==std::array<std::size_t,2>{a,b}&&
                        (vertical||arc.interior_branch==curve.arcno())&&
                        std::equal(arc.carrier.terms.begin(),arc.carrier.terms.end(),polynomial.terms.begin(),polynomial.terms.end(),
                            [](const auto& x,const auto& y){charge_comparison();return x.u==y.u&&x.v==y.v&&x.coefficient==y.coefficient;})){
                        result.stratum=support.stratum;break;
                    }
                }
            }
        }
        if(!result.stratum)fail("ALGEBRAIC_LOCATION","point was not mapped to the certified clipped stratification","algebraic query");
        const auto& cell=certified.strata.at(*result.stratum);result.dimension=cell.dimension;
        result.state=cell.request_interior?StratifiedPointState::InteriorStratum:StratifiedPointState::RequestBoundary;
        return result;
    }
    AlgebraicPosition locate(std::size_t id,const std::optional<std::string>& parameter,const std::string& width,AnalysisWork& work){
        if(id>=out.strata.size())fail("ALGEBRAIC_STRATUM","foreign or invalid stratum index","algebraic locate");
        auto tolerance=affine_coordinate(width,out.request.maximum_derived_bits);if(tolerance<=0)fail("ALGEBRAIC_WIDTH","width must be positive","algebraic locate");
        Point p;
        if(!parameter){if(out.strata[id].dimension!=0)fail("ALGEBRAIC_POINT","stratum is not a point","algebraic locate");p=vertices.at(id)->point();}
        else {if(out.strata[id].dimension!=1)fail("ALGEBRAIC_ARC","stratum is not an arc","algebraic locate");
            const auto& arc=out.supports[id].arc.value();auto q=affine_coordinate(*parameter,out.request.maximum_derived_bits);const auto& a=vertices.at(arc.endpoints[0])->point();const auto& b=vertices.at(arc.endpoints[1])->point();
            auto lower_coordinate=arc.vertical?call([&]{return a.y();}):a.x(),upper_coordinate=arc.vertical?call([&]{return b.y();}):b.x();
            if(cmp(A1(q),lower_coordinate)<=0||cmp(A1(q),upper_coordinate)>=0)fail("ALGEBRAIC_ARC_PARAMETER","parameter is outside the open exact arc domain","algebraic locate");
            if(arc.vertical){auto horizontal=call([&]{return context.kernel().construct_curve_2_object()(polynomial({{{0,0,text(-q)},{0,1,"1"}}}));});p=call([&]{return Point(a.x(),horizontal,0);});}
            else {const auto& native=edges.at(id-vertices.size())->curve();p=call([&]{return Point(A1(q),native.curve(),native.arcno());});}}
        std::array<A1,2> coordinate{p.x(),call([&]{return p.y();})};std::size_t steps=0;AlgebraicPosition result;
        try{for(int a=0;a<2;++a)while(coordinate[a].high()-coordinate[a].low()>tolerance){
                if(steps>=work.budget.line.maximum_refinement_steps)break;
                charge_refinement();++steps;call([&]{coordinate[a].refine();});}}
        catch(const Failure& e){result.diagnostics.push_back(e.diagnostic);}
        for(int a=0;a<2;++a){auto low=coordinate[a].low(),high=coordinate[a].high();derived(low);derived(high);result.lower[a]=text(low);result.upper[a]=text(high);}
        result.target_reached=true;for(int a=0;a<2;++a)result.target_reached&=Rational(result.upper[a])-Rational(result.lower[a])<=tolerance;
        if(!result.target_reached)result.diagnostics.push_back({"ALGEBRAIC_REFINEMENT_BUDGET","reliable bounds retained; requested width not reached","algebraic locate"});
        return result;
    }
};
void reconstruction(const AlgebraicData& original,AlgebraicData& copy){
    std::size_t records=original.planes.size()+original.analyses.size()+original.zero.size();
    for(const auto& a:original.analyses){records+=a.numerator.terms.size()+a.denominator.terms.size()+a.original_denominators.size();for(const auto& q:a.original_denominators)records+=q.terms.size();}
    charge_record(records);copy.request=original.request;copy.planes=original.planes;copy.analyses=original.analyses;copy.zero=original.zero;
}
}
void algebraic_native_build(AlgebraicData& out){charge_node();++out.used.native_calls;Native native(out);native.build();}
AlgebraicPointQuery algebraic_query(const AlgebraicData& original,const std::array<std::string,2>& point,AnalysisWork& work){
    const auto before=work.used;AlgebraicPointQuery result;if(original.completeness!=LineCompleteness::Complete){result.diagnostics.push_back({"ALGEBRAIC_QUERY_PARTIAL","partition is incomplete","algebraic query"});return result;}
    AlgebraicData copy(original.definition);
    try{reconstruction(original,copy);charge_node();++copy.used.native_calls;++copy.used.reconstructions;Native native(copy);native.build();result=native.query(point);}
    catch(const Failure& e){result.diagnostics.push_back(e.diagnostic);}
    catch(const std::exception& e){result.diagnostics.push_back({"ALGEBRAIC_NATIVE_EXCEPTION",e.what(),"algebraic query"});}
    result.consumption=difference(work.used,before);result.native_calls=copy.used.native_calls;result.reconstructions=copy.used.reconstructions;return result;
}
StratifiedPointQuery algebraic_query_stratum(const AlgebraicData& original,const std::array<std::string,2>& point,AnalysisWork& work){
    const auto before=work.used;StratifiedPointQuery result;
    if(original.completeness!=LineCompleteness::Complete){
        result.diagnostics.push_back({"ALGEBRAIC_QUERY_PARTIAL","partition is incomplete","algebraic query"});return result;
    }
    AlgebraicData copy(original.definition);
    try{reconstruction(original,copy);charge_node();Native native(copy);result=native.query_stratum(original,point);}
    catch(const Failure& e){result.diagnostics.push_back(e.diagnostic);}
    catch(const std::exception& e){result.diagnostics.push_back({"ALGEBRAIC_NATIVE_EXCEPTION",e.what(),"algebraic query"});}
    result.consumption=difference(work.used,before);return result;
}
AlgebraicPosition algebraic_locate(const AlgebraicData& original,std::size_t id,const std::optional<std::string>& parameter,const std::string& width,AnalysisWork& work){
    const auto before=work.used;AlgebraicPosition result;if(original.completeness!=LineCompleteness::Complete){result.diagnostics.push_back({"ALGEBRAIC_QUERY_PARTIAL","partition is incomplete","algebraic locate"});return result;}
    AlgebraicData copy(original.definition);
    try{charge_location();reconstruction(original,copy);charge_node();++copy.used.native_calls;++copy.used.reconstructions;Native native(copy);native.build();result=native.locate(id,parameter,width,work);}
    catch(const Failure& e){result.diagnostics.push_back(e.diagnostic);}
    catch(const std::exception& e){result.diagnostics.push_back({"ALGEBRAIC_NATIVE_EXCEPTION",e.what(),"algebraic locate"});}
    result.consumption=difference(work.used,before);result.native_calls=copy.used.native_calls;result.reconstructions=copy.used.reconstructions;return result;
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 18:38 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 18:43 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 20:26 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 20:39 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 20:42 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 20:46 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 20:49 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 20:54 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-17 11:00 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-17 12:28 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-17 17:58 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-18 11:17 +0800 | Kunpeng Zhong | edit (Codex-assisted)
