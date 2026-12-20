// SPDX-License-Identifier: GPL-3.0-only
#include "physical_joint_detail.hpp"
#include "boundary_common_detail.hpp"
#include "boundary_atlas_detail.hpp"
#include "core_execution.hpp"
#include <algorithm>
#include <limits>
namespace algoplasma::geometry::implicit::detail {
JointLimits joint_limits(const AlgebraicRequest& r){return {r.maximum_degree,r.maximum_terms,r.maximum_degree_sum,r.maximum_entities,r.maximum_input_bits,r.maximum_coefficient_bits,r.maximum_derived_bits};}
JointLimits intersect_limits(JointLimits a,const JointLimits& b){
    a.degree=std::min(a.degree,b.degree);a.terms=std::min(a.terms,b.terms);a.degree_sum=std::min(a.degree_sum,b.degree_sum);a.entities=std::min(a.entities,b.entities);
    a.input_bits=std::min(a.input_bits,b.input_bits);a.coefficient_bits=std::min(a.coefficient_bits,b.coefficient_bits);a.derived_bits=std::min(a.derived_bits,b.derived_bits);return a;
}
namespace {
bool same_plane(const FaceChart& a,const FaceChart& b){
    if(a.normal_axis!=b.normal_axis||!same_coordinate(a.fixed,b.fixed))return false;
    for(int i=0;i<2;++i){auto j=b.axes[0]==a.axes[i]?0:b.axes[1]==a.axes[i]?1:-1;if(j<0||!same_coordinate(a.lower[i],b.lower[j])||!same_coordinate(a.upper[i],b.upper[j]))return false;}
    return true;
}
void chart_valid(const FaceChart& c){
    if(c.normal_axis<0||c.normal_axis>2||c.axes[0]<0||c.axes[0]>2||c.axes[1]<0||c.axes[1]>2||c.axes[0]==c.axes[1]||c.normal_axis==c.axes[0]||c.normal_axis==c.axes[1])
        fail("BOUNDARY_JOINT_CHART","physical chart requires three different valid axes","physical joint");
}
void context_valid(const JointSourceContext& c,const FaceChart& chart){
    chart_valid(chart);if(!c.input||!c.input->identity)fail("BOUNDARY_JOINT_CONTEXT","joint point lacks its own source context","physical joint");
    // grid_faces emits canonical keys in (axis, plane, first tangent,
    // second tangent) order for full and active grids. Publication keeps
    // that order. Still verify the complete source key and original chart.
    const auto& faces=c.input->assembly.faces();
    auto found=faces.end();
    if(c.input->assembly.cells().size()==1){
        // A single cell has at most six carriers. Preserve the original
        // search order and one visit per examined face for this local case.
        found=std::find_if(faces.begin(),faces.end(),[&](const auto& f){
            charge_node();
            return f.key==c.carrier;
        });
    }else{
        found=std::lower_bound(faces.begin(),faces.end(),c.carrier,[](const auto& f,const auto& key){
            charge_node();
            return f.key<key;
        });
        if(found!=faces.end())charge_node();
    }
    if(found==faces.end()||!(found->key==c.carrier)||!same_plane(found->chart,chart))
        fail("BOUNDARY_JOINT_CONTEXT","joint embedding differs from its actual original physical face","physical joint");
}
bool same_limits(const JointLimits& a,const JointLimits& b){
    return a.degree==b.degree&&a.terms==b.terms&&a.degree_sum==b.degree_sum&&a.entities==b.entities&&a.input_bits==b.input_bits&&a.coefficient_bits==b.coefficient_bits&&a.derived_bits==b.derived_bits;
}
void restricted_limits(const JointLimits& actual,const JointLimits& ceiling){
    if(!same_limits(actual,intersect_limits(actual,ceiling)))
        fail("BOUNDARY_JOINT_LIMITS","owning point limits exceed their actual provenance","physical joint");
}
void restricted_context(const JointSourceContext& actual,const JointSourceContext& origin){
    if(actual.input!=origin.input||!(actual.carrier==origin.carrier))
        fail("BOUNDARY_JOINT_CONTEXT","restricted point must preserve its actual input and carrier","physical joint");
    restricted_limits(actual.limits,origin.limits);
}
int local_axis(const JointGeometryView& p,int axis){
    if(axis<0||axis>2)fail("BOUNDARY_JOINT_AXIS","physical axis must be 0,1 or 2","physical coordinate");
    if(axis==p.chart->normal_axis)return -1;
    return p.chart->axes[0]==axis?0:1;
}
AlgebraicRootAddress rational_address(const std::string& token,const JointLimits& limits){
    charge_node();auto q=affine_coordinate(token,limits.derived_bits);charge_record(5);
    return {{text(-Integer(mpq_numref(q.get_mp()))),text(Integer(mpq_denref(q.get_mp())))},text(q),text(q)};
}
void source_expected(const JointGeometryView& p,const ComparisonGeometry& expected){
    if(!expected.definition||*expected.definition!=*p.context->input->identity||expected.geometry_version!=p.context->input->request.faces.geometry_version)
        fail("COMPLEX_JOINT_SOURCE","joint point belongs to another original definition or geometry version","physical coordinate");
}
void scalar_expected(const ScalarRootRef& r,const ComparisonGeometry& expected){
    if(!expected.definition||*r.analysis().key().definition!=*expected.definition||r.analysis().key().geometry_version!=expected.geometry_version)
        fail("COMPLEX_JOINT_SOURCE","scalar root belongs to another original definition or geometry version","physical coordinate");
}
void budget_diagnostics(const std::vector<Diagnostic>& diagnostics){
    rethrow_numeric_environment_failure(diagnostics);
    for(const auto& e:diagnostics)if(e.code.find("_BUDGET")!=std::string::npos||e.code.find("_OVERFLOW")!=std::string::npos)fail(e.code,e.message,e.location);
}
}
std::shared_ptr<const JointSourceContext> original_joint_context(std::shared_ptr<const PreparationInput> input,const FaceChart& chart,const JointLimits& limits){
    chart_valid(chart);if(!input)fail("BOUNDARY_JOINT_CONTEXT","original input owner is missing","physical joint");
    for(const auto& f:input->assembly.faces()){charge_node();if(same_plane(f.chart,chart)){charge_record();return std::make_shared<const JointSourceContext>(JointSourceContext{std::move(input),f.key,limits});}}
    fail("BOUNDARY_JOINT_CONTEXT","original physical face is not in its assembly","physical joint");
}
JointGeometryView joint_geometry(const JointPointRef& ref){
    const auto& p=BoundaryAccess::get(ref);if(!p.context)fail("BOUNDARY_JOINT_CONTEXT","joint has no owning original context","physical joint");
    if(auto original=ref.algebraic_planar()){
        validate_original_joint_origin(*original);context_valid(*p.context,original->chart);
        if(&SupportAccess::definition(AlgebraicAccess::owned(original->partition)->definition)!=&SupportAccess::definition(FacesAccess::get(p.context->input->assembly).input->definition))
            fail("BOUNDARY_JOINT_DEFINITION","point and its own context have different original definitions","physical joint");
        bool source=false;for(const auto& plane:original->partition.planes()){charge_node();
            if(original->endpoint_trace&&plane.spec.key!=*original->endpoint_trace)continue;
            if(same_coordinate(plane.spec.fixed,original->chart.fixed)&&plane.spec.source==p.context->input->request.faces.source)source=true;
        }
        if(!source)fail("BOUNDARY_JOINT_SOURCE","original point plane is not its own context's actual source","physical joint");
        restricted_limits(p.context->limits,joint_limits(original->partition.request()));
        return {&*original->partition.supports().at(original->point_stratum).point,&original->chart,p.context};
    }
    if(auto leaf=std::get_if<std::shared_ptr<const AtlasEventLeaf>>(&p.provenance)){
        if(!*leaf)fail("REFINEMENT_ATLAS_POINT","missing atlas point owner","physical joint");
        auto view=atlas_leaf_geometry(**leaf);restricted_context(*p.context,*view.context);
        context_valid(*p.context,*view.chart);view.context=p.context;return view;
    }
    if(auto leaf=std::get_if<std::shared_ptr<const FragmentPointLeaf>>(&p.provenance)){
        if(!*leaf)fail("REFINEMENT_FRAGMENT_POINT","missing prior fragment owner","physical joint");
        auto view=fragment_leaf_geometry(**leaf);restricted_context(*p.context,*view.context);
        context_valid(*p.context,*view.chart);view.context=p.context;return view;
    }
    const auto& derived=std::get<std::shared_ptr<const JointDerivationData>>(p.provenance);
    if(!derived||!derived->input||!derived->input->bindings[0]||!derived->input->bindings[1]||derived->operand>1)
        fail("BOUNDARY_JOINT_DERIVATION","derived point lacks actual original operands","physical joint");
    context_valid(*p.context,derived->chart);
    if(derived->kind==JointDerivationKind::SwapInterior&&(!derived->critical||derived->critical->evidence!=JointCriticalEvidence::OriginalArcInterior||!derived->critical->original_point))
        fail("BOUNDARY_JOINT_DERIVATION","a carrier-only event is not a proved original arc point","physical joint");
    const auto& original=derived->input->bindings[derived->operand]->context;
    if(*p.context->input->identity!=*original->input->identity||p.context->input->request.faces.geometry_version!=original->input->request.faces.geometry_version||!(p.context->carrier==original->carrier))
        fail("BOUNDARY_JOINT_DERIVATION","derived source context differs from its actual operands","physical joint");
    if(p.context->input!=original->input)fail("BOUNDARY_JOINT_CONTEXT","derived point must preserve its actual operand input","physical joint");
    restricted_limits(p.context->limits,derived->input->limits);
    return {&derived->point,&derived->chart,p.context};
}
JointOperation<JointPointRef> restrict_joint_with_work(const JointPointRef& point,const JointLimits& limits,AnalysisWork& work){
    return physical_operation<JointPointRef>(work,[&](JointMetrics&){
        auto original=joint_geometry(point);auto bounded=intersect_limits(original.context->limits,limits);charge_record();
        if(same_limits(bounded,original.context->limits))return point;
        // Provenance handles point down to immutable original analyses/earlier
        // fragments. Copying this variant never creates an old-point back-link.
        const auto& data=BoundaryAccess::get(point);charge_record(3);
        if(auto p=point.algebraic_planar())charge_record(1+p->chart.lower.size()+p->chart.upper.size());
        auto context=std::make_shared<const JointSourceContext>(JointSourceContext{original.context->input,original.context->carrier,bounded});
        // Copy directly into the unpublished object instead of moving an
        // aggregate temporary containing variant<..., shared_ptr<...>>. This
        // also avoids GCC's spurious uninitialized shared-count diagnostic.
        auto copy=std::make_shared<JointPointData>(data);copy->context=std::move(context);
        auto result=BoundaryAccess::joint(std::move(copy));
        (void)joint_geometry(result);return result;
    });
}
JointPointRef derived_joint(std::shared_ptr<const JointDerivationData> evidence,AnalysisWork& work){
    if(work.failure)fail(work.failure->code,work.failure->message,work.failure->location);
    if(work.shared)(void)remaining_resource(work,AnalysisResource::Nodes);
    if(!evidence||!evidence->input||evidence->operand>1||!evidence->input->bindings[evidence->operand])fail("BOUNDARY_JOINT_DERIVATION","missing actual original source","physical joint");
    if(evidence->kind==JointDerivationKind::SwapInterior&&(!evidence->critical||evidence->critical->evidence!=JointCriticalEvidence::OriginalArcInterior||!evidence->critical->original_point))
        fail("BOUNDARY_JOINT_DERIVATION","unassociated candidate cannot generate a joint point","physical joint");
    const auto& source=*evidence->input->bindings[evidence->operand]->context;charge_record(2);
    auto context=std::make_shared<const JointSourceContext>(JointSourceContext{source.input,source.carrier,evidence->input->limits});
    auto result=BoundaryAccess::joint(std::make_shared<const JointPointData>(JointPointData{std::move(context),std::move(evidence)}));(void)joint_geometry(result);return result;
}
std::string joint_origin_description(const JointPointRef& point,int axis){
    auto p=joint_geometry(point);(void)local_axis(p,axis);std::vector<std::string> parts{"joint-origin",p.context->input->request.faces.geometry_version,p.context->input->request.faces.source.value,face_address(p.context->carrier),std::to_string(axis),std::to_string(p.chart->axes[0]),std::to_string(p.chart->axes[1])};
    if(auto original=point.algebraic_planar()){
        parts.push_back("original");parts.push_back(std::to_string(original->point_stratum));parts.push_back(std::to_string(original->origin.entity()));
        parts.push_back(original->endpoint_trace?original->endpoint_trace->value:"embedded");
    }else if(auto leaf=std::get_if<std::shared_ptr<const AtlasEventLeaf>>(&BoundaryAccess::get(point).provenance)){
        parts.push_back(atlas_leaf_description(**leaf));
    }else if(auto leaf=std::get_if<std::shared_ptr<const FragmentPointLeaf>>(&BoundaryAccess::get(point).provenance)){
        parts.push_back(fragment_leaf_description(**leaf));
    }else{
        const auto& e=*std::get<std::shared_ptr<const JointDerivationData>>(BoundaryAccess::get(point).provenance);
        parts.push_back("derived");parts.push_back(std::to_string(static_cast<int>(e.kind)));
        for(const auto& operand:e.input->bindings)parts.push_back(atom_origin_key(operand->atom));
    }
    // This provenance description is for tracing/order, never geometric equality
    // or final feature identity. No polynomial, isolating bound or pointer key.
    return checked_key(parts);
}
JointOperation<AlgebraicRootAddress> scalar_address_with_work(const ScalarRootRef& ref,const JointLimits& limits,AnalysisWork& work){
    return physical_operation<AlgebraicRootAddress>(work,[&](JointMetrics& metrics){
        charge_node();auto actual=actual_root(ref.analysis(),ref.ordinal());const auto& data=SupportAccess::get(actual.support());
        const auto binding=actual.analysis();const auto& original=binding.partition().roots().at(actual.ordinal());const auto& scope=actual.support().uniqueness_scope();
        auto lo=std::max({affine_coordinate(original.location.lower,limits.derived_bits),affine_coordinate(scope.lower,limits.derived_bits),affine_coordinate(binding.exact_lower(),limits.derived_bits)});
        auto hi=std::min({affine_coordinate(original.location.upper,limits.derived_bits),affine_coordinate(scope.upper,limits.derived_bits),affine_coordinate(binding.exact_upper(),limits.derived_bits)});
        if(lo>hi)fail("COMPLEX_SCALAR_ADDRESS_SCOPE","original location, certified scope and binding are disjoint","scalar bridge");
        AlgebraicRootAddress address;
        if(!data.rational.empty()){
            address=rational_address(data.rational,limits);auto value=affine_coordinate(data.rational,limits.derived_bits);
            if(value<lo||value>hi)fail("COMPLEX_SCALAR_ADDRESS_SCOPE","rational original root is outside its actual domain","scalar bridge");
        }else{
            if(data.coefficients.empty())fail("COMPLEX_SCALAR_NONALGEBRAIC","original scalar has no exact polynomial/rational certificate","scalar bridge");
            if(data.coefficients.size()>limits.entities)fail("JOINT_ENTITY_BUDGET","scalar coefficient descriptor exceeds entity cap","scalar bridge");
            charge_record(data.coefficients.size());charge_node();++metrics.native;
            CoreKernelScope core;
            auto poly=polynomial(data.coefficients,std::min(limits.derived_bits,binding.partition().request().budget.maximum_coefficient_bits));
            charge_record(static_cast<std::size_t>(poly.degree())+4);
            for(int i=0;i<=poly.degree();++i)address.polynomial.push_back(text(poly[i]));
            address.lower=text(lo);address.upper=text(hi);
        }
        // Validation uses the existing C1a root restoration through a local
        // v=0 encoding witness. This is no physical joint or ScalarAnalysisRef.
        charge_record(2);AlgebraicPointSupport witness{{{{0,1,"1"}}},std::move(address),0};
        AlgebraicJointWorkspace kernel(work,limits);auto validated=require_joint(kernel.coordinate_address(witness,0),metrics);
        // Restoration certifies the selected value; retain the original
        // source/binding restriction even if a native re-export changes bounds.
        auto lower=affine_coordinate(validated.lower,limits.derived_bits),upper=affine_coordinate(validated.upper,limits.derived_bits);
        auto clipped_lower=std::max(lower,lo),clipped_upper=std::min(upper,hi);
        if(clipped_lower>clipped_upper)fail("COMPLEX_SCALAR_ADDRESS_SCOPE","validated root and original reliable scope are disjoint","scalar bridge");
        if(clipped_lower!=lower||clipped_upper!=upper){charge_record(2);validated.lower=text(clipped_lower);validated.upper=text(clipped_upper);}
        return validated;
    });
}
RootOrder compare_joint_coordinates(const BoundaryCoordinate& a,const BoundaryCoordinate& b,const ComparisonGeometry& geometry,RootEquivalence& roots,AnalysisWork& work,CoordinateProof* output){
    if(work.failure)fail(work.failure->code,work.failure->message,work.failure->location);
    if(work.shared)(void)remaining_resource(work,AnalysisResource::Nodes);
    AnalysisScope scope(work);
    std::optional<JointGeometryView> first,second;JointLimits limits;
    if(a.joint()){first=joint_geometry(a.joint()->point);source_expected(*first,geometry);limits=first->context->limits;}
    if(b.joint()){second=joint_geometry(b.joint()->point);source_expected(*second,geometry);limits=first?intersect_limits(limits,second->context->limits):second->context->limits;}
    if(a.root()){scalar_expected(*a.root(),geometry);(void)actual_root(a.root()->analysis(),a.root()->ordinal());}
    if(b.root()){scalar_expected(*b.root(),geometry);(void)actual_root(b.root()->analysis(),b.root()->ordinal());}
    JointMetrics metrics;AlgebraicJointWorkspace kernel(work,limits);
    auto finish=[&](RootOrder order,CoordinateProofKind kind){if(output){charge_record();*output={kind,a,b,order,{},{}};}return order;};
    auto fixed=[&](const BoundaryCoordinate& c,const std::optional<JointGeometryView>& p)->std::optional<std::string>{
        if(c.rational())return *c.rational();
        if(p&&local_axis(*p,c.joint()->physical_axis)<0){(void)require_joint(kernel.restore_point(*p->point),metrics);return text(original_rational(p->chart->fixed,limits.derived_bits));}
        return std::nullopt;
    };
    auto x=fixed(a,first),y=fixed(b,second);
    if(x&&y){charge_comparison();auto u=affine_coordinate(*x,limits.derived_bits),v=affine_coordinate(*y,limits.derived_bits);return finish(u<v?RootOrder::Less:u>v?RootOrder::Greater:RootOrder::Equal,CoordinateProofKind::Rational);}
    if(first&&second&&!x&&!y){auto result=require_joint(kernel.compare_coordinates(*first->point,local_axis(*first,a.joint()->physical_axis),*second->point,local_axis(*second,b.joint()->physical_axis)),metrics);return finish(result<0?RootOrder::Less:result>0?RootOrder::Greater:RootOrder::Equal,CoordinateProofKind::ExactAlgebraic);}
    if(!(first&&!x)&&!(second&&!y)){
        auto normalized_a=x?BoundaryAccess::rational(*x):a,normalized_b=y?BoundaryAccess::rational(*y):b;CoordinateProof proof;
        auto order=roots.compare(normalized_a,normalized_b,output?&proof:nullptr);
        if(output){charge_record();proof.first=a;proof.second=b;*output=std::move(proof);}return order;
    }
    const bool reverse=!(first&&!x);const auto& point=reverse?*second:*first;const auto& pc=reverse?b:a;const auto& other=reverse?a:b;const auto& rational=reverse?x:y;
    const int axis=local_axis(point,pc.joint()->physical_axis);
    const auto* scalar=other.root();
    if(rational||(scalar&&(!SupportAccess::get(scalar->support()).rational.empty()||!SupportAccess::get(scalar->support()).coefficients.empty()))){
        auto address=rational?rational_address(*rational,limits):require_joint(scalar_address_with_work(*scalar,limits,work),metrics);
        int result=require_joint(kernel.compare_coordinate_to_root(*point.point,axis,address),metrics);if(reverse)result=-result;
        return finish(result<0?RootOrder::Less:result>0?RootOrder::Greater:RootOrder::Equal,CoordinateProofKind::ExactAlgebraic);
    }
    charge_comparison();
    if(!scalar)fail("COMPLEX_JOINT_COORDINATE","invalid physical comparison operand","physical coordinate");
    auto coordinate=require_joint(kernel.coordinate_address(*point.point,axis),metrics);
    const auto lower=affine_coordinate(coordinate.lower,limits.derived_bits),upper=affine_coordinate(coordinate.upper,limits.derived_bits);
    auto location=roots.locate(*scalar,"1");
    for(std::size_t round=0;location&&round<=work.budget.line.maximum_refinement_steps;++round){
        budget_diagnostics(location->diagnostics);auto lo=affine_coordinate(location->lower,limits.derived_bits),hi=affine_coordinate(location->upper,limits.derived_bits);
        int order=upper<lo?-1:hi<lower?1:0;
        if(order){if(reverse)order=-order;return finish(order<0?RootOrder::Less:RootOrder::Greater,CoordinateProofKind::SeparatedEnclosures);}
        if(round==work.budget.line.maximum_refinement_steps)break;
        auto width=(hi-lo)/4;if(width<=0)break;auto previous=*location;location=roots.locate(*scalar,text(width));
        if(location&&location->lower==previous.lower&&location->upper==previous.upper){budget_diagnostics(location->diagnostics);break;}
    }
    return finish(RootOrder::Unresolved,CoordinateProofKind::SeparatedEnclosures);
}
Result<BoundaryPosition> joint_boundary_position_with_work(const JointPointRef& point,const std::string& width,AnalysisWork& work,JointMetrics* metrics){
    const auto before=work.used;
    try{if(work.failure)fail(work.failure->code,work.failure->message,work.failure->location);if(work.shared)(void)remaining_resource(work,AnalysisResource::Nodes);AnalysisScope scope(work);auto located=joint_position_with_work(point,width,work,metrics);rethrow_numeric_environment_failure(located.diagnostics);
        if(!located){const auto& e=located.diagnostics.front();fail(e.code,e.message,e.location);}
        rethrow_numeric_environment_failure(located.value->diagnostics);if(work.failure)fail(work.failure->code,work.failure->message,work.failure->location);
        if(!located.value->bounds){if(!located.value->diagnostics.empty()){const auto& e=located.value->diagnostics.front();fail(e.code,e.message,e.location);}fail("COMPLEX_POSITION_UNRESOLVED","joint has no complete physical position","joint position");}
        charge_record(2);BoundaryPosition result;result.joint=BoundaryJointPosition{point,*located.value->bounds};result.target_reached=located.value->target_reached;result.diagnostics=std::move(located.value->diagnostics);
        for(int a=0;a<3;++a){auto lo=affine_coordinate(result.joint->bounds.lower[a],4096),hi=affine_coordinate(result.joint->bounds.upper[a],4096);result.enclosure[a]=outward(lo,hi);if(lo==hi)result.exact[a]=text(lo);}
        result.consumption=difference(work.used,before);return success(std::move(result));
    }catch(const Failure& e){return failure<BoundaryPosition>(e);}
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 15:59 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-14 16:21 +0800 | Kunpeng Zhong | edit (Codex-assisted)
