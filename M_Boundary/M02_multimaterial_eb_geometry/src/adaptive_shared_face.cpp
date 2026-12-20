// SPDX-License-Identifier: GPL-3.0-only
#include "adaptive_shared_face.hpp"
#include "adaptive_grid_proofs.hpp"
#include "adaptive_mother_geometry.hpp"
#include "area_support_detail.hpp"
#include "planar_algebraic_detail.hpp"
#include "local_cell_analysis_detail.hpp"
#include <limits>

namespace algoplasma::geometry::implicit::detail {
namespace {
void require(bool condition,const char* code,const char* message){
    if(!condition)fail(code,message,"adaptive shared face");
}

int order(const std::string& a,const std::string& b){
    charge_comparison();
    return compare_parameters(a,b);
}

struct Opening {
    AdaptiveSharedOpeningSide original;
    const MaterialId* material;
    Sign sign=Sign::Unresolved;
    bool whole=true;
};

using WholeComponents=std::vector<std::pair<Sign,PlanarAreaSupport>>;

struct Cell {
    const ImplicitTopologySnapshot& graph;
    const FragmentCellScope& scope;
    const FaceAssemblyRequest& request;
    const AdaptiveMotherGeometry* adaptive;
    const MotherGeometryContext* tensor;
    const CartesianFaceAssembly* ordinary;
};

Cell describe(const ImplicitTopologySnapshot& graph){
    require(graph.cells().size()==1&&!graph.fragments().empty(),"ADAPTIVE_SHARED_CELL",
        "each source graph must own exactly one physical cell with its regions");
    const auto& scope=graph.fragments().front().volume.scope();
    require(scope.coordinates==Coordinates::XYZ&&scope.cell==graph.cells().front().cell,
        "ADAPTIVE_SHARED_CELL","fragment volume must belong to that original Cartesian cell");
    if(const auto* adaptive=adaptive_mother_geometry(graph))
        return {graph,scope,adaptive->faces.regions.cover().request().faces,adaptive,nullptr,nullptr};
    if(const auto* face=graph.faces().empty()?nullptr:ordered_face(graph.faces().front().geometry);face&&face->mother()){
        const auto& owner=*face->mother()->owner;
        require(owner.source.has_value(),"ADAPTIVE_SHARED_SOURCE","the tensor shell must retain its complete source complex");
        return {graph,scope,owner.source->preparation().request().faces,nullptr,&owner,nullptr};
    }
    const auto& backend=ImplicitTopologyAccess::get(graph).input->backend;
    const BoundaryComplex* complex=nullptr;
    if(const auto* old=std::get_if<LegacyTopologyBackend>(&backend))complex=&old->complex;
    if(const auto* old=std::get_if<SingleSourceMaterialBackend>(&backend))complex=&old->complex;
    require(complex!=nullptr,"ADAPTIVE_SHARED_SOURCE","requires an accepted original Cartesian or adaptive graph");
    const auto& assembly=complex->preparation().assembly();
    return {graph,scope,assembly.request(),nullptr,nullptr,&assembly};
}

FaceChart physical_chart(const std::array<Cell,2>& cells,const GridFaceKey& key){
    require(key.axis>=0&&key.axis<3,"ADAPTIVE_SHARED_KEY","physical shared face axis must be Cartesian");
    const auto& low=cells[0];const auto& high=cells[1];
    require(low.request.geometry_version==high.request.geometry_version&&low.request.source==high.request.source&&
            &ImplicitTopologyAccess::get(low.graph).input->definition.input()==
            &ImplicitTopologyAccess::get(high.graph).input->definition.input(),
        "ADAPTIVE_SHARED_SOURCE","both cells need the same owning original definition, source and geometry version");
    const int axis=key.axis;
    const auto& a=low.scope.cell;const auto& b=high.scope.cell;
    require(a.grid==key.grid&&b.grid==key.grid&&a.version==key.version&&b.version==key.version&&
            a.layer.ml==key.layer.ml&&a.layer.mg==key.layer.mg&&b.layer.ml==key.layer.ml&&b.layer.mg==key.layer.mg&&
            a.index[axis]<std::numeric_limits<std::int64_t>::max()&&
            a.index[axis]+1==key.fixed_index&&b.index[axis]==key.fixed_index,
        "ADAPTIVE_SHARED_KEY","the key must identify the common face of the actual low and high cells");
    require(order(low.scope.upper[axis],high.scope.lower[axis])==0,"ADAPTIVE_SHARED_DOMAIN",
        "physical low upper and high lower coordinates must be exactly equal");
    FaceChart chart;chart.normal_axis=axis;chart.fixed=low.scope.upper[axis];
    for(int t=0,i=0;t<3;++t)if(t!=axis){
        require(a.index[t]==key.tangent_index[i]&&b.index[t]==key.tangent_index[i],
            "ADAPTIVE_SHARED_KEY","tangent indices must identify the same full physical face");
        require(order(low.scope.lower[t],high.scope.lower[t])==0&&order(low.scope.upper[t],high.scope.upper[t])==0,
            "ADAPTIVE_SHARED_DOMAIN","both cells must own the same finite tangent rectangle");
        chart.axes[i]=t;chart.lower[i]=low.scope.lower[t];chart.upper[i]=low.scope.upper[t];++i;
    }
    return chart;
}

class Match {
public:
    Match(const std::array<Cell,2>& cells,const GridFaceKey& key,const FaceChart& chart,AnalysisWork& work,AdaptiveSharedFaceOutcome& out)
        :cells_(cells),key_(key),chart_(chart),work_(work),out_(out){}

