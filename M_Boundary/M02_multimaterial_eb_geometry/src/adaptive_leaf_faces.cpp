// SPDX-License-Identifier: GPL-3.0-only
#include "adaptive_leaf_cover.hpp"
#include "local_cell_analysis_detail.hpp"
#include "single_source_material_quota.hpp"
#include <algorithm>
#include <limits>

namespace algoplasma::geometry::implicit::detail {
struct AdaptiveLeafFaceInventory {
    struct Record {
        FaceAnalysis analysis;
        std::array<std::optional<std::size_t>,2> leaves;
        std::vector<AdaptiveLeafFacePatch> patches;
        std::optional<WholeZeroFaceSupport> zero;
    };
    AdaptiveLeafCoverRef cover;
    std::vector<Record> records;
};

struct AdaptiveLeafFaceInventoryAccess {
    static const AdaptiveLeafFaceInventory* get(const AdaptiveLeafFacesOutcome& out){return out.inventory_.get();}
    static void set(AdaptiveLeafFacesOutcome& out,std::shared_ptr<const AdaptiveLeafFaceInventory> inventory){
        out.inventory_=std::move(inventory);
    }
};

namespace {
using geometry_internal::Q;
using geometry_internal::Work;
using Slots=std::array<std::optional<std::size_t>,2>;
using local_cell_internal::account_text;

void require(bool condition,const char* code,const char* message){
    if(!condition)fail(code,message,"adaptive leaf faces");
}

void remember_inventory(AdaptiveLeafFacesOutcome& out){
    charge_record(out.faces.size()+1);
    auto inventory=std::make_shared<AdaptiveLeafFaceInventory>(AdaptiveLeafFaceInventory{out.cover,{}});
    inventory->records.reserve(out.faces.size());
    for(const auto& face:out.faces){
        charge_node();charge_record(face.patches.size());
        AdaptiveLeafFaceInventory::Record record{*face.analysis,face.leaves,{},face.zero};
        record.patches.reserve(face.patches.size());
        for(const auto& patch:face.patches){
            charge_node();account_text(patch.material.value);record.patches.push_back(patch);
        }
        inventory->records.push_back(std::move(record));
    }
    AdaptiveLeafFaceInventoryAccess::set(out,std::move(inventory));
}

struct LeafBox {
    std::array<Q,3> lower,upper;
    std::array<Q,6> represented;
};

struct TokenOrder {
    bool operator()(std::string_view a,std::string_view b) const{charge_comparison();return a<b;}
};

class SharedFaces {
public:
    SharedFaces(AdaptiveLeafFacesOutcome& out,const AdaptiveLeafFaceLimits& limits,AnalysisWork& work,
                SingleSourceMaterialQuota* public_pieces,bool independent_tile_limits)
        :out_(out),work_(work),ledger_(work),
         maximum_faces_(independent_tile_limits?limits.maximum_faces:std::min(limits.maximum_faces,out.cover.request().faces.maximum_faces)),
         patches_(independent_tile_limits?limits.maximum_patches:std::min(limits.maximum_patches,out.cover.request().faces.maximum_patches),0),
         public_pieces_(public_pieces){
        ledger_.limits.proof_records=std::numeric_limits<std::size_t>::max();
    }

    void build(){
        check_leaf_source_work(work_);
        require(out_.cover.complete(),"ADAPTIVE_FACE_COVERAGE","shared faces require a complete owning adaptive cover");
        const auto& physical=out_.cover.physical_grid();
        const auto& faces=out_.cover.request().faces;
        local_cell_internal::account_grid(physical.original);local_cell_internal::account_grid(faces.grid);
        account_text(faces.source.value);account_text(faces.geometry_version);
        charge_record(3);
        input_=std::make_shared<const FacesInput>(FacesInput{out_.cover.definition(),faces,physical,std::nullopt});
        auto& w=ledger_.w;
        w.record(w.product(leaves().size(),12));boxes_.reserve(leaves().size());
        for(std::size_t leaf=0;leaf<leaves().size();++leaf){
            w.node();LeafBox box;
            const auto& address=attempt(leaf);
            for(std::size_t a=0;a<3;++a){
                box.lower[a]=coordinate(address.lower[a]);
                box.upper[a]=coordinate(address.upper[a]);
            }
            boxes_.push_back(std::move(box));
        }
        for(std::size_t leaf=0;leaf<leaves().size();++leaf)for(int axis=0;axis<3;++axis){
            check_leaf_source_work(work_);
            if(on_lower_root(attempt(leaf).path,axis))add(axis,{std::nullopt,leaf});
            visit_positive(leaf,axis);
        }
        verify_coverage();
        if(out_.diagnostics.empty()){remember_inventory(out_);out_.complete=true;}
    }

private:
    AdaptiveLeafFacesOutcome& out_;
    AnalysisWork& work_;
    geometry_internal::Ledger ledger_;
    const std::size_t maximum_faces_;
    SingleSourceMaterialQuota patches_;
    SingleSourceMaterialQuota* public_pieces_;
    std::shared_ptr<const FacesInput> input_;
    std::vector<LeafBox> boxes_;
    std::vector<std::size_t> touching_;
    // Token storage belongs to the original retained cover and is immutable.
    std::map<std::string_view,Q,TokenOrder> coordinates_;

