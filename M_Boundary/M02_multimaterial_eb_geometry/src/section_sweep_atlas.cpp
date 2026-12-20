// SPDX-License-Identifier: GPL-3.0-only
#include "section_sweep_detail.hpp"
#include "adaptive_curve_restrictions_detail.hpp"
#include "planar_algebraic_box.hpp"
#include "parallel_tasks.hpp"
#include <algorithm>
#include <exception>
#include <limits>
#include <thread>

namespace algoplasma::geometry::implicit::detail {
namespace {
using geometry_internal::Q;
using geometry_internal::P3;
using geometry_internal::Work;
template<class T>T take(Result<T> out){
    rethrow_numeric_environment_failure(out.diagnostics);
    if(!out){const auto& e=out.diagnostics.front();fail(e.code,e.message,e.location);}
    return std::move(*out.value);
}
void require(bool ok,const char* message){mother_require(ok,"SECTION_ATLAS_UNRESOLVED",message);}
void complete(LineCompleteness state,const std::vector<Diagnostic>& issues){
    if(state==LineCompleteness::Complete)return;
    rethrow_numeric_environment_failure(issues);
    if(!issues.empty()){const auto& d=issues.front();fail(d.code,d.message,d.location);}
    require(false,"the entire original transverse atlas needs certified complete area");
}
std::string branch_name(std::size_t i){return "section_branch_"+std::to_string(i);}
Sign polynomial_sign(const RootRelationPolynomial& p,const P3& point,Work& w){
    Q value=0;
    for(const auto& [powers,coefficient]:p){
        w.node();auto term=w.derived(coefficient);
        for(int a=0;a<3;++a)for(unsigned e=0;e<powers[a];++e)term=w.mul(term,point[a]);
        value=w.add(value,term);
    }
    return value<0?Sign::Negative:value>0?Sign::Positive:Sign::Zero;
}
std::vector<AlgebraicDirectedUse> area_boundary(const AlgebraicPartition& base,const SelectedComponent& component,AnalysisWork& work){
    std::map<std::size_t,int> oriented;
    for(auto stratum:component.strata){
        charge_node();const auto& face=base.supports()[stratum].face;
        if(!face)continue;
        for(const auto& walk:face->walks)for(const auto& edge:walk){
            charge_node();auto at=oriented.find(edge.stratum);
            if(at==oriented.end()){mother_record(work,2);oriented.emplace(edge.stratum,edge.direction);}
            else at->second+=edge.direction;
        }
    }
    std::vector<AlgebraicDirectedUse> out;
    for(const auto& [arc,dir]:oriented)if(dir){
        require(dir==1||dir==-1,"a selected area boundary needs a single oriented use of each actual native arc");
        mother_record(work,2);out.push_back({arc,dir});
    }
    return out;
}
std::optional<std::size_t> cap_branch(const SeparableSectionProof& proof,const AlgebraicPartition& base,
    const SelectedComponent& component,Sign sign,Work& w){
    if(!proof.cut)return {};
    const bool different=sign!=proof.cut->pure_sign;
    std::optional<std::size_t> result;
    bool found=false;
    for(auto stratum:component.strata){
        w.node();const auto& face=base.supports()[stratum].face;
        if(!face)continue;
        P3 point{};
        for(std::size_t u=0;u<2;++u)point[base.request().axes[u]]=w.derived(face->interior_point[u]);
        std::optional<std::size_t> local;found=true;
        for(std::size_t i=0;i<proof.cut->caps.size();++i){
            w.node();const auto& cap=proof.cut->caps[i];const auto actual=polynomial_sign(cap.projected,point,w);
            require(actual!=Sign::Zero,"certified strict transverse area cannot have an identically zero active comparison");
            if(actual==cap.pure_sign)continue;
            require(!local,"one smooth original cap requires exactly one active axial comparison on each strict area");
            local=i;
        }
        // This area connects the same material through the cut only if the
        // original source is actually strict on the opening. Two vanishing
        // factors may leave the sign unchanged across an original zero sheet.
        require(local.has_value()==different&&(!result||local==result),
            "a true cap or ordinary opening requires its own exact original cut sign");
        result=local;
    }
    require(found,"an actual cap or opening needs a positive-area native face");
    return result;
}
}

namespace {
CheckedDefinition section_definition(const SeparableSectionProof& proof,AnalysisWork& work){
    Input input;const std::string sign_function="section_material";
    const auto add=[&](const std::string& source,std::string expression){
        mother_record(work,1);mother_string(work,source);
        input.functions.push_back({{source},std::move(expression)});
    };
    add(sign_function,strict_section_carrier_expression(proof,work));
    mother_record(work,8);
    input.materials={{"section_negative"},{"section_positive"}};
    input.rules={{{"section_negative"},{"section_negative"},sign_function+"<0"},
                 {{"section_positive"},{"section_positive"},sign_function+">0"}};
    for(std::size_t i=0;i<proof.zero_branches.size();++i){
        charge_node();add(branch_name(i),section_polynomial_expression(proof.zero_branches[i].polynomial,work));
    }
    return take(check(std::move(input)));
}
using FootprintIndex=std::array<std::size_t,2>;
AlgebraicRequest section_request(const SeparableSectionProof& proof,const CheckedDefinition& definition,
    const ExactGridDescriptor& grid,const std::array<int,2>& axes,const FootprintIndex& box,
    std::size_t maximum_candidates,AnalysisWork& work){
    AlgebraicRequest request;request.axes=axes;request.budget=work.budget;
    if(!maximum_candidates)fail("COMPLEX_CANDIDATE_BUDGET","exact transverse atlas needs actual candidates","section atlas");
    request.maximum_entities=std::min(request.maximum_entities,maximum_candidates);
    for(int i=0;i<2;++i){
        const auto& knots=grid.original.edges[axes[i]];
        request.lower[i]=knots[box[i]];request.upper[i]=knots[box[i]+1];
        mother_string(work,request.lower[i]);mother_string(work,request.upper[i]);
    }
    const auto& fixed=proof.cut?proof.cut->coordinate:proof.lower[proof.axis];
    for(const auto& function:definition.input().functions){
        mother_record(work,2);mother_string(work,function.id.value);mother_string(work,fixed);
        request.planes.push_back({{function.id.value},function.id,fixed,{}});
    }
    return request;
}
SectionAtlas form_atlas(const SeparableSectionProof& proof,AlgebraicPartition partition,
                        std::size_t maximum_candidates,AnalysisWork& work){
    AnalysisScope scope(work);geometry_internal::Ledger ledger(work);auto& w=ledger.w;
    const std::string sign_function="section_material";
    for(const auto& issue:partition.diagnostics())if(issue.code=="ALGEBRAIC_ENTITY_BUDGET"&&
        maximum_candidates<AlgebraicRequest{}.maximum_entities)
        fail("COMPLEX_CANDIDATE_BUDGET",issue.message,issue.location);
    complete(partition.completeness(),partition.diagnostics());
    SectionAtlas out{std::move(partition),{},{},{},{}};
    const auto strata=out.partition.strata().size();
    w.record(w.product(3,strata));out.arc_index.resize(strata);out.membership.resize(strata);
    for(const auto& support:out.partition.supports())if(support.arc){
        w.node();require(support.request_edges.size()<=1,"positive-length section arc cannot belong to two distinct rectangle sides");
        std::optional<RectangleEdge> wall;
        if(!support.request_edges.empty())wall=support.request_edges[0];
        std::optional<std::size_t> branch;
        for(std::size_t i=0;i<proof.zero_branches.size();++i){
            w.node();const auto& traces=out.partition.strata()[support.stratum].signs;
            const auto& trace=traces.at(i+1);
            require(trace.trace.value==branch_name(i),"actual branch trace belongs to the projected source");
            if(trace.sign!=Sign::Zero)continue;
            require(!branch,"disjoint exact level branches cannot share an open arc");
            branch=i;
        }
        w.record(6);out.arc_index[support.stratum]=out.arcs.size();
        out.arcs.push_back({support.stratum,{},wall,branch});
    }

    for(auto sign:{Sign::Negative,Sign::Positive}){
        auto selected=take(select_with_work(out.partition,StrictSelector{{{SelectorOp::Atom,{sign_function},sign,0,0}},0},work));
        complete(selected.completeness(),selected.diagnostics());
        const auto first=out.areas.size();
        for(const auto& component:selected.components()){
            w.node();const auto id=out.areas.size();
            for(const auto stratum:component.strata){
                w.node();auto& interior=out.membership[stratum].interior;
                require(!interior,"a projected stratum cannot lie in two strict open areas");
                interior=id;
            }
            auto boundary=area_boundary(out.partition,component,work);
            for(const auto& directed:boundary){
                w.node();auto& arc=out.arcs[out.arc_index[directed.stratum].value()];
                auto& side=arc.area[directed.direction>0?0:1];
                require(!side,"one open projected arc cannot have two different left or right selected regions");
                side=id;
            }
            w.record(4);out.areas.push_back({sign,cap_branch(proof,out.partition,component,sign,w),std::move(boundary)});
        }
        // Closure incidences include actual wall and tangent strata without
        // connecting different strict components through a zero point or arc.
        for(const auto& boundary:selected.boundary()){
            w.node();auto& owners=out.membership[boundary.stratum].closure;
            for(auto component:boundary.components){w.node();w.record();owners.push_back(first+component);}
        }
    }
    for(const auto& arc:out.arcs){
        w.node();if(!arc.area[0]&&!arc.area[1])continue;
        if(arc.wall)require(bool(arc.area[0])!=bool(arc.area[1]),"a physical side needs exactly one actual incident interior region");
        else require(arc.area[0]&&arc.area[1]&&arc.branch&&out.areas[*arc.area[0]].sign!=out.areas[*arc.area[1]].sign,
            "an actual interior projected arc needs its opposite strict owners and original branch");
    }
    return out;
}

const AlgebraicPointSupport& endpoint(const AlgebraicPartition& atlas,std::size_t stratum,int end){
    return *atlas.supports()[atlas.supports()[stratum].arc->endpoints[end]].point;
}
int order(AlgebraicJointWorkspace& kernel,const AlgebraicPointSupport& a,int axis,const AlgebraicPointSupport& b){
    return curve_view_internal::accept(kernel.compare_coordinates(a,axis,b,axis));
}

// request_edges certifies containment of the whole stratum. On a wall
// the two distinct corner witnesses fix both coordinates of each endpoint.
// A single arc alone does not prove that it spans the entire wall.
bool spans_wall(const AlgebraicPartition& atlas,std::size_t row,int axis,bool upper){
    const auto wall=static_cast<RectangleEdge>(2*axis+upper);
    const auto& support=atlas.supports()[row];
    if(!support.arc||support.arc->vertical!=(axis==0)||
       support.request_edges.size()!=1||support.request_edges.front()!=wall)return false;
    for(int end=0;end<2;++end){
        const auto& vertex=atlas.supports()[support.arc->endpoints[end]];
        const auto& edges=vertex.request_edges;
        const auto cap=static_cast<RectangleEdge>(2*(1-axis)+end);
        if(!vertex.point||edges.size()!=2||std::find(edges.begin(),edges.end(),wall)==edges.end()||
           std::find(edges.begin(),edges.end(),cap)==edges.end())return false;
    }
    return true;
}

bool same_whole_wall(const AlgebraicPartition& prior,std::size_t left,
                     const AlgebraicPartition& next,std::size_t right,int axis){
    const auto& a=prior.request();
    const auto& b=next.request();
    const int tangent=1-axis;
    // Both rectangles use original knot strings from the same grid.
    // Different encodings remain eligible for exact algebraic comparison.
    return a.axes==b.axes&&a.upper[axis]==b.lower[axis]&&a.lower[tangent]==b.lower[tangent]&&
           a.upper[tangent]==b.upper[tangent]&&spans_wall(prior,left,axis,true)&&spans_wall(next,right,axis,false);
}
struct Match {
    std::vector<std::optional<std::size_t>> points,arcs;
};
class SectionGridBuilder {
public:
    SectionGridBuilder(SectionGrid& grid,std::size_t maximum_proofs,AnalysisWork& work)
        :grid_(grid),maximum_proofs_(maximum_proofs),work_(work){}

