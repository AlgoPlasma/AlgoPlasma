// SPDX-License-Identifier: GPL-3.0-only
#include "adaptive_region_components.hpp"
#include "local_cell_analysis_detail.hpp"
#include <algorithm>

namespace algoplasma::geometry::implicit::detail {
struct AdaptiveRegionPartitionData {
    AdaptiveLeafCoverRef cover;
    std::shared_ptr<const AdaptiveLeafFaceInventory> inventory;
    std::vector<std::size_t> starts; // One cumulative offset per leaf and the exclusive end.
    std::vector<AdaptiveRegion> regions;
    std::vector<AdaptiveRegionChannel> channels;
    std::vector<AdaptiveRegionComponent> components;
};

struct AdaptiveRegionAccess {
    static AdaptiveRegionPartitionRef make(std::shared_ptr<const AdaptiveRegionPartitionData> data){
        return AdaptiveRegionPartitionRef(std::move(data));
    }
};

const AdaptiveLeafCoverRef& AdaptiveRegionPartitionRef::cover() const noexcept{return data_->cover;}
const std::shared_ptr<const AdaptiveLeafFaceInventory>& AdaptiveRegionPartitionRef::finite_inventory() const noexcept{return data_->inventory;}
const std::vector<AdaptiveRegion>& AdaptiveRegionPartitionRef::regions() const noexcept{return data_->regions;}
const std::vector<AdaptiveRegionChannel>& AdaptiveRegionPartitionRef::channels() const noexcept{return data_->channels;}
const std::vector<AdaptiveRegionComponent>& AdaptiveRegionPartitionRef::components() const noexcept{return data_->components;}
std::size_t AdaptiveRegionPartitionRef::region_at(std::size_t leaf,std::size_t region) const{
    if(leaf>=cover().leaves().size()||region>=data_->starts[leaf+1]-data_->starts[leaf])
        throw std::out_of_range("adaptive leaf region address");
    return data_->starts[leaf]+region;
}

namespace {
void require(bool condition,const char* code,const char* message){
    if(!condition)fail(code,message,"adaptive region components");
}

struct Set {std::size_t parent,size=1;};

class Regions {
public:
    Regions(const AdaptiveLeafFacesOutcome& faces,const AdaptiveRegionLimits& limits,AnalysisWork& work,AdaptiveRegionOutcome& out)
        :faces_(faces),limits_(limits),work_(work),out_(out),data_{faces.cover,{},{},{},{},{}}{}

    AdaptiveRegionPartitionRef build(){
        validate_adaptive_leaf_face_inventory_with_work(faces_,work_);
        inventory();
        for(std::size_t i=0;i<faces_.faces.size();++i){
            out_.face=i;charge_node();
            inspect(faces_.faces[i],i);
        }
        out_.face.reset();
        require(interior_==faces_.statistics.interior_faces&&exterior_==faces_.statistics.exterior_faces&&
                patches_==faces_.statistics.patches&&faces_.faces.size()==faces_.statistics.face_analyses,
            "ADAPTIVE_REGION_FACE_INVENTORY","complete shared-face inventory differs from the original finite analysis");
        collect_components();
        check_leaf_source_work(work_);
        charge_record(2);data_.inventory=faces_.finite_inventory();
        return AdaptiveRegionAccess::make(std::make_shared<AdaptiveRegionPartitionData>(std::move(data_)));
    }

private:
    const AdaptiveLeafFacesOutcome& faces_;
    const AdaptiveRegionLimits& limits_;
    AnalysisWork& work_;
    AdaptiveRegionOutcome& out_;
    AdaptiveRegionPartitionData data_;
    std::vector<Set> sets_;
    std::size_t interior_=0,exterior_=0,patches_=0;

    void inventory(){
        const auto& leaves=faces_.cover.leaves();
        for(const auto& leaf:leaves){
            charge_node();charge_record();data_.starts.push_back(data_.regions.size());
            const auto& part=leaf.donor.partition;
            require(part.regions().size()<=limits_.maximum_regions-data_.regions.size(),"ADAPTIVE_REGION_BUDGET",
                "actual original regions exceed capacity");
            require(part.regions().size()==leaf.materials.size(),"ADAPTIVE_REGION_MATERIAL","every actual region needs its owning material");
            for(const auto& region:part.regions()){
                charge_node();charge_record(2);
                const auto& material=leaf.materials.at(region.id);
                local_cell_internal::account_text(material.value);
                sets_.push_back({data_.regions.size()});
                data_.regions.push_back({leaf.donor.id,region.id,0,material,region.support});
            }
        }
        charge_record();data_.starts.push_back(data_.regions.size());
    }

    std::size_t representative(std::size_t index){
        while(index!=sets_[index].parent){
            charge_node();
            auto& set=sets_[index];
            set.parent=sets_[set.parent].parent;
            index=set.parent;
        }
        return index;
    }

    void unite(std::size_t a,std::size_t b){
        a=representative(a);b=representative(b);
        if(a==b)return;
        if(sets_[a].size<sets_[b].size)std::swap(a,b);
        sets_[b].parent=a;
        sets_[a].size+=sets_[b].size;
    }

