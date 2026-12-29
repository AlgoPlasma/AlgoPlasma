// SPDX-License-Identifier: GPL-3.0-only
#include "boundary_fragment_query_detail.hpp"
namespace algoplasma::geometry::implicit::detail {
struct FragmentQueryData {
    QualifiedArcFragmentRef fragment;
    JointLimits limits;
    std::array<JointPointRef,2> endpoints;
};
const QualifiedArcFragmentRef& FragmentQuerySupportRef::fragment()const noexcept{return data_->fragment;}
const FaceChart& FragmentQuerySupportRef::chart()const noexcept{return data_->fragment.chart();}
const JointLimits& FragmentQuerySupportRef::effective_limits()const noexcept{return data_->limits;}
const std::array<JointPointRef,2>& FragmentQuerySupportRef::endpoints()const noexcept{return data_->endpoints;}
int FragmentQuerySupportRef::parameter_axis()const noexcept{return chart().axes[fragment().support().vertical?1:0];}
namespace {
void gate(AnalysisWork& work){
    if(work.failure)fail(work.failure->code,work.failure->message,work.failure->location);
    if(work.shared)(void)remaining_resource(work,AnalysisResource::Nodes);
}
void width_valid(const std::string& width){if(affine_coordinate(width,4096)<=0)fail("ROOT_WIDTH","maximum width must be positive","fragment query");}
bool same_face_chart(const FaceChart& a,const FaceChart& b){
    if(a.normal_axis!=b.normal_axis||!same_coordinate(a.fixed,b.fixed))return false;
    for(int i=0;i<2;++i){charge_node();int j=b.axes[0]==a.axes[i]?0:b.axes[1]==a.axes[i]?1:-1;
        if(j<0||!same_coordinate(a.lower[i],b.lower[j])||!same_coordinate(a.upper[i],b.upper[j]))return false;}
    return true;
}
void namespace_valid(const JointSourceContext& source,const JointSourceContext& expected){
    if(!source.input||!source.input->identity||!expected.input||!expected.input->identity||
       *source.input->identity!=*expected.input->identity||source.input->request.faces.geometry_version!=expected.input->request.faces.geometry_version)
        fail("FRAGMENT_QUERY_SOURCE","fragment and expected face must share the actual definition and geometry version","fragment query");
    if(!(source.carrier==expected.carrier))fail("FRAGMENT_QUERY_FACE","fragment belongs to another physical grid face","fragment query");
}
AlgebraicPointSupport in_chart(const JointPointRef& point,const FaceChart& chart,AlgebraicJointWorkspace& kernel,JointMetrics& metrics){
    auto view=joint_geometry(point);
    if(!same_face_chart(*view.chart,chart))fail("FRAGMENT_QUERY_FACE","endpoint has a different complete physical rectangle","fragment query");
    if(view.chart->axes==chart.axes)return require_joint(kernel.restore_point(*view.point),metrics);
    if(view.chart->axes[0]!=chart.axes[1]||view.chart->axes[1]!=chart.axes[0])
        fail("FRAGMENT_QUERY_FACE","endpoint axes are not the same or exchanged tangential axes","fragment query");
    return std::move(require_joint(kernel.swap_point(*view.point),metrics).swapped);
}
AlgebraicRootAddress parameter_address(const Rational& q){
    charge_record(5);return {{text(-Integer(mpq_numref(q.get_mp()))),text(Integer(mpq_denref(q.get_mp())))},text(q),text(q)};
}
}
/// Only this builder can extend a factory-qualified fragment with a query leaf.
/// The leaf owns the prior fragment, never this support or a query result.
class FragmentQueryBuilder {
public:
    static JointOperation<FragmentQuerySupportRef> make(const QualifiedArcFragmentRef& fragment,
        const PhysicalFaceAtlasRef& expected,const JointLimits& operation,AnalysisWork& work){
        return physical_operation<FragmentQuerySupportRef>(work,[&](JointMetrics& metrics){
            const auto& source=fragment.source();const auto& own=source.context();const auto& face=expected.context();
            if(!own||!face)fail("FRAGMENT_QUERY_SOURCE","missing actual source context","fragment query");
            namespace_valid(*own,*face);
            if(!same_face_chart(fragment.chart(),expected.chart())||!same_face_chart(source.chart(),fragment.chart()))
                fail("FRAGMENT_QUERY_FACE","fragment chart differs from its actual or expected physical rectangle","fragment query");
            auto limits=intersect_limits(intersect_limits(operation,own->limits),face->limits);
            for(const auto& endpoint:fragment.endpoints()){
                charge_node();auto view=joint_geometry(endpoint);namespace_valid(*view.context,*face);
                if(!same_face_chart(*view.chart,fragment.chart()))fail("FRAGMENT_QUERY_FACE","actual endpoint embedding differs from the fragment plane","fragment query");
                limits=intersect_limits(limits,view.context->limits);
            }
            AlgebraicJointWorkspace kernel(work,limits);
            (void)require_joint(kernel.restore_arc(fragment.support()),metrics);
            for(int i=0;i<2;++i){charge_node();auto endpoint=in_chart(fragment.endpoints()[i],fragment.chart(),kernel,metrics);
                if(require_joint(kernel.compare_points(endpoint,fragment.support().endpoints[i]),metrics)!=0)
                    fail("FRAGMENT_QUERY_ENDPOINT","owning endpoint differs from the complete actual trim endpoint","fragment query");}
            std::array<JointPointRef,2> endpoints{
                require_joint(restrict_joint_with_work(fragment.endpoints()[0],limits,work),metrics),
                require_joint(restrict_joint_with_work(fragment.endpoints()[1],limits,work),metrics)};
            gate(work);charge_record(5);
            return FragmentQuerySupportRef(std::make_shared<const FragmentQueryData>(FragmentQueryData{fragment,limits,std::move(endpoints)}));
        });
    }
    static JointPointRef associate(const FragmentQuerySupportRef& support,AlgebraicPointSupport point,AnalysisWork& work,JointMetrics& metrics){
        gate(work);AlgebraicJointWorkspace kernel(work,support.effective_limits());
        if(require_joint(kernel.classify_point(support.fragment().support(),point),metrics)!=JointContainment::Interior)
            fail("FRAGMENT_QUERY_ASSOCIATION","query point is not in the actual prior fragment interior","fragment query");
        // Pure descriptor storage moves from the metered G.B output. Charge the
        // new leaf/context/data plus chart strings and origin handle before allocation.
        gate(work);charge_record(9);const auto& original=*support.fragment().source().context();
        auto context=std::make_shared<const JointSourceContext>(JointSourceContext{original.input,original.carrier,support.effective_limits()});
        auto leaf=std::shared_ptr<const FragmentPointLeaf>(new FragmentPointLeaf(support.fragment(),std::move(point),support.chart()));
        auto result=BoundaryAccess::joint(std::make_shared<const JointPointData>(JointPointData{std::move(context),std::move(leaf)}));
        (void)joint_geometry(result);return result;
    }
};
JointOperation<FragmentQuerySupportRef> make_fragment_query_with_work(const QualifiedArcFragmentRef& fragment,
    const PhysicalFaceAtlasRef& expected,const JointLimits& limits,AnalysisWork& work){
    return FragmentQueryBuilder::make(fragment,expected,limits,work);
}
namespace {
JointOperation<FragmentQueryObservation> query(const FragmentQuerySupportRef& support,const std::string* parameter,
    ChartEnd end,const std::string& width,AnalysisWork& work){
    const auto before=work.used;JointOperation<FragmentQueryObservation> result;FragmentQueryObservation observation;JointMetrics metrics;
    try{gate(work);AnalysisScope scope(work);
        if(!parameter&&end!=ChartEnd::Lower&&end!=ChartEnd::Upper)fail("FRAGMENT_QUERY_END","expected a Lower or Upper fragment endpoint","fragment query");
        std::optional<Rational> value;if(parameter)value=original_rational(*parameter,4096);
        width_valid(width);charge_record();
        if(!parameter){
            observation.membership=end==ChartEnd::Lower?ChartMembership::LowerLimit:ChartMembership::UpperLimit;
            charge_record(); // New observation reference to an existing endpoint.
            observation.point=support.endpoints()[end==ChartEnd::Lower?0:1];
        }else{
            AlgebraicJointWorkspace kernel(work,support.effective_limits());auto address=parameter_address(*value);
            const int axis=support.fragment().support().vertical?1:0;
            // Compare existing pure endpoints under the same effective limit;
            // using old broad owning endpoints here would bypass that limit.
            auto lower=require_joint(kernel.compare_coordinate_to_root(support.fragment().support().endpoints[0],axis,address),metrics);
            auto upper=require_joint(kernel.compare_coordinate_to_root(support.fragment().support().endpoints[1],axis,address),metrics);
            if(lower>0||upper<0)observation.membership=ChartMembership::Outside;
            else if(lower==0||upper==0){
                const int e=lower==0?0:1;observation.membership=e==0?ChartMembership::LowerLimit:ChartMembership::UpperLimit;
                charge_record();observation.point=support.endpoints()[e];
            }else{
                observation.membership=ChartMembership::Interior;
                auto point=require_joint(kernel.point_on_arc_at_parameter(support.fragment().support(),*parameter),metrics);
                observation.point=FragmentQueryBuilder::associate(support,std::move(point),work,metrics);
            }
        }
        if(observation.point){
            auto located=joint_boundary_position_with_work(*observation.point,width,work,&metrics);
            if(located)observation.position=std::move(*located.value);
            else result.diagnostics=std::move(located.diagnostics);
            if(observation.position)result.diagnostics=observation.position->diagnostics;
        }
    }catch(const Failure& e){result.diagnostics.push_back(e.diagnostic);}
    catch(const std::exception& e){result.diagnostics.push_back({"FRAGMENT_QUERY_EXCEPTION",e.what(),"fragment query"});}
    // This value is an observation, not a certificate of successful positioning.
    // Facts proved before a failure survive, with no subsequent numerical work.
    result.value=std::move(observation);result.consumption=difference(work.used,before);
    result.native_calls=metrics.native;result.reconstructions=metrics.reconstructions;
    if(result.value->position)result.value->position->consumption=result.consumption;
    return result;
}
}
JointOperation<FragmentQueryObservation> fragment_query_with_work(const FragmentQuerySupportRef& support,const std::string& parameter,const std::string& width,AnalysisWork& work){return query(support,&parameter,ChartEnd::Lower,width,work);}
JointOperation<FragmentQueryObservation> fragment_end_with_work(const FragmentQuerySupportRef& support,ChartEnd end,const std::string& width,AnalysisWork& work){return query(support,nullptr,end,width,work);}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