    AdaptiveSharedFace build(){
        std::array<std::vector<Opening>,2> openings{collect(0),collect(1)};
        const auto whole=whole_side(openings);
        const bool oriented=(cells_[0].tensor||cells_[1].tensor)&&oriented_tangents();
        if(!whole&&oriented)return match_oriented(openings);
        auto areas=whole?retain_whole_components(*whole,openings[*whole]):original_face_components();
        const auto publisher=whole.value_or(0);
        std::array<std::vector<std::optional<std::size_t>>,2> matched;
        for(std::size_t side=0;side<2;++side){
            if(whole&&side==*whole)continue;
            matched[side]=match_side(side,openings[side],areas);
        }
        AdaptiveSharedFace result{key_,chart_,publisher,whole,{},oriented};
        for(std::size_t i=0;i<areas.size();++i){
            const auto first=whole==0?std::optional<std::size_t>(i):matched[0][i];
            const auto second=whole==1?std::optional<std::size_t>(i):matched[1][i];
            const auto publish_index=publisher==0?first:second;
            locate(publisher,publish_index?std::optional(openings[publisher][*publish_index].original.face):std::nullopt);
            charge_node();
            require(first&&second,"ADAPTIVE_SHARED_BIJECTION","each authoritative positive-area component needs one original opening on each side");
            auto& low=openings[0][*first];auto& high=openings[1][*second];
            require(*low.material==*high.material,"ADAPTIVE_SHARED_MATERIAL","matched original sides must carry the same strict material");
            charge_record();
            auto& [sign,authority]=areas[i];
            result.openings.push_back({sign,{std::move(low.original),std::move(high.original)},std::move(authority)});
        }
        check_leaf_source_work(work_);
        return result;
    }

private:
    const std::array<Cell,2>& cells_;
    const GridFaceKey& key_;
    const FaceChart& chart_;
    AnalysisWork& work_;
    AdaptiveSharedFaceOutcome& out_;

    void locate(std::size_t side,std::optional<ImplicitFaceId> face={},const FacePatchSupport* patch=nullptr){
        out_.failed_cell=cells_[side].scope.cell;out_.failed_opening=std::move(face);
        out_.failed_chart=patch?patch->chart():chart_;out_.failed_path.reset();
    }

    void locate_piece(std::size_t side,const Opening& opening,std::size_t index){
        locate(side,opening.original.face,&opening.original.pieces[index]);
        if(const auto* adaptive=cells_[side].adaptive){
            const auto piece=adaptive->faces.faces[opening.original.face.ordinal()].patches[index];
            const auto leaf=adaptive->faces.patches[piece].leaf;
            const auto& cover=adaptive->faces.regions.cover();
            out_.failed_path=cover.nodes()[cover.leaves()[leaf].node].attempt.path;
        }
    }