    const std::vector<AdaptiveLeaf>& leaves() const{return out_.cover.leaves();}
    const LocalCellAnalysisAttempt& attempt(std::size_t leaf) const{return out_.cover.nodes()[leaves()[leaf].node].attempt;}

    const Q& coordinate(const std::string& token){
        auto found=coordinates_.lower_bound(token);
        if(found!=coordinates_.end()&&found->first==token)return found->second;
        auto value=geometry_internal::decimal_number(token,ledger_.w);
        ledger_.w.record();
        return coordinates_.emplace_hint(found,token,std::move(value))->second;
    }

    const AdaptiveLeafNode& visit(std::size_t node){
        charge_node();++out_.statistics.tree_visits;
        return out_.cover.nodes().at(node);
    }

    bool on_lower_root(const std::vector<std::size_t>& path,int axis){
        const auto bit=std::size_t(4u>>axis);
        for(auto entry:path){charge_node();if(entry&bit)return false;}
        return true;
    }

    void visit_positive(std::size_t leaf,int axis){
        const auto bit=std::size_t(4u>>axis);
        const auto& path=attempt(leaf).path;
        auto turn=path.size();
        while(turn>0){charge_node();if(!(path[turn-1]&bit))break;--turn;}
        if(turn==0){add(axis,{leaf,std::nullopt});return;}

        // Move up to the first ancestor with an upper neighbour. Follow the
        // original tangential path on that side until a coarse leaf is found
        // or the original leaf depth is reached.
        const auto branch=turn-1;
        std::size_t adjacent=0;
        for(std::size_t depth=0;depth<path.size();++depth){
            const auto& node=visit(adjacent);
            if(node.leaf){add(axis,{leaf,*node.leaf});return;}
            require(node.first_child.has_value(),"ADAPTIVE_FACE_COVERAGE","opposite branch has no owning leaf or children");
            auto octant=path[depth];
            if(depth==branch)octant|=bit;
            else if(depth>branch)octant&=~bit;
            adjacent=*node.first_child+octant;
        }

        // Every descendant of the adjacent tile on the low normal side has
        // positive tangential overlap. Descendants behind that tile cannot
        // touch it and are never visited.
        charge_record();touching_.push_back(adjacent);
        while(!touching_.empty()){
            const auto current=touching_.back();touching_.pop_back();
            const auto& node=visit(current);
            if(node.leaf){add(axis,{leaf,*node.leaf});continue;}
            require(node.first_child.has_value(),"ADAPTIVE_FACE_COVERAGE","touching subtree does not own all child faces");
            charge_record(4);
            for(std::size_t octant=8;octant>0;--octant)if(!((octant-1)&bit))touching_.push_back(*node.first_child+octant-1);
        }
    }

    void chart_geometry(int axis,const Slots& slots,FaceChart& chart){
        auto& w=ledger_.w;
        const auto& exterior=out_.cover.physical_grid().exact_edges[axis];
        const auto lower=slots[0],upper=slots[1];
        require(lower||upper,"ADAPTIVE_FACE_COVERAGE","a finite face needs at least one original region side");
        if(lower&&upper){
            w.comparison();
            require(*lower!=*upper&&boxes_[*lower].upper[axis]==boxes_[*upper].lower[axis],
                "ADAPTIVE_FACE_NEIGHBOR","opposite leaves must share the same exact coordinate plane");
        }else{
            w.comparison();
            const bool high=bool(lower);
            const auto bound=w.derived(exterior[high?1:0]);
            const auto& side=high?boxes_[*lower].upper[axis]:boxes_[*upper].lower[axis];
            require(side==bound,"ADAPTIVE_FACE_EXTERIOR","an absent neighbour must lie on an actual physical root plane");
        }
        chart.normal_axis=axis;
        const auto& fixed=lower?attempt(*lower).upper[axis]:attempt(*upper).lower[axis];
        account_text(fixed);chart.fixed=fixed;
        Q area(1);
        int slot=0;
        for(int a=0;a<3;++a)if(a!=axis){
            chart.axes[slot]=a;
            const auto one=lower?*lower:*upper;
            const auto two=upper?*upper:*lower;
            w.comparison();const auto lo=boxes_[one].lower[a]<boxes_[two].lower[a]?two:one;
            w.comparison();const auto hi=boxes_[one].upper[a]>boxes_[two].upper[a]?two:one;
            const auto& low=boxes_[lo].lower[a];const auto& high=boxes_[hi].upper[a];
            w.comparison();require(low<high,"ADAPTIVE_FACE_AREA","edge or point contact does not form an ordinary channel");
            const auto& begin=attempt(lo).lower[a];const auto& end=attempt(hi).upper[a];
            account_text(begin);account_text(end);chart.lower[slot]=begin;chart.upper[slot]=end;
            area=w.mul(area,w.add(high,-low));++slot;
        }
        if(lower){auto& sum=boxes_[*lower].represented[2*axis+1];sum=w.add(sum,area);}
        if(upper){auto& sum=boxes_[*upper].represented[2*axis];sum=w.add(sum,area);}
    }

