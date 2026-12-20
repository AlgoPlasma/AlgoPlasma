// SPDX-License-Identifier: GPL-3.0-only
#include "algebraic_joint.hpp"
#include "adaptive_joint_reuse.hpp"
#include "algebraic_context.hpp"
#include "planar_affine_detail.hpp"
#include <boost/variant/get.hpp>
#include <CGAL/Polynomial_traits_d.h>
#include <algorithm>
#include <limits>
#include <tuple>
namespace algoplasma::geometry::implicit::detail {
namespace {
using Context=AlgebraicContext;
using K=Context::Kernel;
using Traits=Context::Traits;
using P1=CGAL::Polynomial<Integer>;
using P2=Traits::Polynomial_2;
using A1=K::Algebraic_real_1;
using Point=Traits::Point_2;
using Curve=Traits::Curve_2;
using Arc=Traits::X_monotone_curve_2;
using Monotone=boost::variant<Point,Arc>;
using Intersection=boost::variant<std::pair<Point,unsigned>,Arc>;
struct Counts {std::size_t native=0,reconstructions=0;};
Context enter_context(Counts& count){charge_node();++count.native;return Context();}
/// Meter project-owned native result references before insertion. Internal CGAL
/// scratch remains part of the bounded opaque native call, not a project vector.
template<class Vector> struct Output {
    Vector* values;
    std::size_t limit;
    Output& operator*(){return *this;}
    Output& operator++(){return *this;}
    Output operator++(int){return *this;}
    Output& operator=(const typename Vector::value_type& value){
        if(values->size()>=limit)fail("JOINT_ENTITY_BUDGET","native output exceeds the configured entity limit","algebraic joint");
        charge_record();values->push_back(value);return *this;
    }
};
/// One allowance spans the new common-curve decomposition and every subsequent
/// intersection. Existing restore/output helpers retain their original limits.
template<class Vector> struct RegularOutput {
    Vector* values;
    std::size_t* cumulative;
    std::size_t limit;
    RegularOutput& operator*(){return *this;}
    RegularOutput& operator++(){return *this;}
    RegularOutput operator++(int){return *this;}
    RegularOutput& operator=(const typename Vector::value_type& value){
        if(*cumulative>=limit)
            fail("JOINT_ENTITY_BUDGET","common carrier outputs exceed the cumulative reference limit","regular carrier");
        charge_record();++*cumulative;values->push_back(value);return *this;
    }
};
class NativeSession {
    Context context;
    AnalysisWork& work;
    const JointLimits& limits;
    Counts& counts;
    std::size_t address_degree=0;
public:
    NativeSession(AnalysisWork& w,const JointLimits& l,Counts& c)
      :context(enter_context(c)),work(w),limits(l),counts(c){
        // A clipped A1 arrangement includes at most four degree-one rectangle
        // carriers. Bezout/resultant degree <= sum(degrees)^2 bounds its point
        // coordinate addresses. General supplied addresses outside this bounded
        // class are explicitly unsupported, never narrowed to source degree.
        if(l.degree_sum>std::numeric_limits<std::size_t>::max()-4)
            fail("JOINT_DERIVED_DEGREE_BUDGET","degree-sum bound overflows","algebraic joint");
        const auto sum=std::max(l.degree,l.degree_sum+4);
        if(!sum||sum>static_cast<std::size_t>(std::numeric_limits<int>::max())/sum)
            fail("JOINT_DERIVED_DEGREE_BUDGET","derived degree bound exceeds native index capacity","algebraic joint");
        address_degree=sum*sum;
        if(!l.entities||!l.derived_bits)fail("JOINT_ENTITY_BUDGET","positive derived/output limits required","algebraic joint");
    }
    template<class F>decltype(auto) call(F&& function){charge_node();++counts.native;return function();}
    int compare(const A1& a,const A1& b){return static_cast<int>(call([&]{return context.kernel().compare_1_object()(a,b);}));}
    int compare(const Point& a,const Point& b){return static_cast<int>(call([&]{return context.traits().compare_xy_2_object()(a,b);}));}
    void coordinate_axis(int axis){
        charge_node();
        if(axis!=0&&axis!=1)
            fail("JOINT_COORDINATE_AXIS","local coordinate axis must be 0 (u) or 1 (v)","algebraic joint");
    }
    A1 coordinate(const Point& point,int axis){
        // A Point's y may trigger exact elimination. Keep that lazy work in
        // this counted call, under the same bound kernel and execution scope.
        return call([&]{return axis==0?point.x():point.y();});
    }
    A1 independent_root(const AlgebraicRootAddress& input){
        ++counts.reconstructions;
        return restore_root(input);
    }
    void bits(const Integer& z){if(mpz_sizeinbase(z.get_mp(),2)>limits.derived_bits)fail("JOINT_DERIVED_BUDGET","integer exceeds derived bit limit","algebraic joint");}
    void bits(const Rational& q){if(affine_bits(q)>limits.derived_bits)fail("JOINT_DERIVED_BUDGET","rational exceeds derived bit limit","algebraic joint");}
    Rational rational(const std::string& token){charge_node();return affine_coordinate(token,limits.derived_bits);}
    Integer integer(const std::string& token){auto q=rational(token);if(mpz_cmp_ui(mpq_denref(q.get_mp()),1)!=0)fail("JOINT_INTEGER","root polynomial requires exact integer coefficients","algebraic joint");return Integer(mpq_numref(q.get_mp()));}
    void room(std::size_t n){if(n>limits.entities)fail("JOINT_ENTITY_BUDGET","descriptor exceeds entity limit before allocation","algebraic joint");charge_record(n);}
    void event_capacity(const JointNeedsSubdivision& needs){
        if(needs.events.size()>=limits.entities)
            fail("JOINT_ENTITY_BUDGET","transformed event collection exceeds entity limit","algebraic joint");
    }
    P2 polynomial(const AlgebraicPolynomial& source,bool point_witness=false){
        const auto degree=point_witness?address_degree:limits.degree;
        const auto terms=point_witness?limits.entities:limits.terms;
        if(source.terms.size()>terms)fail("JOINT_TERM_BUDGET","carrier exceeds bounded term count","algebraic joint");
        room(source.terms.size());std::vector<Rational> coefficients;coefficients.reserve(source.terms.size());Integer scale(1);
        for(const auto& term:source.terms){
            charge_node();if(term.u>degree||term.v>degree||term.u>degree-term.v)fail("JOINT_DEGREE_BUDGET","carrier exceeds its input/derived degree class","algebraic joint");
            auto q=rational(term.coefficient);Integer den(mpq_denref(q.get_mp()));
            if(mpz_sizeinbase(scale.get_mp(),2)+mpz_sizeinbase(den.get_mp(),2)>limits.derived_bits)
                fail("JOINT_DERIVED_BUDGET","denominator clearing checked before expansion","algebraic joint");
            mpz_lcm(scale.get_mp(),scale.get_mp(),den.get_mp());bits(scale);coefficients.push_back(std::move(q));
        }
        const P2 u(P1(Integer(0),Integer(1))),v(P1(Integer(0)),P1(Integer(1)));P2 result(P1(Integer(0)));
        std::size_t sum_bits=0;for(std::size_t n=source.terms.size();n;n>>=1)++sum_bits;
        for(std::size_t i=0;i<source.terms.size();++i){const auto& q=coefficients[i];Integer numerator(mpq_numref(q.get_mp())),denominator(mpq_denref(q.get_mp()));
            if(mpz_sizeinbase(numerator.get_mp(),2)+mpz_sizeinbase(scale.get_mp(),2)+sum_bits>limits.derived_bits)
                fail("JOINT_DERIVED_BUDGET","coefficient growth checked before carrier construction","algebraic joint");
            auto coefficient=numerator*(scale/denominator);bits(coefficient);P2 term{P1(coefficient)};
            for(unsigned j=0;j<source.terms[i].u;++j)term=call([&]{return term*u;});
            for(unsigned j=0;j<source.terms[i].v;++j)term=call([&]{return term*v;});
            result=call([&]{return result+term;});
        }
        return result;
    }
    Curve curve(const P2& p){if(p.degree()<=0&&p[0].degree()<=0)fail("JOINT_CARRIER_CONSTANT","nonconstant nonzero carrier required","algebraic joint");return call([&]{return context.kernel().construct_curve_2_object()(p);});}
    AlgebraicPolynomial save_polynomial(const P2& p){AlgebraicPolynomial result;
        for(int v=0;v<=p.degree();++v)for(int u=0;u<=p[v].degree();++u){
            charge_node();if(p[v][u]==0)continue;bits(p[v][u]);if(result.terms.size()>=limits.entities)fail("JOINT_ENTITY_BUDGET","saved carrier exceeds output limit","algebraic joint");
            charge_record();result.terms.push_back({static_cast<unsigned>(u),static_cast<unsigned>(v),text(p[v][u])});}
        std::sort(result.terms.begin(),result.terms.end(),[](const auto& a,const auto& b){return std::tie(a.u,a.v)<std::tie(b.u,b.v);});return result;
    }
    AlgebraicRootAddress address(const A1& value){auto p=value.polynomial();if(static_cast<std::size_t>(p.degree())>address_degree)fail("JOINT_DERIVED_DEGREE_BUDGET","generated coordinate polynomial exceeds bounded elimination degree","algebraic joint");
        AlgebraicRootAddress result;room(static_cast<std::size_t>(p.degree())+1);for(int i=0;i<=p.degree();++i){bits(p[i]);result.polynomial.push_back(text(p[i]));}
        auto lo=value.low(),hi=value.high();bits(lo);bits(hi);result.lower=text(lo);result.upper=text(hi);return result;
    }
    A1 restore_root(const AlgebraicRootAddress& input){
        if(input.polynomial.size()<2||input.polynomial.size()-1>address_degree)fail("JOINT_ROOT_DEGREE","invalid or excessive root-address degree","algebraic joint");
        room(input.polynomial.size());std::vector<Integer> coefficients;coefficients.reserve(input.polynomial.size());for(const auto& s:input.polynomial)coefficients.push_back(integer(s));
        if(coefficients.back()==0)fail("JOINT_ROOT_POLYNOMIAL","root polynomial must have nonzero leading coefficient","algebraic joint");
        P1 p(coefficients.begin(),coefficients.end());auto lo=rational(input.lower),hi=rational(input.upper);
        if(lo>hi)fail("JOINT_ROOT_INTERVAL","root isolating bounds are reversed","algebraic joint");
        if(lo==hi){A1 value(lo);if(!call([&]{return context.kernel().is_zero_at_1_object()(p,value);}))fail("JOINT_ROOT_INTERVAL","rational address is not a polynomial root","algebraic joint");return value;}
        std::vector<A1> roots;call([&]{context.kernel().solve_1_object()(p,false,Output<std::vector<A1>>{&roots,limits.entities});});
        std::size_t count=0;std::optional<A1> selected;for(const auto& root:roots)if(compare(root,A1(lo))>=0&&compare(root,A1(hi))<=0){++count;selected=root;}
        if(count!=1)fail("JOINT_ROOT_UNIQUENESS","closed address must contain one distinct real root","algebraic joint");
        // The solver handles multiplicities; reuse its certified root rather
        // than passing a possibly nonsquarefree input to an isolating ctor.
        return *selected;
    }
    Point restore(const AlgebraicPointSupport& input){++counts.reconstructions;auto c=curve(polynomial(input.carrier,true));auto u=restore_root(input.x);auto status=call([&]{return c.status_line_at_exact_x(u);});
        if(status.covers_line())fail("JOINT_POINT_ZERO_FIBER","point carrier is zero on the complete selected fiber","algebraic joint");
        if(input.fiber_ordinal>=static_cast<std::size_t>(status.number_of_events())||input.fiber_ordinal>static_cast<std::size_t>(std::numeric_limits<int>::max()))
            fail("JOINT_POINT_ORDINAL","point fiber ordinal is out of range","algebraic joint");
        return call([&]{return Point(u,c,static_cast<int>(input.fiber_ordinal));});
    }
    int ordinal(const Curve& c,const Point& p){auto status=call([&]{return c.status_line_at_exact_x(p.x());});if(status.covers_line())return -1;
        for(int i=0;i<status.number_of_events();++i){auto candidate=call([&]{return Point(p.x(),c,i);});if(compare(candidate,p)==0)return i;}return -1;}
    P2 horizontal(const A1& v){auto p=v.polynomial();if(static_cast<std::size_t>(p.degree())>address_degree)fail("JOINT_DERIVED_DEGREE_BUDGET","coordinate witness exceeds derived degree limit","algebraic joint");
        room(static_cast<std::size_t>(p.degree())+1);std::vector<P1> coefficients;for(int i=0;i<=p.degree();++i){bits(p[i]);coefficients.emplace_back(p[i]);}return P2(coefficients.begin(),coefficients.end());}
    AlgebraicPointSupport save(const Point& p){auto c=p.curve();int branch=ordinal(c,p);
        if(branch<0){c=curve(horizontal(call([&]{return p.y();})));branch=ordinal(c,p);}
        if(branch<0)fail("JOINT_POINT_CARRIER","cannot establish a nonzero-fiber point encoding witness","algebraic joint");
        charge_record();AlgebraicPointSupport result;result.carrier=save_polynomial(c.polynomial_2());result.x=address(p.x());result.fiber_ordinal=static_cast<std::size_t>(branch);return result;
    }
    std::vector<Monotone> monotone(const Curve& c){std::vector<Monotone> result;call([&]{context.traits().make_x_monotone_2_object()(c,Output<std::vector<Monotone>>{&result,limits.entities});});return result;}
    bool on(const Arc& a,const Point& p){return call([&]{return context.traits().is_on_2_object()(p,a);});}
    JointContainment classify(const Arc& a,const Point& p){if(!on(a,p))return JointContainment::Outside;
        if(compare(p,a.curve_end(CGAL::ARR_MIN_END))==0)return JointContainment::LowerEndpoint;
        if(compare(p,a.curve_end(CGAL::ARR_MAX_END))==0)return JointContainment::UpperEndpoint;
        return JointContainment::Interior;}
    Arc restore(const JointArcSupport& input){++counts.reconstructions;auto a=restore(input.endpoints[0]),b=restore(input.endpoints[1]);auto c=curve(polynomial(input.carrier));
        if(!call([&]{return context.kernel().is_zero_at_2_object()(c.polynomial_2(),a.xy());})||!call([&]{return context.kernel().is_zero_at_2_object()(c.polynomial_2(),b.xy());}))
            fail("JOINT_ARC_ENDPOINT","endpoint does not lie on the arc carrier","algebraic joint");
        if(input.vertical){if(input.interior_branch!=-1||input.endpoint_branches!=std::array<int,2>{-1,-1})fail("JOINT_ARC_BRANCH","vertical arcs have three unused -1 branch numbers","algebraic joint");
            if(compare(a.x(),b.x())!=0||compare(call([&]{return a.y();}),call([&]{return b.y();}))>=0)fail("JOINT_ARC_ORDER","vertical endpoints require equal u and strictly increasing v","algebraic joint");
            auto status=call([&]{return c.status_line_at_exact_x(a.x());});if(!status.covers_line())fail("JOINT_ARC_VERTICAL","vertical arc carrier must contain the complete fixed-u line","algebraic joint");
        }else if(input.interior_branch<0||input.endpoint_branches[0]<0||input.endpoint_branches[1]<0||compare(a.x(),b.x())>=0)
            fail("JOINT_ARC_ORDER","nonvertical arc needs increasing u and nonnegative branches","algebraic joint");
        // Select a genuine native monotone segment and then trim it. Never
        // manufacture an Arc with unverified endpoint/branch combinations.
        auto pieces=monotone(c);std::optional<Arc> found;
        for(const auto& item:pieces){const auto* arc=boost::get<Arc>(&item);if(!arc||arc->is_vertical()!=input.vertical)continue;
            if(!input.vertical&&arc->arcno()!=input.interior_branch)continue;
            if(!on(*arc,a)||!on(*arc,b))continue;
            auto trimmed=call([&]{return arc->trim(a,b);});
            if(!input.vertical&&(trimmed.arcno(CGAL::ARR_MIN_END)!=input.endpoint_branches[0]||trimmed.arcno(CGAL::ARR_MAX_END)!=input.endpoint_branches[1]))continue;
            if(found)fail("JOINT_ARC_AMBIGUOUS","more than one native segment matches the descriptor","algebraic joint");
            found=std::move(trimmed);
        }
        if(!found)fail("JOINT_ARC_BRANCH","descriptor is not one certified native monotone trimmed branch","algebraic joint");
        return *found;
    }
    JointArcSupport save(const Arc& a){charge_record();JointArcSupport result;result.vertical=a.is_vertical();result.carrier=save_polynomial(a.curve().polynomial_2());
        result.endpoints={save(a.curve_end(CGAL::ARR_MIN_END)),save(a.curve_end(CGAL::ARR_MAX_END))};
        if(!result.vertical){result.interior_branch=a.arcno();result.endpoint_branches={a.arcno(CGAL::ARR_MIN_END),a.arcno(CGAL::ARR_MAX_END)};}return result;}
    AlgebraicPointSupport copy(const AlgebraicPointSupport& p){charge_record();room(p.carrier.terms.size());room(p.x.polynomial.size());return p;}
    JointArcSupport copy(const JointArcSupport& a){charge_record();room(a.carrier.terms.size());auto p=copy(a.endpoints[0]),q=copy(a.endpoints[1]);JointArcSupport result;result.carrier=a.carrier;result.endpoints={std::move(p),std::move(q)};result.vertical=a.vertical;result.interior_branch=a.interior_branch;result.endpoint_branches=a.endpoint_branches;return result;}
    std::vector<Intersection> intersections(const Arc& a,const Arc& b){std::vector<Intersection> result;call([&]{context.traits().intersect_2_object()(a,b,Output<std::vector<Intersection>>{&result,limits.entities});});return result;}
    void split_arc(const Arc& a,const Point& p,Arc& lower,Arc& upper){call([&]{context.traits().split_2_object()(a,p,lower,upper);});}
    int same_side_germs(const JointArcSupport& first,JointArcEnd first_end,
        const JointArcSupport& second,JointArcEnd second_end,
        const AlgebraicPointSupport& input,JointGermSide side){
        auto valid_end=[](JointArcEnd e){return e==JointArcEnd::Lower||e==JointArcEnd::Upper;};
        if(!valid_end(first_end)||!valid_end(second_end))
            fail("JOINT_GERM_END","endpoint occurrence must be Lower or Upper","algebraic joint");
        if(side!=JointGermSide::Left&&side!=JointGermSide::Right)
            fail("JOINT_GERM_SIDE","germ side must be Left or Right","algebraic joint");
        charge_comparison();auto a=restore(first),b=restore(second);auto p=restore(input);
        const auto a_end=first_end==JointArcEnd::Lower?CGAL::ARR_MIN_END:CGAL::ARR_MAX_END;
        const auto b_end=second_end==JointArcEnd::Lower?CGAL::ARR_MIN_END:CGAL::ARR_MAX_END;
        if(compare(a.curve_end(a_end),p)!=0||compare(b.curve_end(b_end),p)!=0)
            fail("JOINT_GERM_ENDPOINT","declared endpoints must equal the complete common point","algebraic joint");
        if(a.is_vertical()||b.is_vertical())
            fail("JOINT_GERM_VERTICAL","same-side comparison requires two nonvertical trims","algebraic joint");
        const auto required=side==JointGermSide::Right?JointArcEnd::Lower:JointArcEnd::Upper;
        if(first_end!=required||second_end!=required)
            fail("JOINT_GERM_CONFIGURATION","declared ends do not extend into the requested common side","algebraic joint");
        room(1);
        // These native functors compare immediate germs, including higher-order
        // contacts. All native incidence/side preconditions were proved above.
        return static_cast<int>(call([&]{return side==JointGermSide::Right?
            context.traits().compare_y_at_x_right_2_object()(a,b,p):
            context.traits().compare_y_at_x_left_2_object()(a,b,p);}));
    }
    AlgebraicPointSupport point_at_parameter(const JointArcSupport& input,const std::string& token){
        auto arc=restore(input);auto q=rational(token);A1 exact(q);
        const int axis=arc.is_vertical()?1:0;
        auto lower=coordinate(arc.curve_end(CGAL::ARR_MIN_END),axis);
        auto upper=coordinate(arc.curve_end(CGAL::ARR_MAX_END),axis);
        if(compare(exact,lower)<=0||compare(exact,upper)>=0)
            fail("JOINT_PARAMETER_DOMAIN","parameter must lie strictly inside the actual trimmed arc","algebraic joint");
        // Intersect the actual trim with a degree-one exact fiber. In particular,
        // do not reuse a carrier branch ordinal across unrelated carrier events.
        room(2);AlgebraicPolynomial fiber;
        fiber.terms={{0,0,text(-q)},{axis==0?1u:0u,axis==1?1u:0u,"1"}};
        auto c=curve(polynomial(fiber,true));std::optional<Point> selected;
        for(const auto& piece:monotone(c)){
            charge_node();const auto* line=boost::get<Arc>(&piece);if(!line)continue;
            for(const auto& hit:intersections(arc,*line)){
                charge_node();const auto* point=boost::get<std::pair<Point,unsigned>>(&hit);
                if(!point)fail("JOINT_PARAMETER_UNIQUENESS","exact parameter fiber unexpectedly overlaps the trim","algebraic joint");
                if(classify(arc,point->first)!=JointContainment::Interior||compare(coordinate(point->first,axis),exact)!=0)
                    fail("JOINT_PARAMETER_INCIDENCE","native fiber point lacks exact interior incidence","algebraic joint");
                if(selected){if(compare(*selected,point->first)!=0)
                    fail("JOINT_PARAMETER_UNIQUENESS","multiple distinct points on one parameter fiber","algebraic joint");
                }else{room(1);selected=point->first;}
            }
        }
        if(!selected)fail("JOINT_PARAMETER_UNIQUENESS","actual trim has no point on the exact interior fiber","algebraic joint");
        return save(*selected);
    }
    void regular_polynomial(const P2& p){
        std::size_t terms=0;
        for(int v=0;v<=p.degree();++v)for(int u=0;u<=p[v].degree();++u){
            charge_node();if(p[v][u]==0)continue;
            const auto a=static_cast<std::size_t>(u),b=static_cast<std::size_t>(v);
            if(a>limits.degree||b>limits.degree||a>limits.degree-b)
                fail("JOINT_DEGREE_BUDGET","derived common carrier exceeds structural degree limit","regular carrier");
            if(++terms>limits.terms)
                fail("JOINT_TERM_BUDGET","derived common carrier exceeds structural term limit","regular carrier");
            bits(p[v][u]);
        }
    }
    bool regular_constant(const P2& p){return p.degree()<=0&&p[0].degree()<=0;}
    void regular_coordinate(const A1& value){
        call([&]{const auto& p=value.polynomial();
            if(static_cast<std::size_t>(p.degree())>address_degree)
                fail("JOINT_DERIVED_DEGREE_BUDGET","common output coordinate exceeds derived degree limit","regular carrier");
            for(int i=0;i<=p.degree();++i){charge_node();bits(p[i]);}
            bits(value.low());bits(value.high());
        });
    }
    void regular_point(const Point& p){regular_coordinate(p.x());regular_coordinate(call([&]{return p.y();}));}
    void regular_arc(const Arc& a){
        regular_polynomial(a.curve().polynomial_2());
        // A decomposition piece may be unbounded (e.g. the full line u=0).
        // Only actual finite endpoints are algebraic point addresses.
        if(a.is_finite(CGAL::ARR_MIN_END))regular_point(a.curve_end(CGAL::ARR_MIN_END));
        if(a.is_finite(CGAL::ARR_MAX_END))regular_point(a.curve_end(CGAL::ARR_MAX_END));
    }
    P2 regular_derivative(const P2& p,int axis){
        // Differentiation only multiplies each coefficient by its exponent.
        // Check a conservative product-bit bound before doing that expansion.
        for(int v=0;v<=p.degree();++v)for(int u=0;u<=p[v].degree();++u){
            charge_node();const auto& coefficient=p[v][u];if(coefficient==0)continue;
            const auto exponent=static_cast<unsigned>(axis==0?u:v);if(exponent<=1)continue;
            std::size_t growth=0;for(auto n=exponent-1;n;n>>=1)++growth;
            if(growth>limits.derived_bits||mpz_sizeinbase(coefficient.get_mp(),2)>limits.derived_bits-growth)
                fail("JOINT_DERIVED_BUDGET","derivative coefficient growth checked before multiplication","regular carrier");
        }
        auto derivative=call([&]{return typename CGAL::Polynomial_traits_d<P2>::Differentiate()(p,axis);});
        regular_polynomial(derivative);return derivative;
    }
    JointRegularityProof regular_unproved(JointRegularityReason reason){
        charge_record();JointRegularityProof result;result.reason=reason;return result;
    }
    JointRegularityProof common_regular(const JointArcSupport& first,JointArcEnd first_end,
        const JointArcSupport& second,JointArcEnd second_end,const AlgebraicPointSupport& input){
        auto end=[](JointArcEnd value){
            if(value!=JointArcEnd::Lower&&value!=JointArcEnd::Upper)
                fail("JOINT_REGULAR_END","endpoint occurrence must be Lower or Upper","regular carrier");
            return value==JointArcEnd::Lower?CGAL::ARR_MIN_END:CGAL::ARR_MAX_END;
        };
        const auto a_end=end(first_end),b_end=end(second_end);
        auto a=restore(first),b=restore(second);auto point=restore(input);
        if(compare(a.curve_end(a_end),point)!=0||compare(b.curve_end(b_end),point)!=0)
            fail("JOINT_REGULAR_ENDPOINT","declared arc endpoint is not the complete joint point","regular carrier");
        auto p=call([&]{return context.kernel().make_square_free_2_object()(polynomial(first.carrier));});
        regular_polynomial(p);
        auto q=call([&]{return context.kernel().make_square_free_2_object()(polynomial(second.carrier));});
        regular_polynomial(q);
        P2 g,q1,q2;
        // This bool means coprime/constant gcd, NOT successful computation.
        call([&]{return context.kernel().make_coprime_2_object()(p,q,g,q1,q2);});
        regular_polynomial(g);regular_polynomial(q1);regular_polynomial(q2);
        if(regular_constant(g))return regular_unproved(JointRegularityReason::NoCommonCarrier);
        auto common=curve(g);std::size_t output_refs=0;
        std::vector<Monotone> pieces;
        call([&]{context.traits().make_x_monotone_2_object()(common,
            RegularOutput<std::vector<Monotone>>{&pieces,&output_refs,limits.entities});});
        std::array<std::optional<Arc>,2> covering;
        for(std::size_t i=0;i<2;++i){
            const auto& source=i==0?a:b;
            for(const auto& piece:pieces){
                charge_node();const auto* candidate=boost::get<Arc>(&piece);
                if(!candidate){regular_point(*boost::get<Point>(&piece));continue;}
                regular_arc(*candidate);
                std::vector<Intersection> intersections;
                call([&]{context.traits().intersect_2_object()(source,*candidate,
                    RegularOutput<std::vector<Intersection>>{&intersections,&output_refs,limits.entities});});
                for(const auto& value:intersections){
                    charge_node();const auto* overlap=boost::get<Arc>(&value);
                    if(!overlap){regular_point(boost::get<std::pair<Point,unsigned>>(value).first);continue;}
                    regular_arc(*overlap);
                    // Actual native overlap is a subset of source AND common.
                    // Exact full endpoints therefore prove the whole trim;
                    // endpoints alone without this overlap would be insufficient.
                    if(same_trim(*overlap,source)&&!covering[i]){charge_record();covering[i]=*overlap;}
                }
                if(covering[i])break;
            }
            if(!covering[i])return regular_unproved(JointRegularityReason::TrimCoverageUnproved);
        }
        std::optional<int> nonzero;
        for(int axis=0;axis<2&&!nonzero;++axis){
            auto derivative=regular_derivative(g,axis);
            const bool zero=regular_constant(derivative)?derivative[0][0]==0:
                call([&]{return context.kernel().is_zero_at_2_object()(derivative,point.xy());});
            if(!zero)nonzero=axis;
        }
        if(!nonzero)return regular_unproved(JointRegularityReason::NonzeroPartialUnproved);
        charge_record();JointRegularityProof result;result.state=JointRegularityState::ProvenRegular;
        result.common_carrier=save_polynomial(g);
        for(std::size_t i=0;i<2;++i)result.covering_overlaps[i]=save(*covering[i]);
        result.nonzero_partial_axis=nonzero;return result;
    }
    Point swapped(const Point& p){auto v=call([&]{return p.y();});return call([&]{return Point(v,p.x());});}
    JointPointTransport transport(const AlgebraicPointSupport& input,const Point& p){auto target=swapped(p);AlgebraicPolynomial source;room(input.carrier.terms.size());source=input.carrier;for(auto& t:source.terms)std::swap(t.u,t.v);
        auto c=curve(polynomial(source,true));int branch=ordinal(c,target);charge_record(2);JointPointTransport result;result.original=copy(input);
        if(branch<0){c=curve(horizontal(p.x()));branch=ordinal(c,target);result.witness=JointPointWitness::CoordinatePolynomial;}
        if(branch<0)fail("JOINT_POINT_TRANSPORT","swapped exact coordinate pair lacks encoding witness","algebraic joint");
        result.swapped.carrier=save_polynomial(c.polynomial_2());result.swapped.x=address(target.x());result.swapped.fiber_ordinal=static_cast<std::size_t>(branch);return result;
    }
    bool same_trim(const Arc& a,const Arc& b){return compare(a.curve_end(CGAL::ARR_MIN_END),b.curve_end(CGAL::ARR_MIN_END))==0&&compare(a.curve_end(CGAL::ARR_MAX_END),b.curve_end(CGAL::ARR_MAX_END))==0;}
    bool horizontal_arc(const Arc& a,const Point& p,const Point& q){if(compare(call([&]{return p.y();}),call([&]{return q.y();}))!=0)return false;
        auto c=curve(horizontal(call([&]{return p.y();})));
        for(const auto& item:monotone(c)) {
            if(const auto* candidate=boost::get<Arc>(&item)) {
                for(const auto& intersection:intersections(a,*candidate)) {
                    if(const auto* overlap=boost::get<Arc>(&intersection)) {
                        if(same_trim(*overlap,a))return true;
                    }
                }
            }
        }
        return false;}
    JointSwapArc swap_arc(const JointArcSupport& input){auto a=restore(input);auto p=a.curve_end(CGAL::ARR_MIN_END),q=a.curve_end(CGAL::ARR_MAX_END);auto target_p=swapped(p),target_q=swapped(q);
        AlgebraicPolynomial exchanged;room(input.carrier.terms.size());exchanged=input.carrier;for(auto& term:exchanged.terms)std::swap(term.u,term.v);auto c=curve(polynomial(exchanged));
        const bool vertical=horizontal_arc(a,p,q);JointNeedsSubdivision needs;
        // Endpoints can have the same new parameter on a folded branch. Visit
        // exact transformed events before classifying such an arc as vertical.
        if(!vertical){auto count=call([&]{return c.number_of_status_lines_with_event();});
            for(int i=0;i<count;++i){charge_node();auto status=call([&]{return c.status_line_at_event(i);});
                if(status.covers_line()){
                    // A vertical carrier component can be unrelated to this
                    // trimmed arc. Intersect its exact original horizontal
                    // fiber, then distinguish conjugate roots by exact y.
                    auto horizontal_fiber=curve(horizontal(status.x()));
                    for(const auto& item:monotone(horizontal_fiber)) {
                        const auto* fiber=boost::get<Arc>(&item);if(!fiber)continue;
                        for(const auto& intersection:intersections(a,*fiber)) {
                            if(const auto* hit=boost::get<std::pair<Point,unsigned>>(&intersection)) {
                                if(compare(call([&]{return hit->first.y();}),status.x())!=0||classify(a,hit->first)!=JointContainment::Interior)continue;
                                event_capacity(needs);JointCriticalEvent event;event.swapped_u=address(status.x());event.original_point=save(hit->first);event.evidence=JointCriticalEvidence::OriginalArcInterior;room(1);needs.events.push_back(std::move(event));
                            } else if(const auto* overlap=boost::get<Arc>(&intersection)) {
                                if(compare(call([&]{return overlap->curve_end(CGAL::ARR_MIN_END).y();}),status.x())==0)
                                    fail("JOINT_TRANSPORT_UNRESOLVED","horizontal overlap needs the certified vertical transport path","algebraic joint");
                            }
                        }
                    }
                    continue;
                }
                for(int j=0;j<status.number_of_events();++j){auto point=call([&]{return Point(status.x(),c,j);});auto original=swapped(point);
                    if(classify(a,original)!=JointContainment::Interior)continue;
                    event_capacity(needs);JointCriticalEvent event;event.swapped_u=address(status.x());event.original_point=save(original);event.evidence=JointCriticalEvidence::OriginalArcInterior;room(1);needs.events.push_back(std::move(event));}
            }
        }
        if(!needs.events.empty())return needs;
        int direction=vertical?compare(call([&]{return target_p.y();}),call([&]{return target_q.y();})):compare(target_p.x(),target_q.x());
        if(direction==0)fail("JOINT_TRANSPORT_UNRESOLVED","equal new endpoints without certified vertical support","algebraic joint");
        direction=direction<0?1:-1;
        auto lower=direction>0?target_p:target_q,upper=direction>0?target_q:target_p;std::optional<Arc> selected;
        for(const auto& piece:monotone(c)){auto candidate=boost::get<Arc>(&piece);if(!candidate||candidate->is_vertical()!=vertical||!on(*candidate,lower)||!on(*candidate,upper))continue;
            if(!vertical){// An original vertical arc needs a v sample, never bound_between(u,u).
                if(a.is_vertical()){
                    auto v=call([&]{return context.kernel().bound_between_1_object()(call([&]{return p.y();}),call([&]{return q.y();}));});
                    auto hc=curve(polynomial({{{0,0,text(-v)},{0,1,"1"}}},true));auto mid=call([&]{return Point(p.x(),hc,0);});if(!on(*candidate,swapped(mid)))continue;
                }else {auto original_mid=call([&]{return context.kernel().bound_between_1_object()(p.x(),q.x());});auto mid=call([&]{return Point(A1(original_mid),a.curve(),a.arcno());});if(!on(*candidate,swapped(mid)))continue;}}
            auto trim=call([&]{return candidate->trim(lower,upper);});if(selected)fail("JOINT_TRANSPORT_AMBIGUOUS","more than one transformed branch matches exact transport","algebraic joint");selected=std::move(trim);
        }
        if(!selected)fail("JOINT_TRANSPORT_UNRESOLVED","no native monotone branch matches transformed trim","algebraic joint");
        charge_record();JointArcTransport result;result.original=copy(input);result.swapped=save(*selected);result.direction=direction;result.endpoints={transport(input.endpoints[0],p),transport(input.endpoints[1],q)};return result;
    }
    AlgebraicPosition locate(const AlgebraicPointSupport& input,const std::string& width){auto tolerance=rational(width);if(tolerance<=0)fail("JOINT_WIDTH","positive exact location width required","algebraic joint");charge_location();auto p=restore(input);std::array<A1,2> coordinates{p.x(),call([&]{return p.y();})};AlgebraicPosition result;
        auto capture=[&]{for(int axis=0;axis<2;++axis){auto lo=coordinates[axis].low(),hi=coordinates[axis].high();bits(lo);bits(hi);result.lower[axis]=text(lo);result.upper[axis]=text(hi);}};
        room(4);capture();std::size_t steps=0;
        try{for(int axis=0;axis<2;++axis)while(coordinates[axis].high()-coordinates[axis].low()>tolerance){
            if(steps>=work.budget.line.maximum_refinement_steps)break;
            charge_refinement();++steps;call([&]{coordinates[axis].refine();});capture();}}
        catch(const Failure& failure){result.diagnostics.push_back(failure.diagnostic);}
        result.target_reached=true;for(int axis=0;axis<2;++axis)result.target_reached&=Rational(result.upper[axis])-Rational(result.lower[axis])<=tolerance;
        if(!result.target_reached&&result.diagnostics.empty())result.diagnostics.push_back({"JOINT_REFINEMENT_BUDGET","reliable coordinate bounds retained; requested width not reached","algebraic joint"});
        return result;
    }
};
template<class T,class Function,class... Args>
JointOperation<T> execute(AnalysisWork& work,const JointLimits& limits,Function function,
                          joint_reuse::Op op=joint_reuse::Op::None,const Args&... args){
    const auto before=work.used;Counts count;JointOperation<T> result;
    try{if(work.failure)fail(work.failure->code,work.failure->message,work.failure->location);
        if(work.shared)(void)remaining_resource(work,AnalysisResource::Nodes);
        // Enter the numeric environment on hits as well. Native objects remain
        // local to a single miss and die before the enclosing analysis scope.
        AnalysisScope scope(work);
        const auto compute=[&]{NativeSession session(work,limits,count);return function(session);};
        if constexpr(sizeof...(Args)==0)result.value=compute();
        else result.value=joint_reuse::evaluate<T>(work,limits,compute,op,args...);
    }
    catch(const Failure& failure){result.diagnostics.push_back(failure.diagnostic);}
    catch(const std::exception& failure){result.diagnostics.push_back({"JOINT_NATIVE_EXCEPTION",failure.what(),"algebraic joint"});}
    result.consumption=difference(work.used,before);result.native_calls=count.native;result.reconstructions=count.reconstructions;return result;
}
}
JointOperation<AlgebraicPointSupport> AlgebraicJointWorkspace::restore_point(const AlgebraicPointSupport& input){return execute<AlgebraicPointSupport>(work_,limits_,[&](NativeSession& n){return n.save(n.restore(input));});}
JointOperation<JointArcSupport> AlgebraicJointWorkspace::restore_arc(const JointArcSupport& input){return execute<JointArcSupport>(work_,limits_,[&](NativeSession& n){return n.save(n.restore(input));});}
JointOperation<int> AlgebraicJointWorkspace::compare_points(const AlgebraicPointSupport& a,const AlgebraicPointSupport& b){return execute<int>(work_,limits_,[&](NativeSession& n){charge_comparison();auto x=n.restore(a),y=n.restore(b);return n.compare(x,y);},joint_reuse::Op::ComparePoints,a,b);}
JointOperation<AlgebraicRootAddress> AlgebraicJointWorkspace::coordinate_address(const AlgebraicPointSupport& point,int axis){
    return execute<AlgebraicRootAddress>(work_,limits_,[&](NativeSession& n){
        n.coordinate_axis(axis);auto restored=n.restore(point);auto value=n.coordinate(restored,axis);
        // The address object and its two bounds are project output records;
        // address() separately meters every stored polynomial coefficient.
        n.room(3);return n.call([&]{return n.address(value);});
    },joint_reuse::Op::Coordinate,point,axis);
}
JointOperation<int> AlgebraicJointWorkspace::compare_coordinates(const AlgebraicPointSupport& first,int first_axis,const AlgebraicPointSupport& second,int second_axis){
    return execute<int>(work_,limits_,[&](NativeSession& n){
        n.coordinate_axis(first_axis);n.coordinate_axis(second_axis);charge_comparison();
        auto a=n.restore(first),b=n.restore(second);
        auto x=n.coordinate(a,first_axis),y=n.coordinate(b,second_axis);
        n.room(1);return n.compare(x,y);
    });
}
JointOperation<int> AlgebraicJointWorkspace::compare_coordinate_to_root(const AlgebraicPointSupport& point,int axis,const AlgebraicRootAddress& root){
    return execute<int>(work_,limits_,[&](NativeSession& n){
        n.coordinate_axis(axis);charge_comparison();auto restored=n.restore(point);
        auto x=n.coordinate(restored,axis),y=n.independent_root(root);
        n.room(1);return n.compare(x,y);
    },joint_reuse::Op::CompareRoot,point,axis,root);
}
JointOperation<JointContainment> AlgebraicJointWorkspace::classify_point(const JointArcSupport& a,const AlgebraicPointSupport& p){return execute<JointContainment>(work_,limits_,[&](NativeSession& n){auto arc=n.restore(a);auto point=n.restore(p);return n.classify(arc,point);});}
JointOperation<int> AlgebraicJointWorkspace::compare_same_side_germs(
    const JointArcSupport& first,JointArcEnd first_end,const JointArcSupport& second,
    JointArcEnd second_end,const AlgebraicPointSupport& point,JointGermSide side){
    return execute<int>(work_,limits_,[&](NativeSession& n){return n.same_side_germs(first,first_end,second,second_end,point,side);});
}
JointOperation<AlgebraicPointSupport> AlgebraicJointWorkspace::point_on_arc_at_parameter(
    const JointArcSupport& input,const std::string& parameter){
    return execute<AlgebraicPointSupport>(work_,limits_,[&](NativeSession& n){return n.point_at_parameter(input,parameter);});
}
JointOperation<std::vector<JointIntersection>> AlgebraicJointWorkspace::intersect(const JointArcSupport& a,const JointArcSupport& b){return execute<std::vector<JointIntersection>>(work_,limits_,[&](NativeSession& n){auto first=n.restore(a),second=n.restore(b);std::vector<JointIntersection> result;
    for(const auto& value:n.intersections(first,second)){JointIntersection saved;if(const auto* point=boost::get<std::pair<Point,unsigned>>(&value))saved=JointPointContact{n.save(point->first),point->second};else saved=n.save(*boost::get<Arc>(&value));n.room(1);result.push_back(std::move(saved));}return result;},joint_reuse::Op::Intersect,a,b);}
JointOperation<JointSplit> AlgebraicJointWorkspace::split(const JointArcSupport& a,const AlgebraicPointSupport& p){return execute<JointSplit>(work_,limits_,[&](NativeSession& n){auto arc=n.restore(a);auto point=n.restore(p);auto kind=n.classify(arc,point);JointSplit result;
    if(kind==JointContainment::Outside)return result;
    if(kind!=JointContainment::Interior){result.kind=JointSplitKind::Endpoint;n.room(1);result.pieces.push_back(n.copy(a));return result;}
    result.kind=JointSplitKind::Interior;Arc lower,upper;n.split_arc(arc,point,lower,upper);n.room(2);result.pieces.push_back(n.save(lower));result.pieces.push_back(n.save(upper));return result;},joint_reuse::Op::Split,a,p);}
JointOperation<JointPointTransport> AlgebraicJointWorkspace::swap_point(const AlgebraicPointSupport& p){return execute<JointPointTransport>(work_,limits_,[&](NativeSession& n){auto point=n.restore(p);return n.transport(p,point);});}
JointOperation<JointSwapArc> AlgebraicJointWorkspace::swap_arc(const JointArcSupport& a){return execute<JointSwapArc>(work_,limits_,[&](NativeSession& n){return n.swap_arc(a);},joint_reuse::Op::Swap,a);}
JointOperation<JointRegularityProof> AlgebraicJointWorkspace::certify_common_regular_carrier(
    const JointArcSupport& first,JointArcEnd first_end,const JointArcSupport& second,
    JointArcEnd second_end,const AlgebraicPointSupport& point){
    return execute<JointRegularityProof>(work_,limits_,[&](NativeSession& n){
        return n.common_regular(first,first_end,second,second_end,point);
    });
}
JointOperation<AlgebraicPosition> AlgebraicJointWorkspace::locate_point(const AlgebraicPointSupport& p,const std::string& width){auto result=execute<AlgebraicPosition>(work_,limits_,[&](NativeSession& n){return n.locate(p,width);});
    if(result.value){result.value->consumption=result.consumption;result.value->native_calls=result.native_calls;result.value->reconstructions=result.reconstructions;result.diagnostics=result.value->diagnostics;}return result;}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-16 13:17 +0800 | Kunpeng Zhong | edit (Codex-assisted)