    void add_piece(Opening& opening,const FacePatchSupport& support,std::size_t side){
        charge_node();
        const auto& chart=support.chart();const auto& area=support.area();
        const auto& witness=support.witness();const auto& local=support.sides()[side];
        require(chart.normal_axis==chart_.normal_axis&&chart.axes==chart_.axes&&order(chart.fixed,chart_.fixed)==0&&
                area.axes()==chart.axes&&(!area.embedding()||(area.embedding()->fixed_axis==chart.normal_axis&&
                order(area.embedding()->fixed,chart.fixed)==0)),
            "ADAPTIVE_SHARED_PIECE_DOMAIN","a retained piece must lie on the exact original physical face");
        require(local.kind==FaceSideKind::Region&&local.volume&&local.region&&local.cell&&
                local.volume->sign()==support.sign()&&local.sign==support.sign()&&
                support.sides()[1-side].kind==FaceSideKind::Exterior&&local.grid_sigma==(side==0?1:-1),
            "ADAPTIVE_SHARED_PIECE_SIDE","a real exterior area piece must carry the adjacent strict original volume");
        require((support.sign()==Sign::Negative||support.sign()==Sign::Positive)&&
                (opening.sign==Sign::Unresolved||opening.sign==support.sign())&&
                area.traces().size()==1&&area.traces().front().source==cells_[side].request.source&&
                order(area.traces().front().fixed,chart.fixed)==0&&
                witness.certified&&witness.component==area.component()&&witness.signs.size()==1&&
                witness.signs.front().trace==area.traces().front().key&&witness.signs.front().sign==support.sign(),
            "ADAPTIVE_SHARED_PIECE_WITNESS","each connected area piece needs its actual certified strict interior and source sign");
        for(std::size_t i=0;i<2;++i){
            const auto lo=order(chart.lower[i],chart_.lower[i]);const auto hi=order(chart.upper[i],chart_.upper[i]);
            require(lo>=0&&hi<=0&&order(chart.lower[i],witness.point[i])<0&&order(witness.point[i],chart.upper[i])<0&&
                    order(area.lower()[i],chart.lower[i])==0&&order(area.upper()[i],chart.upper[i])==0,
                "ADAPTIVE_SHARED_PIECE_DOMAIN","an original interior witness must belong strictly to the retained finite piece");
            opening.whole=opening.whole&&lo==0&&hi==0;
        }
        opening.sign=support.sign();charge_record();opening.original.pieces.push_back(support);
    }

    void adaptive_pieces(Opening& opening,const AdaptiveMotherGeometry& geometry,std::size_t side){
        const auto& records=geometry.faces;
        const auto face=opening.original.face.ordinal();
        const auto plane=static_cast<std::size_t>(2*key_.axis+(side==0?1:0));
        const auto& mother=records.faces.at(face);
        require(records.complete&&mother.physical_plane==plane&&mother.volumes[side]==opening.original.fragment.ordinal()&&
                !mother.volumes[1-side],"ADAPTIVE_SHARED_OPENING","original adaptive mouth must own the actual wall and fragment");
        for(const auto piece:mother.patches){
            const auto& original=records.patches.at(piece);
            const auto& cover=records.regions.cover();
            const auto* support=std::get_if<FacePatchSupport>(&original.support);
            require(support&&original.finite_face&&original.physical_plane==plane&&records.parent.at(piece)==face&&
                    original.volumes==mother.volumes,"ADAPTIVE_SHARED_PIECE_OWNER","every original area piece must belong to this actual mother opening");
            locate(side,opening.original.face,support);
            const auto& leaf=cover.leaves().at(original.leaf);
            out_.failed_path=cover.nodes()[leaf.node].attempt.path;
            add_piece(opening,*support,side);
            const auto& binding=support->sides()[side];
            const auto& region=records.regions.regions().at(records.regions.region_at(original.leaf,*binding.region));
            require(*binding.cell==leaf.donor.key&&region.component==opening.original.fragment.ordinal()&&
                    region.material==*opening.material,"ADAPTIVE_SHARED_PIECE_OWNER","the leaf-side region must resolve to the owning physical fragment");
        }
    }