    void insert(SectionAtlas atlas,const std::array<std::size_t,2>& box,bool row_reserved){
        const auto footprint=grid_.atlases.size(),offset=grid_.areas.size();
        auto& native=atlas.partition;
        const auto size=native.strata().size();mother_record(work_,2*size+8);
        Match match;match.points.resize(size);match.arcs.resize(size);
        for(int axis=0;axis<2;++axis)if(box[axis]){
            auto previous=box;--previous[axis];
            match_wall(atlas,axis,grid_.atlases[previous[0]*grid_.shape[1]+previous[1]],match);
        }
        ProjectedAtlas published{std::move(native),std::move(match.points),std::move(match.arcs),std::move(atlas.membership),{}};
        for(auto& row:published.membership){
            charge_node();if(row.interior)*row.interior+=offset;
            for(auto& id:row.closure){charge_node();id+=offset;}
        }
        for(const auto& row:published.partition.supports()){
            if(row.face&&!row.face->isolated_points.empty())grid_.has_isolated_points=true;
            if(!row.point)continue;
            charge_node();auto& value=published.points[row.stratum];
            const auto sign=published.partition.strata()[row.stratum].signs[0].sign;
            if(value){require(grid_.points[*value].sign==sign,"equal shared physical endpoints need their same actual source sign");continue;}
            value=grid_.points.size();mother_record(work_,3);grid_.points.push_back({{footprint,row.stratum},sign});
        }
        for(const auto& arc:atlas.arcs){
            charge_node();if(!arc.area[0]&&!arc.area[1])continue;
            auto& id=published.arcs[arc.stratum];
            const auto& ends=published.partition.supports()[arc.stratum].arc->endpoints;
            std::array<std::size_t,2> points{*published.points[ends[0]],*published.points[ends[1]]};
            std::optional<SectionLine> physical;
            if(arc.wall){
                const auto side=static_cast<int>(*arc.wall);const auto axis=side/2;
                physical=SectionLine{axis,box[axis]+static_cast<std::size_t>(side%2),box[1-axis]};
            }
            if(!id){
                id=grid_.arcs.size();mother_record(work_,8);
                grid_.arcs.push_back({{footprint,arc.stratum},{},points,physical,arc.branch,{}});
            }else{
                auto& old=grid_.arcs[*id];
                require(old.wall==physical&&old.ends==points&&old.branch==arc.branch&&!old.other,
                    "a matched shared interval and its canonical ends need the same actual physical line and source comparison");
                mother_record(work_,2);old.other=ProjectedAddress{footprint,arc.stratum};
            }
            for(int side=0;side<2;++side)if(arc.area[side]){
                auto& to=grid_.arcs[*id].area[side];
                require(!to,"an exact wall restriction has distinct left and right native area owners");
                to=offset+*arc.area[side];
            }
            if(arc.wall){mother_record(work_,1);published.walls[static_cast<int>(*arc.wall)].push_back(*id);}
        }
        for(auto& area:atlas.areas){
            charge_node();area.footprint=footprint;
            for(auto& row:area.boundary){charge_node();row.stratum=*published.arcs[row.stratum];}
            mother_record(work_,1);grid_.areas.push_back(std::move(area));
        }
        if(!row_reserved)mother_record(work_,1);
        grid_.atlases.push_back(std::move(published));
    }

private:
    SectionGrid& grid_;
    std::size_t maximum_proofs_;
    AnalysisWork& work_;

