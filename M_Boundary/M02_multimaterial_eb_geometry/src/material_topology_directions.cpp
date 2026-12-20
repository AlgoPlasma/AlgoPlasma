// SPDX-License-Identifier: GPL-3.0-only
#include "material_topology_detail.hpp"
#include "backend_failure_detail.hpp"
#include <iterator>
namespace algoplasma::geometry::implicit::detail {
ImplicitFaceDirection material_direction(MaterialGraphBuilder& b,const MaterialFaceGroup& group,const PiecewiseFaceSupportRef& geometry){
    auto& w=b.w();w.record();auto data=std::make_shared<PiecewiseDirectionData>(PiecewiseDirectionData{geometry,{},std::nullopt});ImplicitFaceDirection result;
    if(group.grid_face){data->grid_axis=static_cast<unsigned>(group.grid_face->axis);result.kind=ImplicitDirectionKind::GridAxis;result.axis=group.grid_face->axis;}
    else{
        std::set<std::string> sources;bool all_plus=true;
        for(const auto& piece:geometry.pieces()){bool covered=false;std::set<std::size_t> covered_domains;for(std::size_t i=0;i<piece.source_facts().size();++i){w.node();const auto& fact=piece.source_facts()[i].record();if(!fact.effective)continue;covered=true;w.record();covered_domains.insert(fact.surface_cell);support_internal::require(fact.original_sides.has_value(),"TOPOLOGY_SOURCE_SIDE","effective fact has no actual source-side map");const auto& cell=b.geometry->support.cells().at(fact.surface_cell);PieceSourceDirectionBinding binding;binding.piece=piece.ordinal();binding.source=i;binding.original_source=fact.source;
                for(unsigned source_side=0;source_side<2;++source_side){const auto& side=cell.two_sided->sides.at(fact.original_sides->at(source_side));support_internal::require(side.component.has_value(),"TOPOLOGY_SOURCE_SIDE","internal source side must bind an actual material component");std::optional<unsigned> slot;for(unsigned j=0;j<2;++j){w.comparison();if(group.sides[j]&&support_internal::same_component(*group.sides[j],*side.component))slot=j;}support_internal::require(slot.has_value(),"TOPOLOGY_SOURCE_COMPONENT","source side lies outside actual logical face pair");binding.source_sides[source_side]=*slot;}
                support_internal::require(binding.source_sides[0]!=binding.source_sides[1],"TOPOLOGY_SOURCE_COMPONENT","source negative and positive sides collapsed");binding.source_to_face_sign=binding.source_sides[0]==0?1:-1;all_plus&=binding.source_to_face_sign==1;b.limit(b.source_bindings,b.request.limits.maximum_source_bindings,"TOPOLOGY_SOURCE_BINDING_BUDGET");w.record(2);sources.insert(fact.source.value);data->bindings.push_back(std::move(binding));++b.source_bindings;}
            support_internal::require(covered,"TOPOLOGY_SOURCE_UNREADY","every physical smooth piece requires effective original source coverage");for(const auto& domain:piece.proof_domains()){w.node();support_internal::require(covered_domains.count(domain.surface_cell),"TOPOLOGY_SOURCE_UNREADY","every original finite proof domain requires effective source coverage");}}
        if(sources.size()==1&&all_plus){result.kind=ImplicitDirectionKind::SourceGradient;result.source=SourceId{*sources.begin()};}else result.kind=ImplicitDirectionKind::Piecewise;
    }
    result.piecewise=ImplicitTopologyAccess::direction(std::move(data));return result;
}
ImplicitFaceDirection shared_material_direction(const SharedFaceSupportRef& geometry,const std::array<unsigned,2>& spatial_to_face,bool opening,geometry_internal::Work& w,std::size_t& count,std::size_t maximum){
    w.record();auto data=std::make_shared<SharedDirectionData>(SharedDirectionData{geometry,{},std::nullopt});ImplicitFaceDirection out;
    if(opening){data->grid_axis=static_cast<unsigned>(geometry.grid_face().axis);out.kind=ImplicitDirectionKind::GridAxis;out.axis=geometry.grid_face().axis;}
    else{std::set<std::string> sources;bool all_plus=true;
        for(const auto& piece:geometry.pieces()){bool covered=false;for(std::size_t si=0;si<piece.source_facts().size();++si){const auto& fact=piece.source_facts()[si].record();w.node();if(!fact.effective)continue;support_internal::require(fact.spatial_source_sides.has_value(),"TOPOLOGY_SHARED_DIRECTION","effective paired source lacks actual spatial source sides");SharedSourceDirectionBinding b;b.piece=piece.ordinal();b.source=si;b.original_source=fact.source;for(unsigned k=0;k<2;++k)b.source_sides[k]=spatial_to_face.at(fact.spatial_source_sides->at(k));support_internal::require(b.source_sides[0]!=b.source_sides[1],"TOPOLOGY_SHARED_DIRECTION","original source sides must biject onto fixed formal fragment sides");b.source_to_face_sign=b.source_sides[0]==0?1:-1;all_plus&=b.source_to_face_sign==1;if(count>=maximum){support_internal::latch(w.work,{"TOPOLOGY_SOURCE_BINDING_BUDGET","total shared source bindings before append","material direction"});fail(w.work.failure->code,w.work.failure->message,w.work.failure->location);}++count;w.record(fact.source.value.size()*2+2);sources.insert(fact.source.value);data->bindings.push_back(std::move(b));covered=true;}support_internal::require(covered,"TOPOLOGY_SHARED_DIRECTION","every physical overlay piece needs actual effective source coverage");}
        if(sources.size()==1&&all_plus){out.kind=ImplicitDirectionKind::SourceGradient;out.source=SourceId{*sources.begin()};}else out.kind=ImplicitDirectionKind::Piecewise;
    }out.shared=ImplicitTopologyAccess::direction(std::move(data));return out;
}
namespace {
std::string negate_owned(const std::string& text,geometry_internal::Work& w){
    w.node();auto bound=w.product(2,w.limits.derived_bits/3+3);
    if(text.empty()||text.size()>bound){support_internal::latch(w.work,{"GEOMETRY_NORMAL_TEXT_BUDGET","owned canonical normal exceeds bounded derived text size","normal direction"});fail(w.work.failure->code,w.work.failure->message,w.work.failure->location);}
    // These strings were emitted by our bounded canonical codec. Sign reversal
    // preserves reduction and denominator positivity, including 4097-bit dyadics.
    // External point/parameter text never enters this trusted owned-value path.
    w.record(w.sum(text.size(),1));if(text=="0")return "0";
    return text.front()=='-'?text.substr(1):"-"+text;
}
void negate(CertifiedNormal& n,geometry_internal::Work& w){
    for(auto& value:n.exact_ray)value=negate_owned(value,w);
    if(n.unit_components)for(auto& interval:*n.unit_components){auto lower=negate_owned(interval.upper,w),upper=negate_owned(interval.lower,w);interval.lower=std::move(lower);interval.upper=std::move(upper);}
    if(n.binary64_enclosure)for(auto& interval:*n.binary64_enclosure){auto lower=interval.lower,upper=interval.upper;interval.lower=-upper;interval.upper=-lower;}
}
void prepay_normal_copy(const CertifiedNormal& n,geometry_internal::Work& w){
    std::size_t records=1;for(const auto& value:n.exact_ray)records=w.sum(records,w.sum(value.size(),1));
    if(n.unit_components)for(const auto& interval:*n.unit_components)records=w.sum(records,w.sum(w.sum(interval.lower.size(),interval.upper.size()),2));
    if(n.binary64_enclosure)records=w.sum(records,3);
    w.record(records);
}
void prepay_binding_copy(const std::vector<PieceSourceDirectionBinding>& rows,geometry_internal::Work& w){
    std::size_t records=rows.size();for(const auto& row:rows)records=w.sum(records,row.original_source.value.size());w.record(records);
}
std::string ray_key(const CertifiedNormal& n,geometry_internal::Work& w){
    geometry_internal::P3 ray;std::optional<geometry_internal::Q> divisor;
    for(unsigned i=0;i<3;++i){ray[i]=w.derived(n.exact_ray[i]);if(!divisor&&ray[i]!=0)divisor=ray[i]<0?-ray[i]:ray[i];}
    if(divisor)for(auto& value:ray)value=w.div(value,*divisor);
    return geometry_internal::point_key(ray,w);
}
}
Result<FaceNormalQuery> reference_normals_with_work(const PiecewiseFaceDirectionRef& ref,const geometry_internal::P3& p,const NormalQueryRequest& request,AnalysisWork& work){
    const auto before=work.used;FaceNormalQuery out;if(geometry_internal::stopped(work)){if(work.failure)out.diagnostics.push_back(*work.failure);return success(std::move(out));}
    try{AnalysisScope scope(work);geometry_internal::Ledger ledger(work);auto& w=ledger.w;const auto& d=ImplicitTopologyAccess::get(ref);auto original=geometry_internal::original_normals_with_work(d.geometry,p,request,work);if(!original)return {std::nullopt,original.diagnostics};if(original.value->state==GeometryQueryState::Stopped){out.diagnostics=original.value->diagnostics;out.consumption=difference(work.used,before);return success(std::move(out));}out.state=original.value->state;
        std::map<std::size_t,std::string> piece_rays;std::map<std::string,std::size_t> emitted;
        auto add=[&](std::size_t piece,CertifiedNormal normal,std::vector<PieceSourceDirectionBinding> bindings){
            auto key=ray_key(normal,w);auto previous=piece_rays.find(piece);
            support_internal::require(previous==piece_rays.end()||previous->second==key,"TOPOLOGY_NORMAL_INCONSISTENT","transformed original rays disagree on one smooth piece");
            w.record(key.size()+1);piece_rays[piece]=key;auto found=emitted.find(key);
            if(found==emitted.end()){
                w.record(key.size()+3);emitted.emplace(key,out.normals.size());out.normals.push_back({{piece},std::move(bindings),std::move(normal)});
            }else{
                auto& emitted_normal=out.normals[found->second];bool known=false;
                for(auto old:emitted_normal.pieces){w.comparison();known|=old==piece;}
                if(!known){w.record();emitted_normal.pieces.push_back(piece);}
                w.record(bindings.size());emitted_normal.bindings.insert(emitted_normal.bindings.end(),std::make_move_iterator(bindings.begin()),std::make_move_iterator(bindings.end()));
            }
        };
        if(d.grid_axis){auto hit=geometry_internal::face_query_with_work(d.geometry,p,work);if(!hit)return {std::nullopt,hit.diagnostics};if(hit.value->state==GeometryQueryState::Stopped){out=FaceNormalQuery{};out.diagnostics=hit.value->diagnostics;return success(std::move(out));}geometry_internal::P3 axis{};axis[*d.grid_axis]=1;for(const auto& h:hit.value->pieces)add(h.piece,geometry_internal::normalize(axis,request,w),{});}
        else for(const auto& original_piece:original.value->pieces){
            w.node();std::vector<PieceSourceDirectionBinding> bindings;
            for(const auto& binding:d.bindings){w.node();if(binding.piece==original_piece.piece&&binding.source==original_piece.source){w.record(binding.original_source.value.size()+1);bindings.push_back(binding);}}
            support_internal::require(bindings.size()==1,"TOPOLOGY_NORMAL_BINDING","original source fact must retain exactly one actual direction annotation");
            for(const auto& original_normal:original_piece.normals){
                prepay_normal_copy(original_normal,w);auto normal=original_normal;
                prepay_binding_copy(bindings,w);auto annotations=bindings;
                if(annotations[0].source_to_face_sign<0)negate(normal,w);
                add(original_piece.piece,std::move(normal),std::move(annotations));
            }
        }
        out.owner=ref;
    }catch(const support_internal::InputError& e){return {std::nullopt,{e.diagnostic}};}catch(const Failure& e){rethrow_numeric_environment_failure({e.diagnostic});support_internal::latch(work,e.diagnostic);out=FaceNormalQuery{};out.diagnostics.push_back(*work.failure);}
    out.consumption=difference(work.used,before);return success(std::move(out));
}
Result<FaceNormalQuery> reference_normals_with_work(const SharedFaceDirectionRef& ref,const geometry_internal::P3& p,const NormalQueryRequest& request,AnalysisWork& work){
    const auto before=work.used;FaceNormalQuery out;if(geometry_internal::stopped(work)){out.diagnostics.push_back(*work.failure);return success(std::move(out));}
    try{AnalysisScope scope(work);geometry_internal::Ledger ledger(work);auto& w=ledger.w;const auto& d=ImplicitTopologyAccess::get(ref);auto original=shared_geometry_internal::normals_with_work(d.geometry,p,request,work);if(!original)return {std::nullopt,original.diagnostics};if(original.value->state==GeometryQueryState::Stopped){out.diagnostics=original.value->diagnostics;out.consumption=difference(work.used,before);return success(std::move(out));}out.state=original.value->state;
        std::map<std::string,std::size_t> emitted;std::map<std::size_t,std::string> piece_rays;
        auto add=[&](std::size_t piece,CertifiedNormal normal,std::vector<SharedSourceDirectionBinding> bindings){auto key=ray_key(normal,w);auto old=piece_rays.find(piece);support_internal::require(old==piece_rays.end()||old->second==key,"TOPOLOGY_NORMAL_INCONSISTENT","transformed original paired rays disagree on one overlay piece");w.record(key.size()+1);piece_rays[piece]=key;auto at=emitted.find(key);if(at==emitted.end()){w.record(key.size()+2);emitted.emplace(key,out.normals.size());FacePieceNormal n;n.normal=std::move(normal);n.shared_pieces.push_back(piece);n.shared_bindings=std::move(bindings);out.normals.push_back(std::move(n));}else{auto& n=out.normals[at->second];bool known=false;for(auto x:n.shared_pieces){w.comparison();known|=x==piece;}if(!known){w.record();n.shared_pieces.push_back(piece);}w.record(bindings.size());n.shared_bindings.insert(n.shared_bindings.end(),std::make_move_iterator(bindings.begin()),std::make_move_iterator(bindings.end()));}};
        if(d.grid_axis){auto hit=shared_geometry_internal::query_with_work(d.geometry,p,work);if(!hit)return {std::nullopt,hit.diagnostics};if(hit.value->state!=GeometryQueryState::Complete){out=FaceNormalQuery{};out.diagnostics=hit.value->diagnostics;return success(std::move(out));}geometry_internal::P3 axis{};axis[*d.grid_axis]=1;for(const auto& h:hit.value->pieces)add(h.piece,geometry_internal::normalize(axis,request,w),{});}
        else for(const auto& piece:original.value->pieces){std::vector<SharedSourceDirectionBinding> bindings;for(const auto& b:d.bindings){w.node();if(b.piece==piece.piece&&b.source==piece.source){w.record(b.original_source.value.size()+1);bindings.push_back(b);}}support_internal::require(bindings.size()==1,"TOPOLOGY_SHARED_NORMAL_BINDING","paired source fact must resolve exactly one actual shared direction annotation");for(const auto& n:piece.normals){prepay_normal_copy(n,w);auto normal=n;w.record(bindings[0].original_source.value.size()+1);auto annotations=bindings;if(annotations[0].source_to_face_sign<0)negate(normal,w);add(piece.piece,std::move(normal),std::move(annotations));}}
        out.shared_owner=ref;
    }catch(const support_internal::InputError& e){return {std::nullopt,{e.diagnostic}};}catch(const Failure& e){rethrow_numeric_environment_failure({e.diagnostic});support_internal::latch(work,e.diagnostic);out=FaceNormalQuery{};out.diagnostics.push_back(*work.failure);}out.consumption=difference(work.used,before);return success(std::move(out));
}
} // namespace algoplasma::geometry::implicit::detail
namespace algoplasma::geometry::implicit {
const SharedFaceSupportRef& SharedFaceDirectionRef::geometry()const noexcept{return data_->geometry;}
const std::vector<SharedSourceDirectionBinding>& SharedFaceDirectionRef::bindings()const noexcept{return data_->bindings;}
Result<FaceNormalQuery> SharedFaceDirectionRef::reference_normals(const ExactPhysicalPoint& p,NormalQueryRequest r)const{return detail::shared_geometry_internal::public_query<FaceNormalQuery>(p,r.budget,[&](const auto& q,auto& w){return detail::reference_normals_with_work(*this,q,r,w);});}
const PiecewiseFaceSupportRef& PiecewiseFaceDirectionRef::geometry()const noexcept{return data_->geometry;}
const std::vector<PieceSourceDirectionBinding>& PiecewiseFaceDirectionRef::bindings()const noexcept{return data_->bindings;}
Result<FaceNormalQuery> PiecewiseFaceDirectionRef::reference_normals(const ExactPhysicalPoint& p,NormalQueryRequest r)const{
    detail::AnalysisWork work{r.budget,{}};const auto before=work.used;try{if(detail::geometry_internal::stopped(work)){FaceNormalQuery out;if(work.failure)out.diagnostics.push_back(*work.failure);return detail::success(std::move(out));}detail::AnalysisScope scope(work);detail::geometry_internal::Ledger ledger(work);auto q=detail::geometry_internal::parse_point(p,ledger.w);auto out=detail::reference_normals_with_work(*this,q,r,work);if(out)out.value->consumption=detail::difference(work.used,before);return out;}catch(const detail::support_internal::InputError& e){return {std::nullopt,{e.diagnostic}};}catch(const detail::Failure& e){if(!work.failure)return detail::failure<FaceNormalQuery>(e);FaceNormalQuery out;out.consumption=detail::difference(work.used,before);out.diagnostics.push_back(*work.failure);return detail::success(std::move(out));}
}
Result<FaceNormalQuery> ImplicitTopologySnapshot::reference_normals(ImplicitFaceId id,const ExactPhysicalPoint& p,NormalQueryRequest r)const{
    auto f=face(id);if(!f)return {std::nullopt,f.diagnostics};return detail::finite_reference_normals(**f.value,p,std::move(r));
}
Result<OutwardNormalQuery> ImplicitTopologySnapshot::outward_normals(ImplicitIncidenceId id,const ExactPhysicalPoint& p,NormalQueryRequest r)const{
    auto i=incidence(id);if(!i)return {std::nullopt,i.diagnostics};auto f=face((*i.value)->face);if(!f)return {std::nullopt,f.diagnostics};return detail::finite_outward_normals(**f.value,(*i.value)->sigma,p,std::move(r));
}
} // namespace algoplasma::geometry::implicit

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