    void tensor_pieces(Opening& opening,const ImplicitFaceRecord& face,const MotherGeometryContext& geometry,std::size_t side){
        const auto* address=ordered_face(face.geometry);
        require(address&&address->mother()&&address->mother()->owner.get()==&geometry,"ADAPTIVE_SHARED_PIECE_OWNER",
            "the physical opening must retain its actual tensor owner");
        const auto ordinal=address->mother()->face;
        const auto& mother=geometry.faces.at(ordinal);
        const auto plane=static_cast<std::size_t>(2*key_.axis+(side==0?1:0));
        require(mother.root_plane==plane&&mother.finite.layers[side]==opening.original.fragment.ordinal()&&
                !mother.finite.layers[1-side],"ADAPTIVE_SHARED_OPENING","the tensor mouth must own the actual wall and fragment");
        for(const auto piece:mother.children){
            const auto* support=geometry.source_faces.at(piece).grid_patch();
            require(support&&geometry.face_parent.at(piece)==ordinal,"ADAPTIVE_SHARED_PIECE_OWNER",
                "each original area piece must belong to this actual tensor opening");
            locate(side,face.id,support);add_piece(opening,*support,side);
            const auto& binding=support->sides()[side];
            const auto& shape=geometry.grid.cell_shape;
            const auto& first=geometry.grid.original.first_cell;
            std::size_t index=0;
            for(int a=0;a<3;++a){
                const auto offset=static_cast<std::size_t>(binding.cell->index[a]-first[a]);
                require(offset<shape[a],"ADAPTIVE_SHARED_PIECE_OWNER","the finite side must lie in the original tensor cover");
                index=index*shape[a]+offset;
            }
            const auto& leaf=geometry.leaves.at(index);
            require(leaf.cell==*binding.cell&&leaf.region_volume.at(*binding.region)==opening.original.fragment.ordinal(),
                "ADAPTIVE_SHARED_PIECE_OWNER","the tensor leaf-side region must resolve to the owning physical fragment");
        }
    }

    std::vector<Opening> collect(std::size_t side){
        locate(side);
        const auto& root=cells_[side];
        std::vector<Opening> openings;
        for(const auto& face:root.graph.faces()){
            charge_node();
            if(!face.geometry.grid_face()||!(*face.geometry.grid_face()==key_))continue;
            locate(side,face.id);
            require(face.role==FaceRole::PhysicalExterior&&face.direction.kind==ImplicitDirectionKind::GridAxis&&
                    face.direction.axis==key_.axis&&face.sides[side].kind==ImplicitSideKind::Fragment&&
                    face.sides[side].fragment&&face.sides[side].sigma==(side==0?1:-1)&&
                    face.sides[1-side].kind==ImplicitSideKind::Exterior&&!face.sides[1-side].fragment,
                "ADAPTIVE_SHARED_OPENING","the face must be a strict original exterior with one correctly oriented volume side");
            const auto fragment=root.graph.fragment(*face.sides[side].fragment);
            require(fragment&&(*fragment.value)->cell==root.graph.cells().front().id,
                "ADAPTIVE_SHARED_OPENING","the exterior side must refer to an actual fragment of the same cell");
            Opening opening{{face.id,*face.sides[side].fragment,{}},&(*fragment.value)->material};
            if(root.adaptive)adaptive_pieces(opening,*root.adaptive,side);
            else if(root.tensor)tensor_pieces(opening,face,*root.tensor,side);
            else {
                const auto* support=face.geometry.grid_patch();
                require(support&&support->key()==key_,"ADAPTIVE_SHARED_OPENING","an ordinary opening needs its actual GridFace area support");
                locate(side,face.id,support);add_piece(opening,*support,side);
                const auto& binding=support->sides()[side];
                require(*binding.cell==root.scope.cell&&(*fragment.value)->original_local_region==binding.region,
                    "ADAPTIVE_SHARED_PIECE_OWNER","whole original area must belong to the actual face-side fragment");
            }
            require(!opening.original.pieces.empty(),"ADAPTIVE_SHARED_OPENING","a physical opening needs positive original area");
            opening.whole=opening.whole&&opening.original.pieces.size()==1;
            charge_record();openings.push_back(std::move(opening));
        }
        require(!openings.empty(),"ADAPTIVE_SHARED_OPENING","the original physical grid face has no published strict area openings");
        return openings;
    }