    std::size_t from_side(const AdaptiveLeafFace& face,const AdaptiveLeafFacePatch& patch,std::size_t slot){
        const auto& side=patch.support.sides()[slot];
        const auto leaf=*face.leaves[slot];
        const auto& donor=faces_.cover.leaves()[leaf].donor;
        require(side.kind==FaceSideKind::Region&&side.cell&&*side.cell==donor.key&&side.region&&side.volume&&
                *side.region<data_.starts[leaf+1]-data_.starts[leaf],
            "ADAPTIVE_REGION_SIDE","strict channel must name an actual regional owner on each side");
        const auto index=data_.starts[leaf]+*side.region;
        const auto& region=data_.regions[index];
        require(region.material==patch.material&&region.support.sign()==patch.support.sign()&&
                side.sign==patch.support.sign()&&side.grid_sigma==(slot==0?1:-1)&&
                region.support.id()==side.volume->id()&&CellAccess::owned(region.support)==CellAccess::owned(*side.volume),
            "ADAPTIVE_REGION_CHANNEL","ordinary channel preserves the same material and actual oppositely oriented regions");
        return index;
    }

    void inspect(const AdaptiveLeafFace& face,std::size_t ordinal){
        require(face.id==ordinal&&face.analysis&&face.state!=AdaptiveLeafFaceState::Unresolved&&face.diagnostics.empty(),
            "ADAPTIVE_REGION_FACE","requires the original resolved finite face analysis");
        for(std::size_t slot=0;slot<2;++slot){
            charge_node();
            const auto* owned=face.analysis->neighbor(slot);
            const auto leaf=face.leaves[slot];
            if(!leaf){
                require(!owned&&!face.paths[slot],"ADAPTIVE_REGION_EXTERIOR","physical exterior has no donor");
                continue;
            }
            require(*leaf<faces_.cover.leaves().size()&&owned,"ADAPTIVE_REGION_SIDE","face must use an actual leaf");
            const auto& row=faces_.cover.leaves()[*leaf];
            require(face.paths[slot]==faces_.cover.nodes()[row.node].attempt.path&&
                    CellAccess::get(*owned).context==CellAccess::get(row.donor.partition).context,
                "ADAPTIVE_REGION_SIDE","face analysis must use the actual leaf path and owning partition");
        }
        const bool internal=face.leaves[0]&&face.leaves[1];
        require(face.leaves[0]||face.leaves[1],"ADAPTIVE_REGION_FACE","each finite face requires an actual neighbour");
        if(internal)++interior_;else ++exterior_;
        if(face.state==AdaptiveLeafFaceState::WholeZero){
            require(face.zero&&face.patches.empty(),"ADAPTIVE_REGION_FACE","whole-zero support has no ordinary same-material channel");
            return;
        }
        require(!face.patches.empty()&&!face.zero,"ADAPTIVE_REGION_FACE","strict face requires original certified supporting patches");
        for(std::size_t i=0;i<face.patches.size();++i){
            charge_node();++patches_;
            const auto& patch=face.patches[i];
            require(patch.support.key()==face.analysis->key(),"ADAPTIVE_REGION_FACE","patch belongs to a different finite face");
            std::array<std::size_t,2> regions{};
            for(std::size_t slot=0;slot<2;++slot){
                charge_node();
                if(face.leaves[slot])regions[slot]=from_side(face,patch,slot);
                else {
                    const auto& side=patch.support.sides()[slot];
                    require(side.kind==FaceSideKind::Exterior&&!side.cell&&!side.region&&!side.volume,
                        "ADAPTIVE_REGION_EXTERIOR","physical exterior must not fabricate a material");
                }
            }
            if(!internal)continue;
            require(data_.channels.size()<limits_.maximum_channels,"ADAPTIVE_CHANNEL_BUDGET","actual positive-area channels exceed capacity");
            charge_record();
            data_.channels.push_back({ordinal,i,regions,patch.support});
            unite(regions[0],regions[1]);
        }
    }

    void collect_components(){
        charge_record(sets_.size());
        std::vector<std::optional<std::size_t>> component(sets_.size());
        for(std::size_t i=0;i<data_.regions.size();++i){
            charge_node();
            auto& region=data_.regions[i];
            auto& entry=component[representative(i)];
            if(!entry){
                charge_record();local_cell_internal::account_text(region.material.value);
                entry=data_.components.size();
                data_.components.push_back({region.material,{}});
            }
            region.component=*entry;
            charge_record();data_.components[*entry].regions.push_back(i);
        }
    }
};
}

Result<AdaptiveRegionOutcome> build_adaptive_region_components_with_work(
    const AdaptiveLeafFacesOutcome& faces,const AdaptiveRegionLimits& limits,AnalysisWork& work){
    const auto before=work.used;
    AdaptiveRegionOutcome out{faces.cover,std::nullopt,std::nullopt,{},{}};
    try{
        check_leaf_source_work(work);
        AnalysisScope scope(work);
        out.partition=Regions(faces,limits,work,out).build();
    }catch(const Failure& e){out.diagnostics.push_back(subblock_diagnostic(work,e.diagnostic));}
    out.consumption=difference(work.used,before);
    return success(std::move(out));
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
