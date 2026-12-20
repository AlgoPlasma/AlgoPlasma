// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "algebraic_joint.hpp"
#include <map>
#include <string_view>

namespace algoplasma::geometry::implicit::detail {

/// One serial, multi-axis adaptive grid join. Nested analyses with a different
/// ledger cannot borrow its proofs. No CGAL object or caller reference is saved.
class AdaptiveGridProofs {
public:
    AdaptiveGridProofs(AnalysisWork& work,bool enabled)
        :owner_(&work),previous_(active_){active_=enabled&&!work.shared?this:nullptr;}
    ~AdaptiveGridProofs(){active_=previous_;}
    AdaptiveGridProofs(const AdaptiveGridProofs&)=delete;
    AdaptiveGridProofs& operator=(const AdaptiveGridProofs&)=delete;

    static AdaptiveGridProofs* current() noexcept {
        return active_&&active_->owner_==current_analysis_work() ? active_ : nullptr;
    }

    using Value=std::variant<int,AlgebraicRootAddress,JointSwapArc,JointSplit,std::vector<JointIntersection>>;
    struct Entry {std::size_t weight;Value value;};
    const Entry* find(std::string_view key) const {
        charge_comparison();
        const auto found=values_.find(key);
        return found==values_.end()?nullptr:&found->second;
    }
    bool has_space(std::size_t length) const noexcept {
        return values_.size()<8192&&length<remaining_;
    }
    template<class T>
    void store(std::string_view key,std::size_t weight,const T& value){
        // Keys and values have separate per-item bounds. Also bound the sum
        // of their encoded lengths and the number of map and variant objects.
        if(!has_space(key.size())||weight>remaining_-key.size()||
           2+key.size()+weight>remaining_resource(*owner_,AnalysisResource::Records))return;
        charge_record(2+key.size()+weight);
        try{values_.emplace(std::string(key),Entry{weight,value});}
        catch(const std::bad_alloc&){return;} // Optional retention cannot invalidate the native result.
        remaining_-=key.size()+weight;
    }
private:
    inline static thread_local AdaptiveGridProofs* active_=nullptr;
    AnalysisWork* owner_;
    AdaptiveGridProofs* previous_;
    std::map<std::string,Entry,std::less<>> values_;
    std::size_t remaining_=16*1024*1024;
};

} // namespace algoplasma::geometry::implicit::detail

// 2026-12-16 13:17 +0800 | Kunpeng Zhong | create (Codex-assisted)
