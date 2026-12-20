// SPDX-License-Identifier: GPL-3.0-only
#include "ordered_clip_detail.hpp"
#include <algorithm>
namespace algoplasma::geometry::implicit::detail {
    namespace {
        Sign signed_side(int sign){
            return sign<0?Sign::Negative:Sign::Positive;
        }
        std::array<std::string,2> interior(const AlgebraicPartition& p,const ClipSelection& selected,geometry_internal::Work& w){
            for(auto id:selected.selection.components().at(selected.area.component()).strata)if(p.strata()[id].dimension==2){
                w.record(2);
                return p.supports()[id].face->interior_point;
            }
            fail("ORDERED_CLIP_AREA_INTERIOR","selected physical area requires a two-dimensional original chamber","ordered clip");
        }
        std::size_t component_on_plane(const OrderedClipContext& c,std::size_t ci,std::size_t layer,const OrderedPlane& plane,const PlanarAreaSupport& area,const AlgebraicSelection& selection,AnalysisWork& work,geometry_internal::Work& w){
            auto q=interior(plane.partition,{
                selection,area
            },w);
            std::array<std::string,3> p;
            p[plane.chart.normal_axis]=plane.chart.fixed;
            for(unsigned a=0;a<2;++a)p[plane.chart.axes[a]]=q[a];
            const auto& proof=*c.proof;
            auto selected=clip_projection_component(c,ci,layer,{
                p[proof.axes[0]],p[proof.axes[1]]
            },work,true);
            support_internal::require(selected.has_value(),"ORDERED_CLIP_DONOR_COMPONENT","positive finite physical-face germ requires its actual owning component");
            return *selected;
        }
    }
    void clip_append_plane(ClipBuilder& b,ClipPlaneResult result){
        auto& c=*b.context;
        auto pi=c.planes.size();
        b.w().record();
        c.planes.push_back(std::move(*result.plane));
        for(auto& face:result.faces){
            b.limit(c.faces.size(),b.request.limits.maximum_faces,"TOPOLOGY_FACE_BUDGET");
            face.finite.plane=pi;
            face.finite.key=b.key("physical/"+std::to_string(pi)+"/piece/"+std::to_string(c.faces.size()));
            b.w().record();
            for(auto component:face.components)if(component){
                auto ci=c.components[*component].cell;
                b.relation();
                c.cells[ci].faces.push_back(c.faces.size());
            }
            c.faces.push_back(std::move(face));
        }
    }
    ClipPlaneResult clipped_physical_plane(ClipBuilder& b,const GridFaceKey& key,const std::array<std::optional<std::size_t>,2>& cells,AnalysisWork& work){
        if(geometry_internal::stopped(work))fail(work.failure->code,work.failure->message,work.failure->location);
        AnalysisScope scope(work);
        geometry_internal::Ledger ledger(work);
        ledger.limits.proof_records=std::numeric_limits<std::size_t>::max();
        auto& w=ledger.w;
        const auto& c=*b.context;
        const auto& proof=*c.proof;
        const auto ci=cells[0]?*cells[0]:*cells[1];
        const auto& cell=c.cells[ci];
        const auto fixed=cells[0]?cell.upper[key.axis]:cell.lower[key.axis];
        AlgebraicRequest request;
        request.budget=work.budget;
        unsigned next=0;
        for(int a=0;a<3;++a)if(a!=key.axis){
            request.axes[next]=a;
            request.lower[next]=cell.lower[a];
            request.upper[next++]=cell.upper[a];
        }
        for(std::size_t source=0;source<2;++source){
            w.record(16);
            request.planes.push_back({
                {
                    "face-source-"+std::to_string(source)
                },proof.sources[source].id,fixed,"actual original physical-face source"
            });
        }
        auto partition=clip_accept(algebraic_with_work(c.definition,std::move(request),work));
        support_internal::require(partition.completeness()==LineCompleteness::Complete,"ORDERED_CLIP_FACE_UNRESOLVED","complete physical-face source partition required");
        OrderedPlane plane{
            {
                key.axis,partition.request().axes,fixed,partition.request().lower,partition.request().upper
            },key,std::move(partition)
        };
        std::array<bool,2> wholezero{
        };
        for(std::size_t source=0;source<2;++source)for(const auto& zero:plane.partition.zero_layers())if(zero.trace==plane.partition.planes()[source].spec.key)wholezero[source]=true;
        support_internal::require(!(wholezero[0]&&wholezero[1]),"ORDERED_CLIP_ROOT_COINCIDENCE","strictly ordered roots cannot share a physical whole-zero face");
        ClipPlaneResult result;
        for(unsigned layer=0;layer<3;++layer){
            // On a whole-zero plane the actual inward germ supplies the side sign.
            // A nonzero other original trace supplies a genuine constant selector.
            std::optional<unsigned> anchor_side;
            for(unsigned side=0;side<2;++side)if(cells[side]){
                anchor_side=side;
                break;
            }
            auto germ_selector=[&](unsigned side,std::size_t target)->StrictSelector{
                std::vector<std::pair<TraceKey,Sign>> atoms;
                bool possible=true;
                for(unsigned source=0;source<2;++source){
                    if(wholezero[source]){
                        support_internal::require(key.axis==proof.axis,"ORDERED_CLIP_ZERO_AXIS","strict fiber derivative excludes a vertical whole-zero source plane");
                        auto actual=signed_side((side==0?-1:1)*proof.sources[source].increasing);
                        possible&=actual==proof.layers[target].signs[source];
                    }
                    else atoms.push_back({
                        plane.partition.planes()[source].spec.key,proof.layers[target].signs[source]
                    });
                }
                if(!possible){
                    auto source=wholezero[0]?1u:0u;
                    auto key_=plane.partition.planes()[source].spec.key;
                    return {
                        {
                            {
                                SelectorOp::Atom,key_,Sign::Negative,0,0
                            },{
                                SelectorOp::Atom,key_,Sign::Positive,0,0
                            },{
                                SelectorOp::And,{
                                },Sign::Unresolved,0,1
                            }
                        },2
                    };
                }
                return clip_selector(std::move(atoms));
            };
            auto selected=clip_accept(select_with_work(plane.partition,germ_selector(*anchor_side,layer),work));
            support_internal::require(selected.completeness()==LineCompleteness::Complete,"ORDERED_CLIP_FACE_SELECTION","complete actual physical germ selection required");
            for(const auto& component:selected.components()){
                b.reserve(work);
                auto area=clip_accept(area_with_work(plane.partition,selected,component.id,work));
                ClipFace face;
                face.finite.area=area;
                face.finite.selection=selected;
                face.finite.lower=cell.lower;
                face.finite.upper=cell.upper;
                face.finite.lower[key.axis]=fixed;
                face.finite.upper[key.axis]=fixed;
                if(!(cells[0]&&cells[1]))face.cell=ci;
                face.role=cells[0]&&cells[1]?FaceRole::OrdinaryChannel:FaceRole::PhysicalExterior;
                auto sample=interior(plane.partition,{
                    selected,area
                },w);
                for(unsigned side=0;side<2;++side)if(cells[side]){
                    auto local_layer=layer;
                    if(side!=*anchor_side&&(wholezero[0]||wholezero[1])){
                        std::array<Sign,2> signs=proof.layers[layer].signs;
                        for(unsigned source=0;source<2;++source)if(wholezero[source])signs[source]=signed_side((side==0?-1:1)*proof.sources[source].increasing);
                        bool found=false;
                        for(unsigned candidate=0;candidate<3;++candidate)if(proof.layers[candidate].signs==signs){
                            local_layer=candidate;
                            found=true;
                        }
                        support_internal::require(found,"TOPOLOGY_MATERIAL_EVIDENCE","the actual opposite source germ must identify a reachable layer");
                    }
                    auto comp=component_on_plane(c,*cells[side],local_layer,plane,area,selected,work,w);
                    face.components[side]=comp;
                    // Every donor retains its real finite area owner and cell germ.
                    b.reserve(work);
                    auto donor_area=clip_accept(area_with_work(plane.partition,selected,component.id,work));
                    w.record(24);
                    std::array<std::optional<std::size_t>,2> donor_components;
                    donor_components[side]=comp;
                    face.donors.push_back({
                        *cells[side],std::move(donor_area),selected,donor_components
                    });
                    for(unsigned source=0;source<2;++source){
                        w.record();
                        face.source_slots.push_back(source);
                        face.effective_sources.push_back(wholezero[source]);
                    }
                }
                if(wholezero[0]||wholezero[1]){
                    auto source=wholezero[0]?0u:1u;
                    face.finite.source=source;
                    face.role=FaceRole::MaterialInterface;
                    face.source_slots.clear();
                    face.effective_sources.clear();
                    for(std::size_t donor=0;donor<face.donors.size();++donor){
                        w.record(4);
                        face.source_slots.push_back(source);
                        face.source_slots.push_back(1-source);
                        face.effective_sources.push_back(true); // Each donor owns a genuine effective source occurrence.
                        face.effective_sources.push_back(false);
                    }
                    support_internal::require(cells[0]&&cells[1],"ORDERED_CLIP_EXTERIOR_ROOT","global strict interior roots cannot align with the overall exterior endpoint");
                    if(proof.sources[source].increasing<0)std::swap(face.components[0],face.components[1]);
                    const auto& negative=*proof.layers[c.components[face.components[0].value()].layer].interpretation.query.material;
                    const auto& positive=*proof.layers[c.components[face.components[1].value()].layer].interpretation.query.material;
                    auto tags=clip_accept(surfaces_with_work(c.definition,proof.sources[source].id,negative,positive,work));
                    support_internal::require(tags.complete,"ORDERED_SURFACE_TAGS","complete original aligned source tags required");
                    face.finite.tags=std::move(tags.tags);
                }
                w.record();
                result.faces.push_back(std::move(face));
            }
        }
        w.record();
        result.plane=std::move(plane);
        return result;
    }
    void clipped_faces(ClipBuilder& b){
        auto& c=*b.context;
        const auto& proof=*c.proof;
        auto& w=b.w();
        // Root patches carry actual selected finite projections, not whole carriers.
        for(std::size_t ci=0;ci<c.cells.size();++ci){
            auto& cell=c.cells[ci];
            for(unsigned height=0;height<2;++height){
                auto source=proof.height_order[height];
                auto lo=cell.atlas->planes()[2*source].spec.key,hi=cell.atlas->planes()[2*source+1].spec.key;
                auto selected=clip_accept(select_with_work(*cell.atlas,clip_selector({
                    {
                        lo,proof.sources[source].increasing>0?Sign::Negative:Sign::Positive
                    },{
                        hi,proof.sources[source].increasing>0?Sign::Positive:Sign::Negative
                    }
                }),b.work));
                support_internal::require(selected.completeness()==LineCompleteness::Complete,"ORDERED_CLIP_PATCH_UNRESOLVED","complete trimmed original root selection required");
                for(const auto& component:selected.components()){
                    b.limit(c.faces.size(),b.request.limits.maximum_faces,"TOPOLOGY_FACE_BUDGET");
                    b.reserve(b.work);
                    auto area=clip_accept(area_with_work(*cell.atlas,selected,component.id,b.work));
                    auto sample=interior(*cell.atlas,{
                        selected,area
                    },w);
                    auto lower=clip_projection_component(c,ci,height,sample,b.work),upper=clip_projection_component(c,ci,height+1,sample,b.work);
                    support_internal::require(lower&&upper,"ORDERED_CLIP_PATCH_SIDES","root patch must have both actual positive-width component sides");
                    ClipFace face;
                    face.cell=ci;
                    face.role=FaceRole::MaterialInterface;
                    face.finite.source=source;
                    face.finite.area=area;
                    face.finite.selection=selected;
                    face.projection=ClipSelection{
                        selected,std::move(area)
                    };
                    face.finite.lower=cell.lower;
                    face.finite.upper=cell.upper;
                    face.components[proof.sources[source].increasing>0?0:1]=lower;
                    face.components[proof.sources[source].increasing>0?1:0]=upper;
                    face.finite.key=b.key("root/cell/"+std::to_string(ci)+"/source/"+std::to_string(source)+"/component/"+std::to_string(component.id));
                    for(unsigned slot=0;slot<2;++slot){
                        auto original=slot==0?source:1-source;
                        w.record();
                        face.source_slots.push_back(original);
                        face.effective_sources.push_back(slot==0);
                    }
                    const auto& negative=*proof.layers[c.components[face.components[0].value()].layer].interpretation.query.material;
                    const auto& positive=*proof.layers[c.components[face.components[1].value()].layer].interpretation.query.material;
                    auto tags=clip_accept(surfaces_with_work(c.definition,proof.sources[source].id,negative,positive,b.work));
                    support_internal::require(tags.complete,"ORDERED_SURFACE_TAGS","complete original root patch tags required");
                    face.finite.tags=std::move(tags.tags);
                    w.record(24);
                    cell.faces.push_back(c.faces.size());
                    c.faces.push_back(std::move(face));
                }
            }
        }
        // Exterior physical planes. Shared planes are the separate S-task stage.
        for(std::size_t ci=0;ci<c.cells.size();++ci)for(unsigned axis=0;axis<3;++axis)for(unsigned upper=0;upper<2;++upper){
            const auto& cell=c.cells[ci];
            auto index=cell.key.index[axis]+upper;
            auto low=b.request.grid.first_cell[axis],high=low+static_cast<std::int64_t>(c.grid.cell_shape[axis]);
            if(index!=low&&index!=high)continue;
            GridFaceKey key{
                cell.key.grid,cell.key.version,cell.key.layer,static_cast<int>(axis),index,{
                }
            };
            unsigned t=0;
            for(unsigned a=0;a<3;++a)if(a!=axis)key.tangent_index[t++]=cell.key.index[a];
            std::array<std::optional<std::size_t>,2> cells;
            cells[upper?0:1]=ci;
            clip_append_plane(b,clipped_physical_plane(b,key,cells,b.work));
        }
    }
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
