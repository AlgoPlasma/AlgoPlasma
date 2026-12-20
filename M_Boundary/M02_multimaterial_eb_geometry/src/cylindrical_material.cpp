// SPDX-License-Identifier: GPL-3.0-only
#include "cylindrical_aligned_detail.hpp"
#include "cylindrical_angular.hpp"
#include "cylindrical_numeric_detail.hpp"
#include "implicit_logic_detail.hpp"
#include <algorithm>
#include <cmath>

namespace algoplasma::geometry::implicit::detail {
std::shared_ptr<const Prepared> numerical(std::shared_ptr<const Definition>);
namespace {

[[noreturn]] void raise(const Diagnostic& diagnostic){
    fail(diagnostic.code,diagnostic.message,diagnostic.location);
}
template<class T> T take(Result<T> result){
    if(!result)raise(result.diagnostics.front());
    return std::move(*result.value);
}
std::string address(const CylindricalGrid& grid,const std::string& kind,const std::array<std::int64_t,3>& p){
    return grid.request.id+"/"+grid.request.version+"/"+kind+"/"+std::to_string(p[0])+
        "/"+std::to_string(p[1])+"/"+std::to_string(p[2]);
}
bool binary(Op op){
    switch(op){
    case Op::Add:case Op::Subtract:case Op::Multiply:case Op::Divide:case Op::Power:case Op::Min:case Op::Max:
        return true;
    default:return false;
    }
}
bool literal(Op op){return op==Op::Number||op==Op::Pi||op==Op::Coordinate;}
void evaluate(Workspace& scratch,const Box& box){
    charge_record(scratch.prepared->definition->nodes.size());
    for(std::size_t i=0;i<scratch.prepared->definition->nodes.size();++i)charge_node();
    charge_evaluation();scratch.evaluate(box);
}
struct SourceIssue {
    Domain domain=Domain::Unresolved;
    Diagnostic diagnostic;
};
SourceIssue domain_issue(const Jet& jet,const SourceId& source,const std::string& where){
    if(jet.diagnostics.empty())return {jet.domain,{"CYLINDRICAL_SOURCE_DOMAIN",
        source.value+" has no original whole-domain evidence",where}};
    const auto& reason=jet.diagnostics.front();
    return {jet.domain,{reason.code,source.value+": "+reason.message,where+"/"+reason.location}};
}
SourceIssue periodic_issue(const SourceId& source,const std::string& where){
    return {Domain::Unresolved,{"CYLINDRICAL_SOURCE_PERIODIC",source.value+
        " has no exact full-turn compatibility proof",where}};
}
Sign original_sign(const ibex::Interval& bounds){
    if(bounds.ub()<0)return Sign::Negative;
    if(bounds.lb()>0)return Sign::Positive;
    return bounds.lb()==0&&bounds.ub()==0?Sign::Zero:Sign::Unresolved;
}

using Winding=std::optional<std::int64_t>;
constexpr std::int64_t winding_limit=std::int64_t{1}<<30;
Winding bounded_integer(std::int64_t n){
    return -winding_limit<=n&&n<=winding_limit?Winding(n):std::nullopt;
}
Winding point_integer(const ibex::Interval& q){
    const auto a=q.lb();
    if(a==q.ub()&&a>=-winding_limit&&a<=winding_limit&&std::trunc(a)==a)
        return static_cast<std::int64_t>(a);
    return std::nullopt;
}
Winding integer_operation(Op op,Winding a,Winding b){
    if(op==Op::Negate)return a?Winding(-*a):std::nullopt;
    if(!a||!b)return std::nullopt;
    switch(op){
    case Op::Add:return bounded_integer(*a+*b);
    case Op::Subtract:return bounded_integer(*a-*b);
    case Op::Multiply:return bounded_integer((*a)*(*b));
    case Op::Divide:if(*b&&*a%*b==0)return Winding(*a / *b);break;
    default:break;
    }
    return std::nullopt;
}
struct PeriodicProof {
    Winding exact_integer;
    // f(theta+2*pi) - f(theta) = winding*2*pi, where the original f is defined.
    Winding winding=0;
};
std::vector<PeriodicProof> period_proof(const Prepared& prepared){
    const auto& nodes=prepared.definition->nodes;
    charge_record(nodes.size());std::vector<PeriodicProof> out;
    out.reserve(nodes.size());
    for(std::size_t i=0;i<nodes.size();++i){
        charge_node();const auto& n=nodes[i];PeriodicProof proof;
        if(n.op==Op::Number)proof.exact_integer=point_integer(prepared.constants[i]);
        else if(n.op==Op::Coordinate)proof.winding=n.coordinate==1?1:0;
        else if(n.op!=Op::Pi){
            const auto& a=out[n.a];const auto& b=binary(n.op)?out[n.b]:a;
            if(n.op==Op::Reference)proof=a;
            else {
                proof.exact_integer=integer_operation(n.op,a.exact_integer,b.exact_integer);
                if(a.winding==Winding(0)&&b.winding==Winding(0))proof.winding=0;
                else switch(n.op){
                case Op::Sin:case Op::Cos:case Op::Tan:proof.winding=a.winding?Winding(0):std::nullopt;break;
                case Op::Multiply:
                    proof.winding=a.exact_integer?integer_operation(n.op,a.exact_integer,b.winding):
                        integer_operation(n.op,b.exact_integer,a.winding);
                    if(a.exact_integer==Winding(0)||b.exact_integer==Winding(0))proof.winding=0;
                    break;
                case Op::Divide:proof.winding=integer_operation(n.op,a.winding,b.exact_integer);break;
                default:proof.winding=integer_operation(n.op,a.winding,b.winding);break;
                }
            }
        }
        out.push_back(proof);
    }
    return out;
}

void axis_constants(Workspace& scratch,Bounds z,Bounds angle,std::vector<bool>& independent){
    const auto& ast=*scratch.prepared->definition;
    evaluate(scratch,Box{{{0,0},{0,angle.upper},z}});
    for(std::size_t i=0;i<ast.nodes.size();++i){
        charge_node();const auto& n=ast.nodes[i];const auto& jet=scratch.values[i];
        const bool constant=jet.domain==Domain::Valid&&jet.value.lb()==jet.value.ub();
        independent[i]=constant||(literal(n.op)?n.op!=Op::Coordinate||n.coordinate!=1:
            independent[n.a]&&(!binary(n.op)||independent[n.b]));
    }
}
std::optional<SourceIssue> axis_issue(const Workspace& scratch,const std::vector<bool>& independent,
    std::size_t function,const std::string& where){
    const auto& ast=*scratch.prepared->definition;
    const auto root=ast.roots[function];const auto& source=ast.input.functions[function].id;
    if(scratch.values[root].domain!=Domain::Valid)return domain_issue(scratch.values[root],source,where);
    if(!independent[root])return SourceIssue{Domain::Unresolved,{"CYLINDRICAL_SOURCE_AXIS",
        source.value+" has no single-valued proof over the full axis angle family",where}};
    return {};
}
using AxisIssues=std::vector<std::vector<std::optional<SourceIssue>>>;
AxisIssues certify_axis(const CylindricalPureTopology& out,Workspace& scratch,AnalysisWork& work){
    const auto& grid=out.grid;const auto& ast=*scratch.prepared->definition;
    if(grid.axis_segments.empty())return {};
    const auto full_angle=take(cylindrical_radians_with_work(CylindricalTurn(1,1),work));
    charge_record(ast.nodes.size());std::vector<bool> independent(ast.nodes.size());
    charge_record(grid.axis_segments.size());AxisIssues issues;issues.reserve(grid.axis_segments.size());
    for(const auto& axis:grid.axis_segments){
        const auto where=address(grid,"axis",{grid.request.first_cell[0],grid.request.first_cell[1],axis.axial_index});
        const auto z=outward(grid.axial_edges[axis.axial_cell],grid.axial_edges[axis.axial_cell+1]);
        axis_constants(scratch,z,full_angle,independent);
        charge_record(out.active_sources.size());auto& row=issues.emplace_back();
        row.reserve(out.active_sources.size());
        for(const auto i:out.active_sources){charge_node();row.push_back(axis_issue(scratch,independent,i,where));}
    }
    return issues;
}
void certify_seam(CylindricalPureTopology& out){
    const auto& ast=*out.prepared->definition;
    const auto periods=period_proof(*out.prepared);
    charge_record(ast.roots.size());out.periodic_sources.resize(ast.roots.size(),false);
    for(const auto i:out.active_sources){
        charge_node();out.periodic_sources[i]=periods[ast.roots[i]].winding==Winding(0);
    }
}
std::optional<Diagnostic> fragments(CylindricalPureTopology& out,Workspace& scratch,const AxisIssues& axis,AnalysisWork& work){
    const auto& ast=*scratch.prepared->definition;
    charge_record(out.active_sources.size());std::vector<SourceEvidence> evidence;
    evidence.reserve(out.active_sources.size());
    for(std::size_t c=0;c<out.grid.cells.size();++c){
        charge_node();
        const auto& cell=out.grid.cells[c];const auto where=address(out.grid,"cell",cell.key.index);
        evaluate(scratch,take(cylindrical_cell_box_with_work(out.grid,c,ast.input.coordinates,work)));
        evidence.clear();
        for(std::size_t j=0;j<out.active_sources.size();++j){
            charge_node();const auto i=out.active_sources[j];
            const auto& source=ast.input.functions[i].id;const auto& jet=scratch.values[ast.roots[i]];
            const bool seam=!out.periodic_sources.empty()&&(cell.offset[1]==0||cell.offset[1]+1==out.grid.shape[1]);
            std::optional<SourceIssue> issue;
            if(cell.axis_segment&&!axis.empty())issue=axis[*cell.axis_segment][j];
            if(!issue&&jet.domain!=Domain::Valid)issue=domain_issue(jet,source,where);
            if(!issue&&seam&&!out.periodic_sources[i]){
                auto seam_index=cell.key.index;seam_index[1]=out.grid.request.first_cell[1];
                issue=periodic_issue(source,address(out.grid,"periodic seam",seam_index));
            }
            // Original AND/OR evaluation decides whether the failed source
            // affects this material, while point queries retain its own failure.
            if(issue){charge_record();evidence.push_back({source,Sign::Unresolved,issue->domain,{std::move(issue->diagnostic)}});}
            else evidence.push_back({source,original_sign(jet.value),Domain::Valid,{}});
        }
        auto ruling=take(interpret_with_work(out.definition,evidence,work));
        if(!ruling.complete)raise(ruling.query.diagnostics.front());
        const auto& material=ruling.query;
        if(material.state!=MaterialState::Interior||!material.material||material.confirmed_regions.size()!=1){
            if(!material.diagnostics.empty()){
                const auto& why=material.diagnostics.front();
                if(material.state==MaterialState::IllegalQuery)raise(why);
                if(material.state!=MaterialState::InsufficientEvidence&&material.state!=MaterialState::BoundaryCandidate)
                    fail(why.code,why.message,where+"/"+why.location);
                return Diagnostic{why.code,why.message,where+"/"+why.location};
            }
            for(const auto& original:evidence){
                charge_node();
                if(!original.diagnostics.empty()&&std::find(material.unresolved_sources.begin(),
                    material.unresolved_sources.end(),original.source)!=material.unresolved_sources.end())
                    return original.diagnostics.front();
            }
            return Diagnostic{"CYLINDRICAL_CUT_UNRESOLVED","original material is not uniquely certified over the closed sector",where};
        }
        charge_record(4+material.material->value.size()+material.confirmed_regions.front().value.size());
        out.fragments.push_back({c,*material.material,material.confirmed_regions.front(),c});
    }
    return std::nullopt;
}
std::size_t representative(std::vector<CylindricalPureFragment>& fragments,std::size_t i){
    while(fragments[i].component!=i){
        charge_node();const auto parent=fragments[i].component;
        fragments[i].component=fragments[parent].component;i=fragments[i].component;
    }
    return i;
}
}
void connect_cylindrical_cells(CylindricalPureTopology& out){
    for(std::size_t f=0;f<out.grid.faces.size();++f){
        charge_node();const auto& src=out.grid.faces[f];
        if(src.occurrences[0]&&src.occurrences[1]){
            const auto left=src.occurrences[0]->cell,right=src.occurrences[1]->cell;
            if(out.fragments[left].material!=out.fragments[right].material){
                if(!(out.aligned&&out.aligned->interfaces.at(f))&&
                   !(out.angular&&out.angular->faces.at(f).source))
                    fail("CYLINDRICAL_PURE_INCIDENCE","strict adjacent cells disagree on their common physical face",src.key.grid);
            }else{
                const auto a=representative(out.fragments,left),b=representative(out.fragments,right);
                if(a!=b)out.fragments[std::max(a,b)].component=std::min(a,b);
            }
        }
        charge_record(2);out.faces.push_back({f,src.occurrences});
    }
    for(std::size_t i=0;i<out.fragments.size();++i){
        charge_node();const auto root=representative(out.fragments,i);
        out.fragments[i].component=root;out.component_count+=i==root;
    }
}

Result<std::shared_ptr<const CylindricalPureTopology>> build_cylindrical_partition_with_work(
    const CheckedDefinition& definition,const CylindricalGridRequest& request,
    std::optional<std::size_t> angular_limit,AnalysisWork& work){
    try{
        AnalysisScope scope(work);
        if(work.failure)raise(*work.failure);
        (void)remaining_resource(work,AnalysisResource::Nodes);
        CylindricalMpfrEnvironment numeric("cylindrical material");
        auto grid=take(build_cylindrical_grid_with_work(request,work));
        auto required=take(rule_sources_with_work(definition,work));
        if(!required.complete)raise(required.diagnostics.front());
        auto original=std::make_shared<CheckedDefinition>(definition);const auto& ast=SupportAccess::definition(*original);
        charge_record(3*ast.nodes.size());
        auto prepared=numerical(std::shared_ptr<const Definition>(std::move(original),&ast));
        CylindricalPureTopology out{definition,std::move(grid),std::move(prepared),{},{},{},{},0};
        charge_record(required.sources.size());out.active_sources.reserve(required.sources.size());
        for(const auto& source:required.sources){charge_node();out.active_sources.push_back(ast.functions.at(source.value));}
        Workspace scratch(out.prepared);
        AxisIssues axis;
        if(cylindrical_coordinates(ast.input.coordinates)){axis=certify_axis(out,scratch,work);certify_seam(out);}
        charge_record(out.grid.cells.size());charge_record(out.grid.faces.size());
        out.fragments.reserve(out.grid.cells.size());out.faces.reserve(out.grid.faces.size());
        if(auto reason=fragments(out,scratch,axis,work)){
            // A closed-cell enclosure was inconclusive. Reuse the exact host
            // and active-source set; no diagnostic-string routing is needed.
            if(angular_limit&&required.sources.size()==2&&!work.failure){
                auto angular=take(build_angular_regions_with_work(std::move(out),*angular_limit,required.sources,work));
                if(angular)return success(std::move(*angular));
            }
            raise(*reason);
        }
        connect_cylindrical_cells(out);
        return success(std::make_shared<const CylindricalPureTopology>(std::move(out)));
    }catch(const Failure& e){return failure<std::shared_ptr<const CylindricalPureTopology>>(e);}
}

Result<std::shared_ptr<const CylindricalPureTopology>> build_cylindrical_pure_with_work(
    const CheckedDefinition& def,const CylindricalGridRequest& request,AnalysisWork& work){
    return build_cylindrical_partition_with_work(def,request,std::nullopt,work);
}

namespace {
struct AlignedLabel {MaterialId material;RegionTag region;};
AlignedLabel aligned_label(const CheckedDefinition& definition,const SourceId& source,Sign sign,AnalysisWork& work){
    const auto result=take(interpret_with_work(definition,{{source,sign,Domain::Valid,{}}},work));
    if(result.complete&&result.query.state==MaterialState::Interior&&result.query.material&&result.query.confirmed_regions.size()==1){
        const auto& region=result.query.confirmed_regions.front();
        charge_record(1+result.query.material->value.size()+region.value.size());
        return {*result.query.material,region};
    }
    if(!result.query.diagnostics.empty())raise(result.query.diagnostics.front());
    fail("CYLINDRICAL_ALIGNED_RULE","the actual original sign does not assign one material and region",source.value);
}
const std::vector<Rational>& axis_edges(const CylindricalGrid& grid,CylindricalAxis axis){
    return axis==CylindricalAxis::Radial?grid.radial_edges:grid.axial_edges;
}
Rational law_parameter(const Rational& point,const CylindricalAlignedLaw& law){
    return law.variable==CylindricalAlignedVariable::RadiusSquared?point*point:point;
}
bool positive_interval(const CylindricalAlignedLaw& law,const Rational& zero,
    const std::vector<Rational>& axis,std::size_t cell){
    charge_comparison();
    const Rational center=(axis[cell]+axis[cell+1])/2;
    return (law_parameter(center,law)>zero)==(law.slope>0);
}
std::size_t host_cell_index(const CylindricalGrid& grid,const std::array<std::size_t,3>& index){
    return (index[0]*grid.shape[1]+index[1])*grid.shape[2]+index[2];
}
}

Result<std::optional<std::shared_ptr<const CylindricalPureTopology>>> build_cylindrical_aligned_with_work(
    const CheckedDefinition& definition,const CylindricalGridRequest& request,std::size_t maximum_fragments,AnalysisWork& work){
    using Output=std::optional<std::shared_ptr<const CylindricalPureTopology>>;
    try{
        AnalysisScope scope(work);
        if(work.failure)raise(*work.failure);
        CylindricalMpfrEnvironment numeric("cylindrical aligned support");
        const auto required=take(rule_sources_with_work(definition,work));
        if(!required.complete)raise(required.diagnostics.front());
        if(required.sources.size()!=1)return success(Output{});
        auto law=take(cylindrical_aligned_law_with_work(definition,required.sources.front(),work));
        if(!law)return success(Output{});
        auto host=take(build_cylindrical_grid_with_work(request,work));
        const auto axis=law->axis();
        const auto dimension=static_cast<unsigned>(axis);
        const Rational zero=-law->intercept/law->slope;
        charge_record(host.radial_edges.size()+host.axial_edges.size()+1);
        auto radii=host.radial_edges;
        auto heights=host.axial_edges;
        auto& knots=axis==CylindricalAxis::Radial?radii:heights;
        charge_comparison();charge_comparison();
        if(law_parameter(knots.front(),*law)<zero&&zero<law_parameter(knots.back(),*law)){
            auto cut=law->variable==CylindricalAlignedVariable::RadiusSquared?cylindrical_exact_sqrt(zero):std::optional<Rational>{zero};
            if(!cut){
                auto parent=std::upper_bound(knots.begin(),knots.end(),zero,[](const auto& x,const auto& r){charge_comparison();return x<r*r;});
                const auto offset=static_cast<std::int64_t>(parent-knots.begin()-1);
                fail("CYLINDRICAL_ALIGNED_RADIUS_EXACT","the positive radial zero in this physical ring has no exact rational radius",
                    request.id+"/"+request.version+"/radial/"+std::to_string(request.first_cell[0]+offset)+"/"+law->source.value);
            }
            auto next=std::lower_bound(knots.begin(),knots.end(),*cut,[](const auto& a,const auto& b){charge_comparison();return a<b;});
            if(*next!=*cut){charge_record();knots.insert(next,std::move(*cut));}
        }
        // No external lattice name, version, or index is synthesized for the
        // public graph. The refined offset lattice is private support only.
        CylindricalGridRequest private_grid{request.id,request.version,request.layer,{},{},
            request.sectors,{},maximum_fragments,request.maximum_faces,request.maximum_incidences,request.maximum_axis_segments};
        auto native=take(build_cylindrical_support_grid_with_work(private_grid,radii,heights,work));
        auto original=std::make_shared<CheckedDefinition>(definition);
        const auto& ast=SupportAccess::definition(*original);
        charge_record(3*ast.nodes.size()+ast.roots.size()+1);
        auto prepared=numerical(std::shared_ptr<const Definition>(std::move(original),&ast));
        CylindricalPureTopology out{definition,std::move(native),std::move(prepared),{ast.functions.at(law->source.value)},
            std::vector<bool>(ast.roots.size(),true),{},{},0};
        // The owner is mutable only while the exact support graph is being bound.
        charge_record(2);
        auto aligned=std::make_shared<CylindricalAlignedSupport>(CylindricalAlignedSupport{*law,std::move(host),{},{},{},
            axis==CylindricalAxis::Radial&&zero==0&&radii.front()==0});
        out.aligned=aligned;
        const auto& edges=axis_edges(out.grid,axis);
        const auto& original_axis=axis_edges(aligned->host,axis);
        charge_record(edges.size());
        std::vector<std::size_t> parent_offset(edges.size()-1);
        for(std::size_t k=0;k<parent_offset.size();++k){
            charge_node();
            const auto next=std::upper_bound(original_axis.begin(),original_axis.end(),edges[k],
                [](const auto& a,const auto& b){charge_comparison();return a<b;});
            const auto owner=static_cast<std::size_t>(next-original_axis.begin()-1);
            if(owner>=original_axis.size()-1||edges[k+1]>original_axis[owner+1])
                fail("CYLINDRICAL_ALIGNED_PARENT","private support interval is not contained by one actual host cell",request.id);
            parent_offset[k]=owner;
        }
        std::array<std::optional<AlignedLabel>,2> labels;
        charge_record(2*out.grid.cells.size()+3*out.grid.faces.size());
        std::vector<bool> positive;
        positive.reserve(out.grid.cells.size());
        for(std::size_t i=0;i<out.grid.cells.size();++i){
            charge_node();
            auto offset=out.grid.cells[i].offset;
            const auto sign=positive_interval(*law,zero,edges,offset[dimension]);
            positive.push_back(sign);
            if(!labels[sign])labels[sign]=aligned_label(definition,law->source,sign?Sign::Positive:Sign::Negative,work);
            const auto& label=*labels[sign];
            charge_record(4+label.material.value.size()+label.region.value.size());
            out.fragments.push_back({i,label.material,label.region,i});
            offset[dimension]=parent_offset[offset[dimension]];
            aligned->host_cells.push_back(host_cell_index(aligned->host,offset));
        }
        if(labels[0]&&labels[1]&&labels[0]->material==labels[1]->material)
            fail("CYLINDRICAL_ALIGNED_RULE","an exact cut with the same material on both sides needs a material quotient",law->source.value);
        for(const auto& face:out.grid.faces){
            charge_node();
            const auto negative=face.occurrences[0];
            const auto positive_side=face.occurrences[1];
            const bool interface=negative&&positive_side&&positive[negative->cell]!=positive[positive_side->cell];
            const auto direction=static_cast<unsigned>(face.key.axis);
            const bool inserted=direction==dimension&&!std::binary_search(original_axis.begin(),original_axis.end(),edges[face.knot],
                [](const auto& a,const auto& b){charge_comparison();return a<b;});
            if((interface&&(direction!=dimension||law_parameter(edges[face.knot],*law)!=zero))||(inserted&&!interface))
                fail("CYLINDRICAL_ALIGNED_INCIDENCE","private support is not an actual two-sided original zero face",request.id);
            aligned->interfaces.push_back(interface);
            std::optional<std::size_t> host_face;
            if(!inserted){
                const auto side=negative?0u:1u;
                const auto cell=aligned->host_cells[face.occurrences[side]->cell];
                host_face=aligned->host.cells[cell].faces[2*direction+(side==0?1:0)];
                if(!host_face)fail("CYLINDRICAL_ALIGNED_PARENT","background support lacks its actual host face",request.id);
            }
            aligned->host_faces.push_back(host_face);
        }
        connect_cylindrical_cells(out);
        return success(Output{std::make_shared<const CylindricalPureTopology>(std::move(out))});
    }catch(const Failure& e){return failure<Output>(e);}
}

namespace {
const Rational& query_height(const CylindricalPoint& point){return point.height;}
const Rational& query_height(const CylindricalPointAddress& point){return point.height();}
bool query_axis(const CylindricalPoint& point){return point.radius==0;}
bool query_axis(const CylindricalPointAddress& point){return point.axis();}
bool query_seam(const CylindricalPoint& point){return point.turn.periodic().numerator()==0;}
bool query_seam(const CylindricalPointAddress& point){return point.seam();}
bool radius_in_scope(const CylindricalPoint& p,const Rational& lo,const Rational& hi){
    return lo<=p.radius&&p.radius<=hi;
}
bool radius_in_scope(const CylindricalPointAddress& p,const Rational& lo,const Rational& hi){
    return lo*lo<=p.radius_squared&&p.radius_squared<=hi*hi;
}
template<class Point>
Result<FunctionRange> source_query(const CylindricalPureTopology& topology,const SourceId& source,const Point& point,AnalysisWork& work){
    try{
        AnalysisScope scope(work);
        if(work.failure)raise(*work.failure);
        (void)remaining_resource(work,AnalysisResource::Nodes);
        CylindricalMpfrEnvironment numeric("cylindrical source");
        const auto& ast=*topology.prepared->definition;const auto& grid=topology.grid;
        const auto selected=ast.functions.find(source.value);
        const auto active=selected!=ast.functions.end()&&std::any_of(topology.active_sources.begin(),
            topology.active_sources.end(),[&](std::size_t i){charge_node();return i==selected->second;});
        if(!active)fail("CYLINDRICAL_SOURCE_SCOPE","source has no material scope in this cylindrical topology",source.value);
        charge_comparison();charge_comparison();
        if(!radius_in_scope(point,grid.radial_edges.front(),grid.radial_edges.back())||
            query_height(point)<grid.axial_edges.front()||query_height(point)>grid.axial_edges.back())
            fail("CYLINDRICAL_SOURCE_SCOPE","physical point lies outside the certified cylindrical grid",source.value);
        Workspace scratch(topology.prepared);
        auto original_box=take(cylindrical_source_point_box_with_work(point,ast.input.coordinates,work));
        const auto selected_index=selected->second,root=ast.roots[selected_index];
        std::optional<SourceIssue> issue;
        if(cylindrical_coordinates(ast.input.coordinates)&&query_axis(point)){
            const auto full_angle=take(cylindrical_radians_with_work(CylindricalTurn(1,1),work));
            charge_record(ast.nodes.size());std::vector<bool> independent(ast.nodes.size());
            axis_constants(scratch,original_box[2],full_angle,independent);
            issue=axis_issue(scratch,independent,selected_index,grid.request.id+"/"+grid.request.version+"/axis");
            // Every query of this physical point uses the same known chart
            // representative. It may establish a definite original pole even
            // if the enclosing full family could only say the domain is uncertain.
            original_box[1]={0,0};
        }
        evaluate(scratch,original_box);
        const auto& jet=scratch.values[root];
        charge_record(jet.diagnostics.size());
        auto range=scratch.range(selected_index);
        if(!issue&&cylindrical_coordinates(ast.input.coordinates)&&!query_axis(point)&&query_seam(point)&&
            !topology.periodic_sources[selected_index]&&range.domain==Domain::Valid)
            issue=periodic_issue(source,grid.request.id+"/"+grid.request.version+"/periodic seam");
        if(issue){
            if(jet.domain==Domain::Invalid&&issue->domain!=Domain::Invalid)
                issue=domain_issue(jet,source,issue->diagnostic.location+"/theta=0");
            charge_record();
            range={};range.source=source;range.domain=issue->domain;
            range.diagnostics.push_back(std::move(issue->diagnostic));
        }
        return success(std::move(range));
    }catch(const Failure& e){return failure<FunctionRange>(e);}
}
}
Result<FunctionRange> cylindrical_pure_source_with_work(
    const CylindricalPureTopology& topology,const SourceId& source,const CylindricalPoint& point,AnalysisWork& work){
    return source_query(topology,source,point,work);
}
Result<FunctionRange> cylindrical_pure_source_with_work(
    const CylindricalPureTopology& topology,const SourceId& source,const CylindricalPointAddress& point,AnalysisWork& work){
    return source_query(topology,source,point,work);
}
}

// 2026-12-02 17:34 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 17:38 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 17:42 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 17:50 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 17:55 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 20:35 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 23:14 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-03 12:46 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 00:44 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 00:55 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 01:00 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 01:03 +0800 | Kunpeng Zhong | edit (Codex-assisted)
