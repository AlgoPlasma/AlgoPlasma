// SPDX-License-Identifier: GPL-3.0-only
#include "cylindrical_grid_detail.hpp"
#include "cylindrical_numeric_detail.hpp"
#include <atomic>
#include <cfenv>
#include <chrono>
#include <cmath>
#include <future>
#include <iostream>
#include <limits>
#include <set>
#include <stdexcept>
#include <thread>
#include <utility>

namespace g=algoplasma::geometry;
namespace v=g::implicit;
namespace d=v::detail;

namespace {
std::size_t assertions=0;
void check(bool value,const char* message){++assertions;if(!value)throw std::runtime_error(message);}
template<class T>T take(g::Result<T> result){
    if(!result)throw std::runtime_error(result.diagnostics.front().code+" "+result.diagnostics.front().message);
    return std::move(*result.value);
}
d::AnalysisWork ledger(){return {v::AnalysisBudget{}, {}};}
d::CylindricalGridRequest mesh(bool annulus){
    d::CylindricalGridRequest r;
    r.id="real cylindrical mesh";r.version="exact edges";r.layer={1,2};
    r.radial_edges={annulus?"0.10":"-0",".30","1.70"};
    r.axial_edges={"-.2",".1","2.1"};r.first_cell={-9,5,-12};r.sectors=4;return r;
}
bool equality(v::Bounds a,v::Bounds b){return a.lower==b.lower&&a.upper==b.upper;}
d::CylindricalPoint point(const char* r,std::size_t j,std::size_t n,const char* z){
    return {d::Rational(r),d::CylindricalTurn(j,n),d::Rational(z)};
}
std::size_t seam(const d::CylindricalGrid& grid,std::size_t ring,std::size_t z){
    for(std::size_t i=0;i<grid.faces.size();++i){
        const auto& f=grid.faces[i];
        if(f.key.axis==1&&f.knot==0&&f.tangential_cells==std::array<std::size_t,2>{ring,z})return i;
    }
    throw std::runtime_error("grid has no canonical angular seam");
}

void inventory(bool annulus){
    auto work=ledger();const auto r=mesh(annulus);
    const auto grid=take(d::build_cylindrical_grid_with_work(r,work));
    check(grid.shape==std::array<std::size_t,3>{2,4,2}&&grid.cells.size()==16,"nonuniform r,theta,z cell order");
    check(grid.faces.size()==(annulus?64u:56u)&&grid.incidence_count==(annulus?96u:88u),"unique physical face and occurrence counts");
    check(grid.axis_segments.size()==(annulus?0u:2u)&&grid.angular_frames.size()==4,"angle frames and unique axes are independent of footprint");
    std::set<v::GridFaceKey> keys;
    std::size_t occurrences=0,cylinder=0,seams=0;
    d::Rational total(0);
    for(std::size_t i=0;i<grid.cells.size();++i){
        const auto& cell=grid.cells[i];
        check(cell.offset==std::array<std::size_t,3>{i/8,(i/2)%4,i%2},"canonical array order");
        for(int a=0;a<3;++a)check(cell.key.index[a]==r.first_cell[a]+static_cast<std::int64_t>(cell.offset[a]),"signed physical cell index");
        check(cell.key.layer.ml==r.layer.ml&&cell.key.layer.mg==r.layer.mg,"original physical layer");
        check(bool(cell.faces[0])==(annulus||cell.offset[0]>0)&&
            bool(cell.axis_segment)==(!annulus&&cell.offset[0]==0),"axis is one lower-dimensional carrier");
        if(cell.axis_segment)check(grid.axis_segments[*cell.axis_segment].axial_index==cell.key.index[2],"same axis segment across all sectors");
        const auto measure=take(d::cylindrical_cell_measure_with_work(grid,i,work));
        check(measure.times_pi&&measure.coefficient>0,"strict positive exact volume factor");
        total+=measure.coefficient;
    }
    const auto rmin=grid.radial_edges.front(),rmax=grid.radial_edges.back();
    check(total==(rmax*rmax-rmin*rmin)*d::Rational("23/10"),"sum of volumes is the full physical cylinder volume");
    for(std::size_t i=0;i<grid.faces.size();++i){
        const auto& face=grid.faces[i];const auto t=face.tangential_cells;
        check(keys.insert(face.key).second,"physical face is published once");
        check(face.key.fixed_index==r.first_cell[face.key.axis]+static_cast<std::int64_t>(face.knot),"signed normal face index");
        for(int a=0,j=0;a<3;++a)if(a!=face.key.axis){
            check(face.key.tangent_index[j]==r.first_cell[a]+static_cast<std::int64_t>(t[j]),"signed tangential face index");++j;
        }
        for(int side=0;side<2;++side)if(const auto& u=face.occurrences[side]){
            ++occurrences;const auto& cell=grid.cells[u->cell];
            check(u->sigma==(side==0?1:-1)&&cell.faces[2*face.key.axis+1-side]==i,"actual signed occurrence is reciprocal");
        }
        const auto measure=take(d::cylindrical_face_measure_with_work(grid,i,work));
        check(measure.coefficient>0,"published background face has positive area");
        const auto& radial=grid.radial_edges;const auto& axial=grid.axial_edges;
        if(face.key.axis==1){
            check(!measure.times_pi&&measure.coefficient==(radial[t[0]+1]-radial[t[0]])*(axial[t[1]+1]-axial[t[1]]),
                "angular measure is dr dz for its finite rectangle");
            if(!face.knot){
                ++seams;check(face.occurrences[0]&&face.occurrences[1]&&
                    grid.cells[face.occurrences[0]->cell].offset[1]==3&&grid.cells[face.occurrences[1]->cell].offset[1]==0,
                    "canonical seam joins the last and first sectors");
            }
        }else if(face.key.axis==0){
            check(measure.times_pi&&measure.coefficient==radial[face.knot]*(axial[t[1]+1]-axial[t[1]])/2,
                "radial area carries its own radius and angular width");
            if(!face.knot){
                ++cylinder;check(annulus&&!face.occurrences[0]&&face.occurrences[1],"inner cylinder is an actual exterior");
            }
        }else check(measure.times_pi&&measure.coefficient==
            (radial[t[0]+1]*radial[t[0]+1]-radial[t[0]]*radial[t[0]])/4,"axial area carries its own radial square span");
    }
    check(occurrences==grid.incidence_count&&seams==4&&cylinder==(annulus?8u:0u),"complete physical support and seam inventory");
}

void geometry(){
    auto work=ledger();
    auto request=mesh(false);request.radial_edges={"0","1"};request.axial_edges={"0","1"};request.sectors=1;
    const auto one=take(d::build_cylindrical_grid_with_work(request,work));const auto join=seam(one,0,0);
    const auto& face=one.faces[join];
    check(one.cells.size()==1&&one.faces.size()==4&&one.incidence_count==5&&
        face.occurrences[0]->cell==face.occurrences[1]->cell&&face.occurrences[0]->sigma==-face.occurrences[1]->sigma,
        "a full single sector retains two uses of its angular face");
    check(one.cells[0].faces[2]==join&&one.cells[0].faces[3]==join,"a self-sector has distinct low and high occurrences");
    for(const auto& p:{point("1/2",0,1,"1/2"),point("1/2",1,1,"1/2")}){
        const auto in=take(d::cylindrical_cell_location_with_work(one,0,p,work));
        check(in.location==d::CylindricalLocation::Interior&&in.on_periodic_seam&&!in.on_axis,
            "physical full-circle volume treats the angular seam as interior");
        const auto supported=take(d::cylindrical_face_location_with_work(one,join,p,work));
        check(supported.location==d::CylindricalLocation::Interior&&supported.on_periodic_seam,
            "both exact seam representatives name the same finite opening");
    }
    const auto axis=point("0",11,23,"1/2");
    const auto inside=take(d::cylindrical_cell_location_with_work(one,0,axis,work));
    const auto line=take(d::cylindrical_axis_location_with_work(one,0,axis,work));
    const auto ray=take(d::cylindrical_face_location_with_work(one,join,axis,work));
    check(inside.location==d::CylindricalLocation::Interior&&inside.on_axis&&!inside.on_periodic_seam&&
        line.location==d::CylindricalLocation::Interior&&ray.location==d::CylindricalLocation::Boundary,
        "the collapsed axis belongs to the disk interior, actual axis span and ray boundary");
    const auto xyz=take(d::cylindrical_xyz_with_work(axis,work));
    check(equality(xyz[0],{0,0})&&equality(xyz[1],{0,0})&&equality(xyz[2],{.5,.5}),"cartesian point at r=0 has no angular dependence");
    const auto cardinal=take(d::cylindrical_xyz_with_work(point("1/2",1,4,"3/4"),work));
    check(equality(cardinal[0],{0,0})&&equality(cardinal[1],{.5,.5})&&equality(cardinal[2],{.75,.75}),
        "cardinal physical mapping preserves exact coordinates");
    const auto diagonal=take(d::cylindrical_xyz_with_work(point("2",1,8,"0"),work));
    const double sqrt_two=std::sqrt(2.0);
    check(diagonal[0].lower<=sqrt_two&&diagonal[0].upper>=sqrt_two&&diagonal[1].lower<=sqrt_two&&
        diagonal[1].upper>=sqrt_two,"oblique physical mapping encloses both scaled cartesian coordinates");
    const auto open=point("1/2",0,1,"1/2");
    const auto direction=take(d::cylindrical_face_normal_with_work(one,join,open,work));
    check(equality(direction[0],{0,0})&&equality(direction[1],{1,1})&&equality(direction[2],{0,0}),"seam ordinary canonical direction is increasing theta");
    check(!d::cylindrical_face_normal_with_work(one,join,point("1/2",1,4,"1/2"),work),"finite normal query respects actual angle scope");
    const auto circle_start=take(d::cylindrical_radians_with_work(d::CylindricalTurn(0,1),work));
    const auto circle_end=take(d::cylindrical_radians_with_work(d::CylindricalTurn(1,1),work));
    check(equality(circle_start,{0,0})&&circle_end.lower>6.28,"unwrapped angular limits retain their radians");
    request.sectors=4;
    auto four=take(d::build_cylindrical_grid_with_work(request,work));const auto cut=seam(four,0,0);
    std::size_t seam_cells=0;
    for(std::size_t i=0;i<four.cells.size();++i){
        const auto left=take(d::cylindrical_cell_location_with_work(four,i,open,work));
        const auto arrived=take(d::cylindrical_cell_location_with_work(four,i,point("1/2",1,1,"1/2"),work));
        check(left.location==arrived.location,"angular representatives give the same finite supports");
        seam_cells+=left.location==d::CylindricalLocation::Boundary;
        const auto shared_axis=take(d::cylindrical_cell_location_with_work(four,i,axis,work));
        check(shared_axis.location==d::CylindricalLocation::Boundary&&shared_axis.on_axis,
            "closed wedge sectors meet along one actual physical axis");
    }
    check(seam_cells==2&&take(d::cylindrical_face_location_with_work(four,cut,open,work)).location==
        d::CylindricalLocation::Interior,"seam is in exactly the two adjacent closed wedges");
    for(std::size_t i=0;i<four.faces.size();++i){
        const auto& f=four.faces[i];
        if(f.key.axis==0&&f.tangential_cells[0]==1){
            const auto radial=take(d::cylindrical_face_normal_with_work(four,i,point("1",3,8,"1/2"),work));
            check(radial[0].upper<0&&radial[1].lower>0,"radial normal follows its physical position within the wedge");
        }
        if(f.key.axis==2&&f.knot==0&&f.tangential_cells[1]==1){
            const auto z=take(d::cylindrical_face_normal_with_work(four,i,point("0",5,7,"0"),work));
            check(z[2].lower==1&&z[2].upper==1,"axial direction remains well-defined at the physical axis");
        }
    }
}

class HighPrecision {
public:
    HighPrecision(){mpfr_init2(value,448);}
    ~HighPrecision(){mpfr_clear(value);}
    mpfr_t value;
};
void enclosures(){
    auto work=ledger();
    for(auto n:{1u,2u,3u,4u,5u,6u,7u,8u,9u,16u,31u,64u,127u}){
        for(unsigned j=0;j<=n;++j){
            const auto actual=take(d::cylindrical_frame_with_work(d::CylindricalTurn(j,n),work));
            const auto refined=take(d::cylindrical_frame_with_work(d::CylindricalTurn(3*j,3*n),work));
            for(int a=0;a<3;++a)check(equality(actual.radial[a],refined.radial[a])&&equality(actual.angular[a],refined.angular[a]),
                "the same original angular fraction is unchanged by exact subdivision");
            if((4*j)%n==0){
                constexpr std::array<double,4> cos{1,0,-1,0},sin{0,1,0,-1};
                const auto i=(4*j/n)%4;
                check(equality(actual.radial[0],{cos[i],cos[i]})&&equality(actual.radial[1],{sin[i],sin[i]}),
                    "mathematical quadrants have exact zero and unit components");
                continue;
            }
            // Independent direct full-turn argument. A 448-bit evaluator's
            // angle and trig roundings are bounded by 2^-430 on [0,2pi].
            HighPrecision angle,value,lower,upper,unit;
            mpfr_const_pi(angle.value,MPFR_RNDN);mpfr_mul_ui(angle.value,angle.value,2*j,MPFR_RNDN);
            mpfr_div_ui(angle.value,angle.value,n,MPFR_RNDN);
            mpfr_set_ui_2exp(unit.value,1,-430,MPFR_RNDN);
            for(int a=0;a<2;++a){
                if(a==0)mpfr_cos(value.value,angle.value,MPFR_RNDN);
                else mpfr_sin(value.value,angle.value,MPFR_RNDN);
                mpfr_sub(lower.value,value.value,unit.value,MPFR_RNDD);
                mpfr_add(upper.value,value.value,unit.value,MPFR_RNDU);
                const auto bound=actual.radial[a];
                std::optional<double> rational;
                if(a==0&&(6*j)%n==0)rational=(6*j/n==1||6*j/n==5)?.5:-.5;
                if(a==1&&(12*j)%n==0){
                    const auto k=12*j/n;
                    if(k==1||k==5||k==7||k==11)rational=k<6?.5:-.5;
                }
                check(rational?(bound.lower<=*rational&&bound.upper>=*rational):
                    (mpfr_cmp_d(lower.value,bound.lower)>=0&&mpfr_cmp_d(upper.value,bound.upper)<=0),
                    "the native enclosure contains the independently bounded full-turn evaluation");
                check(actual.radial[a].upper-actual.radial[a].lower<=3e-16,"native binary64 frame enclosure is tight");
                check(equality(actual.angular[0],{-actual.radial[1].upper,-actual.radial[1].lower})&&
                    equality(actual.angular[1],actual.radial[0]),"canonical angular direction is rotated from the radial one");
            }
        }
    }
    const auto huge=std::numeric_limits<std::size_t>::max();
    const auto last=take(d::cylindrical_frame_with_work(d::CylindricalTurn(huge-1,huge),work));
    check(last.radial[0].lower>0&&last.radial[1].upper<0,"full-width sector numbers reduce without integer wrapping");
}

struct MpfrState : d::CylindricalMpfrState {
    bool retained()const{
        return emin==mpfr_get_emin()&&emax==mpfr_get_emax()&&flags==d::cylindrical_mpfr_flags();
    }
};
struct RestoreMpfr {MpfrState original;~RestoreMpfr(){original.restore();}};
bool same_frame(const d::CylindricalFrame& a,const d::CylindricalFrame& b){
    for(int i=0;i<3;++i)if(!equality(a.radial[i],b.radial[i])||!equality(a.angular[i],b.angular[i]))return false;
    return true;
}
void numeric_environment(){
    auto normal=ledger();const d::CylindricalTurn angle(1,17);
    const auto p=point("1/2",1,17,"1/2");
    const auto expected=take(d::cylindrical_frame_with_work(angle,normal));
    const auto xyz=take(d::cylindrical_xyz_with_work(p,normal));
    const auto radians=take(d::cylindrical_radians_with_work(angle,normal));
    const d::CylindricalMeasure rational_pi{d::Rational("3/2"),true};
    const auto volume=take(d::cylindrical_enclosure_with_work(rational_pi,normal));
    auto request=mesh(false);request.sectors=17;
    const auto run=[&](mpfr_exp_t emin,mpfr_exp_t emax,unsigned flags,std::atomic<int>* ready){
        RestoreMpfr saved;
        const bool changed=mpfr_set_emin(emin)==0&&mpfr_set_emax(emax)==0;
        d::cylindrical_set_mpfr_flags(flags);
        const MpfrState caller;
        if(ready){++*ready;while(ready->load()<2)std::this_thread::yield();}
        if(!changed)return false;

        auto work=ledger();work.budget.maximum_records=1<<20;
        const auto frame=d::cylindrical_frame_with_work(angle,work);
        if(!frame||!same_frame(*frame.value,expected)||!caller.retained())return false;
        const auto part=d::build_cylindrical_grid_with_work(request,work);
        if(!part||!caller.retained()||!same_frame(part.value->angular_frames[1],expected))return false;
        const auto physical=d::cylindrical_xyz_with_work(p,work);
        if(!physical||!caller.retained())return false;
        for(int a=0;a<3;++a)if(!equality((*physical.value)[a],xyz[a]))return false;
        const auto theta=d::cylindrical_radians_with_work(angle,work);
        const auto measure=d::cylindrical_enclosure_with_work(rational_pi,work);
        if(!theta||!measure||!equality(*theta.value,radians)||!equality(*measure.value,volume)||!caller.retained())return false;
        for(std::size_t i=0;i<part.value->faces.size();++i){
            const auto& f=part.value->faces[i];
            if(f.key.axis!=1||f.knot!=1||f.tangential_cells!=std::array<std::size_t,2>{1,1})continue;
            const auto direction=d::cylindrical_face_normal_with_work(*part.value,i,p,work);
            if(!direction||!caller.retained())return false;
            for(int a=0;a<3;++a)if(!equality((*direction.value)[a],expected.angular[a]))return false;
        }
        auto exhausted=ledger();exhausted.budget.maximum_evaluations=0;
        const auto failure=d::cylindrical_frame_with_work(angle,exhausted);
        if(failure||failure.diagnostics.front().code!="ANALYSIS_EVALUATION_BUDGET"||!caller.retained())return false;
        const d::Rational huge=d::Rational(1e300)*d::Rational(1e300);
        const auto unbounded=d::cylindrical_enclosure_with_work({huge,true},work);
        if(unbounded||unbounded.diagnostics.front().code!="CYLINDRICAL_METRIC_RANGE"||!caller.retained())return false;
        auto outside=request;outside.axial_edges.front()="1/2";
        const auto invalid=d::build_cylindrical_grid_with_work(outside,work);
        return !invalid&&invalid.diagnostics.front().code=="LINE_NUMBER"&&caller.retained();
    };
    check(run(MPFR_EMIN_DEFAULT,-10,d::MpfrUnderflow,nullptr),
        "an abnormally low maximum exponent and preexisting flag are restored after native work");
    check(run(10,MPFR_EMAX_DEFAULT,d::MpfrInexact|d::MpfrDivByZero|d::MpfrOverflow|d::MpfrNaN,nullptr),
        "an abnormally high minimum exponent and every preexisting flag are restored");
    std::atomic<int> ready{0};
    auto low=std::async(std::launch::async,run,MPFR_EMIN_DEFAULT,-10,d::MpfrRange,&ready);
    auto high=std::async(std::launch::async,run,10,MPFR_EMAX_DEFAULT,d::MpfrUnderflow,&ready);
    check(low.get()&&high.get(),"two concurrent caller MPFR states remain independent");
}

void controls(){
    const auto rejected=[](const d::CylindricalGridRequest& r,d::AnalysisWork& work,const char* code){
        const auto outcome=d::build_cylindrical_grid_with_work(r,work);
        check(!outcome&&!outcome.diagnostics.empty()&&outcome.diagnostics.front().code==code,"specific validation or quota fails before any published skeleton");
    };
    auto work=ledger();const auto request=mesh(false);
    const auto room=take(d::build_cylindrical_grid_with_work(request,work));
    auto exact=ledger();exact.budget.maximum_records=work.used.records;
    const auto replay=take(d::build_cylindrical_grid_with_work(request,exact));
    check(replay.faces.size()==room.faces.size()&&exact.used.records==work.used.records,"exact record reservation reproduces the graph seeds");
    auto tight=ledger();tight.budget.maximum_records=work.used.records-1;
    rejected(request,tight,"FACE_GRID_RECORD_BUDGET");
    check(tight.used.records==0,"grid capacities are checked before allocating geometry records");
    auto parent=ledger();parent.budget.maximum_records=work.used.records+6;
    {d::AnalysisScope scope(parent);d::charge_record(7);}
    rejected(request,parent,"FACE_GRID_RECORD_BUDGET");
    check(parent.used.records==7,"the cumulative caller's prior allocation remains accounted for");
    auto seven=request;seven.sectors=7;
    auto no_trig=ledger();no_trig.budget.maximum_evaluations=0;
    rejected(seven,no_trig,"ANALYSIS_EVALUATION_BUDGET");
    for(auto member:{&d::CylindricalGridRequest::maximum_cells,&d::CylindricalGridRequest::maximum_faces,
        &d::CylindricalGridRequest::maximum_incidences,&d::CylindricalGridRequest::maximum_axis_segments}){
        auto r=request;r.*member=0;auto limited=ledger();rejected(r,limited,"FACE_GRID_COUNT_BUDGET");
    }
    auto capped=ledger();capped.budget.maximum_nodes=work.used.nodes-1;
    rejected(request,capped,"ANALYSIS_NODE_BUDGET");
    auto invalid=request;invalid.first_cell[1]=std::numeric_limits<std::int64_t>::max();
    rejected(invalid,work,"FACE_GRID_INDEX");
    invalid=request;invalid.sectors=static_cast<std::size_t>(std::numeric_limits<std::int64_t>::max());invalid.first_cell={0,0,0};
    rejected(invalid,work,"FACE_GRID_SIZE");
    invalid=request;invalid.radial_edges={"0","1"};invalid.axial_edges={"0","1"};
    invalid.id=invalid.version="a";invalid.first_cell={};
    invalid.sectors=std::vector<d::CylindricalFrame>{}.max_size()+1;
    constexpr auto unlimited=std::numeric_limits<std::size_t>::max();
    invalid.maximum_cells=invalid.maximum_faces=invalid.maximum_incidences=invalid.maximum_axis_segments=unlimited;
    auto excessive=ledger();excessive.budget.maximum_records=unlimited;
    rejected(invalid,excessive,"FACE_GRID_SIZE");
    check(excessive.used.records==0,"unlimited policy is still bounded by actual container addressability");
    invalid=request;invalid.sectors=0;rejected(invalid,work,"CYLINDRICAL_SECTORS");
    invalid=request;invalid.radial_edges.front()="-.1";rejected(invalid,work,"CYLINDRICAL_RADIUS");
    invalid=request;invalid.radial_edges.back()="0.300";rejected(invalid,work,"FACE_GRID_ORDER");
    invalid=request;invalid.axial_edges.front()="1/2";rejected(invalid,work,"LINE_NUMBER");
    invalid=request;invalid.radial_edges={"1e-400","1"};
    const auto tiny_hole=take(d::build_cylindrical_grid_with_work(invalid,work));
    check(tiny_hole.axis_segments.empty()&&tiny_hole.faces.front().key.axis==0&&tiny_hole.faces.front().knot==0&&
        take(d::cylindrical_face_measure_with_work(tiny_hole,0,work)).coefficient>0,
        "a positive exact radial hole stays an exterior even under binary64 underflow");
    invalid=request;invalid.radial_edges={"0","1e300"};
    const auto large=take(d::build_cylindrical_grid_with_work(invalid,work));
    const auto exact_area=take(d::cylindrical_cell_measure_with_work(large,0,work));
    const auto enclosure=d::cylindrical_enclosure_with_work(exact_area,work);
    check(!enclosure&&enclosure.diagnostics.front().code=="CYLINDRICAL_METRIC_RANGE","overflowing enclosure leaves the actual measure exact");
    check(!d::cylindrical_cell_location_with_work(room,room.cells.size(),point("0",0,1,"0"),work),"bad cell ordinal fails within its owning grid");
    const auto previous=std::fegetround();std::fesetround(FE_UPWARD);
    (void)take(d::cylindrical_frame_with_work(d::CylindricalTurn(1,7),work));
    const auto restored=std::fegetround();std::fesetround(previous);
    check(restored==FE_UPWARD,"the compatibility path restores the caller rounding environment");
}
}

int main()try{
    if(!d::cylindrical_mpfr_thread_local()){
        const MpfrState before;
        auto work=ledger();const auto setup=d::build_cylindrical_grid_with_work(mesh(false),work);
        check(!setup&&setup.diagnostics.front().code=="NUMERIC_ENVIRONMENT_MPFR_TLS"&&before.retained(),
            "a process-global MPFR build stops before changing its state");
        return 0;
    }
    inventory(false);inventory(true);geometry();enclosures();controls();numeric_environment();
    auto work=ledger();const auto begin=std::chrono::steady_clock::now();
    const auto grid=take(d::build_cylindrical_grid_with_work(mesh(false),work));
    const auto us=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-begin).count();
    std::cout<<"checks="<<assertions<<" cells="<<grid.cells.size()<<" faces="<<grid.faces.size()
        <<" occurrences="<<grid.incidence_count<<" axis_segments="<<grid.axis_segments.size()
        <<" records="<<work.used.records<<" microseconds="<<us<<'\n';
}catch(const std::exception& error){std::cerr<<"checks="<<assertions<<' '<<error.what()<<'\n';return 1;}

// 2026-12-02 00:18 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 00:20 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 00:21 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 00:22 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 00:26 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 00:29 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 17:28 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
