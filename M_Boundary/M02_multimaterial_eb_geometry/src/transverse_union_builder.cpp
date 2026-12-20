// SPDX-License-Identifier: GPL-3.0-only
#include "transverse_union_detail.hpp"
namespace algoplasma::geometry::implicit::detail {
std::shared_ptr<const TransverseUnionContext> transverse_union_build(TransverseBuilder& parent,ImplicitTopologyData& out){
    if(geometry_internal::stopped(parent.work))fail(parent.work.failure->code,parent.work.failure->message,parent.work.failure->location);
    TransverseUnionBuilder builder(parent);
    transverse_union_components(builder);transverse_union_aliases(builder);transverse_union_faces(builder);
    transverse_union_skeleton(builder);transverse_union_publish(builder,out);
    return builder.context;
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
