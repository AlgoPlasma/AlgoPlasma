// SPDX-License-Identifier: GPL-3.0-only
#include "ordered_grid_detail.hpp"
namespace algoplasma::geometry::implicit::detail {
namespace {
std::size_t donor_face(const OrderedRootContext& c,const GridFaceKey& key,std::size_t layer){
    std::optional<std::size_t> result;
    for(std::size_t i=0;i<c.faces.size();++i){const auto& face=c.faces[i];if(!face.plane||!(c.planes[*face.plane].grid_face==key))continue;if(face.layers[0]!=layer&&face.layers[1]!=layer)continue;support_internal::require(!result,"ORDERED_SHARED_GROUP","each actual layer has one complete finite strip on a shared face");result=i;}
    support_internal::require(result.has_value(),"ORDERED_SHARED_GROUP","actual donor finite strip absent");return *result;
}
}
void ordered_grid_shared(OrderedGridBuilder& b){
    ordered_grid_stage(b,b.data->shared.size(),b.execution->faces,[&](std::size_t i,AnalysisWork& work){auto& shared=b.data->shared[i];geometry_internal::Ledger ledger(work);auto& w=ledger.w;const auto& negative=*b.data->cells[shared.cells[0]].geometry;const auto& positive=*b.data->cells[shared.cells[1]].geometry;
        support_internal::require(negative.definition_identity&&positive.definition_identity&&*negative.definition_identity==*positive.definition_identity,"ORDERED_SHARED_DEFINITION","two donors must own the same checked original definition");
        for(unsigned layer=0;layer<3;++layer){b.reserve_piece(work);for(unsigned side=0;side<2;++side)shared.donor_faces[side][layer]=donor_face(side?positive:negative,shared.face,layer);
            const auto& a=negative.faces[shared.donor_faces[0][layer]];const auto& z=positive.faces[shared.donor_faces[1][layer]];
            const auto& p=negative.planes[*a.plane];const auto& q=positive.planes[*z.plane];
            support_internal::require(p.chart.normal_axis==q.chart.normal_axis&&p.chart.axes==q.chart.axes&&compare_parameters(p.chart.fixed,q.chart.fixed)==0,"ORDERED_SHARED_CHART","same physical face and coordinate chart required");
            for(unsigned axis=0;axis<2;++axis){w.comparison();support_internal::require(compare_parameters(p.partition.request().lower[axis],q.partition.request().lower[axis])==0&&compare_parameters(p.partition.request().upper[axis],q.partition.request().upper[axis])==0,"ORDERED_SHARED_DOMAIN","complete projection rectangles must match exactly");}
            support_internal::require(a.selection&&z.selection&&a.area&&z.area&&p.partition.completeness()==LineCompleteness::Complete&&q.partition.completeness()==LineCompleteness::Complete,"ORDERED_SHARED_COVERAGE","both donor selections need complete finite support");
            for(unsigned s=0;s<2;++s){w.comparison();support_internal::require(negative.sources[s].id==positive.sources[s].id&&negative.layers[layer].signs[s]==positive.layers[layer].signs[s],"ORDERED_SHARED_SOURCE","equal domains use the same original source and complete strict sign predicate");}
            support_internal::require(negative.layers[layer].interpretation.query.material==positive.layers[layer].interpretation.query.material,"TOPOLOGY_MATERIAL_EVIDENCE","a genuine shared opening needs equal actual material");
            // Same original functions, exact physical rectangle and complete
            // conjunction of signs imply equality of the entire finite set.
            // No point sample, area number or native ordinal proves equality.
        }
        shared.equal_complete_domain=true;return true;
    });
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