    void match_wall(const SectionAtlas& next,int axis,const ProjectedAtlas& prior,Match& assignment){
        // Request-wall arcs are actual positive-length restrictions of this
        // one Cartesian line. Both atlases install the same full projected
        // carriers and the same two transverse sides. Their differing outer
        // sides are parallel to this line and contribute no boundary event.
        // Verify that both reported subdivisions agree, checking ordered
        // exact endpoints before retaining the two distinct area owners.
        const auto side=static_cast<RectangleEdge>(2*axis);
        const auto& previous=prior.walls[2*axis+1];
        mother_record(work_,previous.size());auto left=previous;
        std::vector<std::size_t> right;
        for(const auto& arc:next.arcs)if(arc.wall==side){
            charge_node();mother_record(work_,1);right.push_back(arc.stratum);
        }
        require(left.size()==right.size()&&!left.empty(),"adjacent actual footprint restrictions need the same complete finite interval subdivision");
        const auto& first=grid_.arcs[left.front()].native;
        const bool whole=left.size()==1&&same_whole_wall(grid_.atlases[first.footprint].partition,
            first.stratum,next.partition,right.front(),axis);
        std::optional<AlgebraicJointWorkspace> kernel;
        if(!whole)kernel.emplace(work_,next.partition.request());
        const auto tangent=1-axis;
        const auto old_endpoint=[&](std::size_t row,int end)->const AlgebraicPointSupport&{
            const auto& arc=grid_.arcs[row];return endpoint(grid_.atlases[arc.native.footprint].partition,arc.native.stratum,end);
        };
        if(!whole){
            std::sort(left.begin(),left.end(),[&](auto a,auto b){
                charge_node();return order(*kernel,old_endpoint(a,0),tangent,old_endpoint(b,0))<0;
            });
            std::sort(right.begin(),right.end(),[&](auto a,auto b){
                charge_node();return order(*kernel,endpoint(next.partition,a,0),tangent,endpoint(next.partition,b,0))<0;
            });
        }
        for(std::size_t i=0;i<left.size();++i){
            charge_node();const auto& arc=grid_.arcs[left[i]];
            const auto& local=*next.partition.supports()[right[i]].arc;
            for(int end=0;end<2;++end){
                if(grid_.matched_endpoints>=maximum_proofs_)fail("COMPLEX_PROOF_BUDGET","shared actual interval equality needs an available proof","section atlas");
                ++grid_.matched_endpoints;
                if(whole)charge_comparison();
                else require(order(*kernel,old_endpoint(left[i],end),tangent,endpoint(next.partition,right[i],end))==0,
                             "both actual ordered line restrictions must have equal finite endpoints");
                auto& alias=assignment.points[local.endpoints[end]];
                require(!alias||*alias==arc.ends[end],"an actual projected grid corner must resolve to one transitive endpoint owner");
                alias=arc.ends[end];
            }
            assignment.arcs[right[i]]=left[i];
        }
    }
};

// The sole geometry entry is the future projected row. Its partition moves
// into the final atlas without another geometry copy or reference. The other
// fields are fixed accounting and error metadata for ordered retirement.
struct BoxSlot {
    std::shared_ptr<AlgebraicData> data;
    AnalysisConsumption consumed{};
    std::exception_ptr error;
};

// The plane expansion is independent of the rectangle. Count every coefficient
// byte, even in terms skipped by an inconclusive first-box test. Work::derived
// visits each digit. The remaining transforms and term visits use at most
// eight nodes per private record. A comparison inspects a paid coefficient.
std::size_t coefficient_bytes(const AlgebraicPartition& first){
    std::size_t bytes=0;
    const auto include=[&](const AlgebraicPolynomial& p){
        for(const auto& term:p.terms)bytes=mother_sum(bytes,term.coefficient.size());
    };
    for(const auto& a:first.analyses()){
        include(a.numerator);include(a.denominator);
        for(const auto& guard:a.original_denominators)include(guard);
    }
    return bytes;
}

// Reserve the original per-row record, all four variable knot strings and
// a whole private strict-box ledger per job. No per-grid scheduling charge.
std::size_t batch_width(std::size_t left,std::size_t candidates,const AnalysisConsumption& first,std::size_t bytes,
                        const AnalysisWork& parent){
    if(parent.shared)return 1;
    const auto cap=PiecewiseSupportLimits{}.proof_records;
    auto width=std::min<std::size_t>({left,4096,candidates/AlgebraicRequest{}.maximum_entities});
    auto fit=[&](AnalysisResource r,std::size_t base,std::size_t extra=0){
        if(extra>std::numeric_limits<std::size_t>::max()-base){width=1;return;}
        if(base+extra)width=std::min(width,remaining_resource(parent,r)/(base+extra));
    };
    fit(AnalysisResource::Nodes,first.nodes,mother_sum(8*cap,bytes));
    fit(AnalysisResource::Records,first.records,1+cap+4*(Limits::numeric_bytes+1));
    fit(AnalysisResource::Comparisons,first.comparisons,cap);
    fit(AnalysisResource::Traces,first.line_analyses);
    fit(AnalysisResource::CacheHits,first.cache_hits);
    fit(AnalysisResource::Locations,first.location_calls);
    fit(AnalysisResource::Refinements,first.refinement_steps);
    fit(AnalysisResource::Evaluations,first.evaluations);
    return width;
}

AnalysisBudget slice(const AnalysisWork& parent,std::size_t count){
    auto b=parent.budget;
    const auto share=[&](AnalysisResource r){return remaining_resource(parent,r)/count;};
    b.maximum_nodes=share(AnalysisResource::Nodes);
    b.maximum_records=share(AnalysisResource::Records);
    b.maximum_comparisons=share(AnalysisResource::Comparisons);
    b.maximum_traces=share(AnalysisResource::Traces);
    b.maximum_evaluations=share(AnalysisResource::Evaluations);
    b.maximum_location_calls=share(AnalysisResource::Locations);
    b.maximum_refinement_steps=share(AnalysisResource::Refinements);
    return b;
}
}

SectionGrid make_section_grid(const SeparableSectionProof& proof,const ExactGridDescriptor& grid,
    std::size_t maximum_candidates,std::size_t maximum_proofs,AnalysisWork& work,std::size_t connectivity_workers){
    AnalysisScope scope(work);SectionGrid out{};
    for(int a=0,i=0;a<3;++a)if(a!=proof.axis){out.axes[i]=a;out.shape[i]=grid.cell_shape[a];++i;}
    auto definition=section_definition(proof,work);
    SectionGridBuilder build(out,maximum_proofs,work);
    std::size_t examined=0;
    const auto size=out.shape[0]*out.shape[1]; // The grid descriptor already checks the product.
    const auto box_at=[&](std::size_t i){return FootprintIndex{i/out.shape[1],i%out.shape[1]};};
    const auto publish=[&](std::size_t i,AlgebraicPartition partition,bool row_reserved=false){
        auto atlas=form_atlas(proof,std::move(partition),maximum_candidates-examined,work);
        examined=mother_sum(examined,atlas.partition.strata().size());
        if(examined>maximum_candidates)fail("COMPLEX_CANDIDATE_BUDGET","retained actual transverse strata exceed their cumulative capacity","section atlas");
        build.insert(std::move(atlas),box_at(i),row_reserved);
    };
    const auto request_at=[&](std::size_t i,AnalysisWork& local){
        charge_node();
        auto r=section_request(proof,definition,grid,out.axes,box_at(i),maximum_candidates-examined,local);
        r.budget=work.budget; // Store the original request, never the scheduling slice.
        return r;
    };
    constexpr std::size_t grain=64;
    std::size_t next=0;
    const bool reusable=connectivity_workers&&size>1&&!work.shared;
    SectionPlaneProof plane;
    if(reusable){
        const auto before=work.used;
        auto head=take(plane.first(definition,request_at(next,work),work));
        const auto first=difference(head.before_native,before);
        const auto bytes=coefficient_bytes(head.partition);
        publish(next++,std::move(head.partition));
        const auto limit=std::min<std::size_t>(connectivity_workers,std::max(1u,std::thread::hardware_concurrency()));
        while(size-next>=2*grain){
            const auto count=batch_width(size-next,maximum_candidates-examined,first,bytes,work);
            if(count<2*grain)break;
            mother_record(work,count); // The same rows otherwise charged by insert().
            const auto budget=slice(work,count);
            const auto lanes=std::min(limit,count/grain);
            std::vector<BoxSlot> slots(count);
            // Only bounded lane controls are passed to the scheduler.
            // Adjacent boxes share read-only grid knots.
            const auto result=run_parallel_tasks(lanes,lanes,[&](std::size_t lane,std::size_t){
                const auto end=count*(lane+1)/lanes;
                for(auto j=count*lane/lanes;j<end;++j){
                    AnalysisWork local{budget,{}};
                    try{
                        AnalysisScope child(local);
                        slots[j].data=take(plane.prepare(definition,request_at(next+j,local),local));
                    }
                    catch(...){slots[j].error=std::current_exception();}
                    slots[j].consumed=local.used;
                }
                return true;
            });
            if(result.launch_error)fail("PARALLEL_THREAD_START","could not launch a section worker","section atlas");
            // All preparations have actually run. Do not let a native call
            // spend the same quota again. Batch boundaries (even for one
            // worker) depend only on capacity and the first proof.
            for(const auto& slot:slots)add_consumption(work.used,slot.consumed);
            for(const auto& error:result.errors)if(error)std::rethrow_exception(error);
            require(result.actual_workers==lanes,"incomplete transverse batch");
            // The owner alone invokes CORE, selects regions and binds shared
            // endpoints. A late-finishing task cannot change physical IDs.
            for(auto& slot:slots){
                if(slot.error)std::rethrow_exception(slot.error);
                publish(next++,finish_section_box(std::move(slot.data),work),true);
            }
        }
    }
    for(;next<size;++next){
        auto request=request_at(next,work);
        if(reusable){
            auto box=take(plane.prepare(definition,std::move(request),work));
            publish(next,finish_section_box(std::move(box),work));
        }else publish(next,take(algebraic_section_with_work(definition,std::move(request),work)));
    }
    return out;
}

bool regular_section_joint(const AlgebraicPartition& plane,std::size_t point,std::size_t first_arc,
                           std::size_t second_arc,AnalysisWork& work){
    // Distinct open arcs in one partition are disjoint. At a regular
    // point of a common carrier they must occupy opposite local branches.
    const auto end=[&](std::size_t row){
        const auto& ends=plane.supports()[row].arc->endpoints;
        require(ends[0]==point||ends[1]==point,"both section arcs must own the joint");
        return ends[0]==point?JointArcEnd::Lower:JointArcEnd::Upper;
    };
    AlgebraicJointWorkspace kernel(work,plane.request());
    const auto a=adaptive_curve_internal::original_arc(plane,first_arc);
    const auto b=adaptive_curve_internal::original_arc(plane,second_arc);
    auto proof=curve_view_internal::accept(kernel.certify_common_regular_carrier(
        a,end(first_arc),b,end(second_arc),*plane.supports()[point].point));
    return proof.state==JointRegularityState::ProvenRegular;
}

std::array<SweepPoint,2> sweep_edge_endpoints(const SectionSweepGeometry& sweep,const SweepEdge& edge){
    if(edge.kind==SweepEdgeKind::Vertical)return {{{edge.stratum,edge.level},{edge.stratum,edge.level+1}}};
    const auto& arc=sweep.atlas.arcs[edge.stratum];
    return {{{arc.ends[0],edge.level},{arc.ends[1],edge.level}}};
}
}

// 2026-12-01 22:40 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 23:07 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-17 15:14 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-17 16:49 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-17 17:15 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-17 17:23 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-17 17:41 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-18 18:29 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-18 18:38 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-18 18:48 +0800 | Kunpeng Zhong | edit (Codex-assisted)
