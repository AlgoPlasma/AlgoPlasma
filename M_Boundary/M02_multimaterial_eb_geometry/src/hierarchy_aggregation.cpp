// SPDX-License-Identifier: GPL-3.0-only
#include "hierarchy_aggregation_detail.hpp"
#include "hierarchy_components.hpp"
#include "scoped_mpfr_detail.hpp"
#include "piecewise_geometry_detail.hpp"
#include <algorithm>
#include <limits>
#include <numeric>
#include <set>

namespace algoplasma::geometry::implicit::detail {
namespace {
using geometry_internal::Q;
using geometry_internal::Work;
using Slot=std::optional<std::size_t>;
using Index=std::array<std::int64_t,3>;

[[noreturn]] void raise(const Diagnostic& d){fail(d.code,d.message,d.location);}
template<class T>T take(Result<T> out){
    if(!out)raise(out.diagnostics.front());
    return std::move(*out.value);
}
bool layer_equal(LayerKey a,LayerKey b){return a.ml==b.ml&&a.mg==b.mg;}
bool registered_grid(const CellKey& key,const CartesianGrid3& grid){
    return key.grid==grid.id&&key.version==grid.version&&layer_equal(key.layer,grid.layer);
}
std::string label(const CellKey& key){
    return key.grid+"/"+key.version+"/"+std::to_string(key.layer.ml)+"/"+std::to_string(key.layer.mg)+"/"+
        std::to_string(key.index[0])+"/"+std::to_string(key.index[1])+"/"+std::to_string(key.index[2]);
}
void need(bool yes,const char* code,const char* text,const std::string& where){
    if(!yes)fail(code,text,where);
}
std::int64_t shifted(std::int64_t first,std::size_t n,const std::string& where){
    const auto max=std::numeric_limits<std::int64_t>::max();
    need(n<=static_cast<std::size_t>(max)&&first<=max-static_cast<std::int64_t>(n),
        "HIERARCHY_GRID_INDEX","exact nesting overflows the signed cell index",where);
    return first+static_cast<std::int64_t>(n);
}
struct SourceLayout {
    const CartesianGrid3& grid;
    const std::string& geometry_version;
};
SourceLayout source_layout(const ImplicitTopologySnapshot& source,const std::string& where){
    if(const auto* r=source.material_build_request())return {r->grid,r->geometry_version};
    if(const auto* r=source.current_build_request()){
        const auto& f=r->boundary.preparation.faces;
        return {f.grid,f.geometry_version};
    }
    fail("HIERARCHY_SOURCE_BACKEND","published topology lacks its actual Cartesian descriptor",where);
}

struct ChildFace {
    const ImplicitFaceRecord* record;
    std::array<Slot,2> children;
    std::optional<HierarchyShellFace> shell;
    bool eliminate;
};
class Builder {
public:
    Builder(const ImplicitTopologySnapshot& source,const HierarchyAggregationRequest& request,Work& arithmetic)
        :source_(source),request_(request),work_(arithmetic),
         parent_key_{request.parent_grid.id,request.parent_grid.version,request.parent_grid.layer,request.parent_index},
         where_(label(parent_key_)),layout_(source_layout(source,where_)),
         result_{source,request.purpose,layout_.grid.layer,request.source_layer,{Coordinates::XYZ,parent_key_,{},{}},
            {request.first_fine,{}},request.ratio,{},{},{},{},{},{}}{}
    HierarchyAggregation run(){
        validate_layout();
        adopt_cells();
        adopt_faces();
        build_components();
        preserve_faces();
        identity();
        return std::move(result_);
    }
private:
    const ImplicitTopologySnapshot& source_;
    const HierarchyAggregationRequest& request_;
    Work& work_;
    CellKey parent_key_;
    std::string where_;
    SourceLayout layout_;
    HierarchyAggregation result_;
    std::array<std::int64_t,3> fine_last_{};
    std::array<bool,6> physical_sides_{};
    std::map<std::size_t,std::size_t> children_;
    std::map<std::string_view,Q> exact_knots_;
    std::vector<const ImplicitFragmentRecord*> child_rows_;
    std::vector<ChildFace> faces_;
    std::size_t expected_=1,relations_=0;
    void require(bool yes,const char* code,const char* text)const{need(yes,code,text,where_);}
    void relation(){
        require(relations_<request_.limits.relations,"HIERARCHY_RELATION_BUDGET","actual hierarchy relation budget exhausted");
        charge_record();++relations_;
    }
    const Q& knot(const std::string& original,bool derived=false){
        charge_node();const bool fraction=original.find('/')!=std::string::npos;
        require(derived||!fraction,"HIERARCHY_GRID_NUMBER","declared Cartesian grid boundaries need original finite decimals");
        const auto cached=exact_knots_.find(original);
        if(cached!=exact_knots_.end())return cached->second;
        charge_record(2);
        auto value=fraction?work_.derived(original):geometry_internal::decimal_number(original,work_);
        return exact_knots_.emplace(original,std::move(value)).first->second;
    }
    const Q& edge(const CartesianGrid3& g,int axis,std::int64_t index){
        const auto k=static_cast<std::size_t>(index-g.first_cell[axis]);
        return knot(g.edges[axis][k]);
    }
    void validate_layout(){
        const auto& fine=layout_.grid;const auto& parent=request_.parent_grid;
        require(request_.source_identity==source_.identity_key()&&request_.source_signature==source_.signature()&&
            request_.geometry_version==layout_.geometry_version&&!request_.geometry_version.empty(),
            "HIERARCHY_SOURCE_IDENTITY","layout registration must bind this actual published source and geometry version");
        require(!fine.periodic&&!fine.halo&&!parent.periodic&&!parent.halo,
            "HIERARCHY_GRID_SCOPE","first exact inheritance requires finite Cartesian physical grids and explicitly valid cells");
        require(!parent.id.empty()&&!parent.version.empty()&&parent.id.size()<=256&&parent.version.size()<=256,
            "HIERARCHY_GRID_ID","parent layout needs a bounded original grid and version");
        require(layer_equal(fine.layer,request_.source_layer)||
            (request_.standalone_source&&layer_equal(fine.layer,LayerKey{})),
            "HIERARCHY_SOURCE_LAYER","source layer does not match the published source or its explicit standalone registration");
        const auto from=request_.source_layer,to=parent.layer;
        if(request_.purpose==HierarchyPurpose::MLInheritance)
            require(from.ml>0&&from.ml-1==to.ml&&from.mg==0&&to.mg==0,
                "HIERARCHY_LAYER_TRANSITION","ML inheritance goes from the next actual ML level to its parent at MG0");
        else {
            require(request_.purpose==HierarchyPurpose::MGCoarsening&&from.ml==to.ml&&to.mg>0&&to.mg-1==from.mg,
                "HIERARCHY_LAYER_TRANSITION","MG coarsening stays in the same ML and advances exactly one MG level");
        }
        require(std::any_of(request_.ratio.begin(),request_.ratio.end(),[](std::size_t n){return n>1;}),
            "HIERARCHY_RATIO","at least one direction must genuinely coarsen");
        for(int a=0;a<3;++a){
            charge_node();
            require(fine.edges[a].size()>=2&&parent.edges[a].size()>=2&&request_.ratio[a],
                "HIERARCHY_RATIO","each physical axis requires strictly positive exact integer coverage");
            const auto parent_end=shifted(parent.first_cell[a],parent.edges[a].size()-1,where_);
            fine_last_[a]=shifted(fine.first_cell[a],fine.edges[a].size()-1,where_);
            const auto k=parent_key_.index[a],l=request_.first_fine[a];
            const auto u=shifted(l,request_.ratio[a],where_);
            result_.fine_range.upper[a]=u;
            require(parent.first_cell[a]<=k&&k<parent_end&&fine.first_cell[a]<=l&&u<=fine_last_[a],
                "HIERARCHY_CELL_RANGE","parent and all expected fine children must be inside their physical grids");
            require(expected_<=request_.limits.cells/request_.ratio[a],
                "HIERARCHY_CELL_BUDGET","exact child count exceeds the parent coverage capacity");
            expected_*=request_.ratio[a];
            const auto* prior=&knot(parent.edges[a][0]);
            for(std::size_t t=1;t<parent.edges[a].size();++t){
                charge_node();const auto& current=knot(parent.edges[a][t]);
                require(*prior<current,"HIERARCHY_GRID_ORDER","parent physical knots must strictly increase exactly");
                prior=&current;
            }
            const auto lo=edge(parent,a,k),hi=edge(parent,a,k+1);
            require(edge(fine,a,l)==lo&&edge(fine,a,u)==hi,"HIERARCHY_CELL_ALIGNMENT",
                "actual fine knots do not cover the exact parent bounds");
            require(edge(fine,a,fine.first_cell[a])>=edge(parent,a,parent.first_cell[a])&&
                edge(fine,a,fine_last_[a])<=edge(parent,a,parent_end),"HIERARCHY_GRID_SCOPE",
                "declared fine patch extends outside the parent grid physical domain");
            result_.parent.lower[a]=parent.edges[a][static_cast<std::size_t>(k-parent.first_cell[a])];
            result_.parent.upper[a]=parent.edges[a][static_cast<std::size_t>(k+1-parent.first_cell[a])];
            physical_sides_[2*a]=k==parent.first_cell[a];physical_sides_[2*a+1]=k+1==parent_end;
        }
    }
    bool inside(const Index& p)const{
        const auto& r=result_.fine_range;
        for(int a=0;a<3;++a)if(p[a]<r.lower[a]||p[a]>=r.upper[a])return false;
        return true;
    }
    std::size_t order(const Index& p)const{
        const auto& b=result_.fine_range.lower;const auto& r=request_.ratio;
        return (static_cast<std::size_t>(p[0]-b[0])*r[1]+static_cast<std::size_t>(p[1]-b[1]))*r[2]+static_cast<std::size_t>(p[2]-b[2]);
    }
    Index coordinate(std::size_t i)const{
        auto p=result_.fine_range.lower;
        for(int a=2;a>=0;--a){
            p[a]+=static_cast<std::int64_t>(i%request_.ratio[a]);i/=request_.ratio[a];
        }
        return p;
    }
    std::string child_label(const Index& index)const{
        return label({layout_.grid.id,layout_.grid.version,layout_.grid.layer,index});
    }
    void adopt_cells(){
        require(request_.effective_cells.size()<=request_.limits.cells,
            "HIERARCHY_CELL_BUDGET","declared effective children exceed capacity");
        charge_record(expected_);std::vector<const ImplicitCellRecord*> cells(expected_,nullptr);
        for(const auto& id:request_.effective_cells){
            charge_node();const auto cell=source_.cell(id);
            require(bool(cell),"HIERARCHY_CHILD_OWNER","effective child does not belong to the actual registered source");
            const auto* c=*cell.value;
            need(registered_grid(c->cell,layout_.grid)&&inside(c->cell.index),"HIERARCHY_CHILD_SCOPE",
                "effective child is outside this parent or belongs to another source layer",label(c->cell));
            auto& slot=cells[order(c->cell.index)];
            need(!slot,"HIERARCHY_CHILD_DUPLICATE","expected fine child was declared twice",label(c->cell));
            slot=c;
        }
        for(std::size_t i=0;i<cells.size();++i){
            charge_node();const auto* c=cells[i];
            need(c!=nullptr,"HIERARCHY_CHILD_MISSING","complete exact parent coverage lacks the named effective child",
                where_+" from "+child_label(coordinate(i)));
            charge_record();result_.cells.push_back(c->id);
            require(!c->fragments.empty(),"HIERARCHY_CHILD_FRAGMENT","published source child has no material fragment");
            for(const auto& id:c->fragments){
                charge_node();const auto* f=take(source_.fragment(id));
                need(f->cell==c->id&&f->volume.scope().cell==c->cell&&f->volume.scope().coordinates==Coordinates::XYZ,
                    "HIERARCHY_CHILD_VOLUME","retained fragment must have its actual fine cell support",label(c->cell));
                for(int a=0;a<3;++a){
                    const auto lo=edge(layout_.grid,a,c->cell.index[a]),hi=edge(layout_.grid,a,c->cell.index[a]+1);
                    need(knot(f->volume.scope().lower[a],true)==lo&&knot(f->volume.scope().upper[a],true)==hi,
                        "HIERARCHY_CHILD_VOLUME","original finite source fragment is registered over different grid bounds",label(c->cell));
                }
                require(child_rows_.size()<request_.limits.fragments,"HIERARCHY_FRAGMENT_BUDGET","actual fine fragment inventory exceeds capacity");
                relation();const auto inserted=children_.emplace(id.ordinal(),child_rows_.size());
                require(inserted.second,"HIERARCHY_CHILD_FRAGMENT","same original source fragment belongs to two effective cells");
                charge_record();child_rows_.push_back(f);
            }
        }
    }
    std::optional<HierarchyShellFace> shell_for(const ImplicitFaceRecord& face,const std::array<Slot,2>& children){
        const auto* f=face.geometry.grid_face();
        const bool ordinary=face.role==FaceRole::OrdinaryChannel,exterior=face.role==FaceRole::PhysicalExterior;
        if(!f){
            require(!ordinary&&!exterior&&children[0]&&children[1],"HIERARCHY_FACE_SCOPE",
                "unaddressed physical opening or exterior cannot certify its place in the parent");
            return {};
        }
        const auto a=f->axis;
        require(a>=0&&a<3&&f->grid==layout_.grid.id&&f->version==layout_.grid.version&&layer_equal(f->layer,layout_.grid.layer),
            "HIERARCHY_FACE_SCOPE","original finite face belongs to a different primary grid/axis/layer");
        if(ordinary)require(face.direction.kind==ImplicitDirectionKind::GridAxis&&face.direction.axis==a,
            "HIERARCHY_FACE_DIRECTION","an original ordinary face needs the same canonical physical axis");
        const auto& r=result_.fine_range;
        require(r.lower[a]<=f->fixed_index&&f->fixed_index<=r.upper[a],
            "HIERARCHY_FACE_SCOPE","the original face is not in the exact parent closure");
        for(int axis=0,j=0;axis<3;++axis)if(axis!=a){
            require(f->tangent_index[j]>=r.lower[axis]&&f->tangent_index[j]<r.upper[axis],
                "HIERARCHY_FACE_SCOPE","the original finite face is outside the parent tangential interval");
            ++j;
        }
        for(std::size_t s=0;s<2;++s)if(face.sides[s].fragment){
            charge_node();const auto* fragment=take(source_.fragment(*face.sides[s].fragment));
            const auto& cell=take(source_.cell(fragment->cell))->cell;
            const auto coordinate=cell.index[a];
            require(registered_grid(cell,layout_.grid)&&(coordinate==f->fixed_index||
                (coordinate<f->fixed_index&&coordinate+1==f->fixed_index)),
                "HIERARCHY_FACE_SCOPE","actual adjacent source cell differs from the inherited face");
            if(ordinary)require((coordinate<f->fixed_index)==(face.sides[s].sigma==1),
                "HIERARCHY_FACE_DIRECTION","original grid orientation and actual body sides disagree");
            for(int axis=0,j=0;axis<3;++axis)if(axis!=a)
                require(cell.index[axis]==f->tangent_index[j++],"HIERARCHY_FACE_SCOPE","actual face and fragment tangential cells do not agree");
        }
        if(f->fixed_index==r.lower[a]){
            require(bool(children[0])!=bool(children[1]),"HIERARCHY_FACE_SCOPE","low shell must have exactly one selected adjacent side");
            return HierarchyShellFace{a,-1,physical_sides_[2*a]};
        }
        if(f->fixed_index==r.upper[a]){
            require(bool(children[0])!=bool(children[1]),"HIERARCHY_FACE_SCOPE","high shell must have exactly one selected adjacent side");
            return HierarchyShellFace{a,1,physical_sides_[2*a+1]};
        }
        require(!exterior&&children[0]&&children[1],"HIERARCHY_SHELL_GAP","source has an exterior or missing side inside complete parent coverage");
        return {};
    }
    void adopt_faces(){
        struct Seen {const ImplicitFaceRecord* face;unsigned selected_sides=0;};
        std::map<std::size_t,Seen> visited;
        for(const auto* piece:child_rows_)for(const auto& ref:piece->incidences){
            charge_node();relation();
            const auto* use=take(source_.incidence(ref));const auto* face=take(source_.face(use->face));
            require(use->fragment==piece->id&&use->side<2&&face->sides[use->side].fragment==piece->id&&
                face->sides[use->side].sigma==use->sigma,
                "HIERARCHY_FACE_INCIDENCE","a published fine occurrence does not reciprocate its actual fragment and face side");
            auto position=visited.find(face->id.ordinal());
            if(position==visited.end()){
                require(visited.size()<request_.limits.faces,"HIERARCHY_FACE_BUDGET","actual inherited face inventory exceeds capacity");
                charge_record(3);position=visited.emplace(face->id.ordinal(),Seen{face}).first;
            }
            const auto flag=1u<<use->side;
            require(!(position->second.selected_sides&flag),"HIERARCHY_FACE_INCIDENCE","one original selected side was repeated");
            position->second.selected_sides|=flag;
        }
        charge_record(visited.size());faces_.reserve(visited.size());
        std::set<GridFaceKey> cover;
        std::set<std::pair<std::string_view,std::string_view>> pieces;
        for(const auto& [id,seen]:visited){
            (void)id;charge_node();const auto* face=seen.face;std::array<Slot,2> children;
            require(face->geometry.finite_support().piece_count()>0,"HIERARCHY_FACE_SUPPORT","published fine face lacks finite physical support");
            for(std::size_t s=0;s<2;++s){
                const auto& side=face->sides[s];
                require((side.kind==ImplicitSideKind::Fragment)==side.fragment.has_value(),
                    "HIERARCHY_FACE_INCIDENCE","fine face has no original side owner of its declared kind");
                if(!side.fragment)continue;
                require(side.sigma==1||side.sigma==-1,"HIERARCHY_FACE_DIRECTION","selected original side has no actual orientation");
                const auto i=children_.find(side.fragment->ordinal());
                if(i!=children_.end())children[s]=i->second;
            }
            const auto expected=(children[0]?1u:0u)|(children[1]?2u:0u);
            require(expected&&expected==seen.selected_sides,"HIERARCHY_FACE_INCIDENCE",
                "every selected original side needs exactly one reciprocal occurrence");
            if(face->sides[0].fragment&&face->sides[1].fragment)
                require(face->sides[0].sigma==-face->sides[1].sigma,"HIERARCHY_FACE_DIRECTION",
                    "a shared physical face needs opposite original outward incidences");
            relation();
            require(pieces.emplace(face->geometry.definition_key(),face->geometry.key()).second,
                "HIERARCHY_FACE_DUPLICATE","two original records cannot claim the same finite physical face support");
            if(const auto* key=face->geometry.grid_face()){
                charge_node();
                if(!cover.count(*key)){relation();charge_record(key->grid.size()+key->version.size());cover.insert(*key);}
            }
            const auto shell=shell_for(*face,children);
            const bool eliminate=face->role==FaceRole::OrdinaryChannel&&!shell;
            if(eliminate)require(child_rows_[*children[0]]->material==child_rows_[*children[1]]->material,
                "HIERARCHY_FACE_MATERIAL","ordinary interior opening separates different actual materials");
            faces_.push_back({face,children,shell,eliminate});
        }
        validate_face_cover(cover);
    }
    void validate_face_cover(const std::set<GridFaceKey>& cover){
        const auto& lower=result_.fine_range.lower;const auto& extent=result_.ratio;
        const auto& fine=layout_.grid;
        for(int a=0;a<3;++a){
            std::array<int,2> tangent{};
            for(int i=0,j=0;i<3;++i)if(i!=a)tangent[j++]=i;
            for(std::size_t k=0;k<=extent[a];++k)
                for(std::size_t u=0;u<extent[tangent[0]];++u)
                    for(std::size_t v=0;v<extent[tangent[1]];++v){
                        charge_node();
                        const GridFaceKey address{fine.id,fine.version,fine.layer,a,
                            lower[a]+static_cast<std::int64_t>(k),
                            {lower[tangent[0]]+static_cast<std::int64_t>(u),lower[tangent[1]]+static_cast<std::int64_t>(v)}};
                        if(!cover.count(address))fail("HIERARCHY_FACE_MISSING","actual complete source has no finite face at an expected fine grid address",
                            where_+"/fine-face/"+std::to_string(a)+"/"+std::to_string(address.fixed_index)+"/"+
                            std::to_string(address.tangent_index[0])+"/"+std::to_string(address.tangent_index[1]));
                    }
        }
    }
    void build_components(){
        HierarchyComponents components(child_rows_.size());
        for(const auto& face:faces_)if(face.eliminate){
            charge_node();components.join(*face.children[0],*face.children[1]);
        }
        charge_record(child_rows_.size());std::vector<Slot> by_root(child_rows_.size());
        for(std::size_t i=0;i<child_rows_.size();++i){
            charge_node();const auto r=components.root(i);const auto& fine=*child_rows_[i];
            auto& id=by_root[r];
            if(!id){charge_record(4);id=result_.fragments.size();result_.fragments.push_back({fine.material,{},{},{}});}
            relation();result_.source_to_parent.emplace(fine.id.ordinal(),*id);
            charge_record(3);result_.fragments[*id].pieces.push_back({fine.id,fine.cell,fine.volume});
        }
    }
    void preserve_faces(){
        for(const auto& face:faces_){
            charge_node();const auto& fine=*face.record;
            std::array<HierarchyFaceSide,2> sides;
            for(std::size_t s=0;s<2;++s){
                relation();const auto side=fine.sides[s];
                if(face.children[s]){
                    const auto body=result_.source_to_parent.at(side.fragment->ordinal());
                    sides[s]={HierarchySideKind::ParentFragment,side,body};
                    auto& region=result_.fragments[body];auto& occurrences=face.eliminate?region.internalized_faces:region.retained_faces;
                    if(occurrences.empty()||occurrences.back()!=result_.faces.size()){
                        charge_record();occurrences.push_back(result_.faces.size());
                    }
                }else {
                    const auto type=side.fragment?HierarchySideKind::OtherFineFragment:
                        face.shell&&face.shell->physical_exterior?HierarchySideKind::PhysicalExterior:HierarchySideKind::NeedsNeighbor;
                    sides[s]={type,side,{}};
                }
            }
            charge_record(8);
            result_.faces.push_back({fine.id,fine.geometry,fine.role,fine.direction,face.eliminate?
                HierarchyFaceDisposition::Internalized:HierarchyFaceDisposition::Retained,face.shell,std::move(sides)});
        }
    }
    void identity(){
        const auto put=[&](std::string_view value){
            const auto prefix=std::to_string(value.size())+":";
            const auto total=result_.layout_key.size(),maximum=request_.limits.identity_bytes;
            require(total<=maximum&&prefix.size()<=maximum-total&&value.size()<=maximum-total-prefix.size(),
                "HIERARCHY_IDENTITY_BUDGET","hierarchy source identity exceeds capacity before copy");
            charge_record(prefix.size()+value.size());result_.layout_key+=prefix;result_.layout_key.append(value);
        };
        put("hierarchy-parent-v1");
        put(request_.purpose==HierarchyPurpose::MLInheritance?"ML":"MG");
        // The source namespace and full signature are already owned by the
        // result's snapshot. Keep the exact tuple without copying their large strings.
        put(request_.geometry_version);
        put(parent_key_.grid);put(parent_key_.version);
        put(std::to_string(parent_key_.layer.ml));put(std::to_string(parent_key_.layer.mg));
        put(std::to_string(request_.source_layer.ml));put(std::to_string(request_.source_layer.mg));
        for(int a=0;a<3;++a){
            put(std::to_string(parent_key_.index[a]));put(std::to_string(request_.parent_grid.first_cell[a]));
            put(std::to_string(request_.parent_grid.edges[a].size()));
            for(const auto& knot:request_.parent_grid.edges[a]){charge_node();put(knot);}
            put(std::to_string(request_.first_fine[a]));put(std::to_string(request_.ratio[a]));
        }
    }
};
}
Result<std::shared_ptr<const HierarchyAggregation>> aggregate_hierarchy_parent_with_work(
    const ImplicitTopologySnapshot& source,const HierarchyAggregationRequest& request,AnalysisWork& work){
    const auto before=work.used;
    try{
        AnalysisScope scope(work);
        if(work.failure)raise(*work.failure);
        (void)remaining_resource(work,AnalysisResource::Nodes);
        ScopedMpfrEnvironment mpfr("hierarchy parent aggregation","hierarchy geometry requires verifiable thread-local MPFR state");
        geometry_internal::Ledger ledger(work);
        auto graph=Builder(source,request,ledger.w).run();
        graph.consumption=difference(work.used,before);
        return success(std::make_shared<const HierarchyAggregation>(std::move(graph)));
    }catch(const support_internal::InputError& e){return {std::nullopt,{e.diagnostic}};}
    catch(const Failure& e){return failure<std::shared_ptr<const HierarchyAggregation>>(e);}
}
}

// 2026-12-02 18:23 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 18:24 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 18:27 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 18:28 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 18:35 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 18:36 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 18:37 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 18:49 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 21:16 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
