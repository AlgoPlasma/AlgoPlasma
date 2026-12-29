// SPDX-License-Identifier: GPL-3.0-only
#include "ordered_root_support_detail.hpp"
namespace algoplasma::geometry::implicit::detail {
namespace {
template<class T>T require(Result<T> result){
    rethrow_numeric_environment_failure(result.diagnostics);
    if(!result){const auto& e=result.diagnostics.at(0);fail(e.code,e.message,e.location);}
    return std::move(*result.value);
}
StrictSelector layer_selector(const OrderedLayer& layer){
    return {{{SelectorOp::Atom,{"ordered-source-0"},layer.signs[0],0,0},
             {SelectorOp::Atom,{"ordered-source-1"},layer.signs[1],0,0},
             {SelectorOp::And,{},Sign::Unresolved,0,1}},2};
}
}
void ordered_faces(OrderedBuilder& b){
    auto& c=*b.context;auto& w=b.w();
    for(int axis=0;axis<3;++axis)for(unsigned upper=0;upper<2;++upper){
        AlgebraicRequest request;request.budget=b.work.budget;
        unsigned j=0;for(int a=0;a<3;++a)if(a!=axis){request.axes[j]=a;request.lower[j]=c.lower[a];request.upper[j]=c.upper[a];++j;}
        auto fixed=upper?c.upper[axis]:c.lower[axis];
        for(unsigned s=0;s<2;++s){w.record(8);request.planes.push_back({{"ordered-source-"+std::to_string(s)},c.sources[s].id,fixed,"original joint material face"});}
        auto partition=require(algebraic_with_work(c.definition,std::move(request),b.work));
        support_internal::require(partition.completeness()==LineCompleteness::Complete,"ORDERED_FACE_UNRESOLVED","each physical face requires complete original joint algebraic coverage");
        GridFaceKey grid{c.cell.grid,c.cell.version,c.cell.layer,axis,c.cell.index[axis]+upper,{}};
        grid.tangent_index={c.cell.index[partition.request().axes[0]],c.cell.index[partition.request().axes[1]]};
        FaceChart chart{axis,partition.request().axes,fixed,partition.request().lower,partition.request().upper};
        auto pi=c.planes.size();w.record();c.planes.push_back({std::move(chart),std::move(grid),std::move(partition)});
        const auto& p=c.planes.back().partition;
        for(unsigned layer=0;layer<3;++layer){
            auto selection=require(select_with_work(p,layer_selector(c.layers[layer]),b.work));
            support_internal::require(selection.completeness()==LineCompleteness::Complete,"ORDERED_SELECTION_UNRESOLVED","joint original layer selection must be complete");
            // Distinct open strips stay distinct. No seed point assigns a
            // material to an unproved union of components.
            for(const auto& component:selection.components()){
                b.limit(c.faces.size(),b.request.limits.maximum_faces,"TOPOLOGY_FACE_BUDGET");
                b.reserve_piece();
                auto area=require(area_with_work(p,selection,component.id,b.work));
                OrderedFace face;face.key=b.key("grid/"+std::to_string(axis)+"/"+std::to_string(upper)+"/layer/"+std::to_string(layer)+"/component/"+std::to_string(component.id));
                face.plane=pi;face.area=std::move(area);face.selection=selection;
                face.layers[upper?0:1]=layer;
                w.record();c.faces.push_back(std::move(face));
            }
        }
        // Every two-dimensional original chamber must be assigned exactly
        // once by the three proved reachable layer sign vectors.
        for(const auto& cell:p.strata())if(cell.dimension==2){
            w.node();unsigned count=0;
            for(std::size_t fi=0;fi<c.faces.size();++fi){const auto& face=c.faces[fi];if(face.plane!=pi)continue;const auto selected=SelectionAccess::owned(*face.selection);count+=selected->membership.at(cell.id)==face.area->component();}
            support_internal::require(count==1,"ORDERED_FACE_COVERAGE","all original joint 2D chambers require exactly one reachable layer owner");
        }
    }
    for(unsigned height=0;height<2;++height){
        b.limit(c.faces.size(),b.request.limits.maximum_faces,"TOPOLOGY_FACE_BUDGET");
        // Reuses the root already reserved with its actual original owning cell.
        auto si=c.height_order[height];auto& source=c.sources[si];
        OrderedFace face;face.key=b.key("root/source/"+source.id.value);face.source=si;
        // Face direction is original negative->positive, independent of height.
        face.layers[source.increasing>0?0:1]=height;
        face.layers[source.increasing>0?1:0]=height+1;
        const auto& negative=*c.layers[*face.layers[0]].interpretation.query.material;
        const auto& positive=*c.layers[*face.layers[1]].interpretation.query.material;
        auto tags=require(surfaces_with_work(c.definition,source.id,negative,positive,b.work));
        support_internal::require(tags.complete,"ORDERED_SURFACE_TAGS","actual source sides require complete original tag interpretation");
        face.tags=std::move(tags.tags);w.record();c.faces.push_back(std::move(face));
    }
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
