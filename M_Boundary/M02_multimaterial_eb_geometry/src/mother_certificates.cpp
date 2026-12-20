// SPDX-License-Identifier: GPL-3.0-only
#include "mother_topology_detail.hpp"
#include "boundary_planned_detail.hpp"
#include "cartesian_cell_detail.hpp"
#include "ordered_root_relation_algebra.hpp"
#include <algorithm>
#include <limits>
namespace algoplasma::geometry::implicit::detail {
namespace {
using Q=geometry_internal::Q;
using Poly=root_relation::Polynomial;
using Exponent=root_relation::Exponent;
struct Ledger:geometry_internal::Ledger {
    explicit Ledger(AnalysisWork& w):geometry_internal::Ledger(w){limits.proof_records=std::numeric_limits<std::size_t>::max();}
};
RootOrder certified(RootOrder order){mother_require(order!=RootOrder::Unresolved,"MOTHER_SEAM_COVERAGE_UNRESOLVED","original root comparison did not certify the finite coverage relation");return order;}
bool less_equal(RootOrder order){return mother_order_less_equal(order);}
bool greater_equal(RootOrder order){order=certified(order);return order==RootOrder::Greater||order==RootOrder::Equal;}
void coordinate_cost(const BoundaryCoordinate& c,AnalysisWork& work){
    mother_record(work,1);if(auto p=c.rational())mother_string(work,*p);
}
BoundaryCoordinate endpoint(const ScalarAnalysisRef& analysis,EndpointRef ref,AnalysisWork& work){
    mother_record(work,1);
    if(ref.kind==EndpointKind::Root)return BoundaryAccess::coordinate(actual_root(analysis,ref.root));
    const auto& value=ref.kind==EndpointKind::RequestLower?analysis.exact_lower():analysis.exact_upper();
    mother_string(work,value);
    return BoundaryAccess::rational(value);
}
std::vector<CellPartition> face_owners(MotherBuilder& b,std::size_t face){
    const auto& g=b.geometry->source_faces.at(face);std::vector<CellPartition> out;
    if(const auto* p=g.owning_cell()){mother_record(b.work,1);out.push_back(*p);return out;}
    if(const auto* grid=g.grid_face()){
        const auto axes=std::array<int,2>{(grid->axis+1)%3,(grid->axis+2)%3};
        // Grid tangent indices follow ascending physical axes, not cyclic axes.
        std::array<int,2> tangent{};int at=0;for(int a=0;a<3;++a)if(a!=grid->axis)tangent[at++]=a;
        (void)axes;
        for(const auto& leaf:b.geometry->leaves){
            charge_node();if(leaf.cell.index[tangent[0]]!=grid->tangent_index[0]||leaf.cell.index[tangent[1]]!=grid->tangent_index[1])continue;
            const auto index=leaf.cell.index[grid->axis];if(index!=grid->fixed_index&&index+1!=grid->fixed_index)continue;
            mother_record(b.work,1);out.push_back(leaf.partition);
        }
    }
    mother_require(!out.empty(),"MOTHER_SOURCE_OWNER","finite face has no actual adjacent closed source cell");return out;
}
struct RankBox {
    std::array<Q,3> lower,upper;
    std::array<std::string,3> low_tokens,high_tokens;
    std::size_t depth=0;
};

bool strict_bound(const Bounds& bound){return bound.lower>0||bound.upper<0;}

void box_copy(MotherBuilder& b,const RankBox& box,geometry_internal::Work& w){
    b.queue(1);mother_record(b.work,13);
    for(int a=0;a<3;++a){
        w.number(box.lower[a]);w.number(box.upper[a]);
        mother_string(b.work,box.low_tokens[a]);mother_string(b.work,box.high_tokens[a]);
    }
}

void restricted_rank_cover(MotherBuilder& b,MotherRankCertificate& proof,const SourceId& source,std::size_t depth){
    Ledger ledger(b.work);auto& w=ledger.w;
    std::array<std::optional<Q>,3> fixed;
    for(std::size_t i=0;i<proof.fixed_axes.size();++i)
        fixed[proof.fixed_axes[i]]=geometry_internal::decimal_number(proof.fixed_values[i],w);
    bool intersects=false;
    for(std::size_t index=0;index<proof.original_owners.size();++index){
        charge_node();const auto& cell=*CellAccess::get(proof.original_owners[index]).context;
        mother_require(cell.prepared&&cell.request.source==source&&
            &cell.definition.input()==&b.geometry->definition.input(),"MOTHER_RANK_OWNER",
            "restricted rank requires an actual prepared original source in its closed cell");
        RankBox box;
        bool disjoint=false;
        for(int a=0;a<3;++a){
            box.lower[a]=geometry_internal::decimal_number(cell.request.lower[a],w);
            box.upper[a]=geometry_internal::decimal_number(cell.request.upper[a],w);
            if(fixed[a]){
                w.comparison();
                if(*fixed[a]<box.lower[a]||*fixed[a]>box.upper[a]){disjoint=true;break;}
                const auto i=std::find(proof.fixed_axes.begin(),proof.fixed_axes.end(),a)-proof.fixed_axes.begin();
                box.lower[a]=box.upper[a]=*fixed[a];
                mother_string(b.work,proof.fixed_values[i]);mother_string(b.work,proof.fixed_values[i]);
                box.low_tokens[a]=box.high_tokens[a]=proof.fixed_values[i];
            }else{
                mother_string(b.work,cell.request.lower[a]);mother_string(b.work,cell.request.upper[a]);
                box.low_tokens[a]=cell.request.lower[a];box.high_tokens[a]=cell.request.upper[a];
            }
        }
        if(disjoint)continue;
        intersects=true;
        std::vector<RankBox> pending;
        b.queue(1);pending.push_back(std::move(box));
        while(!pending.empty()){
            mother_check(b.work);charge_node();
            auto tile=std::move(pending.back());pending.pop_back();
            const auto range=cell_range(*cell.prepared,source,tile.low_tokens,tile.high_tokens);
            rethrow_numeric_environment_failure(range.diagnostics);mother_check(b.work);
            std::optional<Bounds> witness;
            std::optional<int> derivative_axis;
            if(range.domain==Domain::Valid){
                if(range.value&&strict_bound(*range.value))witness=*range.value;
                else if(range.smoothness==Smoothness::Smooth&&range.derivative)
                    for(int a=0;a<3&&!witness;++a)if(!fixed[a]){
                        charge_node();const auto bound=(*range.derivative)[a];
                        if(strict_bound(bound)){witness=bound;derivative_axis=a;}
                    }
            }
            if(witness){
                b.proof();mother_record(b.work,10);
                proof.restricted_cover.push_back({index,std::move(tile.low_tokens),std::move(tile.high_tokens),derivative_axis,*witness});
                continue;
            }
            int axis=-1;Q widest=0;
            for(int a=0;a<3;++a)if(!fixed[a]){
                const auto width=w.add(tile.upper[a],-tile.lower[a]);w.comparison();
                if(width>widest){axis=a;widest=width;}
            }
            if(tile.depth>=depth||axis<0){
                std::string location="mother original rank certificate";
                for(int a=0;a<3;++a){
                    mother_string(b.work,tile.low_tokens[a]);mother_string(b.work,tile.high_tokens[a]);
                    location+=" ["+tile.low_tokens[a]+","+tile.high_tokens[a]+"]";
                }
                if(range.domain!=Domain::Valid&&!range.diagnostics.empty()){
                    const auto& issue=range.diagnostics.front();
                    fail(issue.code,issue.message,std::move(location));
                }
                fail("MOTHER_RANK_UNRESOLVED","bounded original closed-box cover cannot exclude zero or certify a strict free derivative",std::move(location));
            }
            const auto middle=w.div(w.add(tile.lower[axis],tile.upper[axis]),Q(2));
            auto token=finite_internal::exact_decimal(middle,w);
            mother_require(token.has_value(),"MOTHER_RANK_UNRESOLVED","exact restricted subdivision exceeds the finite coordinate representation");
            ++tile.depth;
            // Both children retain the exact shared endpoint. Hence omitted
            // zero-free tiles and strict derivative tiles cover the full box.
            box_copy(b,tile,w);auto high=tile;b.queue(1);
            mother_string(b.work,*token);mother_string(b.work,*token);
            tile.upper[axis]=high.lower[axis]=middle;
            tile.high_tokens[axis]=high.low_tokens[axis]=std::move(*token);
            pending.push_back(std::move(high));pending.push_back(std::move(tile));
        }
    }
    mother_require(intersects,"MOTHER_RANK_OWNER","an actual restricted rank carrier must meet its original closed-cell owners");
    proof.original_numerator.clear();proof.reduced_system.clear();proof.critical_value.reset();
    proof.method=MotherRankMethod::RestrictedIntervalCover;
}

void regular_owner(const CellPartition& owner){
    const auto& range=owner.source_range();
    mother_require(owner.completeness()==LineCompleteness::Complete&&range&&range->domain==Domain::Valid&&range->smoothness==Smoothness::Smooth&&range->derivative,"MOTHER_REGULARITY_UNRESOLVED","full original closed-domain C1 evidence required");
}
void use_coverage(MotherBuilder& b,const FaceBoundaryUse& use,const BoundaryCurveRef& curve,
                  RootEquivalence& compare,MotherSeamCertificate& proof,std::size_t side){
    mother_require(&ComplexAccess::get(use.curve)==&ComplexAccess::get(curve),"MOTHER_SEAM_OWNER","original occurrence must own this complete curve");
    if(!use.pieces.empty()){
        for(std::size_t chart=0;chart<curve.charts().size();++chart){
            const auto& target=curve.charts()[chart];
            b.queue(use.pieces.size());std::vector<const BoundaryRestriction*> pieces;pieces.reserve(use.pieces.size());
            for(const auto& piece:use.pieces){
                charge_node();mother_require(&ComplexAccess::get(piece.curve())==&ComplexAccess::get(curve),"MOTHER_SEAM_OWNER","restriction has a different whole curve owner");
                if(piece.chart_index()==chart)pieces.push_back(&piece);
            }
            mother_require(!pieces.empty(),"MOTHER_SEAM_COVERAGE","every original whole-curve chart needs complete occurrence coverage");
            std::sort(pieces.begin(),pieces.end(),[&](auto a,auto c){
                const auto order=compare.compare(a->chart_domain()[0],c->chart_domain()[0]);
                mother_require(order!=RootOrder::Unresolved,"MOTHER_SEAM_COVERAGE_UNRESOLVED","restriction ordering must be certified before union coverage");
                return order==RootOrder::Less;
            });
            auto cursor=target.domain()[0];coordinate_cost(cursor,b.work);
            for(const auto* piece:pieces){
                const auto& domain=piece->chart_domain();
                mother_require(certified(compare.compare(domain[0],domain[1]))==RootOrder::Less&&greater_equal(compare.compare(domain[0],target.domain()[0]))&&less_equal(compare.compare(domain[1],target.domain()[1])),"MOTHER_SEAM_COVERAGE","actual finite restriction must have certified positive width inside its chart");
                mother_require(less_equal(compare.compare(domain[0],cursor)),"MOTHER_SEAM_COVERAGE","original occurrence has a gap or an unresolved coverage comparison");
                if(certified(compare.compare(cursor,domain[1]))==RootOrder::Less){coordinate_cost(domain[1],b.work);cursor=domain[1];}
                mother_record(b.work,1);proof.restrictions.push_back(*piece);
            }
            mother_require(certified(compare.compare(cursor,target.domain()[1]))==RootOrder::Equal,"MOTHER_SEAM_COVERAGE","source occurrence does not cover the complete chart");
        }
        return;
    }
    // Raw A1 interior-backing uses need not have a fake BoundaryAtomRef.
    // Their actual maximal-plan claims instead certify the entire visit chain.
    const auto& data=ComplexAccess::get(*b.geometry->source);
    mother_require(data.input->planned&&data.planned_relations,"MOTHER_SEAM_COVERAGE","an atomless original occurrence needs its complete actual plan");
    bool found=false;
    for(std::size_t i=0;i<data.planned_relations->uses.size();++i){
        charge_node();const auto& logical=data.planned_relations->uses[i];if(logical.public_use!=use.id.value)continue;
        found=true;const auto& plan=data.input->planned->plan.curves().at(logical.plan_curve);
        mother_require(logical.walk_direction==1||logical.walk_direction==-1,"MOTHER_SEAM_DIRECTION","actual logical walk direction required");
        for(const auto& chart:curve.charts()){
            const auto& query=ComplexAccess::get(chart).query;
            mother_require(query.algebraic&&query.algebraic->curve==logical.plan_curve,"MOTHER_SEAM_OWNER","chart and logical proof must own the same actual plan");
            bool covered=false;
            for(auto index:logical.claims){charge_node();const auto& claim=plan.use_proof().claims.at(index);covered|=claim.visit==query.algebraic->visit;}
            mother_require(covered,"MOTHER_SEAM_COVERAGE","raw original logical use omits an actual chart visit");
        }
        mother_record(b.work,1);proof.planned_uses[side].push_back(i);
    }
    mother_require(found,"MOTHER_SEAM_COVERAGE","no actual original logical-use certificate");
}
void strict_grid_interval(MotherBuilder& b,const BoundaryCurveRef& curve,Sign wanted,RootEquivalence& compare){
    const auto& source=b.geometry->source->preparation().request().faces.source;
    for(const auto& chart:curve.charts()){
        const auto& query=ComplexAccess::get(chart).query;
        mother_require(query.edge.has_value(),"MOTHER_SEAM_SIGN_UNRESOLVED","ordinary planar seam needs its actual complete canonical edge sign proof");
        const auto& analysis=query.edge->analysis;bool found=false;
        for(const auto& interval:analysis.partition().open_intervals()){
            charge_node();bool sign=false;for(const auto& s:interval.signs)if(s.source==source&&s.sign==wanted)sign=true;
            if(!sign)continue;
            const auto lower=endpoint(analysis,interval.lower,b.work),upper=endpoint(analysis,interval.upper,b.work);
            if(less_equal(compare.compare(lower,chart.domain()[0]))&&less_equal(compare.compare(chart.domain()[1],upper))){found=true;break;}
        }
        mother_require(found,"MOTHER_SEAM_SIGN_UNRESOLVED","same material label alone cannot erase an original zero curve");
    }
}
}
bool mother_order_less_equal(RootOrder value){value=certified(value);return value==RootOrder::Less||value==RootOrder::Equal;}
MotherSeamCertificate mother_seam(MotherBuilder& b,std::size_t first,std::size_t second,std::size_t curve_index){
    mother_check(b.work);b.proof();const auto& c=*b.geometry;
    const auto& a=c.source_faces.at(first);const auto& z=c.source_faces.at(second);const auto& curve=c.source->curves().at(curve_index);
    MotherSeamCertificate out;out.first=first;out.second=second;out.curve=curve_index;
    RootEquivalence compare(ComplexAccess::get(*c.source).input->comparisons,b.work,b.request.limits.proofs,&b.proof_count);
    mother_require(!curve.charts().empty(),"MOTHER_SEAM_COVERAGE","one-dimensional seam needs its complete finite charts");
    for(const auto& chart:curve.charts()){
        coordinate_cost(chart.domain()[0],b.work);coordinate_cost(chart.domain()[1],b.work);
        CoordinateProof proof{};mother_require(certified(compare.compare(chart.domain()[0],chart.domain()[1],&proof))==RootOrder::Less,"MOTHER_SEAM_ZERO_LENGTH","point contact is not a positive-dimensional face glue");
        mother_record(b.work,1);out.positive_charts.push_back({chart,std::move(proof)});
    }
    const bool root=a.cell_root()&&z.cell_root();
    if(root){
        mother_require(a.cell()&&z.cell()&&a.cell_root()->gradient_source()==z.cell_root()->gradient_source(),"MOTHER_SEAM_SOURCE","both root patches require the identical original source");
        const auto* plane=std::get_if<GridFaceKey>(&curve.carrier());mother_require(plane!=nullptr,"MOTHER_SEAM_COMPLEMENT_UNRESOLVED","root patch seam requires its actual shared physical cell face");
        for(int axis=0;axis<3;++axis){const auto delta=a.cell()->index[axis]-z.cell()->index[axis];mother_require(axis==plane->axis?(delta==1||delta==-1):delta==0,"MOTHER_SEAM_COMPLEMENT_UNRESOLVED","actual root leaves must be opposite neighbors of the same finite face");}
        auto rank=mother_rank(b,{plane->axis},{c.grid.original.edges[plane->axis].at(std::size_t(plane->fixed_index-c.grid.original.first_cell[plane->axis]))},{first,second});
        // The rank certificate is retained once in the geometric owner.
        mother_record(b.work,1);b.geometry->ranks.push_back(std::move(rank));
    }else{
        const auto* p=a.grid_face();const auto* q=z.grid_face();
        mother_require(p&&q&&p->axis==q->axis&&p->fixed_index==q->fixed_index,"MOTHER_SEAM_COMPLEMENT_UNRESOLVED","planar patches must lie on the same actual original plane");
        std::int64_t distance=0;for(int axis=0;axis<2;++axis){const auto delta=p->tangent_index[axis]-q->tangent_index[axis];mother_require(delta>=-1&&delta<=1,"MOTHER_SEAM_COMPLEMENT_UNRESOLVED","planar pieces must be adjacent physical half-domains");distance+=delta<0?-delta:delta;}
        mother_require(distance==1,"MOTHER_SEAM_COMPLEMENT_UNRESOLVED","only one full tangential grid edge can complement planar pieces");
        if(a.grid_patch()&&z.grid_patch()){
            mother_require(a.grid_patch()->sign()==z.grid_patch()->sign(),"MOTHER_SEAM_SOURCE","ordinary seam requires the same actual strict original sign");
            strict_grid_interval(b,curve,a.grid_patch()->sign(),compare);
        }else mother_require(a.whole_zero()&&z.whole_zero(),"MOTHER_SEAM_SOURCE","mixed planar/root source loci need a separate certificate");
    }
    for(std::size_t side=0;side<2;++side){const auto face=side?second:first;
        auto owners=face_owners(b,face);for(const auto& owner:owners){regular_owner(owner);mother_record(b.work,1);out.regular_owners.push_back(owner);}
        for(const auto& use:c.source->face_uses())if(&BoundaryAccess::get(use.face)==&BoundaryAccess::get(c.source_faces[face])&& &ComplexAccess::get(use.curve)==&ComplexAccess::get(curve)){
            mother_record(b.work,1);out.occurrences[side].push_back(use.id);use_coverage(b,use,curve,compare,out,side);
        }
        mother_require(!out.occurrences[side].empty(),"MOTHER_SEAM_OCCURRENCE","both source pieces must retain genuine matching whole-curve occurrences");
    }
    return out;
}
MotherRankCertificate mother_rank(MotherBuilder& b,const std::vector<int>& axes,
    const std::vector<std::string>& values,const std::vector<std::size_t>& faces){
    mother_check(b.work);b.proof();
    mother_require(axes.size()==values.size()&&axes.size()<=2,"MOTHER_RANK_UNRESOLVED","regular source/root-plane certificate supports at most two independent planes");
    std::array<bool,3> fixed{};
    MotherRankCertificate proof;mother_record(b.work,mother_sum(axes.size(),values.size()));proof.fixed_axes=axes;
    for(std::size_t i=0;i<axes.size();++i){
        mother_require(axes[i]>=0&&axes[i]<3&&!fixed[axes[i]],"MOTHER_RANK_INPUT","actual independent physical coordinate planes required");
        fixed[axes[i]]=true;mother_string(b.work,values[i]);proof.fixed_values.push_back(values[i]);
    }
    bool strict=true;
    for(auto face:faces)for(const auto& owner:face_owners(b,face)){
        regular_owner(owner);
        const auto& derivatives=*owner.source_range()->derivative;
        const auto& mono=owner.monotonicity();
        bool free_derivative=mono&&!fixed[mono->axis]&&(mono->derivative.lower>0||mono->derivative.upper<0);
        for(int axis=0;axis<3&&!free_derivative;++axis){
            if(fixed[axis])continue;
            charge_node();
            free_derivative=derivatives[axis].lower>0||derivatives[axis].upper<0;
        }
        strict&=free_derivative;
        mother_record(b.work,1);proof.original_owners.push_back(owner);
    }
    mother_require(!proof.original_owners.empty(),"MOTHER_RANK_OWNER","rank evidence needs its complete actual original source owners");
    if(strict){proof.method=MotherRankMethod::StrictFreeDerivative;return proof;}
    // On the original valid domain, f=N/D=0 and D!=0 imply grad(f)=grad(N)/D.
    // A quadratic restricted numerator has an affine critical locus. Its value
    // is constant on that entire locus, including singular Hessians. Excluding
    // zero there proves full rank over the whole zero set, not at sample points.
    Diagnostic incomplete;
    const auto& source=b.geometry->source->preparation().request().faces.source;
    try{
        geometry_internal::Ledger ledger(b.work);ledger.limits.proof_records=std::numeric_limits<std::size_t>::max();
        RootRelationLimits limits;root_relation::Algebra algebra(limits,ledger.w);
        root_relation::Lowering lower(b.geometry->definition,algebra);
        auto original=lower.source(source);
        mother_require(algebra.degree(original.numerator)<=2,"MOTHER_RANK_UNRESOLVED","no complete restricted-rank certificate for this original numerator degree");
        proof.method=MotherRankMethod::QuadraticCriticalLocus;proof.original_numerator=algebra.save(original.numerator);
        using Q=root_relation::Q;using Polynomial=root_relation::Polynomial;using Exponent=root_relation::Exponent;
        std::array<Q,3> fixed_value{};for(std::size_t i=0;i<axes.size();++i)fixed_value[axes[i]]=algebra.original(values[i]);
        Polynomial restricted;
        for(const auto& term:original.numerator){
            charge_node();auto exponent=term.first;auto coefficient=term.second;
            for(int a=0;a<3;++a)if(fixed[a]){for(unsigned i=0;i<exponent[a];++i)coefficient=algebra.multiply(coefficient,fixed_value[a]);exponent[a]=0;}
            algebra.insert(restricted,exponent,coefficient);
        }
        std::vector<int> free;mother_record(b.work,3);for(int a=0;a<3;++a)if(!fixed[a])free.push_back(a);
        const auto n=free.size();mother_record(b.work,mother_sum(n,n*(n+1)));
        std::vector<std::vector<Q>> matrix(n,std::vector<Q>(n+1));
        auto coefficient=[&](Exponent exponent){auto it=restricted.find(exponent);return it==restricted.end()?Q(0):it->second;};
        for(std::size_t i=0;i<n;++i){
            Exponent linear{};linear[free[i]]=1;matrix[i][n]=algebra.negate(coefficient(linear));
            for(std::size_t j=0;j<n;++j){Exponent term{};++term[free[i]];++term[free[j]];matrix[i][j]=coefficient(term);if(i==j)matrix[i][j]=algebra.multiply(Q(2),matrix[i][j]);}
        }
        mother_record(b.work,n);std::vector<std::size_t> pivots;std::size_t row=0;
        for(std::size_t column=0;column<n&&row<n;++column){
            std::size_t pivot=row;for(;pivot<n;++pivot){charge_node();if(matrix[pivot][column]!=0)break;}
            if(pivot==n)continue;
            if(pivot!=row)std::swap(matrix[pivot],matrix[row]);
            const auto scale=matrix[row][column];
            for(std::size_t j=column;j<=n;++j)matrix[row][j]=algebra.divide(matrix[row][j],scale);
            for(std::size_t i=0;i<n;++i)if(i!=row){
                const auto scale_other=matrix[i][column];
                for(std::size_t j=column;j<=n;++j)matrix[i][j]=algebra.add(matrix[i][j],algebra.negate(algebra.multiply(scale_other,matrix[row][j])));
            }
            pivots.push_back(column);++row;
        }
        bool inconsistent=false;
        for(std::size_t i=row;i<n;++i){charge_node();bool zero=true;for(std::size_t j=0;j<n;++j)zero&=matrix[i][j]==0;inconsistent|=zero&&matrix[i][n]!=0;}
        mother_record(b.work,n);proof.reduced_system.reserve(n);
        for(const auto& r:matrix){mother_record(b.work,r.size());std::vector<std::string> saved;saved.reserve(r.size());for(const auto& x:r)saved.push_back(algebra.text(x));proof.reduced_system.push_back(std::move(saved));}
        if(inconsistent)return proof;
        std::array<Q,3> point=fixed_value;
        for(std::size_t i=0;i<pivots.size();++i)point[free[pivots[i]]]=matrix[i][n];
        Q value=0;
        for(const auto& term:restricted){
            charge_node();auto product=term.second;
            for(int a=0;a<3;++a)for(unsigned i=0;i<term.first[a];++i)product=algebra.multiply(product,point[a]);
            value=algebra.add(value,product);
        }
        proof.critical_value=algebra.text(value);
        if(value!=0)return proof;
        mother_require(false,"MOTHER_RANK_UNRESOLVED","original restricted zero set may contain an unproved tangency or critical point");
    }catch(const root_relation::NonCertificate& error){
        mother_check(b.work);incomplete={"MOTHER_RANK_UNRESOLVED",error.diagnostic.message,"mother original rank certificate"};
    }catch(const Failure& error){
        mother_check(b.work);
        if(error.diagnostic.code!="MOTHER_RANK_UNRESOLVED")throw;
        incomplete=error.diagnostic;
    }
    const auto depth=b.public_options?b.public_options->policy.maximum_local_depth:0;
    if(!depth||b.geometry->private_carrier())fail(incomplete.code,incomplete.message,incomplete.location);
    restricted_rank_cover(b,proof,source,depth);
    return proof;
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 23:57 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 23:58 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