    void verify_coverage(){
        auto& w=ledger_.w;
        for(const auto& box:boxes_){
            const std::array<Q,3> width{w.add(box.upper[0],-box.lower[0]),w.add(box.upper[1],-box.lower[1]),w.add(box.upper[2],-box.lower[2])};
            for(int a=0;a<3;++a){
                w.comparison();const auto expected=w.mul(width[(a+1)%3],width[(a+2)%3]);
                require(box.represented[2*a]==expected&&box.represented[2*a+1]==expected,
                    "ADAPTIVE_FACE_COVERAGE","all positively covered tiles must account for each actual leaf side exactly");
            }
        }
    }

    std::shared_ptr<FaceContext> make_context(const AdaptiveLeafFace& record){
        charge_record(3);
        auto context=std::make_shared<FaceContext>();context->input=input_;
        const auto& root=out_.cover.request().root;
        const auto& key=leaves().front().donor.key;
        account_text(key.grid);account_text(record.chart.fixed);
        for(std::size_t a=0;a<2;++a){account_text(record.chart.lower[a]);account_text(record.chart.upper[a]);}
        charge_record(8);
        std::string address="face/";
        for(std::size_t side=0;side<2;++side){
            if(record.leaves[side]){const auto& name=leaves()[*record.leaves[side]].donor.key.version;account_text(name);address+=name;}
            address+='/';
        }
        context->seed={GridFaceKey{key.grid,std::move(address),root.layer,record.chart.normal_axis,0,{}},record.chart,record.leaves};
        for(std::size_t side=0;side<2;++side)if(record.leaves[side]){
            const auto& donor=leaves()[*record.leaves[side]].donor;
            charge_record();account_text(donor.key.grid);account_text(donor.key.version);
            context->neighbors[side]=donor;
        }
        return context;
    }

    MaterialId strict_material(const AdaptiveLeafFace& face,const FacePatchSupport& support){
        std::optional<MaterialId> material;
        for(std::size_t side=0;side<2;++side){
            charge_node();const auto& actual=support.sides()[side];
            require(actual.grid_sigma==(side==0?1:-1),"ADAPTIVE_FACE_DIRECTION","each slot must keep its original outward incidence");
            if(!face.leaves[side]){
                require(actual.kind==FaceSideKind::Exterior&&!actual.cell&&!actual.region&&!actual.volume,
                    "ADAPTIVE_FACE_EXTERIOR","actual exterior has no donor volume");
                continue;
            }
            const auto& leaf=leaves()[*face.leaves[side]];
            require(actual.kind==FaceSideKind::Region&&actual.cell&&*actual.cell==leaf.donor.key&&actual.region&&actual.volume&&actual.sign==support.sign(),
                "ADAPTIVE_FACE_SIDE","ordinary face patch must name each actual strict leaf volume");
            const auto& region=leaf.donor.partition.regions().at(*actual.region);
            require(region.id==*actual.region&&actual.volume->id()==region.id&&region.sign==actual.sign&&
                    CellAccess::owned(*actual.volume)==CellAccess::owned(region.support),
                "ADAPTIVE_FACE_SIDE","actual face-side volume must be the same owning local region");
            const auto& label=leaf.materials.at(region.id);
            require(!material||label==*material,"ADAPTIVE_FACE_MATERIAL","ordinary internal channel requires the same actual material on both sides");
            if(!material){account_text(label.value);material=label;}
        }
        require(material.has_value(),"ADAPTIVE_FACE_MATERIAL","strict patch requires at least one actual material owner");
        return std::move(*material);
    }

    void analyze(AdaptiveLeafFace& face){
        auto context=make_context(face);
        face.analysis=FacesAccess::analysis(context);
        ++out_.statistics.face_analyses;
        analyze_face(*context,work_,&patches_,(!face.leaves[0]||!face.leaves[1])?public_pieces_:nullptr);
        if(context->zero){
            associate_whole_zero(*context,work_);
            face.zero=FacesAccess::zero(context);face.state=AdaptiveLeafFaceState::WholeZero;
            return;
        }
        charge_record(context->areas.size());face.patches.reserve(context->areas.size());
        for(const auto& [sign,area]:context->areas){
            auto support=FacesAccess::patch(associate_patch(context,sign,area,work_));
            auto material=strict_material(face,support);
            face.patches.push_back({std::move(material),std::move(support)});
            ++out_.statistics.patches;
        }
        face.state=AdaptiveLeafFaceState::Strict;
    }

