// SPDX-License-Identifier: GPL-3.0-only
#include "boundary_complex_detail.hpp"
#include "physical_joint_detail.hpp"
#include <algorithm>
#include <tuple>
namespace algoplasma::geometry::implicit::detail {
namespace {
std::size_t remaining(std::size_t limit,std::size_t used) {
    return used>=limit?0:limit-used;
}
bool same_analysis(const ScalarAnalysisRef& a,const ScalarAnalysisRef& b) {
    return *a.key().definition==*b.key().definition &&
        a.key().geometry_version==b.key().geometry_version && a.key().address==b.key().address;
}
bool exact(const RootSupport& root) {
    const auto& data=SupportAccess::get(root);
    return !data.rational.empty() || !data.coefficients.empty();
}
std::optional<RestrictedSource> exact_zero(const ScalarRootRef& root,const Rational& q) {
    const auto& data=SupportAccess::get(root.support());
    if(!data.source) return std::nullopt;
    auto source=SupportAccess::source(*data.source);
    auto value=point_structure(source,text(q));
    if(!value) return std::nullopt;
    LineConsumption used;
    if(sign_at(*value,text(q),used,0)!=Sign::Zero) return std::nullopt;
    return value;
}
struct ScopedRootAllowance {
    AnalysisWork& work;
    LineBudget previous;
    ScopedRootAllowance(AnalysisWork& w,const RootWorkState& state):work(w),previous(w.budget.line) {
        work.budget.line.maximum_evaluations=remaining(previous.maximum_evaluations,state.evaluations);
        work.budget.line.maximum_refinement_steps=remaining(previous.maximum_refinement_steps,state.refinements);
    }
    ~ScopedRootAllowance(){work.budget.line=previous;}
};
// Neighboring product rectangles can use different interior fibers for
// the same trace. Compose two complete zero-set maps through a real grid
// edge. No point, proximity or extrapolation is an equality certificate.
std::optional<ScalarAnalysisRef> shared_edge(const ComparisonGeometry& geometry,
        const ScalarAnalysisRef& a,const ScalarAnalysisRef& b){
    if(a.sources().size()!=1||a.partition().completeness()!=LineCompleteness::Complete||
       b.partition().completeness()!=LineCompleteness::Complete||
       a.binding().axis!=b.binding().axis||a.exact_lower()!=b.exact_lower()||
       a.exact_upper()!=b.exact_upper()||a.sources()!=b.sources()||
       *a.key().definition!=*b.key().definition||a.key().geometry_version!=b.key().geometry_version)return {};
    const auto first=geometry.factors.find(a.key().address),second=geometry.factors.find(b.key().address);
    if(first==geometry.factors.end()||second==geometry.factors.end())return {};
    for(const auto& x:first->second)for(const auto& y:second->second){
        charge_node();
        const auto& u=x.owner.request();
        const auto& v=y.owner.request();
        const auto& p=x.owner.planes().at(x.plane).spec;
        const auto& q=y.owner.planes().at(y.plane).spec;
        if(p.source!=q.source||!same_coordinate(p.fixed,q.fixed)||
           u.axes[1-x.axis]!=v.axes[1-y.axis])continue;
        const int i=1-x.axis,j=1-y.axis;
        const std::string* common=nullptr;
        if(same_coordinate(u.upper[i],v.lower[j]))common=&u.upper[i];
        else if(same_coordinate(u.lower[i],v.upper[j]))common=&u.lower[i];
        if(!common)continue;
        // This key only looks up an existing edge. The preparation already
        // checked every registered edge against the caller's smaller caps.
        charge_record(2);
        auto request=a.partition().request();
        request.binding.fixed[u.axes[i]]=*common;
        const auto address=scalar_address(request,65536,4096);
        const auto edge=geometry.edges.find(address);
        if(edge!=geometry.edges.end()&&address!=a.key().address&&address!=b.key().address&&
           edge->second.analysis.partition().zero_spans().empty())return edge->second.analysis;
    }
    return {};
}
bool aligned(const ScalarAnalysisRef& a,const ScalarAnalysisRef& b) {
    if(a.binding().axis!=b.binding().axis || a.exact_lower()!=b.exact_lower() || a.exact_upper()!=b.exact_upper()) return false;
    const auto& x=a.partition().roots();
    const auto& y=b.partition().roots();
    if(x.size()!=y.size()) fail("COMPLEX_ZERO_SET_INVARIANT","proved equivalent zero sets have different complete root counts","zero set");
    for(std::size_t i=0;i<x.size();++i) {
        if(x[i].request_lower!=y[i].request_lower || x[i].request_upper!=y[i].request_upper)
            fail("COMPLEX_ZERO_SET_INVARIANT","equivalent full ranges disagree at a request endpoint","zero set");
    }
    return true;
}
}
bool RootKey::operator<(const RootKey& b) const {
    const auto& akey=analysis.key();
    const auto& bkey=b.analysis.key();
    return std::tie(*akey.definition,akey.geometry_version,akey.address,ordinal)<
           std::tie(*bkey.definition,bkey.geometry_version,bkey.address,b.ordinal);
}
std::string checked_key(const std::vector<std::string>& parts,std::size_t maximum) {
    std::string result;
    for(const auto& part:parts) {
        auto length=std::to_string(part.size());
        auto room=maximum-result.size();
        if(length.size()+1>room || part.size()>room-length.size()-1)
            fail("COMPLEX_KEY_BUDGET","stable descriptor exceeds its character limit before append","identity");
        result+=length;
        result+=':';
        result+=part;
    }
    return result;
}
std::string coordinate_key(const BoundaryCoordinate& c) {
    if(auto q=c.rational()) return checked_key({"rational",*q});
    if(auto joint=c.joint())return joint_origin_description(joint->point,joint->physical_axis);
    const auto& r=*c.root();
    return checked_key({"root",r.analysis().key().geometry_version,r.analysis().key().address,std::to_string(r.ordinal())});
}
std::string carrier_key(const BoundaryCarrier& carrier) {
    if(auto f=std::get_if<GridFaceKey>(&carrier)) return face_address(*f);
    if(auto e=std::get_if<GridEdgeKey>(&carrier)) return edge_address(*e);
    const auto& v=std::get<GridVertexKey>(carrier);
    return checked_key({"vertex",v.grid,v.version,std::to_string(v.layer.ml),std::to_string(v.layer.mg),
        std::to_string(v.index[0]),std::to_string(v.index[1]),std::to_string(v.index[2])});
}
std::string point_origin_key(const BoundaryPointRef& p) {
    const auto& e=p.evidence();
    std::vector<std::string> parts{carrier_key(p.carrier()),p.face().key(),std::to_string(static_cast<int>(e.kind))};
    if(e.stratum) parts.push_back(std::to_string(*e.stratum));
    if(e.ordinary_point) parts.push_back(std::to_string(*e.ordinary_point));
    if(e.area_boundary) {
        parts.push_back(std::to_string(static_cast<int>(e.area_boundary->kind())));
        parts.push_back(std::to_string(e.area_boundary->entity()));
    }
    if(e.rectangle) parts.push_back("rectangle:"+std::to_string(e.rectangle->id));
    if(e.rectangle_vertex) parts.push_back("rectangle-vertex:"+std::to_string(*e.rectangle_vertex));
    if(e.line_endpoint) parts.push_back("line-end:"+std::to_string(static_cast<int>(e.line_endpoint->kind))+":"+std::to_string(e.line_endpoint->root));
    if(e.endpoint_trace) parts.push_back(e.endpoint_trace->value);
    for(const auto& branch:e.branches) parts.push_back("branch:"+std::to_string(branch.curve)+":"+std::to_string(branch.parameter_upper));
    for(const auto& c:p.coordinates()) parts.push_back(coordinate_key(c));
    return checked_key(parts);
}
std::string atom_origin_key(const BoundaryAtomRef& a) {
    return checked_key({a.face().key(),std::to_string(a.original_boundary()),std::to_string(a.dimension()),carrier_key(a.carrier())});
}
ScalarRootRef actual_root(const ScalarAnalysisRef& a,std::size_t ordinal) {
    const auto& p=a.partition();
    if(p.completeness()!=LineCompleteness::Complete || ordinal>=p.roots().size() ||
       p.roots()[ordinal].id!=ordinal || !p.roots()[ordinal].support.uniqueness_scope().certified)
        fail("COMPLEX_ROOT_ADDRESS","root must resolve an actual complete original ordinal and source scope","root");
    return BoundaryAccess::root(BoundaryAccess::owned(a),ordinal);
}
ComparisonGeometry comparison_geometry(const BoundaryPreparation& p,AnalysisWork&) {
    ComparisonGeometry result;
    if(p.analyses().empty()) fail("COMPLEX_ANALYSES","complete physical grid has no original edge analyses","comparison geometry");
    result.definition=p.analyses().front().key().definition;
    result.geometry_version=p.request().faces.geometry_version;
    for(const auto& a:p.analyses()) {
        charge_record();
        result.analyses.emplace(a.key().address,a);
    }
    for(const auto& e:p.edges()) {
        charge_record();
        result.edges.emplace(e.analysis.key().address,e);
    }
    const auto& definition=FacesAccess::get(p.assembly()).input->definition;
    std::set<std::string> seen;
    for(const auto& point:p.points()) for(const auto& t:point.evidence().transports) {
        if(t.axis<0||t.axis>1)fail("COMPLEX_FIBER_ADDRESS","transport axis must name an actual plane axis","comparison geometry");
        const auto& request=t.owner.request();
        const auto& plane=t.owner.planes().at(t.plane);
        const auto& axis=t.owner.axes().at(t.axis);
        if(!axis.overlay||t.analysis!=plane.analysis||!plane.fibers[t.axis]||!(*plane.fibers[t.axis]==t.fiber_trace)||
           t.lower!=request.lower||t.upper!=request.upper)
            fail("COMPLEX_FIBER_ADDRESS","transport must retain its original finite plane, axis and declared fiber","comparison geometry");
        const auto& traces=axis.overlay->traces();
        if(std::none_of(traces.begin(),traces.end(),[&](const auto& trace){
            charge_node();
            return trace.spec.key==t.fiber_trace&&trace.analysis==t.fiber_analysis;
        }))fail("COMPLEX_FIBER_ADDRESS","transport must retain the actual original trace-to-analysis relation","comparison geometry");
        const auto& line=axis.overlay->analyses().at(t.fiber_analysis);
        auto address=scalar_address(line.request(),p.request().maximum_address_characters,p.request().maximum_coordinate_bits);
        auto transported=line.request();transported.binding=t.original_fiber;transported.sources={plane.spec.source};
        if(scalar_address(transported,p.request().maximum_address_characters,p.request().maximum_coordinate_bits)!=address)
            fail("COMPLEX_FIBER_ADDRESS","transport binding must equal its original scalar analysis on the closed fiber","comparison geometry");
        auto found=result.analyses.find(address);
        if(found==result.analyses.end()) fail("COMPLEX_FIBER_ADDRESS","transport fiber has no actual I analysis owner","comparison geometry");
        auto plane_key=plane_identity(definition,request,plane.spec);
        auto key=checked_key({plane_key,std::to_string(t.axis),address});
        if(seen.count(key)) continue;
        charge_record(3);
        seen.insert(key);
        auto list=result.factors.find(address);
        if(list==result.factors.end()) list=result.factors.emplace(address,std::vector<FactorEvidence>{}).first;
        list->second.push_back({t.owner,t.plane,t.analysis,t.axis,t.fiber_trace,t.fiber_analysis,found->second,std::move(plane_key)});
    }
    return result;
}
RootEquivalence::RootEquivalence(const ComparisonGeometry& geometry,AnalysisWork& work,std::size_t proofs,std::size_t* shared)
    :geometry_(geometry),work_(work),maximum_proofs_(proofs),shared_proofs_(shared) {}
RootWorkState& RootEquivalence::state(const ScalarRootRef& root) {
    RootKey key{root.analysis(),root.ordinal()};
    auto found=states_.find(key);
    if(found!=states_.end()) return found->second;
    charge_record();
    RootWorkState data;
    data.location=root.analysis().partition().roots().at(root.ordinal()).location;
    const auto& scope=root.support().uniqueness_scope();
    auto lo=std::max(Rational(data.location->lower),Rational(scope.lower));
    auto hi=std::min(Rational(data.location->upper),Rational(scope.upper));
    if(lo>hi) fail("COMPLEX_ROOT_SCOPE","original reliable position and certified scope are disjoint","root work");
    data.location->lower=text(lo);
    data.location->upper=text(hi);
    data.location->enclosure=outward(lo,hi);
    return states_.emplace(std::move(key),std::move(data)).first->second;
}
std::optional<RootLocation> RootEquivalence::locate(const ScalarRootRef& root,const std::string& width) {
    auto requested=affine_coordinate(width,4096);
    if(requested<=0) fail("ROOT_WIDTH","maximum width must be positive","complex root");
    auto& data=state(root);
    if(Rational(data.location->upper)-Rational(data.location->lower)<=requested) {
        charge_location();
        auto cached=*data.location;
        cached.target_reached=true;
        cached.steps=0;
        cached.evaluations=0;
        cached.diagnostics.clear();
        return cached;
    }
    const auto before=work_.used;
    Result<ScalarRootLocation> result;
    {
        // The same parent ledger remains active; only this root's remaining
        // child allowances are scoped and restored, including exceptional exits.
        ScopedRootAllowance allowance(work_,data);
        result=scalar_root_locate_with_work(root,width,work_);
    }
    data.evaluations+=work_.used.evaluations-before.evaluations;
    data.refinements+=work_.used.refinement_steps-before.refinement_steps;
    rethrow_numeric_environment_failure(result.diagnostics);
    if(!result) fail(result.diagnostics.front().code,result.diagnostics.front().message,"complex root");
    rethrow_numeric_environment_failure(result.value->diagnostics);
    if(!result.value->location) return data.location;
    auto next=*result.value->location;
    auto lo=std::max(Rational(data.location->lower),Rational(next.lower));
    auto hi=std::min(Rational(data.location->upper),Rational(next.upper));
    if(lo>hi) fail("COMPLEX_ROOT_SCOPE","repeated original root positions disagree","root work");
    next.lower=text(lo);
    next.upper=text(hi);
    next.enclosure=outward(lo,hi);
    next.target_reached=hi-lo<=requested;
    next.diagnostics=result.value->diagnostics;
    data.location=std::move(next);
    return data.location;
}
std::optional<std::size_t> RootEquivalence::equivalent(const ScalarAnalysisRef& a,const ScalarAnalysisRef& b) {
    if(*a.key().definition!=*b.key().definition || a.key().geometry_version!=b.key().geometry_version) return std::nullopt;
    if(a.binding().axis!=b.binding().axis || a.exact_lower()!=b.exact_lower() || a.exact_upper()!=b.exact_upper()) return std::nullopt;
    auto pair=std::minmax(a.key().address,b.key().address);
    auto cache_key=std::make_pair(pair.first,pair.second);
    auto cached=certificate_cache_.find(cache_key);
    if(cached!=certificate_cache_.end()) return cached->second;
    std::optional<ZeroSetCertificate> proof;
    auto first=geometry_.factors.find(a.key().address);
    auto second=geometry_.factors.find(b.key().address);
    if(first!=geometry_.factors.end() && second!=geometry_.factors.end()) {
        for(const auto& x:first->second) for(const auto& y:second->second) {
            if(x.plane_key!=y.plane_key || x.owner.request().axes[x.axis]!=y.owner.request().axes[y.axis]) continue;
            ZeroSetCertificate p;
            p.basis=ZeroSetBasis::SamePlaneFibers;
            p.first=a;p.second=b;
            p.first_plane_owner=x.owner;p.first_plane=x.plane;
            p.second_plane_owner=y.owner;p.second_plane=y.plane;
            proof=std::move(p);
            break;
        }
    }
    auto edge_proof=[&](const std::vector<FactorEvidence>& factors,const CanonicalEdgeAnalysis& edge,bool reverse) {
        for(const auto& f:factors) {
            const auto& request=f.owner.request();
            const auto& plane=f.owner.planes().at(f.plane).spec;
            const auto& line=edge.analysis;
            auto normal=3-request.axes[0]-request.axes[1];
            int other=1-f.axis;
            if(line.sources()!=f.fiber.sources() || line.binding().axis!=request.axes[f.axis] ||
               !same_coordinate(line.binding().fixed[normal],plane.fixed)) continue;
            auto value=original_rational(line.binding().fixed[request.axes[other]],4096);
            if(value<original_rational(request.lower[other],4096) || value>original_rational(request.upper[other],4096)) continue;
            if(!line.partition().zero_spans().empty()) continue;
            std::optional<std::size_t> nonzero;
            for(std::size_t i=0;i<line.partition().open_intervals().size();++i) {
                const auto& signs=line.partition().open_intervals()[i].signs;
                if(!signs.empty() && (signs.front().sign==Sign::Negative || signs.front().sign==Sign::Positive)) {nonzero=i;break;}
            }
            if(!nonzero) continue;
            // An original nonzero edge interval proves that the fixed other
            // factor is nonzero. A whole-zero edge can never enter this branch.
            ZeroSetCertificate p;
            p.basis=ZeroSetBasis::PlaneFiberEdge;
            p.first=a;p.second=b;p.edge=edge;p.nonzero_edge_interval=nonzero;
            if(reverse) {p.second_plane_owner=f.owner;p.second_plane=f.plane;}
            else {p.first_plane_owner=f.owner;p.first_plane=f.plane;}
            return std::optional<ZeroSetCertificate>(std::move(p));
        }
        return std::optional<ZeroSetCertificate>{};
    };
    if(!proof && first!=geometry_.factors.end()) {
        auto edge=geometry_.edges.find(b.key().address);
        if(edge!=geometry_.edges.end()) proof=edge_proof(first->second,edge->second,false);
    }
    if(!proof && second!=geometry_.factors.end()) {
        auto edge=geometry_.edges.find(a.key().address);
        if(edge!=geometry_.edges.end()) proof=edge_proof(second->second,edge->second,true);
    }
    if(!proof) return std::nullopt;
    if(!aligned(a,b)) return std::nullopt;
    if((shared_proofs_?*shared_proofs_:certificates_.size())>=maximum_proofs_) fail("COMPLEX_PROOF_BUDGET","zero-set certificates exceed their quota","zero set");
    if(shared_proofs_) ++*shared_proofs_;
    charge_record(2+a.partition().roots().size());
    proof->exact_lower=a.exact_lower();proof->exact_upper=a.exact_upper();
    for(std::size_t i=0;i<a.partition().roots().size();++i) proof->ordinal_map.emplace_back(i,i);
    auto id=certificates_.size();
    certificates_.push_back(std::move(*proof));
    certificate_cache_.emplace(std::move(cache_key),id);
    return id;
}
RootOrder RootEquivalence::compare(const BoundaryCoordinate& a,const BoundaryCoordinate& b,CoordinateProof* output) {
    if(a.joint()||b.joint())return compare_joint_coordinates(a,b,geometry_,*this,work_,output);
    charge_comparison();
    CoordinateProof proof;
    proof.first=a;proof.second=b;
    auto done=[&](RootOrder order,CoordinateProofKind kind) {
        proof.order=order;proof.kind=kind;
        if(output) *output=std::move(proof);
        return order;
    };
    if(a.rational() && b.rational()) {
        Rational x(*a.rational()),y(*b.rational());
        return done(x<y?RootOrder::Less:x>y?RootOrder::Greater:RootOrder::Equal,CoordinateProofKind::Rational);
    }
    if(a.root() && b.root()) {
        auto x=a.root()->analysis(),y=b.root()->analysis();
        if(same_analysis(x,y)) return done(a.root()->ordinal()<b.root()->ordinal()?RootOrder::Less:a.root()->ordinal()>b.root()->ordinal()?RootOrder::Greater:RootOrder::Equal,CoordinateProofKind::OriginalOrdinal);
        if(auto equivalent=RootEquivalence::equivalent(x,y)) {
            if(output) {
                charge_record(1+certificates_.at(*equivalent).ordinal_map.size());
                proof.zero_sets.push_back(certificates_.at(*equivalent));
            }
            return done(a.root()->ordinal()<b.root()->ordinal()?RootOrder::Less:a.root()->ordinal()>b.root()->ordinal()?RootOrder::Greater:RootOrder::Equal,CoordinateProofKind::EquivalentZeroSets);
        }
    }
    bool exact_a=a.rational() || exact(a.root()->support());
    bool exact_b=b.rational() || exact(b.root()->support());
    if(exact_a && exact_b) {
        auto x=a.root()?a.root()->support():rational_root(Rational(*a.rational()),"exact comparison coordinate",{});
        auto y=b.root()?b.root()->support():rational_root(Rational(*b.rational()),"exact comparison coordinate",{});
        auto order=compare_roots(x,y,0);
        rethrow_numeric_environment_failure(order.diagnostics);
        if(!order) fail(order.diagnostics.front().code,order.diagnostics.front().message,"coordinate comparison");
        return done(*order.value,CoordinateProofKind::ExactAlgebraic);
    }
    auto interval=[&](const BoundaryCoordinate& c) {
        if(auto q=c.rational()) return std::make_pair(Rational(*q),Rational(*q));
        auto& s=state(*c.root());
        return std::make_pair(Rational(s.location->lower),Rational(s.location->upper));
    };
    for(std::size_t round=0;round<=work_.budget.line.maximum_refinement_steps;++round) {
        auto x=interval(a),y=interval(b);
        if(x.second<y.first) return done(RootOrder::Less,CoordinateProofKind::SeparatedEnclosures);
        if(y.second<x.first) return done(RootOrder::Greater,CoordinateProofKind::SeparatedEnclosures);
        // Separated original enclosures need no new certificate. Try the
        // composed map once, before spending any refinement allowance.
        if(round==0&&!exact_a&&!exact_b){
            const auto left=a.root()->analysis(),right=b.root()->analysis();
            if(const auto edge=shared_edge(geometry_,left,right)){
                const auto first=equivalent(left,*edge);
                const auto second=first?equivalent(*edge,right):std::nullopt;
                if(first&&second){
                    if(output)for(auto id:{*first,*second}){
                        const auto& cert=certificates_.at(id);
                        charge_record(1+cert.ordinal_map.size());
                        proof.zero_sets.push_back(cert);
                    }
                    return done(a.root()->ordinal()<b.root()->ordinal()?RootOrder::Less:
                        a.root()->ordinal()>b.root()->ordinal()?RootOrder::Greater:RootOrder::Equal,
                        CoordinateProofKind::EquivalentZeroSets);
                }
            }
        }
        if(a.rational() && b.root() && x.first>=y.first && x.first<=y.second) {
            if(auto value=exact_zero(*b.root(),x.first)) {
                if(output) {charge_record();proof.point_values.push_back(*value);}
                return done(RootOrder::Equal,CoordinateProofKind::ExactPoint);
            }
        }
        if(b.rational() && a.root() && y.first>=x.first && y.first<=x.second) {
            if(auto value=exact_zero(*a.root(),y.first)) {
                if(output) {charge_record();proof.point_values.push_back(*value);}
                return done(RootOrder::Equal,CoordinateProofKind::ExactPoint);
            }
        }
        if(round==work_.budget.line.maximum_refinement_steps) break;
        auto width=std::max(x.second-x.first,y.second-y.first)/4;
        if(width<=0) break;
        bool changed=false;
        for(const auto* coordinate:{&a,&b}) if(coordinate->root()) {
            auto before=interval(*coordinate);
            auto next=locate(*coordinate->root(),text(width));
            if(!next) continue;
            rethrow_numeric_environment_failure(next->diagnostics);
            auto after=interval(*coordinate);
            changed|=before!=after;
            if(!next->target_reached) {
                for(const auto& diagnostic:next->diagnostics)
                    if(diagnostic.code.find("_BUDGET")!=std::string::npos) fail(diagnostic.code,diagnostic.message,"coordinate comparison");
            }
        }
        if(!changed) break;
    }
    return done(RootOrder::Unresolved,CoordinateProofKind::SeparatedEnclosures);
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-14 11:35 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-14 11:41 +0800 | Kunpeng Zhong | edit (Codex-assisted)
