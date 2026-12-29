// SPDX-License-Identifier: GPL-3.0-only
#include "boundary_preparation_detail.hpp"
#include <algorithm>
namespace algoplasma::geometry::implicit::detail {
namespace {
const PlanarAreaSupport* area(const GeometricFaceRef& face){if(auto p=face.grid_patch())return &p->area();if(auto p=face.cell_root())return &p->projection();return nullptr;}
int orientation(const GeometricFaceRef& face,const std::array<int,2>& axes){
    int normal=face.cell_root()?face.owning_cell()->monotonicity()->axis:face.grid_patch()->chart().normal_axis;
    std::array<int,3> order{axes[0],axes[1],normal};int sign=1;for(int a=0;a<3;++a)for(int b=a+1;b<3;++b)if(order[a]>order[b])sign=-sign;
    if(face.cell_root()&&!face.owning_cell()->monotonicity()->increasing)sign=-sign;
    return sign;
}
std::map<std::size_t,BoundaryAtomRef> atoms(const BoundaryBuilder& b,const GeometricFaceRef& face){
    std::map<std::size_t,BoundaryAtomRef> result;for(const auto& atom:b.out.atoms){charge_node();if(atom.face().id()!=face.id())continue;
        auto original=atom.area_boundary();if(!original||!original->algebraic_partition())continue;
        charge_record();if(!result.emplace(original->entity(),atom).second)fail("BOUNDARY_WALK_ATOM","original boundary entity has duplicate atoms in one geometric face","original walks");
    }return result;
}
void walk_room(BoundaryBuilder& b){if(b.out.walks>=b.request().maximum_walks)fail("BOUNDARY_WALK_BUDGET","original walk collection exceeds cumulative capacity","original walks");charge_record();++b.out.walks;}
void use_room(BoundaryBuilder& b){if(b.out.walk_uses>=b.request().maximum_walk_uses)fail("BOUNDARY_WALK_USE_BUDGET","original walk/isolated occurrences exceed cumulative capacity","original walks");charge_record();++b.out.walk_uses;}
void actual_atom(const std::optional<BoundaryAtomRef>& atom,const GeometricFaceRef& face,std::size_t entity,int dimension){
    if(!atom||atom->face().id()!=face.id()||atom->dimension()!=dimension||!atom->area_boundary()||atom->area_boundary()->entity()!=entity)
        fail("BOUNDARY_WALK_OCCURRENCE","boundary use must retain its actual atom occurrence","original walks");
}
}
void import_original_area_occurrences(const AlgebraicPartition& partition,const StratifiedSelection& selection,
    std::size_t component,const PlanarAreaSupport& support,OriginalAreaImportSink& sink,AnalysisWork& work){
    if(work.failure)fail(work.failure->code,work.failure->message,work.failure->location);
    if(work.shared)(void)remaining_resource(work,AnalysisResource::Nodes);
    const auto selected=SelectionAccess::owned(selection);const auto data=AreaAccess::owned(support);
    const auto* actual=std::get_if<std::shared_ptr<const SelectionData>>(&data->owner);
    const auto* base=std::get_if<std::shared_ptr<const AlgebraicData>>(&selected->base);
    if(support.backend()!=AreaBackend::Algebraic||!actual||actual->get()!=selected.get()||!base||base->get()!=AlgebraicAccess::owned(partition).get()||
        partition.completeness()!=LineCompleteness::Complete||selection.completeness()!=LineCompleteness::Complete||component!=support.component()||component>=selection.components().size())
        fail("BOUNDARY_WALK_OWNER","raw source import requires the actual complete partition/selection/area component","original walks");
    const auto& boundary=support.boundary();
    const bool sorted=std::is_sorted(boundary.begin(),boundary.end(),[](const auto& a,const auto& b){return a.entity()<b.entity();});
    auto target_boundary=[&](std::size_t id){
        // Algebraic area construction already emits ordered stratum IDs. A
        // correct borrowed-input fallback needs neither a duplicate index nor
        // a second array of source supports.
        if(!sorted)return std::any_of(boundary.begin(),boundary.end(),[&](const auto& b){return b.entity()==id;});
        auto found=std::lower_bound(boundary.begin(),boundary.end(),id,[](const auto& b,std::size_t value){return b.entity()<value;});
        return found!=boundary.end()&&found->entity()==id;
    };
    std::size_t ancestor=0;
    for(auto id:selection.components()[component].strata){charge_node();if(partition.strata().at(id).dimension!=2)continue;
        const auto& native=partition.supports().at(id).face;if(!native)fail("BOUNDARY_WALK_SOURCE","selected two-dimensional ancestor lacks its actual face support","original walks");
        sink.ancestor(ancestor++,id);
        for(std::size_t i=0;i<native->walks.size();++i){sink.walk(i);for(std::size_t u=0;u<native->walks[i].size();++u){charge_node();const auto& use=native->walks[i][u];sink.use(u,use.stratum,use.direction,target_boundary(use.stratum));}}
        for(std::size_t i=0;i<native->isolated_points.size();++i){charge_node();const auto point=native->isolated_points[i];sink.isolated(i,point,target_boundary(point));}
    }
}
void import_original_boundaries(BoundaryBuilder& b){
    for(const auto& face:b.out.faces){const auto* support=area(face);if(!support||support->backend()!=AreaBackend::Algebraic)continue;
        b.location.stage="original algebraic walks";b.location.geometric_face=face.id();b.location.original_boundary.reset();
        auto data=AreaAccess::owned(*support);auto selected=std::get<std::shared_ptr<const SelectionData>>(data->owner);auto selection=SelectionAccess::selection(selected);
        auto base=std::get<std::shared_ptr<const AlgebraicData>>(selected->base);auto partition=AlgebraicAccess::algebraic(base);auto boundary_atoms=atoms(b,face);
        charge_record(2);auto record=std::make_shared<OriginalBoundaryData>(OriginalBoundaryData{face,*support,std::move(selection),partition,{},orientation(face,support->axes())});
        struct Sink final:OriginalAreaImportSink {
            BoundaryBuilder& b;OriginalBoundaryData& record;const std::map<std::size_t,BoundaryAtomRef>& atoms;
            Sink(BoundaryBuilder& builder,OriginalBoundaryData& data,const std::map<std::size_t,BoundaryAtomRef>& map):b(builder),record(data),atoms(map){}
            void ancestor(std::size_t,std::size_t face)override{charge_record();OriginalAncestorBoundary out;out.source_face=face;record.ancestors.push_back(std::move(out));}
            void walk(std::size_t ordinal)override{walk_room(b);record.ancestors.back().walks.push_back({ordinal,{}});}
            std::optional<BoundaryAtomRef> occurrence(std::size_t stratum,int dimension,bool boundary){
                auto found=atoms.find(stratum);if(boundary!=(found!=atoms.end()))fail("BOUNDARY_WALK_ATOM","actual target boundary and original atom inventory differ","original walks");
                if(found==atoms.end())return std::nullopt;
                if(found->second.dimension()!=dimension)fail("BOUNDARY_WALK_DIMENSION","native occurrence has inconsistent original atom dimension","original walks");
                return found->second;
            }
            void use(std::size_t,std::size_t stratum,int direction,bool boundary)override{use_room(b);auto atom=occurrence(stratum,1,boundary);record.ancestors.back().walks.back().uses.push_back({stratum,direction,boundary?OriginalUseRole::BoundaryAtom:OriginalUseRole::InteriorBacking,std::move(atom)});}
            void isolated(std::size_t,std::size_t point,bool boundary)override{use_room(b);auto atom=occurrence(point,0,boundary);record.ancestors.back().isolated_points.push_back({point,boundary?OriginalUseRole::BoundaryAtom:OriginalUseRole::InteriorBacking,std::move(atom)});}
        } sink(b,*record,boundary_atoms);
        import_original_area_occurrences(partition,record->selection,support->component(),*support,sink,b.work);
        b.out.originals.push_back(BoundaryAccess::original(std::move(record)));
    }
}
void validate_original_boundaries(BoundaryBuilder& b){
    std::size_t expected_records=0,total_walks=0,total_uses=0;
    for(const auto& face:b.out.faces){const auto* support=area(face);if(!support||support->backend()!=AreaBackend::Algebraic)continue;++expected_records;
        const OriginalBoundaryRef* record=expected_records<=b.out.originals.size()?&b.out.originals[expected_records-1]:nullptr;
        if(record&&record->face().id()!=face.id())fail("BOUNDARY_WALK_OWNER","original records must follow their actual geometric face occurrence order","original validation");
        if(!record||record->component()!=support->component()||!record->algebraic_partition())fail("BOUNDARY_WALK_OWNER","algebraic area must have its exact original-boundary record","original validation");
        const auto& partition=*record->algebraic_partition();auto data=AreaAccess::owned(*support);auto selected=std::get<std::shared_ptr<const SelectionData>>(data->owner);const auto& component=selected->components.at(support->component());
        if(record->selected_strata()!=component.strata||AlgebraicAccess::owned(partition).get()!=std::get<std::shared_ptr<const AlgebraicData>>(selected->base).get())fail("BOUNDARY_WALK_OWNER","original records lost their actual component or backend owner","original validation");
        auto boundary_atoms=atoms(b,face);std::size_t ancestor_index=0;
        for(auto id:component.strata){charge_node();if(partition.strata().at(id).dimension!=2)continue;
            if(ancestor_index>=record->ancestors().size()||record->ancestors()[ancestor_index].source_face!=id)fail("BOUNDARY_WALK_INVENTORY","original selected ancestors must be preserved without deduplication","original validation");
            const auto& ancestor=record->ancestors()[ancestor_index++];const auto& source=*partition.supports().at(id).face;
            if(ancestor.walks.size()!=source.walks.size()||ancestor.isolated_points.size()!=source.isolated_points.size())fail("BOUNDARY_WALK_INVENTORY","walk and isolated inventories differ from the original ancestor","original validation");
            for(std::size_t i=0;i<source.walks.size();++i){const auto& walk=ancestor.walks[i];++total_walks;
                if(walk.ordinal!=i||walk.uses.size()!=source.walks[i].size())fail("BOUNDARY_WALK_INVENTORY","original walk occurrence inventory was changed","original validation");
                for(std::size_t j=0;j<walk.uses.size();++j){charge_node();++total_uses;const auto& use=walk.uses[j];const auto& native=source.walks[i][j];bool boundary=boundary_atoms.count(native.stratum);
                    if(use.source_stratum!=native.stratum||use.direction!=native.direction||(use.direction!=1&&use.direction!=-1)||use.role!=(boundary?OriginalUseRole::BoundaryAtom:OriginalUseRole::InteriorBacking))fail("BOUNDARY_WALK_ORDER","walk must preserve every original directed occurrence and target-domain role","original validation");
                    if(boundary)actual_atom(use.atom,face,use.source_stratum,1);else if(use.atom)fail("BOUNDARY_WALK_INTERNAL","internal source use must not invent a boundary atom","original validation");}}
            for(std::size_t i=0;i<source.isolated_points.size();++i){charge_node();++total_uses;const auto& use=ancestor.isolated_points[i];bool boundary=boundary_atoms.count(source.isolated_points[i]);
                if(use.source_point!=source.isolated_points[i]||use.role!=(boundary?OriginalUseRole::BoundaryAtom:OriginalUseRole::InteriorBacking))fail("BOUNDARY_ISOLATED_INVENTORY","isolated occurrences must be retained once per original ancestor","original validation");
                if(boundary)actual_atom(use.atom,face,use.source_point,0);else if(use.atom)fail("BOUNDARY_WALK_INTERNAL","internal isolated use must not invent a boundary atom","original validation");}
        }
        if(ancestor_index!=record->ancestors().size()||record->embedding_direction()!=orientation(face,support->axes()))fail("BOUNDARY_WALK_INVENTORY","original ancestor count or physical orientation disagrees","original validation");
    }
    if(expected_records!=b.out.originals.size()||total_walks!=b.out.walks||total_uses!=b.out.walk_uses)fail("BOUNDARY_WALK_INVENTORY","complete original occurrence inventory does not match the published storage","original validation");
}
} // namespace algoplasma::geometry::implicit::detail
namespace algoplasma::geometry::implicit {
const GeometricFaceRef& OriginalBoundaryRef::face()const noexcept{return data_->face;}
std::size_t OriginalBoundaryRef::component()const noexcept{return data_->area.component();}
const std::vector<std::size_t>& OriginalBoundaryRef::selected_strata()const noexcept{return data_->selection.components()[component()].strata;}
const AlgebraicPartition* OriginalBoundaryRef::algebraic_partition()const noexcept{return &data_->algebraic;}
const std::vector<OriginalAncestorBoundary>& OriginalBoundaryRef::ancestors()const noexcept{return data_->ancestors;}
int OriginalBoundaryRef::embedding_direction()const noexcept{return data_->direction;}
} // namespace algoplasma::geometry::implicit

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