    std::optional<std::size_t> whole_side(const std::array<std::vector<Opening>,2>& sides){
        for(std::size_t side=0;side<2;++side){
            locate(side);
            bool complete=true;
            for(const auto& o:sides[side]){charge_node();complete=complete&&o.whole;}
            if(!complete)continue;
            const auto& root=cells_[side];
            if(root.adaptive){
                const auto& cover=root.adaptive->faces.regions.cover();
                if(cover.leaves().size()==1&&cover.nodes().size()==1)return side;
            }else if(root.tensor){
                if(root.tensor->leaves.size()==1)return side;
            }else for(const auto& original:root.ordinary->faces()){
                charge_node();
                if(original.key==key_&&!original.whole_zero&&original.patches.size()==sides[side].size())return side;
            }
        }
        return {};
    }

    bool oriented_tangents(){
        const auto& owner=cells_[0].tensor?*cells_[0].tensor:*cells_[1].tensor;
        auto prepared=prepare(owner.definition);
        rethrow_numeric_environment_failure(prepared.diagnostics);
        if(!prepared)require_complete(LineCompleteness::Partial,prepared.diagnostics);
        std::array<std::string,3> lo,hi;
        lo[chart_.normal_axis]=hi[chart_.normal_axis]=chart_.fixed;
        for(std::size_t t=0;t<2;++t){lo[chart_.axes[t]]=chart_.lower[t];hi[chart_.axes[t]]=chart_.upper[t];}
        const auto range=cell_range(*prepared.value,cells_[0].request.source,lo,hi);
        if(range.domain!=Domain::Valid||range.smoothness!=Smoothness::Smooth||!range.derivative)return false;
        for(const auto axis:chart_.axes){
            const auto& bound=(*range.derivative)[axis];
            if(!(bound.lower>=0||bound.upper<=0))return false;
        }
        return true;
    }

    AdaptiveSharedFace match_oriented(std::array<std::vector<Opening>,2>& openings){
        // Orient each tangent so that the source is nondecreasing. Between
        // any negative point and the lower corner, the two coordinate steps
        // stay strictly negative. Positive points connect to the upper
        // corner. Hence each strict sign has at most one area component in
        // the original rectangle, independently of the two finite covers.
        std::array<std::array<Opening*,2>,2> by_sign{};
        for(std::size_t side=0;side<2;++side)for(auto& opening:openings[side]){
            locate(side,opening.original.face);charge_node();
            auto& slot=by_sign[side][opening.sign==Sign::Positive];
            require(!slot,"ADAPTIVE_SHARED_BIJECTION","one strictly signed region can have only one connected physical opening");
            slot=&opening;
        }
        AdaptiveSharedFace result{key_,chart_,0,{},{},true};
        for(std::size_t sign=0;sign<2;++sign){
            auto* low=by_sign[0][sign];auto* high=by_sign[1][sign];
            require(bool(low)==bool(high),"ADAPTIVE_SHARED_BIJECTION","the complete covers must expose the same strict original sign regions");
            if(!low)continue;
            locate(0,low->original.face);charge_node();
            require(*low->material==*high->material,"ADAPTIVE_SHARED_MATERIAL","matched original sides must carry the same strict material");
            charge_record();result.openings.push_back({low->sign,{std::move(low->original),std::move(high->original)},std::nullopt});
        }
        check_leaf_source_work(work_);
        return result;
    }

    WholeComponents retain_whole_components(std::size_t side,const std::vector<Opening>& openings){
        locate(side);
        charge_record(openings.size());
        WholeComponents result;
        result.reserve(openings.size());
        for(const auto& opening:openings){
            locate(side,opening.original.face);
            charge_node();
            result.emplace_back(opening.sign,opening.original.pieces.front().area());
        }
        return result;
    }

    void require_complete(LineCompleteness complete,const std::vector<Diagnostic>& diagnostics){
        rethrow_numeric_environment_failure(diagnostics);
        check_leaf_source_work(work_);
        if(complete==LineCompleteness::Complete)return;
        if(!diagnostics.empty()){
            const auto& cause=diagnostics.front();
            fail(cause.code,cause.message,cause.location);
        }
        fail("ADAPTIVE_SHARED_WHOLE_FACE","the complete original physical face partition could not be proved","adaptive shared face");
    }

