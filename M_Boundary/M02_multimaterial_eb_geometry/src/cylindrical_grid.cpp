// SPDX-License-Identifier: GPL-3.0-only
#include "cylindrical_grid_detail.hpp"
#include "cylindrical_angular.hpp"
#include "cylindrical_numeric_detail.hpp"
#include "cylindrical_point_detail.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <numeric>

namespace algoplasma::geometry::implicit::detail {
namespace {
using Shape=std::array<std::size_t,3>;
using Vector=std::array<Bounds,3>;
constexpr Bounds zero{0,0};

void require(bool valid,const char* code,const char* message){
    if(!valid)fail(code,message,"cylindrical grid");
}
template<bool needs_mpfr=false,class Operation>
auto with_work(AnalysisWork& work,Operation operation)->Result<decltype(operation())>{
    try{
        AnalysisScope scope(work);
        if(work.failure)fail(work.failure->code,work.failure->message,work.failure->location);
        (void)remaining_resource(work,AnalysisResource::Nodes);
        if constexpr(needs_mpfr){
            CylindricalMpfrEnvironment numeric("cylindrical grid");
            return success(operation());
        }else return success(operation());
    }catch(const Failure& e){return failure<decltype(operation())>(e);}
}
std::size_t mul(std::size_t a,std::size_t b){
    require(!b||a<=std::numeric_limits<std::size_t>::max()/b,"FACE_GRID_SIZE","cylindrical grid count overflows size_t");
    return a*b;
}
std::size_t add(std::size_t a,std::size_t b){
    require(a<=std::numeric_limits<std::size_t>::max()-b,"FACE_GRID_SIZE","cylindrical grid count overflows size_t");
    return a+b;
}
std::int64_t signed_index(std::int64_t first,std::size_t offset){
    constexpr auto maximum=std::numeric_limits<std::int64_t>::max();
    require(offset<=static_cast<std::size_t>(maximum)&&first<=maximum-static_cast<std::int64_t>(offset),
        "FACE_GRID_INDEX","signed cylindrical grid index overflows");
    return first+static_cast<std::int64_t>(offset);
}
std::size_t cell_index(const Shape& p,const Shape& n){return (p[0]*n[1]+p[1])*n[2]+p[2];}
Integer integer(std::size_t value){
    Integer out;mpz_import(out.get_mp(),1,1,sizeof(value),0,0,&value);return out;
}
Rational fraction(std::size_t numerator,std::size_t denominator){return Rational(integer(numerator),integer(denominator));}
Rational fraction(CylindricalTurn angle){return fraction(angle.numerator(),angle.denominator());}

class MpfrNumber {
public:
    explicit MpfrNumber(mpfr_prec_t precision=160){mpfr_init2(value,precision);}
    ~MpfrNumber(){mpfr_clear(value);}
    MpfrNumber(const MpfrNumber&)=delete;
    MpfrNumber& operator=(const MpfrNumber&)=delete;
    mpfr_t value;
};
Bounds minus(Bounds b){return b.lower==0&&b.upper==0?zero:Bounds{-b.upper,-b.lower};}
Bounds finite_bounds(double lower,double upper){
    require(std::isfinite(lower)&&std::isfinite(upper)&&lower<=upper,
        "CYLINDRICAL_METRIC_RANGE","physical quantity has no finite binary64 enclosure");
    return {lower,upper};
}
Bounds measure_bounds(const Rational& coefficient,bool times_pi){
    charge_node();charge_evaluation();
    if(!times_pi){
        const auto ratio=outward(coefficient,coefficient);
        return finite_bounds(ratio.lower,ratio.upper);
    }
    MpfrNumber pi,scaled;
    const bool nonnegative=coefficient>=0;
    mpfr_const_pi(pi.value,nonnegative?MPFR_RNDD:MPFR_RNDU);
    mpfr_mul_q(scaled.value,pi.value,coefficient.get_mp(),MPFR_RNDD);
    const auto lower=mpfr_get_d(scaled.value,MPFR_RNDD);
    mpfr_const_pi(pi.value,nonnegative?MPFR_RNDU:MPFR_RNDD);
    mpfr_mul_q(scaled.value,pi.value,coefficient.get_mp(),MPFR_RNDU);
    return finite_bounds(lower,mpfr_get_d(scaled.value,MPFR_RNDU));
}

struct Quarter {
    std::size_t remaining,denominator;
    unsigned quadrant;
};
Quarter quarter(CylindricalTurn angle){
    angle=angle.periodic();
    auto remaining=angle.numerator();
    const auto n=angle.denominator();
    unsigned quadrant=0;
    // Exact division of 4*j by N without overflowing at large sector counts.
    for(int i=0;i<2;++i){
        quadrant*=2;
        if(remaining>=n-remaining){++quadrant;remaining-=n-remaining;}
        else remaining+=remaining;
    }
    return {remaining,n,quadrant};
}
struct DirectedRange {
    MpfrNumber lower,upper;
    explicit DirectedRange(mpfr_prec_t precision):lower(precision),upper(precision){}
};
void quarter_ranges(const Quarter& angle,mpfr_prec_t precision,DirectedRange& cosine,DirectedRange& sine){
    charge_evaluation();charge_evaluation();
    const auto ratio=fraction(angle.remaining,angle.denominator);
    MpfrNumber middle(precision),lo(precision),hi(precision);
    mpfr_const_pi(middle.value,MPFR_RNDD);
    mpfr_div_2ui(middle.value,middle.value,1,MPFR_RNDD);
    mpfr_mul_q(lo.value,middle.value,ratio.get_mp(),MPFR_RNDD);
    mpfr_const_pi(hi.value,MPFR_RNDU);
    mpfr_div_2ui(hi.value,hi.value,1,MPFR_RNDU);
    mpfr_mul_q(hi.value,hi.value,ratio.get_mp(),MPFR_RNDU);
    // The true reduced angle lies in the first quadrant. Sin increases there,
    // while cos decreases at least to pi. Clamp at the exact quadrant extrema.
    mpfr_sin(sine.lower.value,lo.value,MPFR_RNDD);
    if(mpfr_cmp(hi.value,middle.value)<0)mpfr_sin(sine.upper.value,hi.value,MPFR_RNDU);
    else mpfr_set_ui(sine.upper.value,1,MPFR_RNDN);
    mpfr_cos(cosine.lower.value,hi.value,MPFR_RNDD);
    if(mpfr_sgn(cosine.lower.value)<0)mpfr_set_zero(cosine.lower.value,1);
    mpfr_cos(cosine.upper.value,lo.value,MPFR_RNDU);
}
template<class Range,class Negate>
std::pair<Range,Range> rotate(unsigned quadrant,Range cosine,Range sine,Negate negate){
    switch(quadrant){
    case 1:return {negate(sine),cosine};
    case 2:return {negate(cosine),negate(sine)};
    case 3:return {sine,negate(cosine)};
    default:return {cosine,sine};
    }
}
std::pair<Bounds,Bounds> quarter_frame(const Quarter& angle){
    if(!angle.remaining)return {{1,1},zero};
    DirectedRange c(160),s(160);
    quarter_ranges(angle,160,c,s);
    return {{mpfr_get_d(c.lower.value,MPFR_RNDD),mpfr_get_d(c.upper.value,MPFR_RNDU)},
        {mpfr_get_d(s.lower.value,MPFR_RNDD),mpfr_get_d(s.upper.value,MPFR_RNDU)}};
}
CylindricalFrame frame(CylindricalTurn angle){
    charge_node();
    const auto reduced=quarter(angle);
    const auto [cosine,sine]=quarter_frame(reduced);
    const auto [c,s]=rotate(reduced.quadrant,cosine,sine,minus);
    for(const auto bound:{c,s})
        require(std::isfinite(bound.lower)&&std::isfinite(bound.upper)&&bound.lower>=-1&&
            bound.upper<=1&&bound.lower<=bound.upper,
            "NUMERIC_ENVIRONMENT_MPFR_FRAME","unit-direction component lacks a finite physical enclosure");
    return {{c,s,zero},{minus(s),c,zero}};
}

Bounds scaled_bounds(const Rational& factor,Bounds interval){
    charge_evaluation();MpfrNumber base,product;
    mpfr_set_d(base.value,interval.lower,MPFR_RNDD);
    mpfr_mul_q(product.value,base.value,factor.get_mp(),MPFR_RNDD);
    const auto lower=mpfr_get_d(product.value,MPFR_RNDD);
    mpfr_set_d(base.value,interval.upper,MPFR_RNDU);
    mpfr_mul_q(product.value,base.value,factor.get_mp(),MPFR_RNDU);
    return finite_bounds(lower,mpfr_get_d(product.value,MPFR_RNDU));
}
void validate_point(const CylindricalPoint& p){
    charge_node();require(p.radius>=0,"CYLINDRICAL_RADIUS","physical radius must be nonnegative");
    for(const auto* coordinate:{&p.radius,&p.height}){
        require(mpz_sizeinbase(mpq_numref(coordinate->get_mp()),2)<=4096&&
            mpz_sizeinbase(mpq_denref(coordinate->get_mp()),2)<=4096,"LINE_COEFFICIENT_BUDGET",
            "exact cylindrical point exceeds the coefficient bit budget");
    }
}
template<class Table> const auto& at(const Table& table,std::size_t i){
    require(i<table.size(),"CYLINDRICAL_ADDRESS","address lies outside its owning cylindrical grid");
    return table[i];
}
std::array<int,2> tangents(int axis){
    std::array<int,2> t{};
    for(int a=0,n=0;a<3;++a)if(a!=axis)t[n++]=a;
    return t;
}
struct Membership {bool inside,boundary;};
Membership interval(const Rational& value,const std::vector<Rational>& edges,std::size_t k){
    charge_comparison();
    return {value>=edges[k]&&value<=edges[k+1],value==edges[k]||value==edges[k+1]};
}
Membership angular(CylindricalTurn angle,std::size_t sector,const CylindricalGrid& grid){
    const auto n=grid.shape[1];
    charge_comparison();
    if(n==1)return {true,false};
    angle=angle.periodic();
    if(!angle.numerator())return {sector==0||sector==n-1,true};
    const auto lower=grid.turn(sector),upper=grid.turn(sector+1);
    const auto coordinate=fraction(angle);
    return {coordinate>=fraction(lower)&&coordinate<=fraction(upper),angle==lower||angle==upper};
}
struct PointTrim {
    const Rational& radius;
    const Rational& height;
    std::optional<CylindricalTurn> exact_turn;
    std::size_t angular_ordinal=0;
    bool angular_knot=false;
    bool axis()const{return radius==0;}
    bool seam()const{return !axis()&&(exact_turn?!exact_turn->numerator():angular_knot&&angular_ordinal==0);}
    bool radius_equals(const Rational& edge)const{
        return exact_turn?radius==edge:radius==edge*edge;
    }
    Membership radial(const std::vector<Rational>& edges,std::size_t k)const{
        if(exact_turn)return interval(radius,edges,k);
        charge_comparison();
        const auto lo=edges[k]*edges[k],hi=edges[k+1]*edges[k+1];
        return {radius>=lo&&radius<=hi,radius==lo||radius==hi};
    }
    Membership sector(std::size_t j,const CylindricalGrid& grid)const{
        const auto n=grid.shape[1];
        if(n==1)return {true,false};
        if(axis())return {true,true};
        if(exact_turn)return angular(*exact_turn,j,grid);
        charge_comparison();
        if(angular_knot)return {angular_ordinal==j||angular_ordinal==(j+1)%n,true};
        return {angular_ordinal==j,false};
    }
    bool ray(std::size_t j,const CylindricalGrid& grid)const{
        if(axis())return true;
        if(exact_turn)return *exact_turn==grid.turn(j);
        return angular_knot&&angular_ordinal==j;
    }
};
PointTrim trim(const CylindricalPoint& p){
    validate_point(p);return {p.radius,p.height,p.turn.periodic()};
}
PointTrim trim(const CylindricalGrid& grid,const CylindricalPointAddress& p){
    require(p.belongs(grid),"CYLINDRICAL_ADDRESS","point address belongs to a different angular grid");
    return {p.radius_squared,p.height(),std::nullopt,p.angular,p.angular_knot};
}
CylindricalPointLocation located(std::initializer_list<Membership> limits,const PointTrim& point){
    bool boundary=false;
    for(const auto& limit:limits){if(!limit.inside)return {};boundary|=limit.boundary;}
    return {boundary?CylindricalLocation::Boundary:CylindricalLocation::Interior,point.axis(),point.seam()};
}
CylindricalPointLocation cell_location(const CylindricalGrid& grid,const CylindricalCell& cell,const PointTrim& p){
    const auto c=cell.offset;const auto n=grid.shape[1];
    auto radial=p.radial(grid.radial_edges,c[0]);
    if(p.axis()&&n==1)radial.boundary=false;
    return located({radial,p.sector(c[1],grid),interval(p.height,grid.axial_edges,c[2])},p);
}
CylindricalPointLocation face_location(const CylindricalGrid& grid,const CylindricalFace& face,const PointTrim& p){
    const auto t=face.tangential_cells;
    const auto n=grid.shape[1];
    charge_comparison();
    switch(static_cast<CylindricalAxis>(face.key.axis)){
    case CylindricalAxis::Radial:
        if(!p.radius_equals(grid.radial_edges[face.knot]))return {};
        return located({p.sector(t[0],grid),interval(p.height,grid.axial_edges,t[1])},p);
    case CylindricalAxis::Angular:
        if(!p.ray(face.knot,grid))return {};
        return located({p.radial(grid.radial_edges,t[0]),interval(p.height,grid.axial_edges,t[1])},p);
    case CylindricalAxis::Axial:{
        if(p.height!=grid.axial_edges[face.knot])return {};
        auto radial=p.radial(grid.radial_edges,t[0]);
        if(p.axis()&&n==1)radial.boundary=false;
        return located({radial,p.sector(t[1],grid)},p);
    }
    }
    fail("CYLINDRICAL_ADDRESS","unknown ordinary cylindrical face direction","cylindrical grid");
}
Rational turn_span(const CylindricalGrid& grid,std::size_t sector){
    if(!grid.angular_edges)return fraction(1,grid.shape[1]);
    return fraction(grid.turn(sector+1))-fraction(grid.turn(sector));
}
Rational radial_square_span(const CylindricalGrid& grid,std::size_t ring){
    const auto& r=grid.radial_edges;
    return (r[ring+1]-r[ring])*(r[ring+1]+r[ring]);
}
}

CylindricalTurn::CylindricalTurn(std::size_t numerator,std::size_t denominator){
    require(denominator&&numerator<=denominator,"CYLINDRICAL_TURN","an unwrapped angle must be a bounded fraction of one turn");
    const auto divisor=std::gcd(numerator,denominator);
    numerator_=numerator/divisor;denominator_=denominator/divisor;
}

static Result<CylindricalGrid> build_grid(const CylindricalGridRequest& request,AnalysisWork& work,
    const std::vector<Rational>* exact_radii=nullptr,const std::vector<Rational>* exact_heights=nullptr,
    const CylindricalGrid* fine=nullptr,const std::vector<CylindricalTurn>* knots=nullptr){
    return with_work<true>(work,[&]{
        struct Edges {
            const std::vector<std::string>& decimal;
            const std::vector<double>& binary64;
            const std::vector<Rational>* native;
            std::size_t size() const{return native?native->size():binary64.empty()?decimal.size():binary64.size();}
            Rational exact(std::size_t i) const {
                if(native)return cylindrical_rational_value((*native)[i]);
                if(binary64.empty())return original_rational(decimal[i],4096);
                require(std::isfinite(binary64[i]),"FACE_GRID_NUMBER","cylindrical binary edges must be finite");
                return binary(binary64[i]);
            }
        };
        const Edges radial{request.radial_edges,request.radial_binary_edges,exact_radii};
        const Edges axial{request.axial_edges,request.axial_binary_edges,exact_heights};
        const auto names=add(request.id.size(),request.version.size());
        require(!request.id.empty()&&!request.version.empty()&&request.id.size()<=256&&request.version.size()<=256,
            "FACE_GRID_ID","bounded nonempty cylindrical grid id and version are required");
        require(radial.size()>=2&&axial.size()>=2,"FACE_GRID_EDGES",
            "radial and axial coordinates each require at least two edges");
        require(request.sectors>0,"CYLINDRICAL_SECTORS","a complete revolution requires at least one equal sector");
        const Shape n{radial.size()-1,request.sectors,axial.size()-1};
        std::size_t angular_ratio=0;
        if(fine){
            require(!fine->angular_edges&&fine->shape[1]>=n[1]&&fine->shape[1]%n[1]==0&&fine->angular_frames.size()==fine->shape[1],
                "MG_GRID_ALIGNMENT","target angular knots must form a subset of the actual source turn");
            angular_ratio=fine->shape[1]/n[1];
        }
        for(int a=0;a<3;++a)signed_index(request.first_cell[a],n[a]);
        const auto cells=mul(mul(n[0],n[1]),n[2]);
        const auto first=radial.exact(0);
        require(first>=0,"CYLINDRICAL_RADIUS","the first radial edge must be nonnegative");
        const bool has_axis=first==0;
        const auto axial_panel=mul(n[1],n[2]);
        const auto radial_faces=mul(add(n[0],!has_axis),axial_panel);
        const auto axial_faces=mul(mul(n[0],n[1]),add(n[2],1));
        const auto faces=add(add(radial_faces,cells),axial_faces);
        const auto incidences=mul(cells,6)-(has_axis?axial_panel:0);
        const auto axes=has_axis?n[2]:0;
        require(cells<=request.maximum_cells&&faces<=request.maximum_faces&&incidences<=request.maximum_incidences&&
            axes<=request.maximum_axis_segments,"FACE_GRID_COUNT_BUDGET","physical cylindrical records exceed request limits");
        require(cells<=std::vector<CylindricalCell>{}.max_size()&&faces<=std::vector<CylindricalFace>{}.max_size()&&
            axes<=std::vector<CylindricalAxisSegment>{}.max_size()&&n[1]<=std::vector<CylindricalFrame>{}.max_size()&&
            radial.size()<=std::vector<Rational>{}.max_size()&&axial.size()<=std::vector<Rational>{}.max_size(),
            "FACE_GRID_SIZE","physical cylindrical tables exceed their container capacities");
        std::size_t edge_records=add(24,names);
        for(const auto* list:{&request.radial_edges,&request.axial_edges})
            for(const auto& token:*list){charge_node();edge_records=add(edge_records,add(2,token.size()));}
        edge_records=add(edge_records,mul(2,add(radial.binary64.size(),axial.binary64.size())));
        for(const auto* axis:{exact_radii,exact_heights})if(axis)
            for(const auto& value:*axis){
                charge_node();
                edge_records=add(edge_records,add(2,add(mpz_size(mpq_numref(value.get_mp())),mpz_size(mpq_denref(value.get_mp())))));
            }
        const auto cell_records=mul(cells,add(16,names));
        const auto face_records=mul(faces,add(10,names));
        const auto table_records=add(add(cell_records,face_records),add(mul(2,incidences),add(mul(6,n[1]),mul(2,axes))));
        require(add(edge_records,table_records)<=remaining_resource(work,AnalysisResource::Records),
            "FACE_GRID_RECORD_BUDGET","complete cylindrical skeleton exceeds the remaining records before allocation");
        charge_record(edge_records);
        CylindricalGrid out{request,n,{},{},{},{},{},{},incidences};
        if(knots){
            require(knots->size()==n[1]+1&&knots->front()==CylindricalTurn{}&&knots->back()==CylindricalTurn(1,1),
                "CYLINDRICAL_SECTORS","private support must cover exactly one revolution");
            charge_record(knots->size()+1);
            for(std::size_t i=1;i<knots->size();++i){
                charge_comparison();
                require(fraction((*knots)[i-1])<fraction((*knots)[i]),
                    "CYLINDRICAL_SECTORS","overlapping private angular intervals");
            }
            out.angular_edges=std::make_shared<const std::vector<CylindricalTurn>>(*knots);
        }
        const auto edges=[&](const Edges& input,std::vector<Rational>& dest,bool first_is_radial){
            dest.reserve(input.size());
            for(std::size_t k=0;k<input.size();++k){
                charge_node();const auto value=first_is_radial&&!k?first:input.exact(k);
                charge_comparison();require(dest.empty()||dest.back()<value,"FACE_GRID_ORDER","cylindrical edges must be strictly increasing in their exact input values");
                dest.push_back(value);
            }
        };
        edges(radial,out.radial_edges,true);edges(axial,out.axial_edges,false);
        charge_record(table_records);
        out.angular_frames.reserve(n[1]);out.cells.reserve(cells);out.faces.reserve(faces);out.axis_segments.reserve(axes);
        for(std::size_t j=0;j<n[1];++j){
            if(fine){charge_node();out.angular_frames.push_back(fine->angular_frames[j*angular_ratio]);}
            else out.angular_frames.push_back(frame(out.turn(j)));
        }
        for(std::size_t k=0;k<axes;++k){charge_node();out.axis_segments.push_back({signed_index(request.first_cell[2],k),k});}
        for(std::size_t i=0;i<n[0];++i)for(std::size_t j=0;j<n[1];++j)for(std::size_t k=0;k<n[2];++k){
            charge_node();const Shape p{i,j,k};
            CellKey key{request.id,request.version,request.layer,{}};
            for(int a=0;a<3;++a)key.index[a]=signed_index(request.first_cell[a],p[a]);
            out.cells.push_back({std::move(key),p,{},has_axis&&i==0?std::optional<std::size_t>(k):std::nullopt});
        }
        std::size_t uses=0;
        for(int a=0;a<3;++a){
            const bool periodic=a==1;
            const auto t=tangents(a);
            const auto first_knot=(a==0&&has_axis)?1u:0u;
            const auto knots=n[a]+(periodic?0:1);
            for(std::size_t k=first_knot;k<knots;++k)for(std::size_t i=0;i<n[t[0]];++i)for(std::size_t j=0;j<n[t[1]];++j){
                charge_node();
                GridFaceKey key{request.id,request.version,request.layer,a,signed_index(request.first_cell[a],k),
                    {signed_index(request.first_cell[t[0]],i),signed_index(request.first_cell[t[1]],j)}};
                CylindricalFace face{std::move(key),k,{i,j},{}};
                Shape p{};p[t[0]]=i;p[t[1]]=j;
                if(k||periodic){
                    p[a]=k?k-1:n[a]-1;
                    const auto cell=cell_index(p,n);face.occurrences[0]=CylindricalOccurrence{cell,1};
                    out.cells[cell].faces[2*a+1]=out.faces.size();++uses;
                }
                if(k<n[a]){
                    p[a]=k;
                    const auto cell=cell_index(p,n);face.occurrences[1]=CylindricalOccurrence{cell,-1};
                    out.cells[cell].faces[2*a]=out.faces.size();++uses;
                }
                out.faces.push_back(std::move(face));
            }
        }
        require(out.faces.size()==faces&&uses==incidences,"CYLINDRICAL_INCIDENCE","actual face and incidence inventory must match its validated size");
        return out;
    });
}

Result<CylindricalGrid> build_cylindrical_grid_with_work(const CylindricalGridRequest& request,AnalysisWork& work){
    return build_grid(request,work);
}
Result<CylindricalGrid> angular_support_grid_with_work(const CylindricalGridRequest& request,
    const CylindricalGrid& host,const std::vector<CylindricalTurn>& knots,AnalysisWork& work){
    return build_grid(request,work,&host.radial_edges,&host.axial_edges,nullptr,&knots);
}
Result<CylindricalGrid> build_inherited_cylindrical_grid_with_work(const CylindricalGridRequest& request,
    const CylindricalGrid& fine,AnalysisWork& work){
    return build_grid(request,work,nullptr,nullptr,&fine);
}
Result<CylindricalGrid> build_cylindrical_support_grid_with_work(const CylindricalGridRequest& request,
    const std::vector<Rational>& radii,const std::vector<Rational>& heights,AnalysisWork& work){
    return build_grid(request,work,&radii,&heights);
}

Result<CylindricalFrame> cylindrical_frame_with_work(CylindricalTurn angle,AnalysisWork& work){
    return with_work<true>(work,[&]{charge_record(6);return frame(angle);});
}
Result<Bounds> cylindrical_radians_with_work(CylindricalTurn angle,AnalysisWork& work){
    return with_work<true>(work,[&]{charge_record();return measure_bounds(2*fraction(angle),true);});
}
Result<Vector> cylindrical_xyz_with_work(const CylindricalPoint& p,AnalysisWork& work){
    return with_work<true>(work,[&]{
        validate_point(p);charge_record(3);
        const auto z=measure_bounds(p.height,false);
        if(p.radius==0)return Vector{zero,zero,z};
        const auto direction=frame(p.turn).radial;
        return Vector{scaled_bounds(p.radius,direction[0]),scaled_bounds(p.radius,direction[1]),z};
    });
}
namespace {
using ExactRange=std::array<Rational,2>;
Rational exact_dyadic(mpfr_srcptr value){
    require(mpfr_number_p(value),"CYLINDRICAL_METRIC_RANGE","physical enclosure lost a finite endpoint");
    if(mpfr_zero_p(value))return Rational(0);
    Integer n,d(1);
    const auto exponent=mpfr_get_z_2exp(n.get_mp(),value);
    const auto magnitude=exponent>=0?static_cast<std::size_t>(exponent):
        static_cast<std::size_t>(-(exponent+1))+1;
    charge_record(add(2,magnitude/64));
    if(exponent>=0)mpz_mul_2exp(n.get_mp(),n.get_mp(),magnitude);
    else mpz_mul_2exp(d.get_mp(),d.get_mp(),magnitude);
    return Rational(n,d);
}
ExactRange scaled_exact(DirectedRange& bounds,const Rational& r){
    charge_evaluation();
    mpfr_mul_q(bounds.lower.value,bounds.lower.value,r.get_mp(),MPFR_RNDD);
    mpfr_mul_q(bounds.upper.value,bounds.upper.value,r.get_mp(),MPFR_RNDU);
    return {exact_dyadic(bounds.lower.value),exact_dyadic(bounds.upper.value)};
}
ExactRange scaled_exact(DirectedRange& angular,const DirectedRange& radius){
    charge_evaluation();
    mpfr_mul(angular.lower.value,angular.lower.value,radius.lower.value,MPFR_RNDD);
    mpfr_mul(angular.upper.value,angular.upper.value,radius.upper.value,MPFR_RNDU);
    return {exact_dyadic(angular.lower.value),exact_dyadic(angular.upper.value)};
}
ExactRange negate(const ExactRange& b){return {-b[1],-b[0]};}
CylindricalExactPosition exact_xy(const ExactRange& x,const ExactRange& y,const Rational& z){
    const auto axial=cylindrical_rational_value(z);
    return {{x[0],y[0],axial},{x[1],y[1],axial},true,{}};
}
template<class Coordinates>
CylindricalExactPosition refine_position(const Rational& upper,const Rational& z,const Rational& width,
    AnalysisWork& work,Coordinates coordinates){
    const auto extent=cylindrical_rational_value(upper),axial=cylindrical_rational_value(z);
    CylindricalExactPosition out{{-extent,-extent,axial},{extent,extent,axial},false,{}};
    if(2*upper<=width){out.target_reached=true;return out;}
    const auto capacity=std::min(work.budget.line.maximum_coefficient_bits,static_cast<std::size_t>(MPFR_PREC_MAX));
    const auto refinements=refinement_limit(work.budget.line.maximum_refinement_steps);
    if(capacity>=MPFR_PREC_MIN){
        auto bits=std::min<std::size_t>(160,capacity);
        for(std::size_t steps=0;;++steps){
            try{
                charge_node();
                if(steps)charge_refinement();
                charge_record(add(8,mul(7,add(bits/64,1))));
                const auto [x,y]=coordinates(static_cast<mpfr_prec_t>(bits));
                out.lower={x[0],y[0],axial};out.upper={x[1],y[1],axial};
                charge_comparison();charge_comparison();
                out.target_reached=x[1]-x[0]<=width&&y[1]-y[0]<=width;
            }catch(const Failure& failure){
                if(!work.failure)throw;
                out.diagnostics.push_back(failure.diagnostic);return out;
            }
            if(out.target_reached)return out;
            if(bits==capacity)break;
            if(steps==refinements){
                out.diagnostics.push_back({"CYLINDRICAL_FEATURE_REFINEMENT","existing line refinement limit cannot attain the requested width","cylindrical position"});
                return out;
            }
            bits=bits>capacity/2?capacity:2*bits;
        }
    }
    out.diagnostics.push_back({"CYLINDRICAL_FEATURE_PRECISION","existing line coefficient precision cannot attain the requested width","cylindrical position"});
    return out;
}
CylindricalExactPosition rational_position(const CylindricalPoint& point,const Rational& width,AnalysisWork& work){
    const auto& r=point.radius;
    const auto& z=point.height;
    const auto reduced=quarter(point.turn);
    if(r==0||!reduced.remaining){
        const auto radius=cylindrical_rational_value(r);
        const auto [x,y]=rotate(reduced.quadrant,ExactRange{radius,radius},ExactRange{0,0},negate);
        return exact_xy(x,y,z);
    }
    return refine_position(r,z,width,work,[&](mpfr_prec_t precision){
        DirectedRange c(precision),s(precision);
        quarter_ranges(reduced,precision,c,s);
        return rotate(reduced.quadrant,scaled_exact(c,r),scaled_exact(s,r),negate);
    });
}
}
std::optional<Rational> cylindrical_exact_sqrt(const Rational& square){
    if(square<0||!mpz_perfect_square_p(mpq_numref(square.get_mp()))||!mpz_perfect_square_p(mpq_denref(square.get_mp())))
        return std::nullopt;
    Rational root;
    mpz_sqrt(mpq_numref(root.get_mp()),mpq_numref(square.get_mp()));
    mpz_sqrt(mpq_denref(root.get_mp()),mpq_denref(square.get_mp()));
    return root;
}
std::array<std::array<Rational,2>,2> cylindrical_turn_enclosure(
    CylindricalTurn turn,std::size_t precision,AnalysisWork& work){
    auto result=with_work<true>(work,[&]{
        require(precision>=MPFR_PREC_MIN&&precision<=static_cast<std::size_t>(MPFR_PREC_MAX),
            "CYLINDRICAL_FEATURE_PRECISION","grid ray enclosure needs a valid MPFR precision");
        const auto reduced=quarter(turn);
        if(!reduced.remaining){
            const auto [x,y]=rotate(reduced.quadrant,ExactRange{1,1},ExactRange{0,0},negate);
            return std::array<ExactRange,2>{x,y};
        }
        DirectedRange c(precision),s(precision);
        quarter_ranges(reduced,precision,c,s);
        const auto [x,y]=rotate(reduced.quadrant,
            ExactRange{exact_dyadic(c.lower.value),exact_dyadic(c.upper.value)},
            ExactRange{exact_dyadic(s.lower.value),exact_dyadic(s.upper.value)},negate);
        return std::array<ExactRange,2>{x,y};
    });
    if(!result){const auto& d=result.diagnostics.front();fail(d.code,d.message,d.location);}
    return std::move(*result.value);
}
std::array<Rational,2> cylindrical_sqrt_enclosure(const Rational& square,std::size_t precision,AnalysisWork& work){
    auto result=with_work<true>(work,[&]{
        require(square>=0&&precision>=MPFR_PREC_MIN&&precision<=static_cast<std::size_t>(MPFR_PREC_MAX),
            "CYLINDRICAL_FEATURE_PRECISION","square root enclosure needs a nonnegative square and valid MPFR precision");
        charge_evaluation();
        DirectedRange root(precision);
        mpfr_set_q(root.lower.value,square.get_mp(),MPFR_RNDD);
        mpfr_set_q(root.upper.value,square.get_mp(),MPFR_RNDU);
        mpfr_sqrt(root.lower.value,root.lower.value,MPFR_RNDD);
        mpfr_sqrt(root.upper.value,root.upper.value,MPFR_RNDU);
        return ExactRange{exact_dyadic(root.lower.value),exact_dyadic(root.upper.value)};
    });
    if(!result){const auto& d=result.diagnostics.front();fail(d.code,d.message,d.location);}
    return std::move(*result.value);
}
Result<CylindricalExactPosition> cylindrical_exact_position_with_work(
    const CylindricalPoint& point,const Rational& width,AnalysisWork& work){
    return with_work<true>(work,[&]{
        validate_point(point);charge_record(7);
        require(width>0,"CYLINDRICAL_FEATURE_WIDTH","point location width must be a positive exact value");
        return rational_position(point,width,work);
    });
}
Result<CylindricalExactPosition> cylindrical_exact_squared_position_with_work(
    const Rational& square,CylindricalTurn turn,const Rational& z,const Rational& width,AnalysisWork& work){
    return with_work<true>(work,[&]{
        const auto axial=cylindrical_rational_value(z);
        validate_point({0,turn,axial});charge_record(7);
        require(width>0,"CYLINDRICAL_FEATURE_WIDTH","point location width must be a positive exact value");
        require(square>=0,"CYLINDRICAL_RADIUS","physical squared radius must be nonnegative");
        require(mpz_sizeinbase(mpq_numref(square.get_mp()),2)<=4096&&mpz_sizeinbase(mpq_denref(square.get_mp()),2)<=4096,
            "LINE_COEFFICIENT_BUDGET","exact squared radius exceeds the coefficient bit budget");
        charge_node();
        if(const auto radius=cylindrical_exact_sqrt(square))return rational_position({*radius,turn,axial},width,work);
        const auto reduced=quarter(turn);
        if(reduced.remaining==reduced.denominator-reduced.remaining){
            if(const auto s=cylindrical_exact_sqrt(square/2)){
                const auto [x,y]=rotate(reduced.quadrant,ExactRange{*s,*s},ExactRange{*s,*s},negate);
                return exact_xy(x,y,axial);
            }
        }
        return refine_position(std::max(square,Rational(1)),axial,width,work,[&](mpfr_prec_t precision){
            DirectedRange r(precision),c(precision),s(precision);
            charge_evaluation();
            mpfr_set_q(r.lower.value,square.get_mp(),MPFR_RNDD);
            mpfr_set_q(r.upper.value,square.get_mp(),MPFR_RNDU);
            mpfr_sqrt(r.lower.value,r.lower.value,MPFR_RNDD);
            mpfr_sqrt(r.upper.value,r.upper.value,MPFR_RNDU);
            if(reduced.remaining)quarter_ranges(reduced,precision,c,s);
            else{
                mpfr_set_ui(c.lower.value,1,MPFR_RNDN);
                mpfr_set_ui(c.upper.value,1,MPFR_RNDN);
                mpfr_set_zero(s.lower.value,1);
                mpfr_set_zero(s.upper.value,1);
            }
            return rotate(reduced.quadrant,scaled_exact(c,r),scaled_exact(s,r),negate);
        });
    });
}
Result<Box> cylindrical_source_point_box_with_work(const CylindricalPoint& p,Coordinates coordinate,AnalysisWork& work){
    if(coordinate==Coordinates::XYZ)return cylindrical_xyz_with_work(p,work);
    return with_work<true>(work,[&]{
        validate_point(p);charge_record(3);
        require(cylindrical_coordinates(coordinate),"CYLINDRICAL_SOURCE_COORDINATES","unknown source coordinates");
        return Box{measure_bounds(p.radius,false),p.radius==0?zero:measure_bounds(2*fraction(p.turn.periodic()),true),
            measure_bounds(p.height,false)};
    });
}
Result<Box> cylindrical_cell_box_with_work(const CylindricalGrid& grid,std::size_t i,Coordinates coordinate,AnalysisWork& work){
    return with_work<true>(work,[&]{
        const auto p=at(grid.cells,i).offset;
        const auto& rlo=grid.radial_edges[p[0]];const auto& rhi=grid.radial_edges[p[0]+1];
        const auto z0=measure_bounds(grid.axial_edges[p[2]],false);
        const auto z1=measure_bounds(grid.axial_edges[p[2]+1],false);
        const auto n=grid.shape[1];
        const auto first=fraction(grid.turn(p[1])),last=fraction(grid.turn(p[1]+1));
        charge_record(3);
        if(cylindrical_coordinates(coordinate)){
            const auto r0=measure_bounds(rlo,false),r1=measure_bounds(rhi,false);
            const auto a0=measure_bounds(2*first,true),a1=measure_bounds(2*last,true);
            return Box{{{r0.lower,r1.upper},{a0.lower,a1.upper},{z0.lower,z1.upper}}};
        }
        require(coordinate==Coordinates::XYZ,"CYLINDRICAL_SOURCE_COORDINATES","unknown source coordinates");
        const auto& a=grid.angular_frames[p[1]].radial;const auto& b=grid.angular_frames[(p[1]+1)%n].radial;
        Box direction{};
        for(int j=0;j<2;++j)
            direction[j]={std::min(a[j].lower,b[j].lower),std::max(a[j].upper,b[j].upper)};
        // Interior angular extrema matter even when the boundary rays agree.
        for(int q=1;q<4;++q){
            charge_comparison();
            const Rational critical(q,4);
            if(critical<first||critical>last)continue;
            if(q==1)direction[1].upper=1;
            else if(q==2)direction[0].lower=-1;
            else direction[1].lower=-1;
        }
        Box out{};
        for(int j=0;j<2;++j){
            const auto lo=scaled_bounds(rlo,direction[j]),hi=scaled_bounds(rhi,direction[j]);
            out[j]=finite_bounds(std::min(lo.lower,hi.lower),std::max(lo.upper,hi.upper));
        }
        out[2]={z0.lower,z1.upper};
        return out;
    });
}
Result<CylindricalMeasure> cylindrical_cell_measure_with_work(const CylindricalGrid& grid,std::size_t i,AnalysisWork& work){
    return with_work(work,[&]{
        const auto p=at(grid.cells,i).offset;
        charge_node();charge_record();const auto& z=grid.axial_edges;
        return CylindricalMeasure{radial_square_span(grid,p[0])*(z[p[2]+1]-z[p[2]])*turn_span(grid,p[1]),true};
    });
}
Result<CylindricalMeasure> cylindrical_face_measure_with_work(const CylindricalGrid& grid,std::size_t i,AnalysisWork& work){
    return with_work(work,[&]()->CylindricalMeasure{
        const auto& f=at(grid.faces,i);const auto t=f.tangential_cells;
        const auto& r=grid.radial_edges;const auto& z=grid.axial_edges;
        charge_node();charge_record();
        switch(static_cast<CylindricalAxis>(f.key.axis)){
        case CylindricalAxis::Radial:return {2*r[f.knot]*(z[t[1]+1]-z[t[1]])*turn_span(grid,t[0]),true};
        case CylindricalAxis::Angular:return {(r[t[0]+1]-r[t[0]])*(z[t[1]+1]-z[t[1]]),false};
        case CylindricalAxis::Axial:return {radial_square_span(grid,t[0])*turn_span(grid,t[1]),true};
        }
        fail("CYLINDRICAL_ADDRESS","unknown ordinary cylindrical face direction","cylindrical grid");
    });
}
Result<Bounds> cylindrical_enclosure_with_work(const CylindricalMeasure& measure,AnalysisWork& work){
    return with_work<true>(work,[&]{charge_record();return measure_bounds(measure.coefficient,measure.times_pi);});
}
Result<CylindricalPointLocation> cylindrical_cell_location_with_work(const CylindricalGrid& grid,std::size_t i,const CylindricalPoint& p,AnalysisWork& work){
    return with_work(work,[&]{charge_record();return cell_location(grid,at(grid.cells,i),trim(p));});
}
Result<CylindricalPointLocation> cylindrical_cell_location_with_work(const CylindricalGrid& grid,std::size_t i,const CylindricalPointAddress& p,AnalysisWork& work){
    return with_work(work,[&]{charge_record();return cell_location(grid,at(grid.cells,i),trim(grid,p));});
}
Result<CylindricalPointLocation> cylindrical_face_location_with_work(const CylindricalGrid& grid,std::size_t i,const CylindricalPoint& p,AnalysisWork& work){
    return with_work(work,[&]{charge_record();return face_location(grid,at(grid.faces,i),trim(p));});
}
Result<CylindricalPointLocation> cylindrical_face_location_with_work(const CylindricalGrid& grid,std::size_t i,const CylindricalPointAddress& p,AnalysisWork& work){
    return with_work(work,[&]{charge_record();return face_location(grid,at(grid.faces,i),trim(grid,p));});
}
Result<CylindricalPointLocation> cylindrical_axis_location_with_work(const CylindricalGrid& grid,std::size_t i,const CylindricalPoint& p,AnalysisWork& work){
    return with_work(work,[&]{
        const auto query=trim(p);const auto& axis=at(grid.axis_segments,i);charge_record();
        return located({{query.axis(),false},interval(query.height,grid.axial_edges,axis.axial_cell)},query);
    });
}
Result<CylindricalPointLocation> cylindrical_axis_location_with_work(const CylindricalGrid& grid,std::size_t i,const CylindricalPointAddress& p,AnalysisWork& work){
    return with_work(work,[&]{
        const auto query=trim(grid,p);const auto& axis=at(grid.axis_segments,i);charge_record();
        return located({{query.axis(),false},interval(query.height,grid.axial_edges,axis.axial_cell)},query);
    });
}
Result<Vector> cylindrical_face_normal_with_work(const CylindricalGrid& grid,std::size_t i,const CylindricalPoint& p,AnalysisWork& work){
    return with_work<true>(work,[&]{
        const auto& face=at(grid.faces,i);
        require(face_location(grid,face,trim(p)).location!=CylindricalLocation::Outside,
            "CYLINDRICAL_NORMAL_SCOPE","normal requires an actual point on this finite cylindrical face");
        charge_record(3);
        switch(static_cast<CylindricalAxis>(face.key.axis)){
        case CylindricalAxis::Radial:return frame(p.turn).radial;
        case CylindricalAxis::Angular:return grid.angular_frames[face.knot].angular;
        case CylindricalAxis::Axial:return Vector{zero,zero,Bounds{1,1}};
        }
        fail("CYLINDRICAL_ADDRESS","unknown ordinary cylindrical face direction","cylindrical grid");
    });
}
Result<Vector> cylindrical_face_normal_with_work(const CylindricalGrid& grid,std::size_t i,const CylindricalPointAddress& p,AnalysisWork& work){
    return with_work<true>(work,[&]()->Vector{
        const auto& face=at(grid.faces,i);
        require(face_location(grid,face,trim(grid,p)).location!=CylindricalLocation::Outside,
            "CYLINDRICAL_NORMAL_SCOPE","normal requires an actual point on this finite cylindrical face");
        charge_record(3);
        switch(static_cast<CylindricalAxis>(face.key.axis)){
        case CylindricalAxis::Radial:{
            charge_evaluation();
            if(p.original.coordinates==Coordinates::XYZ){
                const auto& r=grid.radial_edges[face.knot];
                const auto& values=p.original.values;const Rational x=values[0]/r,y=values[1]/r;
                return {outward(x,x),outward(y,y),zero};
            }
            const ibex::Interval angle(p.radians.lower,p.radians.upper);
            const auto c=ibex::cos(angle),s=ibex::sin(angle);
            return {finite_bounds(c.lb(),c.ub()),finite_bounds(s.lb(),s.ub()),zero};
        }
        case CylindricalAxis::Angular:return grid.angular_frames[face.knot].angular;
        case CylindricalAxis::Axial:return {zero,zero,Bounds{1,1}};
        }
        fail("CYLINDRICAL_ADDRESS","unknown ordinary cylindrical face direction","cylindrical grid");
    });
}
}

// 2026-12-02 00:16 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 00:18 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 00:22 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 00:26 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 17:28 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 17:32 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 17:42 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 17:59 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 18:31 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 20:35 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 20:45 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 23:14 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 00:15 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-03 12:46 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 22:11 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 18:06 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 18:22 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 00:44 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 00:55 +0800 | Kunpeng Zhong | edit (Codex-assisted)
