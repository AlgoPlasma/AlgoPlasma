// SPDX-License-Identifier: GPL-3.0-only
#include "local_cell_analysis_detail.hpp"
#include "implicit_logic_detail.hpp"
#include "mother_topology_detail.hpp"
#include "regular_double_cap_mother.hpp"
#include <algorithm>
#include <boost/uuid/detail/sha1.hpp>

namespace algoplasma::geometry::implicit::detail {
namespace {
using local_cell_internal::ObservedFailure;
using local_cell_internal::account_text;
using local_cell_internal::account_grid;
using Stage=LocalCellAnalysisStage;
constexpr std::size_t child_count=8;
constexpr std::array<std::size_t,3> child_bits{4,2,1};

class Phase {
public:
    Phase(AnalysisWork& work,AnalysisConsumption& used):work_(work),used_(used),before_(work.used){}
    ~Phase(){used_=difference(work_.used,before_);}
private:
    AnalysisWork& work_;
    AnalysisConsumption& used_;
    const AnalysisConsumption before_;
};

void require(bool value,const char* code,const char* message){
    if(!value)fail(code,message,"local cell analysis");
}

[[noreturn]] void stop(std::vector<Diagnostic> diagnostics,const char* code){
    if(diagnostics.empty())fail(code,"required construction returned no accepted result","local cell analysis");
    throw ObservedFailure{std::move(diagnostics)};
}

template<class T>T accept(Result<T> result,const char* code){
    if(!result)stop(result.diagnostics,code);
    return std::move(*result.value);
}
}

namespace local_cell_internal {
void account_text(const std::string& text){charge_record(mother_sum(1,text.size()));}

void account_grid(const CartesianGrid3& grid){
    charge_record(3);
    account_text(grid.id);account_text(grid.version);
    for(const auto& axis:grid.edges)for(const auto& token:axis)account_text(token);
}

ExactGridDescriptor validate_physical_root(const CheckedDefinition& definition,const FaceAssemblyRequest& faces,const CellKey& root,
    AnalysisWork& work,bool require_two_declared_materials){
    check_leaf_source_work(work);
    const auto& grid=faces.grid;
    require(!grid.id.empty()&&!grid.version.empty()&&!faces.geometry_version.empty()&&grid.id.size()<=256&&grid.version.size()<=256&&faces.geometry_version.size()<=256,
        "FACE_GRID_ID","bounded nonempty grid and geometry versions are required");
    require(!grid.layer.ml&&!grid.layer.mg,"LOCAL_CELL_LAYER","the local cell must be at ML0/MG0");
    require(root.grid.size()<=256&&root.version.size()<=256&&grid.id==root.grid&&grid.version==root.version&&
            grid.layer.ml==root.layer.ml&&grid.layer.mg==root.layer.mg&&grid.first_cell==root.index,
        "LOCAL_CELL_ROOT","the root key must address the actual physical cell");
    for(const auto& edges:grid.edges){
        require(edges.size()==2,"LOCAL_CELL_GRID","the physical grid must contain exactly one cell");
        for(const auto& edge:edges)if(edge.size()>Limits::numeric_bytes)fail("LINE_NUMBER","requires a finite original decimal token","line");
    }
    if(require_two_declared_materials)
        require(definition.input().materials.size()==2,"LOCAL_CELL_MATERIALS","exactly two declared materials are required");
    const auto rules=accept(rule_sources_with_work(definition,work),"LOCAL_CELL_RULES");
    if(!rules.complete)stop(rules.diagnostics,"LOCAL_CELL_RULES");
    require(rules.sources.size()==1&&rules.sources.front()==faces.source,"LOCAL_CELL_SOURCE","material rules must use the single requested original source");
    account_grid(grid);account_text(faces.geometry_version);
    auto checked=faces;
    checked.budget=work.budget;
    return validate_grid(definition,checked);
}

void analyze(const CheckedDefinition& definition,const FaceAssemblyRequest& faces,LocalCellAnalysisAttempt& attempt,AnalysisWork& work,std::size_t* calls,
             SingleSourceMaterialQuota* quota){
    Phase measured(work,attempt.consumption);
    check_leaf_source_work(work);
    account_text(faces.source.value);
    for(std::size_t axis=0;axis<3;++axis){account_text(attempt.lower[axis]);account_text(attempt.upper[axis]);}
    CellRequest request{faces.source,attempt.lower,attempt.upper,faces.preferred_cell_axis,work.budget};
    if(calls)++*calls;
    attempt.partition=accept(cell_with_work(definition,std::move(request),work,quota),"LOCAL_CELL_PARTITION");
    check_leaf_source_work(work);
}
}

namespace {
using local_cell_internal::analyze;
ExactGridDescriptor validate(const CheckedDefinition& definition,const LocalCellAnalysisRequest& request,AnalysisWork& work){
    check_leaf_source_work(work);
    const auto& topology=request.topology;
    const auto& boundary=topology.boundary.preparation;
    require(request.maximum_depth<=1,"LOCAL_CELL_DEPTH","this local analysis accepts only depth zero or one");
    require(!topology.version.empty(),"TOPOLOGY_INPUT_VERSION","nonempty physical topology version required");
    require(topology.version.size()<=topology.maximum_identity_characters,"TOPOLOGY_IDENTITY_BUDGET","topology version exceeds the existing identity capacity");
    if(!boundary.maximum_coordinate_bits||boundary.maximum_coordinate_bits>4096||!boundary.maximum_address_characters||boundary.maximum_address_characters>65536)
        fail("BOUNDARY_INPUT_LIMITS","coordinate/address limits exceed supported [1,4096]/[1,65536]","boundary request");
    return local_cell_internal::validate_physical_root(definition,boundary.faces,request.root,work);
}

LocalCellAnalysisAttempt attempt_address(const CellKey& root,const CartesianGrid3& grid,std::optional<std::size_t> child){
    charge_record(2);
    account_text(root.grid);account_text(root.version);
    LocalCellAnalysisAttempt out;
    out.root=root;
    if(child){charge_record();out.path.push_back(*child);out.depth=1;}
    for(std::size_t axis=0;axis<3;++axis){
        const std::size_t side=child&&(*child&child_bits[axis])?1:0;
        const auto& lower=grid.edges[axis][side];
        const auto& upper=grid.edges[axis][side+1];
        account_text(lower);account_text(upper);
        out.lower[axis]=lower;out.upper[axis]=upper;
    }
    return out;
}

bool complete(const LocalCellAnalysisAttempt& attempt){
    return attempt.partition->completeness()==LineCompleteness::Complete;
}

long exponent_characters(long exponent){
    if(exponent==0)return 0;
    long length=exponent<0?3:2; // e, one exponent digit, and a sign if needed.
    for(long magnitude=exponent<0?-exponent:exponent;magnitude>=10;magnitude/=10)++length;
    return length;
}

std::string shortest_decimal(std::string digits,long power,geometry_internal::Work& w){
    const bool negative=digits.front()=='-';
    if(negative)digits.erase(0,1);
    const long n=static_cast<long>(digits.size());
    constexpr long limit=static_cast<long>(Limits::numeric_bytes);
    long best_length=limit+1,best_point=0,best_exponent=0;

    // After removing redundant zeros, every spelling of D * 10^power is
    // determined by the decimal point's position relative to the n digits.
    // Positions beyond either end add only the necessary zeros. More distant
    // positions already exceed the byte limit before any exponent is written.
    for(long point=-limit;point<=limit;++point){
        w.node();
        const long mantissa=negative+std::max(n,point)+(point<n?1+std::max(0L,-point):0);
        if(mantissa>=best_length)continue;
        const long exponent=power+n-point;
        if(exponent<-Limits::maximum_decimal_exponent||exponent>Limits::maximum_decimal_exponent)continue;
        const long length=mantissa+exponent_characters(exponent);
        if(length>=best_length)continue; // Keep the leftmost point on ties.
        best_length=length;best_point=point;best_exponent=exponent;
    }
    require(best_length<=limit,"LOCAL_CELL_MIDPOINT_UNRESOLVED","exact midpoint exceeds the current decimal token limit");
    w.record(static_cast<std::size_t>(best_length)+1);
    std::string token;
    token.reserve(static_cast<std::size_t>(best_length));
    if(negative)token+='-';
    if(best_point>=n){
        token+=digits;
        token.append(static_cast<std::size_t>(best_point-n),'0');
    }else if(best_point<=0){
        token+='.';
        token.append(static_cast<std::size_t>(-best_point),'0');
        token+=digits;
    }else{
        const auto point=static_cast<std::size_t>(best_point);
        token.append(digits,0,point);
        token+='.';
        token.append(digits,point,std::string::npos);
    }
    if(best_exponent){token+='e';token+=std::to_string(best_exponent);}
    return token;
}
}

namespace local_cell_internal {
std::string midpoint(const geometry_internal::Q& lo,const geometry_internal::Q& hi,geometry_internal::Work& w){
    using geometry_internal::Q;
    const auto midpoint=w.div(w.add(lo,hi),Q(2));
    auto decimal=finite_internal::exact_decimal(midpoint,w);
    if(!decimal){
        // Normalize the finite rational to a signed integer and a power of 10
        // before looking for a spelling within the original token limit.
        const auto bits=geometry_internal::Work::number_bits(midpoint);
        w.record(w.sum(w.product(8,bits),32));
        Integer numerator(mpq_numref(midpoint.mpq())),denominator(mpq_denref(midpoint.mpq()));
        const Integer two(2),five(5);
        const auto powers_of_two=mpz_remove(denominator.get_mp(),denominator.get_mp(),two.get_mp());
        const auto powers_of_five=mpz_remove(denominator.get_mp(),denominator.get_mp(),five.get_mp());
        const auto scale=std::max(powers_of_two,powers_of_five);
        require(denominator==1&&scale<=4096,"LOCAL_CELL_MIDPOINT_UNRESOLVED","exact midpoint exceeds the current decimal representation");
        Integer factor;
        mpz_ui_pow_ui(factor.get_mp(),2,scale-powers_of_two);numerator*=factor;
        mpz_ui_pow_ui(factor.get_mp(),5,scale-powers_of_five);numerator*=factor;
        auto digits=text(numerator);
        auto exponent=-static_cast<long>(scale);
        while(digits.size()>1&&digits.back()=='0'){w.node();digits.pop_back();++exponent;}
        decimal=shortest_decimal(std::move(digits),exponent,w);
    }
    const auto original=original_rational(*decimal,4096);
    require(mpq_equal(original.get_mp(),midpoint.mpq())&&lo<midpoint&&midpoint<hi,
        "LOCAL_CELL_MIDPOINT_UNRESOLVED","the actual decimal midpoint must split the original closed interval exactly");
    return std::move(*decimal);
}

std::string private_grid_name(const ExactGridDescriptor& physical,const CellKey& root,const std::string& geometry_version,const std::string& purpose){
    boost::uuids::detail::sha1 state;
    auto append=[&](const std::string& value){
        const auto size=std::to_string(value.size())+":";
        state.process_bytes(size.data(),size.size());
        state.process_bytes(value.data(),value.size());
    };
    append(purpose);
    append(root.grid);append(root.version);append(geometry_version);
    append(std::to_string(root.layer.ml));append(std::to_string(root.layer.mg));
    for(std::size_t axis=0;axis<3;++axis){
        append(std::to_string(root.index[axis]));
        append(physical.exact_edges[axis][0]);append(physical.exact_edges[axis][1]);
    }
    boost::uuids::detail::sha1::digest_type value;
    state.get_digest(value);
    std::string name=purpose+"/";
    constexpr char hex[]="0123456789abcdef";
    for(auto word:value)for(int shift=28;shift>=0;shift-=4)name+=hex[(word>>shift)&15u];
    return name;
}
}

namespace {
void split_grid(const CheckedDefinition& definition,const ExactGridDescriptor& physical,
                const CellKey& root,FaceAssemblyRequest& faces,std::size_t maximum_leaves,AnalysisWork& work){
    require(maximum_leaves>=child_count,"LOCAL_CELL_LEAF_BUDGET","the complete first subdivision requires room for eight distinct leaves");
    charge_record(68);
    faces.grid.id=local_cell_internal::private_grid_name(physical,root,faces.geometry_version,"local-cell-analysis-v1");
    if(faces.grid.id==root.grid)faces.grid.id+="/split";
    faces.grid.first_cell={};
    if(faces.roi)faces.roi=GridCellRange{{0,0,0},{2,2,2}};
    geometry_internal::Ledger ledger(work);
    for(std::size_t axis=0;axis<3;++axis){
        const auto& exact=physical.exact_edges[axis];
        const auto lo=ledger.w.derived(exact[0]),hi=ledger.w.derived(exact[1]);
        auto token=local_cell_internal::midpoint(lo,hi,ledger.w);
        account_text(token);
        auto& edges=faces.grid.edges[axis];edges.insert(edges.begin()+1,std::move(token));
    }
    // Apply the existing grid/record gates before running any child analysis.
    account_grid(faces.grid);(void)validate_grid(definition,faces);
}

GridCellRange complete_range(const ExactGridDescriptor& descriptor){
    GridCellRange range;
    range.lower=descriptor.original.first_cell;
    for(std::size_t axis=0;axis<3;++axis)range.upper[axis]=range.lower[axis]+static_cast<std::int64_t>(descriptor.cell_shape[axis]);
    return range;
}

std::vector<FaceAssemblyCell> cached_cells(const LocalCellAnalysisOutcome& out,const CartesianGrid3& grid){
    std::vector<FaceAssemblyCell> cells;
    const auto count=out.leaves.empty()?1:out.leaves.size();
    charge_record(count);cells.reserve(count);
    for(std::size_t i=0;i<count;++i){
        charge_node();account_text(grid.id);account_text(grid.version);
        auto index=grid.first_cell;
        if(!out.leaves.empty())for(std::size_t axis=0;axis<3;++axis)index[axis]+=bool(i&child_bits[axis]);
        const auto& actual=out.leaves.empty()?*out.root_attempt:out.leaves[i];
        cells.push_back({i,{grid.id,grid.version,grid.layer,index},*actual.partition});
    }
    return cells;
}

void check_cache_ownership(const LocalCellAnalysisOutcome& out,const CellKey& root,const FaceAssemblyRequest& request){
    const auto& cached=out.leaf_source->cells();
    const auto count=out.leaves.empty()?1:out.leaves.size();
    require(cached.size()==count,"LOCAL_CELL_CACHE_OWNER","actual cache must keep every parsed leaf");
    for(std::size_t i=0;i<count;++i){
        charge_node();
        const auto& parsed=out.leaves.empty()?*out.root_attempt:out.leaves[i];
        require(parsed.root==root&&cached[i].key.grid==request.grid.id&&
                CellAccess::get(cached[i].partition).context==CellAccess::get(*parsed.partition).context,
            "LOCAL_CELL_CACHE_OWNER","cached leaf must own the actual root and immutable parsed partition instance");
    }
}

bool same_diagnostic(const Diagnostic& a,const Diagnostic& b){return a.code==b.code&&a.message==b.message&&a.location==b.location;}

void append_diagnostics(std::vector<Diagnostic>& out,const std::vector<Diagnostic>& more){
    for(const auto& diagnostic:more)if(std::none_of(out.begin(),out.end(),[&](const auto& old){return same_diagnostic(old,diagnostic);}))out.push_back(diagnostic);
}

std::vector<Diagnostic> actual_topology_diagnostics(const ImplicitTopologyOutcome& topology){
    std::vector<Diagnostic> out;
    if(topology.boundary_failure){
        const auto& boundary=*topology.boundary_failure;
        for(const auto& failure:boundary.face_failures)append_diagnostics(out,failure.diagnostics);
        for(const auto& failure:boundary.preparation_failures)append_diagnostics(out,failure.diagnostics);
        for(const auto& failure:boundary.failures)append_diagnostics(out,failure.diagnostics);
    }
    for(const auto& failure:topology.failures)append_diagnostics(out,failure.diagnostics);
    return out;
}

LocalCellAnalysisAddress failure_address(const LocalCellAnalysisRequest& request,const LocalCellAnalysisOutcome& out,
                                         Stage stage,std::optional<std::size_t> child,const CartesianGrid3& grid){
    if(stage==Stage::Leaf&&child){
        if(*child<out.leaves.size())return out.leaves[*child];
        LocalCellAnalysisAddress address{request.root,{*child},1,{},{}};
        for(std::size_t axis=0;axis<3;++axis){
            const std::size_t side=(*child&child_bits[axis])?1:0;
            address.lower[axis]=grid.edges[axis][side];
            address.upper[axis]=grid.edges[axis][side+1];
        }
        return address;
    }
    if(out.root_attempt)return *out.root_attempt;
    LocalCellAnalysisAddress address;
    address.root.layer=request.root.layer;address.root.index=request.root.index;
    if(request.root.grid.size()<=256)address.root.grid=request.root.grid;
    if(request.root.version.size()<=256)address.root.version=request.root.version;
    const auto& edges=request.topology.boundary.preparation.faces.grid.edges;
    for(std::size_t axis=0;axis<3;++axis)if(!edges[axis].empty()){
        if(edges[axis].front().size()<=Limits::numeric_bytes)address.lower[axis]=edges[axis].front();
        if(edges[axis].back().size()<=Limits::numeric_bytes)address.upper[axis]=edges[axis].back();
    }
    return address;
}
}

Result<LocalCellAnalysisOutcome> build_local_cell_analysis_with_work(
    const CheckedDefinition& definition,const LocalCellAnalysisRequest& request,AnalysisWork& work){
    const auto before=work.used;
    LocalCellAnalysisOutcome out;
    Stage stage=Stage::Validation;
    std::optional<std::size_t> current;
    ImplicitTopologyRequest topology;
    try{
        AnalysisScope scope(work);
        {
            Phase measured(work,out.phases.validation);
            out.physical_grid=validate(definition,request,work);
        }
        const auto& original=request.topology.boundary.preparation.faces;
        stage=Stage::Root;
        {
            Phase measured(work,out.phases.root);
            out.root_attempt=attempt_address(request.root,original.grid,{});
            analyze(definition,original,*out.root_attempt,work);
        }
        const bool split=!complete(*out.root_attempt);
        if(split){
            const auto& diagnostics=out.root_attempt->partition->diagnostics();
            if(request.maximum_depth==0||diagnostics.size()!=1||diagnostics.front().code!="CELL_MONOTONICITY")
                stop(diagnostics,"LOCAL_CELL_ROOT_UNRESOLVED");
        }

        auto copy_request=[&]{
            account_grid(original.grid);account_text(original.geometry_version);account_text(request.topology.version);
            topology=request.topology;
            topology.boundary.preparation.faces.budget=work.budget;
        };
        if(split){
            stage=Stage::Split;
            Phase measured(work,out.phases.split);
            require(request.topology.version.size()<=256,"MOTHER_VERSION","bounded nonempty actual mother version required");
            copy_request();
            split_grid(definition,*out.physical_grid,request.root,topology.boundary.preparation.faces,request.maximum_leaves,work);
            charge_record(child_count);out.leaves.reserve(child_count);
        }
        if(split){
            stage=Stage::Leaf;
            Phase measured(work,out.phases.leaves);
            const auto& faces=topology.boundary.preparation.faces;
            for(std::size_t i=0;i<child_count;++i){
                current=i;
                out.leaves.push_back(attempt_address(request.root,faces.grid,i));
                auto& leaf=out.leaves.back();
                analyze(definition,faces,leaf,work);
                if(!complete(leaf))stop(leaf.partition->diagnostics(),"LOCAL_CELL_LEAF_UNRESOLVED");
            }
        }

        stage=Stage::Cache;
        {
            Phase measured(work,out.phases.cache);
            if(!split)copy_request();
            const auto& faces=topology.boundary.preparation.faces;
            auto cells=cached_cells(out,faces.grid);
            account_grid(faces.grid);account_text(faces.geometry_version);
            auto cache=accept(make_cartesian_leaf_source_with_work(definition,faces,cells,work),"LOCAL_CELL_CACHE");
            if(!cache.source)stop(cache.diagnostics,"LOCAL_CELL_CACHE");
            out.leaf_source=std::move(cache.source);
            check_cache_ownership(out,request.root,faces);
        }
        stage=Stage::Topology;
        std::optional<ImplicitTopologySnapshot> fine;
        {
            Phase measured(work,out.phases.topology);
            // Only the split case supplies a private child graph to aggregation.
            auto built=accept(split?
                cached_donor_topology_with_work(definition,std::move(topology),work,*out.leaf_source,nullptr):
                topology_with_work(definition,std::move(topology),work,&*out.leaf_source),"LOCAL_CELL_TOPOLOGY");
            out.execution_report=std::move(built.execution_report);
            if(!built.snapshot)stop(actual_topology_diagnostics(built),"LOCAL_CELL_TOPOLOGY");
            fine=std::move(built.snapshot);
        }
        if(split){
            stage=Stage::Aggregation;
            std::optional<SubblockAggregationRef> result;
            {
                Phase measured(work,out.phases.aggregation);
                SubblockRequest sub;
                sub.purpose=SubblockPurpose::MotherCellAnalysis;
                account_text(fine->identity_key());account_text(fine->signature());
                sub.source_identity=fine->identity_key();sub.source_signature=fine->signature();
                account_text(request.root.grid);account_text(request.root.version);
                for(std::size_t axis=0;axis<3;++axis){account_text(out.root_attempt->lower[axis]);account_text(out.root_attempt->upper[axis]);}
                sub.root={Coordinates::XYZ,request.root,out.root_attempt->lower,out.root_attempt->upper};
                sub.mother=complete_range(out.leaf_source->descriptor());sub.limits=request.subblock_limits;
                auto aggregated=accept(aggregate_subblock_with_work(*fine,sub,work),"LOCAL_CELL_AGGREGATION");
                if(!aggregated.result)stop(aggregated.diagnostics,"LOCAL_CELL_AGGREGATION");
                result=std::move(aggregated.result);
            }
            stage=Stage::Mother;
            Phase measured(work,out.phases.mother);
            account_text(request.topology.version);
            MotherTopologyRequest mother{MotherPurpose::CompleteSourceRoot,request.topology.version,request.mother_limits};
            auto built=accept(build_mother_topology_with_work(*result,mother,work),"LOCAL_CELL_MOTHER");
            if(!built.snapshot){
                if(!built.failures.empty())stop(built.failures.front().diagnostics,"LOCAL_CELL_MOTHER");
                fail("LOCAL_CELL_MOTHER","the complete aggregated root did not yield a mother graph","local cell analysis");
            }
            fine=std::move(built.snapshot);
        }
        check_leaf_source_work(work);
        require(fine->cells().size()==1&&fine->cells().front().cell==request.root,
            "LOCAL_CELL_PUBLICATION","only the original physical cell can be formally published");
        out.snapshot=std::move(fine);
    }catch(ObservedFailure& error){
        const auto first=subblock_diagnostic(work,error.diagnostics.front());
        if(!same_diagnostic(error.diagnostics.front(),first))error.diagnostics.insert(error.diagnostics.begin(),first);
        out.failure=LocalCellAnalysisFailure{failure_address(request,out,stage,current,topology.boundary.preparation.faces.grid),stage,std::move(error.diagnostics)};
    }catch(const support_internal::InputError& error){
        out.failure=LocalCellAnalysisFailure{failure_address(request,out,stage,current,topology.boundary.preparation.faces.grid),stage,{error.diagnostic}};
    }catch(const Failure& error){
        const auto cause=subblock_diagnostic(work,error.diagnostic);
        out.failure=LocalCellAnalysisFailure{failure_address(request,out,stage,current,topology.boundary.preparation.faces.grid),stage,{cause}};
    }
    out.consumption=difference(work.used,before);
    return success(std::move(out));
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 13:55 +0800 | Kunpeng Zhong | edit (Codex-assisted)