    WholeComponents original_face_components(){
        out_.failed_cell.reset();out_.failed_opening.reset();out_.failed_path.reset();out_.failed_chart=chart_;
        const auto& low=cells_[0];
        const auto& definition=ImplicitTopologyAccess::get(low.graph).input->definition;
        charge_record(2);
        ProductRequest request;
        request.axes=chart_.axes;request.lower=chart_.lower;request.upper=chart_.upper;request.budget=work_.budget;
        const TraceKey trace{"canonical_face"};
        request.planes={{trace,low.request.source,chart_.fixed,"physical grid face"}};
        auto partition=product_with_work(definition,std::move(request),work_);
        if(!partition)require_complete(LineCompleteness::Partial,partition.diagnostics);
        const auto& original=*partition.value;
        const auto& diagnostics=original.diagnostics();
        check_leaf_source_work(work_);
        if(original.completeness()==LineCompleteness::Partial&&diagnostics.size()==1&&
           diagnostics.front().code=="PRODUCT_SEPARATION_UNPROVEN"){
            // Only a failed separability proof warrants a second partition.
            // Keep the full source expression, the same finite plane and the
            // already charged work. Never infer connectivity from sign alone.
            charge_record(2);
            AlgebraicRequest exact;
            exact.axes=chart_.axes;exact.lower=chart_.lower;exact.upper=chart_.upper;exact.budget=work_.budget;
            exact.planes={{trace,low.request.source,chart_.fixed,"physical grid face"}};
            auto algebraic=algebraic_with_work(definition,std::move(exact),work_);
            if(!algebraic)require_complete(LineCompleteness::Partial,algebraic.diagnostics);
            return strict_components(*algebraic.value,trace);
        }
        return strict_components(original,trace);
    }

    template<class Partition>
    WholeComponents strict_components(const Partition& partition,const TraceKey& trace){
        require_complete(partition.completeness(),partition.diagnostics());
        require(partition.zero_layers().empty(),"ADAPTIVE_SHARED_WHOLE_ZERO","a whole zero original face cannot certify strict openings");
        WholeComponents areas;
        for(const auto sign:{Sign::Negative,Sign::Positive}){
            charge_node();charge_record();
            auto selection=select_with_work(partition,{{{SelectorOp::Atom,trace,sign,0,0}},0},work_);
            if(!selection)require_complete(LineCompleteness::Partial,selection.diagnostics);
            require_complete(selection.value->completeness(),selection.value->diagnostics());
            for(const auto& component:selection.value->components()){
                charge_node();charge_record();
                auto area=area_with_work(partition,*selection.value,component.id,work_);
                if(!area)require_complete(LineCompleteness::Partial,area.diagnostics);
                check_leaf_source_work(work_);
                areas.emplace_back(sign,std::move(*area.value));
            }
        }
        require(!areas.empty(),"ADAPTIVE_SHARED_WHOLE_FACE","the original face must have strict positive-area components");
        return areas;
    }

    std::vector<std::optional<std::size_t>> match_side(std::size_t side,const std::vector<Opening>& openings,
        const WholeComponents& areas){
        locate(side);
        charge_record(areas.size());
        std::vector<std::optional<std::size_t>> matched(areas.size());
        for(std::size_t i=0;i<openings.size();++i){
            const auto common=match(side,openings[i],areas);
            require(!matched[common],"ADAPTIVE_SHARED_BIJECTION","multiple physical mother openings claim one whole-face component");
            matched[common]=i;
        }
        return matched;
    }

    std::optional<::algoplasma::geometry::implicit::Prepared> original_;

    // Both inventories are complete. A strict witness already certified by
    // collect() belongs to a unique signed component only if the entire face
    // has exactly one component of that sign. Prove the sign on the original
    // source again, in physical coordinates, before using that implication.
    bool strict_unique(const FacePatchSupport& piece,const PlanarAreaSupport& area){
        if(!AdaptiveGridProofs::current()||area.axes()!=chart_.axes||area.traces().size()!=1||
           area.traces().front().source!=cells_[0].request.source||
           order(area.traces().front().fixed,chart_.fixed)!=0)return false;
        std::array<std::string,3> p;
        p[chart_.normal_axis]=chart_.fixed;
        for(int i=0;i<2;++i){
            const auto& q=piece.witness().point[i];
            if(order(area.lower()[i],chart_.lower[i])||order(area.upper()[i],chart_.upper[i])||
               order(chart_.lower[i],q)>=0||order(q,chart_.upper[i])>=0)return false;
            p[chart_.axes[i]]=q;
        }
        if(!original_){
            auto prepared=prepare(ImplicitTopologyAccess::get(cells_[0].graph).input->definition);
            rethrow_numeric_environment_failure(prepared.diagnostics);
            if(!prepared)return false;
            original_=std::move(*prepared.value);
        }
        const auto proof=cell_range(*original_,cells_[0].request.source,p,p);
        return proof.domain==Domain::Valid&&proof.smoothness==Smoothness::Smooth&&proof.sign==piece.sign();
    }