    void add(int axis,Slots slots){
        check_leaf_source_work(work_);
        require(out_.faces.size()<maximum_faces_,"ADAPTIVE_FACE_BUDGET","positive-area tile count would exceed capacity");
        const auto before=work_.used;
        AdaptiveLeafFace face;face.id=out_.faces.size();face.leaves=slots;
        charge_record(4);chart_geometry(axis,slots,face.chart);
        for(std::size_t side=0;side<2;++side)if(slots[side]){
            const auto& path=attempt(*slots[side]).path;
            charge_record(path.size()+1);face.paths[side]=path;
        }
        out_.faces.push_back(std::move(face));
        auto& record=out_.faces.back();
        if(slots[0]&&slots[1])++out_.statistics.interior_faces;
        else ++out_.statistics.exterior_faces;
        try{analyze(record);}
        catch(const Failure& error){
            const auto cause=subblock_diagnostic(work_,error.diagnostic);
            record.diagnostics.push_back(cause);
            record.consumption=difference(work_.used,before);
            if(work_.failure||is_numeric_environment_failure(cause)||backend_resource_failure(record.diagnostics))
                fail(cause.code,cause.message,cause.location);
            if(out_.diagnostics.empty())out_.diagnostics.push_back(cause);
        }
        record.consumption=difference(work_.used,before);
    }
};
}

void validate_adaptive_leaf_face_inventory_with_work(const AdaptiveLeafFacesOutcome& out,AnalysisWork& work){
    check_leaf_source_work(work);
    AnalysisScope scope(work);
    if(!out.complete&&!out.diagnostics.empty()){
        const auto& cause=out.diagnostics.front();fail(cause.code,cause.message,cause.location);
    }
    const auto invalid=[](bool ok){
        require(ok,"ADAPTIVE_FACE_INVENTORY","downstream needs the complete original finite face and patch inventory");
    };
    const auto* inventory=AdaptiveLeafFaceInventoryAccess::get(out);
    invalid(out.complete&&out.diagnostics.empty()&&inventory&& &inventory->cover.nodes()==&out.cover.nodes()&&
            inventory->records.size()==out.faces.size());
    for(std::size_t i=0;i<out.faces.size();++i){
        charge_node();
        const auto& face=out.faces[i];const auto& record=inventory->records[i];
        invalid(face.id==i&&face.analysis&& &face.analysis->chart()==&record.analysis.chart()&&face.leaves==record.leaves&&
                face.patches.size()==record.patches.size()&&face.diagnostics.empty()&&
                face.state==(record.zero?AdaptiveLeafFaceState::WholeZero:AdaptiveLeafFaceState::Strict)&&
                face.zero.has_value()==record.zero.has_value());
        const auto& chart=record.analysis.chart();
        invalid(face.chart.axes==chart.axes&&face.chart.normal_axis==chart.normal_axis&&face.chart.fixed==chart.fixed&&
                face.chart.lower==chart.lower&&face.chart.upper==chart.upper);
        if(record.zero)invalid(&face.zero->boundary()==&record.zero->boundary());
        for(std::size_t side=0;side<2;++side){
            charge_node();
            const auto leaf=record.leaves[side];
            invalid(leaf?face.paths[side]&&*face.paths[side]==out.cover.nodes()[out.cover.leaves()[*leaf].node].attempt.path:
                         !face.paths[side]);
        }
        for(std::size_t patch=0;patch<record.patches.size();++patch){
            charge_node();
            invalid(&face.patches[patch].support.sides()==&record.patches[patch].support.sides()&&
                    face.patches[patch].material==record.patches[patch].material);
        }
    }
}

Result<AdaptiveLeafFacesOutcome> build_adaptive_leaf_faces_with_work(const AdaptiveLeafCoverRef& cover,const AdaptiveLeafFaceLimits& limits,AnalysisWork& work,
    SingleSourceMaterialQuota* public_pieces,bool independent_tile_limits){
    const auto before=work.used;
    AdaptiveLeafFacesOutcome out(cover);
    try{AnalysisScope scope(work);SharedFaces(out,limits,work,public_pieces,independent_tile_limits).build();}
    catch(const support_internal::InputError& error){out.diagnostics.insert(out.diagnostics.begin(),error.diagnostic);}
    catch(const Failure& error){out.diagnostics.insert(out.diagnostics.begin(),subblock_diagnostic(work,error.diagnostic));}
    out.consumption=difference(work.used,before);
    return success(std::move(out));
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
