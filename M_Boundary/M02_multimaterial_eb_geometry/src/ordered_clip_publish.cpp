// SPDX-License-Identifier: GPL-3.0-only
#include "ordered_clip_detail.hpp"
#include "implicit_equivalence.hpp"
#include "independent_section_proof.hpp"
#include "ordered_root_relation_algebra.hpp"
#include "single_source_material_detail.hpp"
#include <limits>
#include "transverse_detail.hpp"
#include <algorithm>
#include <map>
#include <string_view>
namespace algoplasma::geometry::implicit::detail {
    void clipped_publish(ClipBuilder& b,ImplicitTopologyData& out){
        auto& w=b.w();
        const auto owner=std::shared_ptr<const OrderedClipContext>(b.context);
        const auto& c=*owner;
        for(std::size_t ci=0;ci<c.cells.size();++ci){
            w.record(1024);
            out.cells.push_back({
                ImplicitTopologyAccess::id<ImplicitCellTag>(c.identity,ci),b.key("cell/"+std::to_string(ci)),c.cells[ci].key,{
                }
            });
        }
        for(std::size_t component=0;component<c.components.size();++component){
            const auto& actual=c.components[component];
            const auto& cell=c.cells[actual.cell];
            auto key=b.key("fragment/"+std::to_string(component));
            w.record(2048);
            FragmentCellScope scope{
                Coordinates::XYZ,cell.key,cell.lower,cell.upper
            };
            auto volume=ImplicitTopologyAccess::volume(std::make_shared<const FragmentVolumeData>(FragmentVolumeData{
                key,std::move(scope),OrderedVolumeRef(ClipVolumeAddress{
                    owner,component
                })
            }));
            auto id=ImplicitTopologyAccess::id<ImplicitFragmentTag>(c.identity,component);
            const auto& material=c.proof->layers[actual.layer].interpretation.query;
            w.record(8+material.confirmed_regions.size());
            out.fragments.push_back({
                id,key,out.cells[actual.cell].id,*material.material,material.confirmed_regions,std::move(volume),std::nullopt,{
                }
            });
            b.relation();
            out.cells[actual.cell].fragments.push_back(id);
        }
        std::map<std::size_t,std::size_t> features;
        for(std::size_t i=0;i<c.features.size();++i){
            const auto& feature=c.features[i].finite;
            if(!feature.physical)continue;
            b.limit(out.features.size(),b.request.limits.maximum_features,"TOPOLOGY_FEATURE_BUDGET");
            w.record(feature.key.size()+8);
            auto geometry=ImplicitTopologyAccess::feature(std::make_shared<const FeatureGeometryData>(FeatureGeometryData{
                feature.key,OrderedFeatureRef(ClipFeatureAddress{
                    owner,i
                })
            }));
            auto id=ImplicitTopologyAccess::id<ImplicitFeatureTag>(c.identity,out.features.size());
            features.emplace(i,out.features.size());
            out.features.push_back({
                id,feature.key,feature.dimension,std::move(geometry),{
                },{
                },{
                },{
                },{
                },{
                }
            });
        }
        auto relate=[&](auto& values,const auto& value){
            for(const auto& old:values){
                w.comparison();
                if(old==value)return;
            }
            b.relation();
            values.push_back(value);
        };
        std::size_t sources=0;
        for(std::size_t fi=0;fi<c.faces.size();++fi){
            const auto& actual=c.faces[fi];
            const auto& face=actual.finite;
            std::optional<GridFaceKey> grid;
            if(face.plane){
                w.record(1024);
                grid=c.planes[*face.plane].grid_face;
            }
            std::optional<CellKey> cell;
            if(actual.cell){
                w.record(1024);
                cell=c.cells[*actual.cell].key;
            }
            w.record(face.key.size()+16);
            auto geometry=BoundaryAccess::face(std::make_shared<const PreparationFaceData>(PreparationFaceData{
                nullptr,{
                    fi
                },face.key,OrderedFaceRef(ClipFaceAddress{
                    owner,fi
                }),std::move(grid),std::move(cell),std::nullopt,c.definition_identity
            }));
            ImplicitFaceDirection direction;
            direction.kind=face.source?ImplicitDirectionKind::SourceGradient:ImplicitDirectionKind::GridAxis;
            if(face.source){
                b.limit(sources,b.request.limits.maximum_source_bindings,"TOPOLOGY_SOURCE_BINDING_BUDGET");
                ++sources;
                w.record(c.proof->sources[*face.source].id.value.size()+1);
                direction.source=c.proof->sources[*face.source].id;
            }
            else direction.axis=c.planes[*face.plane].chart.normal_axis;
            auto fid=ImplicitTopologyAccess::id<ImplicitFaceTag>(c.identity,fi);
            w.record(face.key.size()+face.tags.size()+8);
            ImplicitFaceRecord record{
                fid,face.key,std::move(geometry),actual.role,std::move(direction),{
                },face.tags,{
                },{
                },{
                }
            };
            for(unsigned side=0;side<2;++side){
                record.sides[side].sigma=side==0?1:-1;
                if(!actual.components[side])continue;
                auto fragment=out.fragments.at(*actual.components[side]).id;
                record.sides[side].kind=ImplicitSideKind::Fragment;
                record.sides[side].fragment=fragment;
                b.limit(out.incidences.size(),b.request.limits.maximum_incidences,"TOPOLOGY_INCIDENCE_BUDGET");
                auto iid=ImplicitTopologyAccess::id<ImplicitIncidenceTag>(c.identity,out.incidences.size());
                w.record();
                out.incidences.push_back({
                    iid,fragment,fid,side,record.sides[side].sigma
                });
                b.relation();
                out.fragments[fragment.ordinal()].incidences.push_back(iid);
            }
            std::map<std::size_t,ImplicitEdgeUseId> edges;
            for(const auto& cycle:face.cycles)for(auto oi:cycle){
                const auto& occurrence=c.occurrences[oi];
                auto feature=out.features.at(features.at(occurrence.feature)).id;
                auto uid=ImplicitTopologyAccess::id<ImplicitEdgeUseTag>(c.identity,out.edge_uses.size());
                auto raw=FiniteAccess::occurrence(record.geometry.finite_support(),3,0,oi);
                b.relation(4);
                out.edge_uses.push_back({
                    uid,fid,feature,std::nullopt,std::nullopt,std::nullopt,raw
                });
                record.edge_uses.push_back(uid);
                out.features[feature.ordinal()].edge_uses.push_back(uid);
                edges.emplace(oi,uid);
            }
            for(const auto& point:face.point_uses){
                const auto& occurrence=c.occurrences[point.occurrence];
                auto feature=out.features.at(features.at(occurrence.feature)).id;
                auto end=[&](std::size_t oi,bool outgoing){
                    const auto& edge=c.occurrences[oi];
                    const auto& curve=c.features[edge.feature].finite;
                    support_internal::require(curve.endpoints.size()==2&&(edge.parameter_direction==1||edge.parameter_direction==-1),"ORDERED_CLIP_BRANCH_ENDPOINT","actual open canonical end occurrences required");
                    const std::size_t e=outgoing?(edge.parameter_direction>0?0:1):(edge.parameter_direction>0?1:0);
                    support_internal::require(curve.endpoints[e]==occurrence.feature,"ORDERED_CLIP_BRANCH_ENDPOINT","point must resolve its actual canonical complete-curve end");
                    return e;
                };
                auto uid=ImplicitTopologyAccess::id<ImplicitPointUseTag>(c.identity,out.point_uses.size());
                auto raw=FiniteAccess::occurrence(record.geometry.finite_support(),3,0,point.occurrence);
                b.relation(5);
                out.point_uses.push_back({
                    uid,fid,feature,std::nullopt,false,{
                        {
                            edges.at(point.incoming),end(point.incoming,false)
                        },{
                            edges.at(point.outgoing),end(point.outgoing,true)
                        }
                    },std::nullopt,std::nullopt,raw
                });
                record.point_uses.push_back(uid);
                out.features[feature.ordinal()].point_uses.push_back(uid);
            }
            for(auto oi:face.isolated){
                const auto& occurrence=c.occurrences[oi];
                auto feature=out.features.at(features.at(occurrence.feature)).id;
                auto uid=ImplicitTopologyAccess::id<ImplicitPointUseTag>(c.identity,out.point_uses.size());
                auto raw=FiniteAccess::occurrence(record.geometry.finite_support(),3,0,oi);
                b.relation(4);
                out.point_uses.push_back({
                    uid,fid,feature,std::nullopt,true,{
                    },std::nullopt,std::nullopt,raw
                });
                record.point_uses.push_back(uid);
                out.features[feature.ordinal()].point_uses.push_back(uid);
            }
            w.record();
            out.faces.push_back(std::move(record));
        }
        for(const auto& row:features){
            auto& formal=out.features[row.second];
            const auto& raw=c.features[row.first];
            for(auto face:raw.faces)relate(formal.faces,out.faces.at(face).id);
            for(auto component:raw.components)relate(formal.fragments,out.fragments.at(component).id);
            for(const auto& pair:raw.contacts){
                b.relation();
                formal.contact_pairs.emplace_back(out.fragments.at(pair.first).id,out.fragments.at(pair.second).id);
            }
            for(auto endpoint:raw.finite.endpoints){
                // Endpoint order and occurrence multiplicity are public data.
                b.relation();
                formal.boundary_features.push_back(out.features.at(features.at(endpoint)).id);
            }
            support_internal::require(!raw.closed||formal.boundary_features.empty(),"ORDERED_CLIP_CLOSED_ENDS","closed curves have no artificial formal endpoints");
        }
        for(const auto& point:out.point_uses)for(const auto& branch:point.branches){
            const auto& edge=out.edge_uses.at(branch.use.ordinal());
            const auto& curve=out.features.at(edge.feature.ordinal());
            support_internal::require(edge.face==point.face&&branch.end_occurrence<curve.boundary_features.size()&&curve.boundary_features[branch.end_occurrence]==point.feature,"ORDERED_CLIP_BRANCH_ENDPOINT","canonical branch endpoint must be its actual formal point");
        }
        for(const auto& face:out.faces){
            auto sides=unsigned(bool(face.sides[0].fragment))+unsigned(bool(face.sides[1].fragment));
            support_internal::require(sides==(face.role==FaceRole::PhysicalExterior?1u:2u),"TOPOLOGY_SIDE_COUNT","every complete finite face requires its actual full side inventory");
            if(face.role==FaceRole::OrdinaryChannel)support_internal::require(out.fragments[face.sides[0].fragment->ordinal()].material==out.fragments[face.sides[1].fragment->ordinal()].material,"TOPOLOGY_CHANNEL_MATERIAL","ordinary openings join equal actual materials");
        }
        auto text=[&](const std::string& value){
            auto bytes=w.sum(value.size(),w.sum(std::to_string(value.size()).size(),1));
            support_internal::require(bytes<=b.request.limits.maximum_signature_characters-out.signature.size(),"TOPOLOGY_SIGNATURE_BUDGET","full signature quota before append");
            w.record(w.product(2,bytes));
            out.signature+=std::to_string(value.size());
            out.signature+=':';
            out.signature+=value;
        };
        auto number=[&](std::size_t n){
            w.record(32);
            text(std::to_string(n));
        };
        text(*c.identity);
        for(const auto& cell:out.cells)text(cell.key);
        for(const auto& f:out.fragments){
            text(f.key);
            text(f.material.value);
            number(f.cell.ordinal());
        }
        for(const auto& face:out.faces){
            text(face.key);
            number(static_cast<unsigned>(face.role));
            for(const auto& side:face.sides){
                text(side.fragment?"fragment":"exterior");
                if(side.fragment)number(side.fragment->ordinal());
                text(side.sigma>0?"+":"-");
            }
        }
        for(const auto& f:out.features){
            text(f.key);
            number(f.dimension);
            for(auto face:f.faces)number(face.ordinal());
            for(auto fragment:f.fragments)number(fragment.ordinal());
            for(auto endpoint:f.boundary_features)number(endpoint.ordinal());
            for(const auto& pair:f.contact_pairs){
                number(pair.first.ordinal());
                number(pair.second.ordinal());
            }
        }
        for(const auto& edge:out.edge_uses){
            number(edge.face.ordinal());
            number(edge.feature.ordinal());
            number(ordered_occurrence_index(*edge.finite_occurrence));
        }
        for(const auto& point:out.point_uses){
            number(point.face.ordinal());
            number(point.feature.ordinal());
            for(const auto& branch:point.branches){
                number(branch.use.ordinal());
                number(branch.end_occurrence);
            }
        }
    }
    namespace {
        struct PhysicalDivisorZero {CellKey cell;int axis;std::string coordinate;};
        std::optional<PhysicalDivisorZero> physical_divisor_zero(const CheckedDefinition& definition,
            const CartesianGrid3& grid,const Diagnostic& diagnostic,AnalysisWork& work){
            const auto& ast=SupportAccess::definition(definition);
            const auto node=std::find_if(ast.nodes.begin(),ast.nodes.end(),[&](const auto& n){
                charge_node();return n.op==Op::Divide&&n.location==diagnostic.location;
            });
            if(node==ast.nodes.end())return std::nullopt;
            geometry_internal::Ledger ledger(work);auto& w=ledger.w;
            RootRelationLimits bounds;
            root_relation::Algebra algebra(bounds,w);
            try{
                auto divisor=root_relation::Lowering(definition,algebra).checked_node(node->b);
                const root_relation::Exponent constant{};
                if(divisor.denominator.size()!=1||divisor.denominator.begin()->first!=constant||
                    divisor.denominator.begin()->second!=1||algebra.degree(divisor.numerator)!=1)return std::nullopt;
                geometry_internal::Q intercept=0,slope;
                int axis=-1;
                for(const auto& [powers,value]:divisor.numerator){
                    w.node();
                    if(powers==constant){intercept=value;continue;}
                    if(axis>=0)return std::nullopt;
                    axis=static_cast<int>(std::find(powers.begin(),powers.end(),1u)-powers.begin());
                    slope=value;
                }
                if(axis<0||slope==0)return std::nullopt;
                const auto zero=algebra.divide(-intercept,slope);
                const auto& edges=grid.edges[axis];
                w.comparison();
                if(zero<geometry_internal::decimal_number(edges.front(),w))return std::nullopt;
                const auto knot=std::lower_bound(edges.begin()+1,edges.end(),zero,[&](const auto& edge,const auto& root){
                    w.comparison();return geometry_internal::decimal_number(edge,w)<root;
                });
                if(knot==edges.end())return std::nullopt;
                w.record(w.sum(w.sum(grid.id.size(),grid.version.size()),8));
                auto cell=CellKey{grid.id,grid.version,grid.layer,grid.first_cell};
                cell.index[axis]+=static_cast<std::int64_t>(knot-edges.begin()-1);
                return PhysicalDivisorZero{std::move(cell),axis,algebra.text(zero)};
            }catch(const root_relation::NonCertificate&){return std::nullopt;}
        }
    }
    namespace {
    // A unique unguarded AST expansion proves a global affine expression.
    // The probe box alone never establishes the shape in neighboring cells.
    bool oblique_affine_pair(const CheckedDefinition& definition,const PiecewiseSourceCandidates& single){
        const auto& d=SupportAccess::definition(definition);
        if(single.proofs.size()!=1||d.input.materials.size()!=2||d.rule_roots.size()!=2||
           d.input.rules[0].material==d.input.rules[1].material)return false;
        const auto& a=d.logic.at(d.rule_roots[0]);
        const auto& b=d.logic.at(d.rule_roots[1]);
        if(!((a.op==Logic::Negative&&b.op==Logic::Positive)||(a.op==Logic::Positive&&b.op==Logic::Negative))||
           a.a!=b.a||single.proofs.front().source()!=d.input.functions.at(a.a).id)return false;
        const auto& pieces=single.proofs.front().candidates();
        if(pieces.size()!=1||!pieces.front().constraints.empty()||!pieces.front().choices.empty())return false;
        // All three exact coefficients must be nonzero. This excludes entire
        // lattice edges lying in the interface, including coincident faces.
        const auto& c=pieces.front().coefficients;
        return c[0]!="0"&&c[1]!="0"&&c[2]!="0";
    }
    }
    std::optional<Result<ImplicitTopologyOutcome>> clipped_try_with_work(const CheckedDefinition& definition,
        const MaterialTopologyRequest& request,AnalysisWork& work,const AnalysisConsumption& before,bool standalone){
        ImplicitTopologyOutcome out;
        ImplicitTopologyFailure failure;
        failure.stage="ordered clipped source admission";
        if(geometry_internal::stopped(work)){
            // A latched stop is a decided failed attempt, never healthy fallback.
            if(work.failure)failure.diagnostics.push_back(*work.failure);
            failure.kind=topology_failure_kind(failure.diagnostics);
            out.failures.push_back(std::move(failure));
            out.consumption=difference(work.used,before);
            return success(std::move(out));
        }
        try{
            AnalysisScope scope(work);
            PiecewiseMaterialRequest candidate;
            for(unsigned a=0;a<3;++a){
                if(request.grid.edges[a].size()<2)return std::nullopt;
                candidate.lower[a]=request.grid.edges[a].front();
                candidate.upper[a]=request.grid.edges[a].back();
            }
            // This request-level route requires one proof over the whole bbox.
            // Unresolved interval domain there is not evidence against the old
            // independently validated physical-cell route. Classify it before
            // invoking the C1 compiler, whose domain failures latch its work.
            auto actual=clip_accept(rule_sources_with_work(definition,work));
            support_internal::require(actual.complete,"PWM_RULE_SOURCES","complete actual source extraction required");
            if(actual.sources.size()==1){
                // C1 NotApplicable is an original-AST grammar result. Probe
                // only the first real cell, then validate/build ALL original
                // cells under the same parent in the single-source backend.
                // A whole-bbox interval domain failure cannot veto this route.
                std::size_t copy=12;
                for(unsigned a=0;a<3;++a)for(const auto* s:std::array<const std::string*,3>{&candidate.lower[a],&candidate.upper[a],&request.grid.edges[a][1]}){
                    if(s->size()>std::numeric_limits<std::size_t>::max()-copy)fail("TOPOLOGY_IDENTITY_BUDGET","candidate address size overflows","single-source admission");
                    copy+=s->size();
                }
                charge_record(copy);
                auto local=candidate;
                for(unsigned a=0;a<3;++a)local.upper[a]=request.grid.edges[a][1];
                auto single=piecewise_candidates_with_work(definition,local,work);
                if(single.state==PiecewiseCandidateState::Complete){
                    if(!standalone||!oblique_affine_pair(definition,single))return std::nullopt;
                    // Commit to the actual source before native construction.
                    // No retry after a failure or reset of the parent budget.
                    return single_source_material_with_work(definition,request,actual.sources.front(),work,before,
                        nullptr,&single.proofs.front().candidates().front().coefficients);
                }
                if(single.state==PiecewiseCandidateState::NotApplicable&&!geometry_internal::stopped(work)){
                    // Publish the same exact physical rings for a smooth
                    // signed multiple of an oblique plane. The multiplier
                    // must separate on the whole grid, including its rim.
                    if(standalone&&definition.input().coordinates==Coordinates::XYZ){
                        const auto box=decimal_box(candidate.lower,candidate.upper);
                        rethrow_numeric_environment_failure(box.diagnostics);
                        if(box){
                            const auto view=equivalent_field(definition,actual.sources.front(),*box.value,work);
                            if(&view.input()!=&definition.input()){
                                auto carrier=piecewise_candidates_with_work(view,local,work);
                                if(carrier.state==PiecewiseCandidateState::Complete&&oblique_affine_pair(view,carrier))
                                    return single_source_material_with_work(definition,request,actual.sources.front(),
                                        work,before,nullptr,&carrier.proofs.front().candidates().front().coefficients);
                            }
                        }
                    }
                    return single_source_material_with_work(definition,request,actual.sources.front(),work,before);
                }
                failure.diagnostics=std::move(single.diagnostics);
                const auto* cause=work.failure?&*work.failure:
                    (failure.diagnostics.empty()?nullptr:&failure.diagnostics.front());
                const std::string_view code=cause?std::string_view(cause->code):std::string_view{};
                constexpr std::string_view domain_suffix="_DOMAIN";
                if(code.size()>=domain_suffix.size()&&code.substr(code.size()-domain_suffix.size())==domain_suffix){
                    const auto& grid=request.grid;
                    failure.cell=CellKey{grid.id,grid.version,grid.layer,grid.first_cell};
                    failure.source=actual.sources.front();
                }
                if(work.failure)fail(work.failure->code,work.failure->message,work.failure->location);
                if(!failure.diagnostics.empty()){const auto& e=failure.diagnostics.front();fail(e.code,e.message,e.location);}
                fail("TOPOLOGY_MATERIAL_INCOMPLETE","single-source original admission incomplete","single-source admission");
            }
            const auto& original=SupportAccess::definition(definition);
            for(unsigned i=0;i<4;++i)charge_record(original.nodes.size());
            auto prepared=clip_accept(prepare(definition));
            bool unresolved_domain=false;
            for(const auto& source:actual.sources){
                auto range=cell_range(prepared,source,candidate.lower,candidate.upper);
                rethrow_numeric_environment_failure(range.diagnostics);
                if(geometry_internal::stopped(work))fail(work.failure->code,work.failure->message,work.failure->location);
                if(range.domain==Domain::Invalid){
                    if(!range.diagnostics.empty()){
                        const auto& d=range.diagnostics.front();
                        fail(d.code,d.message,d.location);
                    }
                    fail("ORDERED_ORIGINAL_DOMAIN","original source is invalid on the closed bbox","ordered clip admission");
                }
                if(range.domain==Domain::Unresolved&&actual.sources.size()==2&&definition.input().coordinates==Coordinates::XYZ){
                    for(const auto& diagnostic:range.diagnostics){
                        charge_node();
                        if(diagnostic.code!="DIVISION_DOMAIN")continue;
                        if(const auto zero=physical_divisor_zero(definition,request.grid,diagnostic,work)){
                            failure.cell=zero->cell;failure.source=source;
                            failure.diagnostics={{diagnostic.code,"original divisor is exactly zero at "+
                                std::string(1,"xyz"[zero->axis])+"="+zero->coordinate,diagnostic.location}};
                            failure.kind=ImplicitTopologyFailureKind::MaterialEvidence;
                            out.failures.push_back(std::move(failure));out.consumption=difference(work.used,before);
                            return success(std::move(out));
                        }
                    }
                }
                unresolved_domain|=range.domain==Domain::Unresolved;
            }
            if(unresolved_domain)return std::nullopt;
            auto sources=piecewise_candidates_with_work(definition,candidate,work);
            if(sources.state==PiecewiseCandidateState::Complete)return std::nullopt;
            if(sources.state!=PiecewiseCandidateState::NotApplicable){
                failure.diagnostics=std::move(sources.diagnostics);
                if(work.failure)fail(work.failure->code,work.failure->message,work.failure->location);
                if(!failure.diagnostics.empty()){
                    const auto& e=failure.diagnostics.front();
                    fail(e.code,e.message,e.location);
                }
                fail("TOPOLOGY_MATERIAL_INCOMPLETE","original source admission failed","ordered clip");
            }
            if(auto transverse=transverse_try_with_work(definition,request,work,before))return std::move(*transverse);
            if(auto independent=independent_section_try_with_work(definition,request,work,before))return std::move(*independent);
            ClipBuilder b(definition,request,work);
            auto phase=[&](std::size_t i,const auto& fn){
                auto start=std::chrono::steady_clock::now();
                auto used=work.used;
                fn();
                b.profile.seconds[i]=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
                b.profile.consumption[i]=difference(work.used,used);
            };
            phase(0,[&]{
                clipped_sources(b,failure.diagnostics);
            });
            if(b.context->grid.cell_shape[b.context->proof->axis]==1)return std::nullopt;
            failure.stage="ordered clipped actual cell atlas";
            phase(1,[&]{
                clip_stage(b,b.context->cells.size(),b.execution->cells,[&](std::size_t i,AnalysisWork& task){
                    clipped_cell_atlas(b,i,task);
                });clipped_components(b);
            });
            failure.stage="ordered clipped finite physical faces";
            phase(2,[&]{
                clipped_faces(b);clipped_shared(b);
            });
            failure.stage="ordered clipped complete skeleton";
            phase(3,[&]{
                clipped_skeleton(b);
            });
            failure.stage="ordered clipped publication";
            b.w().record();
            auto data=std::make_shared<ImplicitTopologyData>();
            phase(4,[&]{
                clipped_publish(b,*data);
            });
            b.w().record(1024);
            data->input=std::make_shared<const ImplicitTopologyInput>(definition,ClippedTopologyBackend{
                request,b.context->grid,b.context,b.profile
            },b.context->identity);
            if(geometry_internal::stopped(work))fail(work.failure->code,work.failure->message,work.failure->location);
            b.execution->total=difference(work.used,before);
            b.execution->serial=difference(difference(b.execution->total,b.execution->cells.consumption),b.execution->faces.consumption);
            data->used=b.execution->total;
            out.execution_report=FacesAccess::report(b.execution);
            out.snapshot=ImplicitTopologyAccess::snapshot(std::move(data));
        }
        catch(const support_internal::InputError& e){
            return Result<ImplicitTopologyOutcome>{
                std::nullopt,{
                    e.diagnostic
                }
            };
        }
        catch(const Failure& e){
            rethrow_numeric_environment_failure({
                e.diagnostic
            });
            failure.diagnostics.push_back(e.diagnostic);
            if(work.failure&&work.failure->code!=e.diagnostic.code)failure.diagnostics.push_back(*work.failure);
            failure.kind=topology_failure_kind(failure.diagnostics);
            if(failure.stage=="ordered clipped source admission"&&!work.failure&&failure.kind==ImplicitTopologyFailureKind::Unsupported)return std::nullopt;
            out.failures.push_back(std::move(failure));
        }
        out.consumption=difference(work.used,before);
        return success(std::move(out));
    }
}

// 2026-12-26 18:22 +0800 | Kunpeng Zhong | edit (Codex-assisted)
