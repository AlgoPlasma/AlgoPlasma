// SPDX-License-Identifier: GPL-3.0-only
#include "single_source_material_detail.hpp"
#include "shared_analysis_budget.hpp"
#include "compact_topology_signature.hpp"
#include <iostream>
#include <stdexcept>
namespace g=algoplasma::geometry;
namespace v=g::implicit;
namespace d=v::detail;
namespace {
std::size_t checks=0;
void check(bool b,const char* message){++checks;if(!b)throw std::runtime_error(message);}
template<class T>T take(g::Result<T> r){if(!r){for(const auto& e:r.diagnostics)std::cerr<<e.code<<":"<<e.message<<'\n';throw std::runtime_error("outer failure");}return std::move(*r.value);}
v::AnalysisBudget budget(){v::AnalysisBudget b;b.maximum_records=b.maximum_nodes=b.maximum_comparisons=2097152;b.maximum_evaluations=524288;b.maximum_traces=4096;return b;}
v::CheckedDefinition definition(){v::Input in;in.functions={{{"f"},"z-x*x"}};in.materials={{"minus"},{"plus"}};in.rules={{{"n"},{"minus"},"f<0"},{{"p"},{"plus"},"f>0"}};return take(v::check(in));}
v::FaceAssemblyRequest face_request(){v::FaceAssemblyRequest r;r.source={"f"};r.geometry_version="quota-original";r.grid.id="quota-grid";r.grid.version="1";r.grid.edges={{{"-0.5","0.5"},{"-1","1"},{"-0.5","0.5"}}};r.budget=budget();return r;}
void pieces(){
    auto f=face_request();v::CellRequest c;c.source=f.source;c.budget=f.budget;
    for(unsigned a=0;a<3;++a){c.lower[a]=f.grid.edges[a][0];c.upper[a]=f.grid.edges[a][1];}
    auto def=definition();
    for(std::size_t cap:{0u,1u}){
        d::AnalysisWork work{f.budget,{}};d::SingleSourceMaterialQuota quota(cap,1);
        auto cell=take(d::cell_with_work(def,c,work,&quota));
        check(quota.pieces()==cap&&quota.pieces_materialized()==cap,"reservation matches actual created root area prefix");
        check(quota.piece_factory_entries()==cap,"zero quota never enters real root area factory; healthy quota enters once");
        if(!cap){check(cell.completeness()!=v::LineCompleteness::Complete&&cell.root_surfaces().empty(),"real nonempty root area is not created at zero quota");check(work.failure&&work.failure->code=="TOPOLOGY_PIECE_BUDGET","actual root allocation hook latches first reason");}
        else check(cell.completeness()==v::LineCompleteness::Complete&&cell.root_surfaces().size()==1,"healthy quota creates the actual original root once");
    }
    for(std::size_t cap:{1u,10u,11u}){
        d::AnalysisWork work{f.budget,{}};d::SingleSourceMaterialQuota quota(cap,1);
        auto faces=take(d::faces_with_work(def,f,work,{},nullptr,&quota));
        check(quota.pieces()==cap&&quota.pieces_materialized()==cap,"real local plus grid face construction respects exact reserved prefix");
        check(quota.piece_factory_entries()==cap,"denied grid quota does not enter another actual area factory");
        check(faces.assembly.has_value()==(cap==11),"one actual root and ten actual grid pieces, no partial assembly");
        if(cap!=11)check(quota.failure()&&quota.failure()->code=="TOPOLOGY_PIECE_BUDGET","grid area hook retains its first scale reason");
    }
}
void bindings(const v::CheckedDefinition& def,const v::FaceAssemblyRequest& face){
    v::ImplicitTopologyRequest request;request.version="real-binding-source";request.boundary.preparation.faces=face;
    auto actual=take(v::build_implicit_topology(def,request));check(actual.snapshot.has_value(),"real original complex available for hook control");
    auto complex=*actual.snapshot->boundary_complex();v::MaterialTopologyRequest material;material.version=request.version;material.geometry_version=request.boundary.preparation.faces.geometry_version;material.grid=request.boundary.preparation.faces.grid;material.budget=budget();
    for(std::size_t cap:{0u,1u}){
        d::AnalysisWork work{budget(),{}};d::AnalysisScope scope(work);d::SingleSourceMaterialQuota quota(11,cap);
        d::ImplicitTopologyData data;auto name=std::make_shared<const std::string>(actual.snapshot->identity_key());
        data.input=std::make_shared<const d::ImplicitTopologyInput>(def,d::SingleSourceMaterialBackend{material,request,complex,11,1},name);
        d::TopologyBuilder builder(data,work,&quota);bool stopped=false;
        try{d::topology_materials(builder);d::topology_faces(builder);}catch(const d::Failure& e){check(e.diagnostic.code=="TOPOLOGY_SOURCE_BINDING_BUDGET","actual direction constructor stops at its own quota");stopped=true;}
        std::size_t created=0;for(const auto& f:data.faces)created+=f.direction.kind==v::ImplicitDirectionKind::SourceGradient;
        check(stopped==(cap==0)&&created==cap&&quota.bindings()==cap&&quota.bindings_materialized()==cap,"no stored direction annotation before its successful binding reservation");
        check(quota.binding_factory_entries()==cap,"zero quota excludes actual SourceGradient factory invocation, not just its append");
    }
}
void whole_zero(){
    v::Input in;in.functions={{{"f"},"z+z*z*z"}};in.materials={{"minus"},{"plus"}};
    in.rules={{{"n"},{"minus"},"f<0"},{{"p"},{"plus"},"f>0"}};
    auto def=take(v::check(in));auto r=face_request();r.grid.edges[2]={"-1","0","1"};
    d::AnalysisWork source_work{budget(),{}};
    auto actual=take(d::faces_with_work(def,r,source_work));
    check(actual.assembly&&actual.assembly->whole_zero_faces().size()==1,"actual old geometry has the shared WholeZero support");
    const auto& data=d::FacesAccess::get(*actual.assembly);
    for(std::size_t cap:{0u,1u}){
        d::AnalysisWork work{budget(),{}};d::AnalysisScope scope(work);
        auto seeds=d::grid_faces(*data.input);std::optional<d::FaceSeed> seed;
        for(const auto& s:seeds)if(s.key.axis==2&&s.key.fixed_index==1)seed=s;
        check(seed.has_value(),"real canonical shared face seed found");
        d::FaceContext context;context.input=data.input;context.seed=*seed;
        for(unsigned side=0;side<2;++side){check(seed->cells[side].has_value(),"both original physical neighbors exist");context.neighbors[side]=data.cells.at(*seed->cells[side]);}
        d::SingleSourceMaterialQuota quota(cap,1);bool stopped=false;
        try{d::analyze_face(context,work,&quota);}catch(const d::Failure& e){stopped=true;check(e.diagnostic.code=="TOPOLOGY_PIECE_BUDGET","real WholeZero factory is gated by owning-piece quota");}
        check(stopped==(cap==0)&&context.zero.has_value(),"original WholeZero proof is real before finite rectangle construction");
        check(context.rectangle.size()==(cap?8u:0u),"zero quota prevents all real WholeZero rectangle boundary construction");
        check(quota.piece_factory_entries()==cap&&quota.pieces_materialized()==cap,"actual rectangle factory entry is zero before failed reservation");
    }
    bindings(def,r); // Exercise the separate actual WholeZero direction branch.
}
void stopped(){
    d::AnalysisWork work{budget(),{}};work.budget.maximum_records=0;
    {d::AnalysisScope scope(work);try{d::charge_record();}catch(const d::Failure&){}}
    check(work.failure&&work.failure->code=="ANALYSIS_RECORD_BUDGET","real record stop was latched");
    const auto first=*work.failure;const auto prefix=work.used;work.budget.maximum_nodes=0;
    d::SingleSourceMaterialQuota quota(1,1);
    std::size_t entered=0;
    for(bool binding:{false,true}){
        auto factory=[&]{++entered;return 1;};
        try{if(binding)(void)quota.create_binding(work,factory);else (void)quota.create_piece(work,factory);check(false,"stopped work must not reserve");}
        catch(const d::Failure& e){check(e.diagnostic.code==first.code&&e.diagnostic.message==first.message&&e.diagnostic.location==first.location,"cross-resource reentry preserves immutable first diagnostic");}
        check(d::equal_consumption(work.used,prefix)&&quota.pieces()==0&&quota.bindings()==0&&entered==0&&quota.piece_factory_entries()==0&&quota.binding_factory_entries()==0,"stopped reentry neither charges nor enters either factory");
    }
}
bool same(const g::Diagnostic& a,const g::Diagnostic& b){return a.code==b.code&&a.message==b.message&&a.location==b.location;}
template<class F>g::Diagnostic attempt(d::AnalysisWork& work,F action){
    try{d::AnalysisScope scope(work);action();}
    catch(const d::Failure& e){return e.diagnostic;}
    throw std::runtime_error("expected real child stop");
}
void shared_first(){
    for(bool binding:{false,true})for(bool reverse:{false,true}){
        auto b=budget();b.maximum_records=0;
        d::AnalysisWork parent{b,{}};parent.used.nodes=3;
        auto gate=std::make_shared<d::SharedAnalysisBudget>(parent);
        d::AnalysisWork a{b,{},std::nullopt,gate},later{b,{},std::nullopt,gate};
        d::SingleSourceMaterialQuota quota(0,0);
        auto owning=[&]{if(binding)quota.reserve_binding(a);else quota.reserve_piece(a);};
        auto records=[&]{d::charge_record();};
        const auto first=reverse?attempt(later,records):attempt(a,owning);
        const auto prefix=gate->increment();
        const auto follow=reverse?attempt(a,owning):attempt(later,records);
        check(same(first,follow)&&d::equal_consumption(prefix,gate->increment()),"late child preserves all original diagnostic fields and eight gate counters");
        bool remaining=false;
        try{(void)gate->remaining(d::AnalysisResource::Nodes);}catch(const d::Failure& e){remaining=same(e.diagnostic,first);}
        check(remaining,"remaining query recognizes owning and analysis first reasons");
        d::SingleSourceMaterialQuota spare(5,5);std::size_t entered=0;
        auto factory=[&]{++entered;return 1;};
        const auto reject=attempt(a,[&]{if(binding)(void)spare.create_binding(a,factory);else (void)spare.create_piece(a,factory);});
        check(same(reject,first)&&entered==0&&spare.pieces()==0&&spare.bindings()==0&&d::equal_consumption(prefix,gate->increment()),"stopped shared gate rejects even a fresh quota with available capacity");
        // Exercise the admission serialization point directly: it must reject
        // after the gate stops even if a preceding node entry was accepted.
        std::atomic<std::size_t> available{0};
        const auto* code=gate->reserve_owning(binding?d::SharedOwningQuota::SourceBindings:d::SharedOwningQuota::Pieces,available,5);
        check(code&&same(d::analysis_failure_diagnostic(code),first)&&available==0,"no owning increment can slip through the gate-stop/admission window");
        const auto again=attempt(a,owning);check(same(again,first),"stopped reentry keeps complete original cause");
        auto total=a.used;d::add_consumption(total,later.used);gate->merge(parent,total);
        check(parent.failure&&same(*parent.failure,first)&&parent.used.nodes==3+total.nodes&&parent.used.records==0,"merge preserves exact first cause and nonzero accepted prefix");
    }
}
void compact_signature(){
    using Codec=d::CompactTopologySignature;
    auto emit=[](std::string_view input,std::size_t step,std::size_t limit,bool accepted){
        std::string out;
        Codec stream(out,limit);
        bool ok=stream.begin();
        while(ok&&!input.empty()){
            const auto part=input.substr(0,step);
            ok=stream.write(part);input.remove_prefix(part.size());
        }
        if(ok)ok=stream.finish();
        check(ok==accepted&&out.size()<=limit,"exact quota at a token or final partial base64 digit");
        return out;
    };
    // Independent wire fixtures. ABCD and AB\xb3\x35 share hash slot 14093
    // but have different bytes. A distance-one match requires forward copying.
    const auto pinned=[&](std::string_view input,std::string_view expected){
        check(emit(input,1,expected.size(),true)==expected,"canonical v2 token bytes");
        emit(input,256,expected.size()-1,false);
    };
    pinned(std::string_view("\x00\x7f\x80\xff",4),"!APGT2!AwB_gP8");
    pinned("AAAAAAAA","!APGT2!AEGDAAE");
    pinned("ABCDABCD","!APGT2!A0FCQ0SAAAQ");
    pinned("ABCD!AB\xb3\x35","!APGT2!CEFCQ0QhQUKzNQ");
    std::string fields;
    for(int i=0;i<8193;++i)fields+="ABCD";
    const auto canonical=emit(fields,fields.size(),fields.size(),true);
    check(emit(fields,13,canonical.size(),true)==canonical,"write boundaries never choose block boundaries");
    emit(fields,32768,canonical.size()-1,false);
    fields.back()='X';
    check(emit(fields,101,fields.size(),true)!=canonical,"last block is part of the exact signature");
}
// Exercise the real field writer at the format boundary, without creating
// millions of geometry objects. Only a private copy of a cell key is padded.
void format_boundary(){
    using Codec=d::CompactTopologySignature;
    const auto face=face_request();
    v::MaterialTopologyRequest request;
    request.version="format";request.geometry_version=face.geometry_version;request.grid=face.grid;request.budget=budget();
    auto built=take(v::build_material_topology(definition(),request));
    check(built.snapshot.has_value(),"source graph for the signature boundary test");
    auto data=d::ImplicitTopologyAccess::get(*built.snapshot);
    const auto& cell=data.cells.front().key;
    const auto other=data.signature.size()-cell.size()-std::to_string(cell.size()).size()-1;
    // The padded key has eight decimal length digits plus a colon.
    data.cells.front().key.assign(Codec::legacy_limit-other-9,'K');
    auto write=[&](std::size_t cap,bool expected){
        auto input=std::make_shared<d::ImplicitTopologyInput>(*data.input);
        std::get<d::SingleSourceMaterialBackend>(input->backend).geometry_request.maximum_signature_characters=cap;
        data.input=std::move(input);data.signature.clear();
        auto b=budget();b.maximum_records=1u<<26;
        d::AnalysisWork work{b,{}};d::AnalysisScope scope(work);d::TopologyBuilder builder(data,work);
        try{d::topology_signature(builder);check(expected,"signature exceeds target size");}
        catch(const d::Failure& failure){
            check(!expected&&failure.diagnostic.code=="TOPOLOGY_SIGNATURE_BUDGET"&&work.failure&&
                  work.failure->code==failure.diagnostic.code,"short limit keeps the original budget cause");
        }
        check(data.signature.size()<=cap,"no partial write may exceed the output quota");
    };
    write(Codec::legacy_limit,true);
    check(data.signature.size()==Codec::legacy_limit&&data.signature.front()!='!',"exactly 16 MiB still uses v1");
    write(Codec::legacy_limit-1,false);
    data.cells.front().key.push_back('K');
    write(Codec::legacy_limit,true);
    const auto encoded=data.signature;
    check(encoded.compare(0,Codec::version.size(),Codec::version)==0,"the next byte selects v2");
    write(encoded.size()-1,false);
    write(encoded.size(),true);
    check(data.signature==encoded,"recovery, exact quota and version independent of output capacity");
}
}
int main(){try{compact_signature();format_boundary();pieces();bindings(definition(),face_request());whole_zero();stopped();shared_first();std::cout<<"PASS quota-construction checks="<<checks<<'\n';return 0;}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 12:20 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 12:22 +0800 | Kunpeng Zhong | edit (Codex-assisted)
