// SPDX-License-Identifier: GPL-3.0-only
#include "piecewise_material_detail.hpp"
#include "piecewise_envelope.hpp"
#include "implicit_logic_detail.hpp"
#include "planar_affine_detail.hpp"
#include <algorithm>
namespace algoplasma::geometry::implicit::detail {
namespace {
struct MaterialBody {MaterialId id;BoundedSet open,closure;};
struct Need {Diagnostic diagnostic;};
void gate(AnalysisWork& w){
    if(w.failure)fail(w.failure->code,w.failure->message,w.failure->location);
    if(w.shared)(void)remaining_resource(w,AnalysisResource::Nodes);
}
void latch(AnalysisWork& w,const Diagnostic& d){if(!w.failure)w.failure=d;}
[[noreturn]]void propagate(const std::vector<Diagnostic>& ds,const char* code,const char* message){
    if(!ds.empty())fail(ds.front().code,ds.front().message,ds.front().location);
    fail(code,message,"piecewise material");
}
Affine3Coefficients negative(const Affine3Coefficients& c){
    Affine3Coefficients out;charge_record(4);
    for(int i=0;i<4;++i){charge_node();if(c[i].empty())fail("PWM_SOURCE_INVARIANT","empty affine coefficient","piecewise material");
        out[i]=c[i]=="0"?"0":c[i].front()=='-'?c[i].substr(1):"-"+c[i];}
    return out;
}
bool empty(const BoundedSet& s,BoundedNefExecution& n){
    auto result=bounded_nef_is_empty(s,n);
    if(result.state==BoundedTruth::Unresolved)propagate(result.diagnostics,"PWM_FINITE_UNKNOWN","finite emptiness is unresolved");
    return result.state==BoundedTruth::True;
}
bool member(const BoundedSet& s,const std::array<std::string,3>& p,BoundedNefExecution& n){
    auto result=bounded_nef_locate(s,p,n);
    if(result.member==BoundedTruth::Unresolved)propagate(result.diagnostics,"PWM_LOCATE_UNKNOWN","frozen native location is unresolved");
    return result.member==BoundedTruth::True;
}
Sign sign_of(const std::string& canonical){
    if(canonical=="0")return Sign::Zero;
    if(canonical.empty())fail("PWM_SOURCE_INVARIANT","empty original source value","piecewise material query");
    return canonical.front()=='-'?Sign::Negative:Sign::Positive;
}
constexpr std::array<Sign,3> signs={Sign::Negative,Sign::Zero,Sign::Positive};
} // namespace
PiecewiseSourceCandidates piecewise_candidates_with_work(const CheckedDefinition& definition,const PiecewiseMaterialRequest& request,AnalysisWork& work){
    PiecewiseSourceCandidates out;
    try{
        gate(work);AnalysisScope scope(work);
        std::array<std::string,3> lo,hi;
        for(unsigned a=0;a<3;++a){lo[a]=text(original_rational(request.lower[a],request.limits.native.coordinate_bits));hi[a]=text(original_rational(request.upper[a],request.limits.native.coordinate_bits));}
        auto actual=rule_sources_with_work(definition,work);
        if(!actual)propagate(actual.diagnostics,"PWM_RULE_SOURCES","actual rule source extraction failed");
        if(!actual.value->complete)propagate(actual.value->diagnostics,"PWM_RULE_SOURCES","actual rule source extraction is incomplete");
        out.sources=std::move(actual.value->sources);
        if(out.sources.size()>request.limits.sources)
            fail("PWM_SOURCE_LIMIT","actual rule source count exceeds private limit","piecewise material");
        auto& proofs=out.proofs;charge_record(out.sources.size());proofs.reserve(out.sources.size());
        // Validate every original source before creating any native geometry.
        for(const auto& source:out.sources){
            charge_node();PiecewiseAffineRequest r{source,request.lower,request.upper,request.limits.affine};
            auto result=piecewise_affine_with_work(definition,r,work);
            if(!result.proof){
                if(result.state==PiecewiseAffineState::NotApplicable&&!work.failure){
                    if(result.diagnostics.empty())throw Need{{"PWM_SOURCE_UNSUPPORTED","original source has no affine candidate cover",source.value}};
                    throw Need{result.diagnostics.front()};
                }
                propagate(result.diagnostics,"PWM_SOURCE_FAILURE","original source candidate compilation failed");
            }
            if(&SupportAccess::definition(result.proof->definition())!=&SupportAccess::definition(definition)||
               result.proof->source()!=source||result.proof->lower()!=lo||result.proof->upper()!=hi)
                fail("PWM_SOURCE_OWNER","candidate evidence has a foreign source/owner/closed box",source.value);
            proofs.push_back(std::move(*result.proof));
        }
        out.state=PiecewiseCandidateState::Complete;
    }catch(const Need& n){out.state=PiecewiseCandidateState::NotApplicable;out.diagnostics.push_back(n.diagnostic);}
    catch(const Failure& e){rethrow_numeric_environment_failure({e.diagnostic});out.diagnostics.push_back(e.diagnostic);}
    return out;
}
struct PiecewiseMaterialData {
    CheckedDefinition definition;PiecewiseMaterialRequest request;
    BoundedSet box,box_interior;
    std::vector<PiecewiseSourceSets> sources;
    std::vector<PiecewiseSignCell> cells;
    std::vector<MaterialBody> materials;
    BoundedNefStatistics native_statistics;
};
const CheckedDefinition& PiecewiseMaterialRef::definition()const noexcept{return data_->definition;}
const PiecewiseMaterialRequest& PiecewiseMaterialRef::request()const noexcept{return data_->request;}
const BoundedSet& PiecewiseMaterialRef::box()const noexcept{return data_->box;}
const std::vector<PiecewiseSourceSets>& PiecewiseMaterialRef::sources()const noexcept{return data_->sources;}
const std::vector<PiecewiseSignCell>& PiecewiseMaterialRef::sign_cells()const noexcept{return data_->cells;}
const BoundedNefStatistics& PiecewiseMaterialRef::native_statistics()const noexcept{return data_->native_statistics;}
std::size_t PiecewiseMaterialRef::material_count()const noexcept{return data_->materials.size();}
PiecewiseMaterialSupportRef PiecewiseMaterialRef::material(std::size_t i)const{
    (void)data_->materials.at(i);return PiecewiseMaterialSupportRef(data_,i);
}
std::weak_ptr<const void> PiecewiseMaterialRef::lifetime()const noexcept{return data_;}
const MaterialId& PiecewiseMaterialSupportRef::id()const noexcept{return data_->materials[index_].id;}
const BoundedSet& PiecewiseMaterialSupportRef::open_set()const noexcept{return data_->materials[index_].open;}
const BoundedSet& PiecewiseMaterialSupportRef::closure_set()const noexcept{return data_->materials[index_].closure;}
std::weak_ptr<const void> PiecewiseMaterialSupportRef::lifetime()const noexcept{return data_;}
struct PiecewiseMaterialAccess {
    static const PiecewiseMaterialData& get(const PiecewiseMaterialRef& p){return *p.data_;}
    static const PiecewiseMaterialData& get(const PiecewiseMaterialSupportRef& p){return *p.data_;}
    static std::size_t selected(const PiecewiseMaterialSupportRef& p){return p.index_;}
};
class PiecewiseMaterialBuilder {
public:
    PiecewiseMaterialBuilder(const CheckedDefinition& d,const PiecewiseMaterialRequest& r,
        AnalysisWork& w,PiecewiseMaterialOutcome& out,BoundedNefExecution& native)
        :definition_(d),request_(r),work_(w),out_(out),native_(native){}
    static PiecewiseSourceSets source_cover(const CheckedDefinition& definition,const SourceId& source,
        const PiecewiseAffineRef& proof,const BoundedSet& box,BoundedNefExecution& native){
        try{
            gate(native.work);AnalysisScope scope(native.work);charge_node();
            if(&SupportAccess::definition(proof.definition())!=&SupportAccess::definition(definition)||
               proof.source()!=source||proof.lower()!=box.lower()||proof.upper()!=box.upper())
                fail("PWM_SOURCE_OWNER","source evidence differs from actual owner/source/closed native box",source.value);
            return {source,proof,source_sets(box,proof,native)};
        }catch(const Failure& e){latch(native.work,e.diagnostic);throw;}
        catch(const std::exception& e){
            latch(native.work,{"PWM_SOURCE_EXCEPTION",e.what(),"piecewise source sets"});
            fail(native.work.failure->code,native.work.failure->message,native.work.failure->location);
        }
    }
    PiecewiseMaterialRef run(){
        if(definition_.input().coordinates!=Coordinates::XYZ)
            throw Need{{"PWM_COORDINATES_UNSUPPORTED","piecewise material partition requires XYZ coordinates","piecewise material"}};
        std::array<std::string,3> lo,hi;charge_record(6);
        for(int i=0;i<3;++i){
            charge_node();auto a=original_rational(request_.lower[i],request_.limits.native.coordinate_bits);
            auto b=original_rational(request_.upper[i],request_.limits.native.coordinate_bits);
            if(a>=b)fail("PWM_BOX","material scope requires strictly positive XYZ widths","piecewise material");
            lo[i]=text(a);hi[i]=text(b);
        }
        auto candidates=piecewise_candidates_with_work(definition_,request_,work_);
        if(candidates.state==PiecewiseCandidateState::NotApplicable)throw Need{candidates.diagnostics.at(0)};
        if(candidates.state!=PiecewiseCandidateState::Complete)propagate(candidates.diagnostics,"PWM_SOURCE_FAILURE","original candidate compilation failed");
        auto& proofs=candidates.proofs;
        auto box=bounded_nef_box(lo,hi,native_);
        std::vector<PiecewiseSourceSets> sources;charge_record(proofs.size());sources.reserve(proofs.size());
        for(std::size_t i=0;i<proofs.size();++i){
            charge_node();sources.push_back(piecewise_source_sets_with_work(definition_,candidates.sources[i],proofs[i],box,native_));
        }
        auto cells=sign_cells(box,sources);
        auto box_interior=bounded_nef_interior(box,native_);
        std::vector<MaterialBody> materials;charge_record(definition_.input().materials.size());
        materials.reserve(definition_.input().materials.size());
        for(const auto& id:definition_.input().materials){
            charge_node();auto united=bounded_nef_empty(box,native_);bool found=false;
            for(const auto& c:cells){
                charge_node();if(!c.has_three_dimensional_interior||c.original_interpretation.query.material!=id)continue;
                found=true;
                if(empty(united,native_))united=bounded_nef_alias(*c.closed_piece,native_);
                else united=bounded_nef_union(united,*c.closed_piece,native_);
            }
            if(!found)continue;
            auto interior=bounded_nef_interior(united,native_);
            auto open=bounded_nef_intersection(interior,box_interior,native_);
            if(empty(open,native_))fail("PWM_RECOVERY_INVARIANT","a nonempty full-dimensional material lost its open support",id.value);
            auto closure=bounded_nef_closure(open,native_);
            charge_record();materials.push_back({id,std::move(open),std::move(closure)});
        }
        gate(work_);charge_record();
        auto data=std::make_shared<const PiecewiseMaterialData>(PiecewiseMaterialData{
            definition_,request_,std::move(box),std::move(box_interior),std::move(sources),
            std::move(cells),std::move(materials),native_.statistics});
        return PiecewiseMaterialRef(std::move(data));
    }
private:
    const CheckedDefinition& definition_;const PiecewiseMaterialRequest& request_;
    AnalysisWork& work_;PiecewiseMaterialOutcome& out_;BoundedNefExecution& native_;
    static std::array<BoundedSet,3> source_sets(const BoundedSet& box,const PiecewiseAffineRef& proof,BoundedNefExecution& native){
        // For an upper envelope, F<0 and F<=0 are intersections. Their
        // difference retains exact ties even on the boundary of the box.
        // For a lower envelope use -F and interchange the strict signs.
        if(const int sense=envelope_sense(proof);sense&&proof.candidates().size()>2){
            auto closed=bounded_nef_alias(box,native),strict=bounded_nef_alias(box,native);
            for(const auto& q:proof.candidates()){
                charge_node();
                const auto clip=[&](const Affine3Coefficients& a){
                    closed=bounded_nef_clip(closed,a,BoundedHalfspace::ClosedNegative,native);
                    if(!empty(strict,native))strict=bounded_nef_clip(strict,a,BoundedHalfspace::OpenNegative,native);
                };
                if(sense>0)clip(q.coefficients);
                else clip(negative(q.coefficients));
                if(empty(closed,native))break;
            }
            auto zero=bounded_nef_difference(closed,strict,native);
            auto other=bounded_nef_difference(box,closed,native);
            if(sense<0)return {std::move(other),std::move(zero),std::move(strict)};
            return {std::move(strict),std::move(zero),std::move(other)};
        }
        std::array<BoundedSet,3> result={bounded_nef_empty(box,native),bounded_nef_empty(box,native),bounded_nef_empty(box,native)};
        for(const auto& candidate:proof.candidates()){
            charge_node();auto guard=bounded_nef_alias(box,native);
            for(const auto& c:candidate.constraints){
                charge_node();auto coeff=c.relation==PiecewiseRelation::LessEqualZero?c.coefficients:negative(c.coefficients);
                guard=bounded_nef_clip(guard,coeff,BoundedHalfspace::ClosedNegative,native);
                if(empty(guard,native))break;
            }
            if(empty(guard,native))continue;
            for(unsigned side=0;side<3;++side){
                charge_node();auto part=bounded_nef_alias(guard,native);
                if(side==0)part=bounded_nef_clip(part,candidate.coefficients,BoundedHalfspace::OpenNegative,native);
                else if(side==2)part=bounded_nef_clip(part,negative(candidate.coefficients),BoundedHalfspace::OpenNegative,native);
                else{
                    part=bounded_nef_clip(part,candidate.coefficients,BoundedHalfspace::ClosedNegative,native);
                    if(!empty(part,native))part=bounded_nef_clip(part,negative(candidate.coefficients),BoundedHalfspace::ClosedNegative,native);
                }
                if(empty(part,native))continue;
                if(empty(result[side],native))result[side]=std::move(part);
                else result[side]=bounded_nef_union(result[side],part,native);
            }
        }
        return result;
    }
    std::vector<PiecewiseSignCell> sign_cells(const BoundedSet& box,const std::vector<PiecewiseSourceSets>& sources){
        if(!request_.limits.sign_combinations)fail("PWM_SIGN_LIMIT","no sign-combination storage permitted","piecewise material");
        std::vector<PiecewiseSignCell> cells;charge_record();
        cells.push_back({{},bounded_nef_alias(box,native_),{},false,{},{}});
        for(const auto& source:sources){
            charge_node();std::vector<PiecewiseSignCell> next;
            const auto cap=request_.limits.sign_combinations;
            const auto reserve=cells.size()>cap/3?cap:cells.size()*3;
            charge_record(reserve);next.reserve(reserve);
            for(const auto& c:cells)for(unsigned side=0;side<3;++side){
                charge_node();
                // The empty signature denotes the initial box. Each source sign
                // was already clipped to that same certified box by source_sets.
                auto set=c.signs.empty()?bounded_nef_alias(source.signs[side],native_):
                    bounded_nef_intersection(c.set,source.signs[side],native_);
                if(empty(set,native_))continue;
                if(next.size()>=cap)fail("PWM_SIGN_LIMIT","actual nonempty sign combinations exceed storage limit","piecewise material");
                charge_record(c.signs.size()+1);auto signature=c.signs;signature.push_back(signs[side]);
                next.push_back({std::move(signature),std::move(set),{},false,{},{}});
            }
            cells=std::move(next);
        }
        for(auto& c:cells){
            charge_node();auto inside=bounded_nef_interior(c.set,native_);
            c.has_three_dimensional_interior=!empty(inside,native_);
            std::vector<SourceEvidence> evidence;charge_record(sources.size());evidence.reserve(sources.size());
            for(std::size_t i=0;i<sources.size();++i){charge_node();evidence.push_back({sources[i].source,c.signs[i],Domain::Valid,{}});}
            auto original=interpret_with_work(definition_,evidence,work_);
            if(!original)propagate(original.diagnostics,"PWM_INTERPRETATION","original material interpretation failed");
            if(!original.value->complete)propagate(original.value->query.diagnostics,"PWM_INTERPRETATION","original material interpretation is incomplete");
            c.original_interpretation=std::move(*original.value);
            if(c.has_three_dimensional_interior){
                if(!(inside.summary().marked_dimensions&8))fail("PWM_INTERIOR_INVARIANT","native interior has no marked 3D cell","piecewise material");
                const auto& q=c.original_interpretation.query;
                if(q.state!=MaterialState::Interior||!q.material||q.confirmed_regions.size()!=1){
                    charge_record(c.signs.size());out_.failure_signs=c.signs;out_.failure_interpretation=c.original_interpretation;
                    propagate(q.diagnostics,"PWM_BOUNDARY_VOLUME","a full-dimensional original sign cell has no unique complete Interior material");
                }
                c.closed_piece=bounded_nef_closure(inside,native_);c.open_piece=std::move(inside);
            }
        }
        return cells;
    }
};
PiecewiseSourceSets piecewise_source_sets_with_work(const CheckedDefinition& definition,const SourceId& source,
    const PiecewiseAffineRef& proof,const BoundedSet& box,BoundedNefExecution& native){
    return PiecewiseMaterialBuilder::source_cover(definition,source,proof,box,native);
}
PiecewiseMaterialOutcome piecewise_material_with_work(const CheckedDefinition& definition,const PiecewiseMaterialRequest& request,AnalysisWork& work){
    const auto before=work.used;PiecewiseMaterialOutcome out;BoundedNefExecution native{work,request.limits.native,{}};
    try{
        gate(work);AnalysisScope scope(work);charge_node();
        PiecewiseMaterialBuilder builder(definition,request,work,out,native);out.partition=builder.run();out.state=PiecewiseMaterialState::Complete;
    }catch(const Need& n){out.state=PiecewiseMaterialState::NotApplicable;out.diagnostics.push_back(n.diagnostic);}
    catch(const Failure& e){latch(work,e.diagnostic);out.partition.reset();out.diagnostics.push_back(*work.failure);}
    catch(const std::exception& e){latch(work,{"PWM_EXCEPTION",e.what(),"piecewise material"});out.partition.reset();out.diagnostics.push_back(*work.failure);}
    out.consumption=difference(work.used,before);out.native_statistics=native.statistics;return out;
}
namespace {
PiecewiseMaterialPointOutcome query(const PiecewiseMaterialData& data,const std::optional<std::size_t>& selected,
    const std::array<std::string,3>& point,AnalysisWork& work,const CheckedDefinition* owner){
    const auto before=work.used;PiecewiseMaterialPointOutcome out;BoundedNefExecution native{work,data.request.limits.native,{}};
    try{
        gate(work);AnalysisScope scope(work);charge_node();
        if(owner && &SupportAccess::definition(*owner)!=&SupportAccess::definition(data.definition))
            fail("PWM_OWNER","query owner differs from the actual original AST snapshot","piecewise material query");
        if(!member(data.box,point,native)){
            out.outside_box=true;out.state=PiecewiseMaterialPointState::Outside;
        }else{
            out.cell_boundary=!member(data.box_interior,point,native);
            std::vector<Sign> signature;charge_record(data.sources.size());signature.reserve(data.sources.size());
            charge_record(data.sources.size());out.sources.reserve(data.sources.size());
            for(const auto& source:data.sources){
                charge_node();auto value=piecewise_affine_query_with_work(source.proof,point,work,&data.definition,&source.source);
                if(value.state!=PiecewisePointState::Value||!value.value)propagate(value.diagnostics,"PWM_SOURCE_QUERY","original source query is not a certified value");
                auto sign=sign_of(*value.value);signature.push_back(sign);
                out.sources.push_back({source.source,sign,std::move(*value.value),std::move(value.active)});
            }
            for(std::size_t i=0;i<data.cells.size();++i){
                charge_comparison();if(data.cells[i].signs!=signature)continue;
                if(out.original_sign_cell)fail("PWM_SIGN_INVARIANT","multiple frozen sign cells have the same signature","piecewise material query");
                if(!member(data.cells[i].set,point,native))fail("PWM_SIGN_INVARIANT","original source values disagree with the frozen E_sigma carrier","piecewise material query");
                out.original_sign_cell=i;out.original_interpretation=data.cells[i].original_interpretation;
            }
            if(!out.original_sign_cell)fail("PWM_SIGN_INVARIANT","no actual frozen E_sigma matches the original values","piecewise material query");
            std::size_t interior_count=0;
            for(const auto& material:data.materials){
                charge_node();const bool inside=member(material.open,point,native),closed=member(material.closure,point,native);
                if(inside){++interior_count;out.material=material.id;if(!closed)fail("PWM_CLOSURE_INVARIANT","material interior is not in its prebuilt closure","piecewise material query");}
                if(closed){charge_record();out.closure_materials.push_back(material.id);}
            }
            if(interior_count>1)fail("PWM_MATERIAL_OVERLAP","recovered open materials overlap","piecewise material query");
            if(out.closure_materials.empty())fail("PWM_CLOSURE_GAP","in-box point has no material closure association","piecewise material query");
            out.state=interior_count?PiecewiseMaterialPointState::Interior:PiecewiseMaterialPointState::Boundary;
            for(std::size_t i=0;i<data.cells.size();++i){
                charge_node();const auto& c=data.cells[i];if(!c.closed_piece||!member(*c.closed_piece,point,native))continue;
                const auto& original=c.original_interpretation.query;
                for(const auto& region:original.confirmed_regions){
                    auto found=std::find_if(out.incident_regions.begin(),out.incident_regions.end(),[&](const auto& r){return r.material==*original.material&&r.region==region;});
                    if(found==out.incident_regions.end()){
                        charge_record(2);out.incident_regions.push_back({*original.material,region,{i}});
                    }else{charge_record();found->sign_cells.push_back(i);}
                }
            }
            if(selected){
                const auto& id=data.materials[*selected].id;
                if(out.material==id)out.state=PiecewiseMaterialPointState::Interior;
                else{
                    out.material.reset();out.state=std::find(out.closure_materials.begin(),out.closure_materials.end(),id)!=out.closure_materials.end()?
                        PiecewiseMaterialPointState::Boundary:PiecewiseMaterialPointState::Outside;
                }
            }
        }
    }catch(const Failure& e){latch(work,e.diagnostic);out.state=PiecewiseMaterialPointState::Unresolved;out.material.reset();out.closure_materials.clear();out.incident_regions.clear();out.diagnostics.push_back(*work.failure);}
    catch(const std::exception& e){latch(work,{"PWM_QUERY_EXCEPTION",e.what(),"piecewise material query"});out.state=PiecewiseMaterialPointState::Unresolved;out.material.reset();out.diagnostics.push_back(*work.failure);}
    out.consumption=difference(work.used,before);out.native_statistics=native.statistics;return out;
}
} // namespace
PiecewiseMaterialPointOutcome piecewise_material_query_with_work(const PiecewiseMaterialRef& p,
    const std::array<std::string,3>& point,AnalysisWork& work,const CheckedDefinition* owner){
    return query(PiecewiseMaterialAccess::get(p),{},point,work,owner);
}
PiecewiseMaterialPointOutcome piecewise_material_query_with_work(const PiecewiseMaterialSupportRef& p,
    const std::array<std::string,3>& point,AnalysisWork& work,const CheckedDefinition* owner){
    return query(PiecewiseMaterialAccess::get(p),PiecewiseMaterialAccess::selected(p),point,work,owner);
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-12-26 19:28 +0800 | Kunpeng Zhong | edit (Codex-assisted)
