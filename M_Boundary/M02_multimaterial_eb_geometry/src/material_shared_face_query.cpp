// SPDX-License-Identifier: GPL-3.0-only
#include "material_shared_face_internal.hpp"
#include "planar_chart_point_detail.hpp"
namespace algoplasma::geometry::implicit::detail {
const GridFaceKey& SharedFaceRef::face()const noexcept{return data_->request.face;}
const ExactGridDescriptor& SharedFaceRef::grid()const noexcept{return data_->request.grid;}
const std::string& SharedFaceRef::key()const noexcept{return data_->identity;}
const std::array<SharedFaceCellOwner,2>& SharedFaceRef::owners()const noexcept{return data_->owners;}
const ChartRecord& SharedFaceRef::atlas()const noexcept{return data_->geometry.charts[0];}
const std::vector<SharedC4Origin>& SharedFaceRef::origins()const noexcept{return data_->origins;}
const std::vector<SharedOccurrenceCoverage>& SharedFaceRef::occurrence_coverage()const noexcept{return data_->coverage;}
const std::vector<SharedVertexOrigins>& SharedFaceRef::vertex_origins()const noexcept{return data_->vertex_origins;}
const std::vector<SharedPairedCertificate>& SharedFaceRef::paired_certificates()const noexcept{return data_->certificates;}
const std::vector<SharedFaceAtom>& SharedFaceRef::atoms()const noexcept{return data_->atoms;}
const std::vector<SharedFaceGroup>& SharedFaceRef::groups()const noexcept{return data_->groups;}
const std::vector<SharedBoundaryCycle>& SharedFaceRef::group_cycles()const noexcept{return data_->cycles;}
const std::vector<SharedClosureFact>& SharedFaceRef::edges()const noexcept{return data_->edges;}
const std::vector<SharedClosureFact>& SharedFaceRef::vertices()const noexcept{return data_->vertices;}
const PiecewiseSupportStatistics& SharedFaceRef::statistics()const noexcept{return data_->statistics;}
bool SharedFaceRef::same_owner(const SharedFaceRef& r)const noexcept{return data_==r.data_;}
std::weak_ptr<const void> SharedFaceRef::lifetime()const noexcept{return data_;}
SharedFaceGroupRef SharedFaceRef::group(std::size_t n)const{if(n>=data_->groups.size())throw std::out_of_range("shared group outside owning context");return {data_,n};}
SharedCertificateRef SharedFaceRef::certificate(std::size_t n)const{if(n>=data_->certificates.size())throw std::out_of_range("shared certificate outside owning context");return {data_,n};}
SharedFaceRef SharedFaceGroupRef::owner()const{return SharedFaceRef(data_);}
const SharedFaceGroup& SharedFaceGroupRef::record()const noexcept{return data_->groups[ordinal_];}
SharedFaceRef SharedCertificateRef::owner()const{return SharedFaceRef(data_);}
const SharedPairedCertificate& SharedCertificateRef::record()const noexcept{return data_->certificates[ordinal_];}
namespace {
using namespace shared_internal;

SupportAtlasHit group_point(const SharedFaceData& data,const P3& p,bool selected,Work& w){
    const auto& g=data.geometry;
    const auto& chart=g.charts[0];
    if(!selected||data.groups.size()<2)return locate(g,0,p,w);
    std::optional<std::size_t> unbounded;
    for(std::size_t i=0;i<chart.faces.size();++i){
        w.node();
        const auto& face=chart.faces[i];
        if(face.unbounded){unbounded=i;continue;}
        if(!simple_chart_atom(face))return locate(g,0,p,w);
    }
    require(unbounded.has_value(),"SHARED_QUERY_INVARIANT","frozen chart has no outside face");
    w.location(false);
    const auto projected=project(g.planes[0],p,w);
    for(std::size_t i=0;i<chart.faces.size();++i){
        w.node();
        if(chart.faces[i].unbounded)continue;
        if(const auto hit=locate_simple_atom(chart,0,i,projected,w))return *hit;
    }
    return {0,2,*unbounded};
}

Result<SharedFaceQuery> query(const SharedFaceRef& ref,const ExactPhysicalPoint& input,std::optional<std::size_t> selected,AnalysisWork& work,const SharedFaceRef* expected){
    const auto before=work.used;PiecewiseSupportStatistics statistics;PiecewiseSupportProgress progress;
    auto stop=[&](const Diagnostic& d){latch(work,d);SharedFaceQuery out;out.state=SharedFaceState::Stopped;out.consumption=difference(work.used,before);out.statistics=statistics;out.diagnostics.push_back(*work.failure);return success(std::move(out));};
    if(stopped(work))return stop(*work.failure);
    try{
        AnalysisScope scope(work);
        try{
            const auto& d=SharedFaceAccess::get(ref);Work w{work,d.request.limits,statistics,progress};geometry_internal::Work parsing{work,d.request.limits,statistics,progress};
            if(expected){w.comparison();if(!ref.same_owner(*expected))reject("SHARED_QUERY_OWNER","foreign actual shared-face owner");}
            if(selected&&*selected>=d.groups.size())reject("SHARED_QUERY_OWNER","group outside shared-face owner");
            // All axes are parsed before any geometric range decision.
            auto p=geometry_internal::parse_point(input,parsing);SharedFaceQuery out;
            for(const auto& q:p)w.number(q);
            out.outside_rectangle=equation(d.geometry.planes[0].canonical,p,w)!=0||outside_box(d.geometry,p,w);
            if(!out.outside_rectangle){
                auto hit=group_point(d,p,selected.has_value(),w);const auto& c=d.geometry.charts[0];
                std::size_t hit_count=0;
                auto append=[&](std::vector<std::size_t>& xs,std::size_t id){for(auto old:xs){w.comparison();if(old==id)return;}require(hit_count<w.limits.query_hits,"SHARED_QUERY_HITS_LIMIT","total hit count before append");++hit_count;w.record();xs.push_back(id);};
                auto atom=[&](std::size_t a){
                    std::optional<std::size_t> group;for(std::size_t g=0;g<d.groups.size();++g)for(auto i:d.groups[g].atoms){w.comparison();if(i==a)group=g;}require(group.has_value(),"SHARED_QUERY_INVARIANT","cached atom lacks group");if(selected&&*selected!=*group)return;append(out.atoms,a);append(out.groups,*group);append(out.certificates,d.atoms[a].certificate);
                };
                if(hit.dimension==2){if(d.face_atoms[hit.ordinal])atom(*d.face_atoms[hit.ordinal]);}
                else if(hit.dimension==1){
                    auto h=std::min(hit.ordinal,c.halfedges[hit.ordinal].twin);
                    for(std::size_t i=0;i<d.edges.size();++i)if(d.edges[i].overlay_ordinal==h){for(auto a:d.edges[i].incident_atoms)atom(a);if(!out.atoms.empty())append(out.edges,i);}
                    for(auto g:out.groups)for(auto cy:d.groups[g].boundary_cycles)for(auto b:d.cycles[cy].halfedges){w.comparison();out.boundary|=b==h||c.halfedges[b].twin==h;}
                }else{
                    const auto& fact=d.vertices[hit.ordinal];for(auto a:fact.incident_atoms)atom(a);if(!out.atoms.empty())append(out.vertices,hit.ordinal);
                    for(auto g:out.groups){for(auto v:d.groups[g].isolated_boundary_vertices){w.comparison();out.boundary|=v==hit.ordinal;}for(auto cy:d.groups[g].boundary_cycles)for(auto b:d.cycles[cy].halfedges){w.comparison();out.boundary|=c.halfedges[b].source==hit.ordinal||c.halfedges[b].target==hit.ordinal;}}
                }
                if(!out.atoms.empty())out.atom_dimension=hit.dimension;
            }
            w.record();out.owner=ref;out.state=SharedFaceState::Complete;out.consumption=difference(work.used,before);out.statistics=statistics;return success(std::move(out));
        }catch(const InputError& e){return {std::nullopt,{e.diagnostic}};}
        catch(const Failure& e){if(stopped(work)||e.diagnostic.code.find("LIMIT")!=std::string::npos||e.diagnostic.code=="SUPPORT_BITS"||e.diagnostic.code=="SUPPORT_SIZE")return stop(e.diagnostic);return failure<SharedFaceQuery>(e);}
    }catch(const Failure& e){if(stopped(work))return stop(*work.failure);return failure<SharedFaceQuery>(e);}
}
}
Result<SharedFaceQuery> shared_face_query_with_work(const SharedFaceRef& r,const ExactPhysicalPoint& p,AnalysisWork& work,const SharedFaceRef* expected){return query(r,p,{},work,expected);}
Result<SharedFaceQuery> shared_face_query_with_work(const SharedFaceGroupRef& r,const ExactPhysicalPoint& p,AnalysisWork& work){
    if(support_internal::stopped(work)){SharedFaceQuery out;out.state=SharedFaceState::Stopped;out.diagnostics.push_back(*work.failure);return success(std::move(out));}
    auto owner=r.owner();return query(owner,p,r.ordinal(),work,nullptr);
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 22:49 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
