// SPDX-License-Identifier: GPL-3.0-only
#include "transverse_detail.hpp"
#include <algorithm>
namespace algoplasma::geometry::implicit::detail {
namespace {
std::size_t region_id(const std::array<Sign,2>& signs){return (signs[0]==Sign::Positive?2u:0u)+(signs[1]==Sign::Positive?1u:0u);}
std::array<std::string,2> interior(const AlgebraicPartition& atlas,const AlgebraicSelection& selection,const PlanarAreaSupport& area,geometry_internal::Work& w){
    for(auto id:selection.components().at(area.component()).strata)if(atlas.strata().at(id).dimension==2){const auto& point=atlas.supports().at(id).face->interior_point;w.record(w.sum(2,w.sum(point[0].size(),point[1].size())));return point;}
    fail("TRANSVERSE_AREA_INTERIOR","an actual selected open native chamber is required","transverse faces");
}
std::size_t donor_component(const TransverseContext& c,std::size_t ci,std::size_t region,const TransversePhysicalEmbedding& embedding,
    const AlgebraicPartition& partition,const AlgebraicSelection& selection,const PlanarAreaSupport& area,AnalysisWork& work,geometry_internal::Work& w){
    auto xy=interior(partition,selection,area,w);std::array<std::string,3> point;point[embedding.chart.normal_axis]=embedding.chart.fixed;
    for(unsigned a=0;a<2;++a)point[embedding.chart.axes[a]]=xy[a];
    auto component=transverse_component(c,ci,region,{point[c.proof->axes[0]],point[c.proof->axes[1]]},work,true);
    support_internal::require(component.has_value(),"TRANSVERSE_DONOR_COMPONENT","the actual physical-face germ must belong to one positive-width owning component");return *component;
}
}
void transverse_append_plane(TransverseBuilder& b,TransversePlaneResult result){
    auto& c=*b.context;const auto chart=c.charts.size();b.w().record();c.charts.push_back(std::move(*result.chart));
    for(auto& face:result.faces){
        b.limit(c.faces.size(),b.request.limits.maximum_faces,"TOPOLOGY_FACE_BUDGET");face.chart=chart;face.finite.plane=chart;
        face.finite.key=b.key("physical/"+std::to_string(chart)+"/piece/"+std::to_string(c.faces.size()));
        for(auto component:face.components)if(component){b.relation();c.cells[c.components[*component].cell].faces.push_back(c.faces.size());}
        b.w().record();c.faces.push_back(std::move(face));
    }
}
TransversePlaneResult transverse_physical_plane(TransverseBuilder& b,const GridFaceKey& key,const std::array<std::optional<std::size_t>,2>& cells,AnalysisWork& work){
    if(geometry_internal::stopped(work))fail(work.failure->code,work.failure->message,work.failure->location);
    AnalysisScope scope(work);geometry_internal::Ledger ledger(work);ledger.limits.proof_records=std::numeric_limits<std::size_t>::max();auto& w=ledger.w;
    const auto& c=*b.context;const auto& proof=*c.proof;const auto ci=cells[0]?*cells[0]:*cells[1];const auto& cell=c.cells[ci];
    const auto fixed=cells[0]?cell.upper[key.axis]:cell.lower[key.axis];
    AlgebraicRequest request;request.budget=work.budget;unsigned next=0;
    for(int axis=0;axis<3;++axis)if(axis!=key.axis){request.axes[next]=axis;request.lower[next]=cell.lower[axis];request.upper[next++]=cell.upper[axis];}
    for(unsigned source=0;source<2;++source){w.record(16);request.planes.push_back({{"transverse-physical-source-"+std::to_string(source)},proof.sources[source].id,fixed,"actual original physical-face source"});}
    auto partition=transverse_accept(algebraic_with_work(c.definition,std::move(request),work));
    support_internal::require(partition.completeness()==LineCompleteness::Complete,"TRANSVERSE_FACE_UNSUPPORTED","complete actual physical-face source arrangement required");
    TransversePhysicalEmbedding physical{{key.axis,partition.request().axes,fixed,partition.request().lower,partition.request().upper},key};
    std::array<bool,2> wholezero{};
    for(unsigned s=0;s<2;++s)for(const auto& layer:partition.zero_layers())if(layer.trace==partition.planes()[s].spec.key)wholezero[s]=true;
    support_internal::require(!(wholezero[0]&&wholezero[1]),"TRANSVERSE_FACE_COINCIDENCE_UNSUPPORTED","the two transverse source sheets cannot both vanish on an open physical plane");
    const unsigned anchor=cells[0]?0u:1u;TransversePlaneResult result;
    for(unsigned region=0;region<4;++region){
        std::vector<std::pair<TraceKey,Sign>> atoms;w.record(4);bool possible=true;
        for(unsigned source=0;source<2;++source){
            if(wholezero[source]){
                support_internal::require(key.axis==proof.axis,"TRANSVERSE_ZERO_AXIS","strict fiber derivative excludes an entire transverse source-zero plane");
                possible&=transverse_sign((anchor==0?-1:1)*proof.sources[source].increasing)==c.regions[region].signs[source];
            }else atoms.push_back({partition.planes()[source].spec.key,c.regions[region].signs[source]});
        }
        if(!possible)continue;
        auto selected=transverse_accept(select_with_work(partition,transverse_selector(atoms,w),work));
        support_internal::require(selected.completeness()==LineCompleteness::Complete,"TRANSVERSE_FACE_SELECTION_UNSUPPORTED","complete physical-face selection required");
        for(const auto& component:selected.components()){
            b.reserve(work);auto area=transverse_accept(area_with_work(partition,selected,component.id,work));
            TransverseFace face;face.finite.area=area;face.finite.selection=selected;
            std::size_t payload=16;for(unsigned axis=0;axis<3;++axis)payload=w.sum(payload,w.sum(cell.lower[axis].size(),cell.upper[axis].size()));w.record(payload);
            face.finite.lower=cell.lower;face.finite.upper=cell.upper;
            face.finite.lower[key.axis]=face.finite.upper[key.axis]=fixed;
            if(!(cells[0]&&cells[1]))face.cell=ci;
            face.role=cells[0]&&cells[1]?FaceRole::OrdinaryChannel:FaceRole::PhysicalExterior;
            for(unsigned side=0;side<2;++side)if(cells[side]){
                auto signs=c.regions[region].signs;
                for(unsigned source=0;source<2;++source)if(wholezero[source])signs[source]=transverse_sign((side==0?-1:1)*proof.sources[source].increasing);
                auto owning=donor_component(c,*cells[side],region_id(signs),physical,partition,selected,area,work,w);
                face.components[side]=owning;b.reserve(work);auto donor_area=transverse_accept(area_with_work(partition,selected,component.id,work));
                std::array<std::optional<std::size_t>,2> components;components[side]=owning;w.record(24);
                face.donors.push_back({*cells[side],{selected,std::move(donor_area)},components});
                for(unsigned source=0;source<2;++source){w.record(2);face.source_slots.push_back(source);face.effective_sources.push_back(wholezero[source]);}
            }
            if(wholezero[0]||wholezero[1]){
                unsigned source=wholezero[0]?0u:1u;face.finite.source=source;face.role=FaceRole::MaterialInterface;
                // Preserve each donor's actual effective source occurrence.
                // Only source ordering is canonicalized, not the original AST.
                face.source_slots.clear();face.effective_sources.clear();
                for(std::size_t donor=0;donor<face.donors.size();++donor){w.record(4);face.source_slots.push_back(source);face.source_slots.push_back(1-source);face.effective_sources.push_back(true);face.effective_sources.push_back(false);}
                if(proof.sources[source].increasing<0)std::swap(face.components[0],face.components[1]);
                support_internal::require(face.components[0]&&face.components[1],"TRANSVERSE_EXTERIOR_ROOT","global strict original endpoints exclude a root on the exterior fiber end");
                const auto& negative=*c.regions[c.components[*face.components[0]].region].interpretation.query.material;
                const auto& positive=*c.regions[c.components[*face.components[1]].region].interpretation.query.material;
                auto tags=transverse_accept(surfaces_with_work(c.definition,proof.sources[source].id,negative,positive,work));
                support_internal::require(tags.complete,"TRANSVERSE_SURFACE_TAGS","complete original interface tags required");face.finite.tags=std::move(tags.tags);
            }
            w.record();result.faces.push_back(std::move(face));
        }
    }
    w.record();result.chart=TransverseChart{std::move(physical),std::move(partition)};return result;
}
void transverse_faces(TransverseBuilder& b){
    auto& c=*b.context;const auto& proof=*c.proof;auto& w=b.w();
    for(std::size_t ci=0;ci<c.cells.size();++ci){
        auto& cell=c.cells[ci];
        for(unsigned source=0;source<2;++source){
            const auto chart=c.charts.size();w.record(16);c.charts.push_back({TransverseRootEmbedding{ci,source},*cell.atlas});
            for(unsigned other_positive=0;other_positive<2;++other_positive){
                std::vector<std::pair<TraceKey,Sign>> atoms;w.record(6);
                atoms.push_back({cell.atlas->planes()[2*source].spec.key,transverse_sign(-proof.sources[source].increasing)});
                atoms.push_back({cell.atlas->planes()[2*source+1].spec.key,transverse_sign(proof.sources[source].increasing)});
                atoms.push_back({cell.atlas->planes()[4].spec.key,transverse_sign((other_positive?1:-1)*proof.other_source_factor[source])});
                auto selected=transverse_accept(select_with_work(*cell.atlas,transverse_selector(atoms,w),b.work));
                support_internal::require(selected.completeness()==LineCompleteness::Complete,"TRANSVERSE_PATCH_UNSUPPORTED","complete actual root-patch selection required");
                for(const auto& component:selected.components()){
                    b.limit(c.faces.size(),b.request.limits.maximum_faces,"TOPOLOGY_FACE_BUDGET");b.reserve(b.work);
                    auto area=transverse_accept(area_with_work(*cell.atlas,selected,component.id,b.work));auto sample=interior(*cell.atlas,selected,area,w);
                    TransverseFace face;face.cell=ci;face.chart=chart;face.role=FaceRole::MaterialInterface;face.finite.source=source;
                    face.finite.area=area;face.finite.selection=selected;
            std::size_t payload=16;for(unsigned axis=0;axis<3;++axis)payload=w.sum(payload,w.sum(cell.lower[axis].size(),cell.upper[axis].size()));w.record(payload);
            face.finite.lower=cell.lower;face.finite.upper=cell.upper;
                    face.finite.key=b.key("root/cell/"+std::to_string(ci)+"/source/"+std::to_string(source)+"/other/"+std::to_string(other_positive)+"/piece/"+std::to_string(component.id));
                    for(unsigned side=0;side<2;++side){
                        std::array<Sign,2> signs;signs[source]=side?Sign::Positive:Sign::Negative;signs[1-source]=other_positive?Sign::Positive:Sign::Negative;
                        face.components[side]=transverse_component(c,ci,region_id(signs),sample,b.work);
                        support_internal::require(face.components[side].has_value(),"TRANSVERSE_PATCH_SIDES","both actual original-sign open components must support the root patch");
                    }
                    for(unsigned slot=0;slot<2;++slot){w.record(2);face.source_slots.push_back(slot?1-source:source);face.effective_sources.push_back(slot==0);}
                    const auto& negative=*c.regions[c.components[*face.components[0]].region].interpretation.query.material;
                    const auto& positive=*c.regions[c.components[*face.components[1]].region].interpretation.query.material;
                    auto tags=transverse_accept(surfaces_with_work(c.definition,proof.sources[source].id,negative,positive,b.work));
                    support_internal::require(tags.complete,"TRANSVERSE_SURFACE_TAGS","complete actual original interface tags required");face.finite.tags=std::move(tags.tags);
                    w.record(24);face.donors.push_back({ci,{selected,area},face.components});cell.faces.push_back(c.faces.size());c.faces.push_back(std::move(face));
                }
            }
        }
    }
    for(std::size_t ci=0;ci<c.cells.size();++ci)for(unsigned axis=0;axis<3;++axis)for(unsigned upper=0;upper<2;++upper){
        const auto& cell=c.cells[ci];auto index=cell.key.index[axis]+upper;
        auto low=b.request.grid.first_cell[axis],high=low+static_cast<std::int64_t>(c.grid.cell_shape[axis]);if(index!=low&&index!=high)continue;
        GridFaceKey key{cell.key.grid,cell.key.version,cell.key.layer,static_cast<int>(axis),index,{}};
        unsigned next=0;for(unsigned a=0;a<3;++a)if(a!=axis)key.tangent_index[next++]=cell.key.index[a];
        std::array<std::optional<std::size_t>,2> sides;sides[upper?0:1]=ci;
        transverse_append_plane(b,transverse_physical_plane(b,key,sides,b.work));
    }
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
