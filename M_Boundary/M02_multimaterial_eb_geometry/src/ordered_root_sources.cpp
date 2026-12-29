// SPDX-License-Identifier: GPL-3.0-only
#include "ordered_root_support_detail.hpp"
namespace algoplasma::geometry::implicit::detail {
void OrderedBuilder::limit(std::size_t n,std::size_t maximum,const char* code){
    if(n>=maximum){support_internal::latch(work,{code,"ordered material scale quota before allocation","ordered material"});fail(work.failure->code,work.failure->message,work.failure->location);}
}
void OrderedBuilder::relation(std::size_t n){
    if(n>request.limits.maximum_relations-relations){support_internal::latch(work,{"TOPOLOGY_RELATION_BUDGET","ordered material relation quota before append","ordered material"});fail(work.failure->code,work.failure->message,work.failure->location);}
    w().record(n);relations+=n;
}
void OrderedBuilder::reserve_piece(){
    limit(pieces,request.limits.maximum_pieces,"TOPOLOGY_PIECE_BUDGET");if(reserve_piece_hook)reserve_piece_hook();w().record();++pieces;
}
std::string OrderedBuilder::key(const std::string& local){
    auto bytes=w().sum(context->identity->size(),w().sum(local.size(),128));
    support_internal::require(bytes<=request.limits.maximum_identity_characters,"TOPOLOGY_KEY_BUDGET","bounded complete ordered support identity required");
    w().record(w().product(2,bytes));return checked_key({*context->identity,local},request.limits.maximum_identity_characters);
}
AlgebraicPartition ordered_plane_proof(OrderedBuilder& b,int axis,const std::array<const SourceId*,2>& sources,std::size_t count,const std::string& height){return root_plane_proof(*b.context,b.work,axis,sources,count,height);}
void ordered_sources(OrderedBuilder& b,std::vector<Diagnostic>& diagnostics){prove_ordered_root_sources(*b.context,b.request,b.work,b.preferred_axis,[&]{b.reserve_piece();},diagnostics);}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
