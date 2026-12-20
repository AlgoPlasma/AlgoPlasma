// SPDX-License-Identifier: GPL-3.0-only
#include "implicit_topology_detail.hpp"
#include "ordered_root_support_detail.hpp"
#include "adaptive_mother_topology.hpp"
#include <algorithm>
namespace algoplasma::geometry::implicit::detail {
namespace {
template<class Tag> std::size_t checked_id(const ImplicitId<Tag>& id,const ImplicitTopologyData& data,std::size_t count) {
    auto name=id.namespace_key();
    if(!name || (name!=data.input->identity.get() && *name!=*data.input->identity))
        fail("TOPOLOGY_ID_FOREIGN","entity ID belongs to another formal geometry/version namespace","lookup");
    if(id.ordinal()>=count) fail("TOPOLOGY_ID_RANGE","entity ID is outside the actual formal table","lookup");
    return id.ordinal();
}
template<class Id,class Record> Result<const Record*> lookup(const ImplicitTopologyData& data,Id id,const std::vector<Record>& records) {
    try {return success(&records[checked_id(id,data,records.size())]);}
    catch(const Failure& e) {return failure<const Record*>(e);}
}
}
Result<MaterialComponentsOutcome> components_with_work(const ImplicitTopologyData& data,const MaterialComponentsRequest& request,AnalysisWork& work) {
    const auto before=work.used;
    MaterialComponentsOutcome outcome;
    ImplicitTopologyFailure failed;failed.stage="material components";
    try {
        AnalysisScope scope(work);
        const auto& materials=data.input->definition.input().materials;
        if(std::find(materials.begin(),materials.end(),request.material)==materials.end())
            fail("TOPOLOGY_INPUT_MATERIAL","component query requires a declared material","components");
        MaterialComponents result;
        // Full-length output and scope arrays are both prepaid, including an
        // explicitly empty selection. Labels also serve as the visited table.
        charge_record(data.fragments.size());result.labels.resize(data.fragments.size());
        charge_record(data.cells.size());std::vector<bool> selected(data.cells.size(),!request.cells.has_value());
        if(request.cells) for(const auto& id:*request.cells) {
            charge_node();selected[checked_id(id,data,data.cells.size())]=true;
        }
        std::size_t total_members=0;
        auto eligible=[&](std::size_t index) {
            const auto& fragment=data.fragments[index];
            return fragment.material==request.material && selected[fragment.cell.ordinal()];
        };
        // Formal fragment ordinals are sorted by stable FragmentKey. Starting
        // here orders components by their minimum key without global labels.
        for(std::size_t seed=0;seed<data.fragments.size();++seed) {
            charge_node();
            if(!eligible(seed) || result.labels[seed]) continue;
            if(result.components.size()>=request.maximum_components)
                fail("TOPOLOGY_COMPONENT_BUDGET","component quota exhausted before publication","components");
            charge_record();result.components.emplace_back();
            std::vector<std::size_t> queue;
            auto enqueue=[&](std::size_t index) {
                if(queue.size()>=request.maximum_queue) fail("TOPOLOGY_QUEUE_BUDGET","work queue quota exhausted before growth","components");
                if(total_members>=request.maximum_members) fail("TOPOLOGY_MEMBER_BUDGET","member quota exhausted before growth","components");
                charge_record();queue.push_back(index);
                charge_record();result.components.back().push_back(data.fragments[index].id);
                ++total_members;result.labels[index]=result.components.size()-1;
            };
            enqueue(seed);
            for(std::size_t head=0;head<queue.size();++head) {
                charge_node();auto current=queue[head];
                for(auto id:data.fragments[current].incidences) {
                    charge_node();
                    const auto& incidence=data.incidences.at(id.ordinal());
                    const auto& face=data.faces.at(incidence.face.ordinal());
                    if(face.role!=FaceRole::OrdinaryChannel) continue;
                    for(const auto& side:face.sides) {
                        charge_node();
                        if(!side.fragment || side.fragment->ordinal()==current) continue;
                        auto next=side.fragment->ordinal();
                        if(eligible(next) && !result.labels[next]) enqueue(next);
                    }
                }
            }
            auto& members=result.components.back();
            std::sort(members.begin(),members.end(),[](auto a,auto c){return a.ordinal()<c.ordinal();});
        }
        if(work.failure) fail(work.failure->code,work.failure->message,"components");
        outcome.result=std::move(result);
    } catch(const Failure& e) {
        failed.diagnostics.push_back(e.diagnostic);
        if(work.failure && (e.diagnostic.code!=work.failure->code || e.diagnostic.location!=work.failure->location))
            failed.diagnostics.push_back(*work.failure);
        failed.kind=topology_failure_kind(failed.diagnostics);
        outcome.failures.push_back(std::move(failed));
    }
    outcome.consumption=difference(work.used,before);
    return success(std::move(outcome));
}
} // namespace algoplasma::geometry::implicit::detail
namespace algoplasma::geometry::implicit {
const std::string& ImplicitTopologySnapshot::identity_key() const noexcept{return *data_->input->identity;}
const std::string& ImplicitTopologySnapshot::version() const noexcept{
    if(std::holds_alternative<detail::MotherTopologyBackend>(data_->input->backend)){
        if(auto request=detail::adaptive_implicit_request(*this))return request->version;
        if(auto request=detail::adaptive_material_request(*this))return request->version;
    }
    return std::visit([](const auto& b)->const std::string&{return b.request.version;},data_->input->backend);
}
const std::string& ImplicitTopologySnapshot::signature() const noexcept{return data_->signature;}
const AnalysisConsumption& ImplicitTopologySnapshot::consumption() const noexcept{return data_->used;}
const std::vector<ImplicitCellRecord>& ImplicitTopologySnapshot::cells() const noexcept{return data_->cells;}
const std::vector<ImplicitFragmentRecord>& ImplicitTopologySnapshot::fragments() const noexcept{return data_->fragments;}
const std::vector<ImplicitFaceRecord>& ImplicitTopologySnapshot::faces() const noexcept{return data_->faces;}
const std::vector<ImplicitFeatureRecord>& ImplicitTopologySnapshot::features() const noexcept{return data_->features;}
const std::vector<ImplicitIncidenceRecord>& ImplicitTopologySnapshot::incidences() const noexcept{return data_->incidences;}
const std::vector<ImplicitEdgeUseRecord>& ImplicitTopologySnapshot::edge_uses() const noexcept{return data_->edge_uses;}
const std::vector<ImplicitPointUseRecord>& ImplicitTopologySnapshot::point_uses() const noexcept{return data_->point_uses;}
const BoundaryComplex* ImplicitTopologySnapshot::boundary_complex() const noexcept{
    const auto& backend=data_->input->backend;
    if(auto b=std::get_if<detail::LegacyTopologyBackend>(&backend))return &b->complex;
    if(auto b=std::get_if<detail::SingleSourceMaterialBackend>(&backend);b&&b->oblique)return &b->complex;
    return nullptr;
}
const ImplicitTopologyRequest* ImplicitTopologySnapshot::current_build_request() const noexcept{
    auto b=std::get_if<detail::LegacyTopologyBackend>(&data_->input->backend);
    return b?&b->request:detail::adaptive_implicit_request(*this);
}
const MaterialTopologyRequest* ImplicitTopologySnapshot::material_build_request()const noexcept{if(auto b=std::get_if<detail::SingleSourceMaterialBackend>(&data_->input->backend))return &b->request;auto b=std::get_if<detail::MaterialTopologyBackend>(&data_->input->backend);if(b)return &b->request;auto union_backend=std::get_if<detail::TransverseUnionTopologyBackend>(&data_->input->backend);if(union_backend)return &union_backend->request;auto transverse=std::get_if<detail::TransverseTopologyBackend>(&data_->input->backend);if(transverse)return &transverse->request;auto clipped=std::get_if<detail::ClippedTopologyBackend>(&data_->input->backend);if(clipped)return &clipped->request;auto ordered=std::get_if<detail::OrderedTopologyBackend>(&data_->input->backend);return ordered?&ordered->request:detail::adaptive_material_request(*this);}
ImplicitTopologyBackend ImplicitTopologySnapshot::backend()const noexcept{if((std::holds_alternative<detail::CylindricalTopologyBackend>(data_->input->backend)||std::holds_alternative<detail::MotherTopologyBackend>(data_->input->backend)||std::holds_alternative<detail::SingleSourceMaterialBackend>(data_->input->backend)||std::holds_alternative<detail::OrderedTopologyBackend>(data_->input->backend)||std::holds_alternative<detail::ClippedTopologyBackend>(data_->input->backend)||std::holds_alternative<detail::TransverseTopologyBackend>(data_->input->backend)||std::holds_alternative<detail::TransverseUnionTopologyBackend>(data_->input->backend)))return ImplicitTopologyBackend::MaterialSupport;return std::holds_alternative<detail::LegacyTopologyBackend>(data_->input->backend)?ImplicitTopologyBackend::LegacyBoundaryComplex:ImplicitTopologyBackend::PiecewiseMaterial;}
Result<const ImplicitCellRecord*> ImplicitTopologySnapshot::cell(ImplicitCellId id) const {return detail::lookup(*data_,id,data_->cells);}
Result<const ImplicitFragmentRecord*> ImplicitTopologySnapshot::fragment(ImplicitFragmentId id) const {return detail::lookup(*data_,id,data_->fragments);}
Result<const ImplicitFaceRecord*> ImplicitTopologySnapshot::face(ImplicitFaceId id) const {return detail::lookup(*data_,id,data_->faces);}
Result<const ImplicitFeatureRecord*> ImplicitTopologySnapshot::feature(ImplicitFeatureId id) const {return detail::lookup(*data_,id,data_->features);}
Result<const ImplicitIncidenceRecord*> ImplicitTopologySnapshot::incidence(ImplicitIncidenceId id) const {return detail::lookup(*data_,id,data_->incidences);}
Result<const ImplicitEdgeUseRecord*> ImplicitTopologySnapshot::edge_use(ImplicitEdgeUseId id) const {return detail::lookup(*data_,id,data_->edge_uses);}
Result<const ImplicitPointUseRecord*> ImplicitTopologySnapshot::point_use(ImplicitPointUseId id) const {return detail::lookup(*data_,id,data_->point_uses);}
Result<MaterialComponentsOutcome> ImplicitTopologySnapshot::material_components(const MaterialComponentsRequest& request) const {
    detail::AnalysisWork work{request.budget,{}};
    return detail::components_with_work(*data_,request,work);
}
} // namespace algoplasma::geometry::implicit

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 20:35 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 13:24 +0800 | Kunpeng Zhong | edit (Codex-assisted)