    std::size_t match(std::size_t side,const Opening& other,const WholeComponents& areas){
        std::optional<std::size_t> common;
        for(std::size_t i=0;i<other.original.pieces.size();++i){
            locate_piece(side,other,i);charge_node();
            const auto& piece=other.original.pieces[i];
            std::optional<std::size_t> which;
            for(std::size_t j=0;j<areas.size();++j){
                charge_node();
                const auto& [sign,area]=areas[j];
                if(sign!=piece.sign())continue;
                if((areas.size()==1||(areas.size()==2&&areas[1-j].first!=sign))&&strict_unique(piece,area)){
                    which=j;
                    continue;
                }
                auto q=area_query_with_work(area,piece.witness().point,work_);
                check_leaf_source_work(work_);
                const auto cause=[&](const auto& diagnostics){
                    if(!diagnostics.empty()){const auto& d=diagnostics.front();fail(d.code,d.message,d.location);}
                };
                if(!q){cause(q.diagnostics);fail("ADAPTIVE_SHARED_AREA_QUERY","whole-face area query failed","adaptive shared face");}
                if(q.value->state==AreaPointState::Unresolved){
                    cause(q.value->diagnostics);
                    fail("ADAPTIVE_SHARED_AREA_QUERY","whole-face membership is unresolved","adaptive shared face");
                }
                require(q.value->state!=AreaPointState::Boundary,"ADAPTIVE_SHARED_STRICT_INTERIOR",
                    "an original strictly interior area witness cannot match only a boundary contact");
                if(q.value->state!=AreaPointState::Interior)continue;
                require(q.value->dimension==2&&q.value->signs.size()==1&&
                        q.value->signs.front().trace==area.traces().front().key&&q.value->signs.front().sign==piece.sign(),
                    "ADAPTIVE_SHARED_PIECE_WITNESS","both original area proofs must certify the same strict source sign");
                require(!which,"ADAPTIVE_SHARED_BIJECTION","a strict original witness belongs to multiple whole-face components");
                which=j;
            }
            require(which.has_value(),"ADAPTIVE_SHARED_BIJECTION","each retained finite area piece needs one strict whole-face component");
            require(!common||*common==*which,"ADAPTIVE_SHARED_BIJECTION","all original pieces of one mother opening must share one complete component");
            common=which;
        }
        return *common;
    }
};
}

Result<AdaptiveSharedFaceOutcome> match_adaptive_shared_face_with_work(const ImplicitTopologySnapshot& low,
    const ImplicitTopologySnapshot& high,const GridFaceKey& key,AnalysisWork& work){
    const auto before=work.used;
    AdaptiveSharedFaceOutcome outcome;
    try{
        check_leaf_source_work(work);AnalysisScope scope(work);
        const std::array<Cell,2> cells{describe(low),describe(high)};
        outcome.failed_cell=cells[0].scope.cell;
        auto chart=physical_chart(cells,key);
        outcome.face=Match(cells,key,chart,work,outcome).build();
        outcome.failed_cell.reset();outcome.failed_opening.reset();outcome.failed_chart.reset();outcome.failed_path.reset();
    }catch(const Failure& e){
        if(is_numeric_environment_failure(e.diagnostic))return failure<AdaptiveSharedFaceOutcome>(e);
        outcome.diagnostics.push_back(subblock_diagnostic(work,e.diagnostic));
    }
    outcome.consumption=difference(work.used,before);
    return success(std::move(outcome));
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-01 20:08 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 12:10 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-16 13:17 +0800 | Kunpeng Zhong | edit (Codex-assisted)
