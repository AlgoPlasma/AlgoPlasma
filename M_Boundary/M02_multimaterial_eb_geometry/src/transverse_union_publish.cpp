// SPDX-License-Identifier: GPL-3.0-only
#include "transverse_union_detail.hpp"
#include <map>
namespace algoplasma::geometry::implicit::detail {
    void transverse_union_publish(TransverseUnionBuilder& b,ImplicitTopologyData& out){
        auto& w=b.w();
        const auto owner=std::shared_ptr<const TransverseUnionContext>(b.context);
        const auto& c=*owner;const auto& a=*c.atomic;
        for(std::size_t ci=0;ci<a.cells.size();++ci){
            w.record(1024);
            out.cells.push_back({
                ImplicitTopologyAccess::id<ImplicitCellTag>(c.identity,ci),b.key("cell/"+std::to_string(ci)),a.cells[ci].key,{
                }
            });
        }
        for(std::size_t component=0;component<c.components.size();++component){
            const auto& actual=c.components[component];
            const auto& cell=a.cells[actual.cell];
            auto key=b.key("fragment/"+std::to_string(component));
            w.record(2048);
            FragmentCellScope scope{
                Coordinates::XYZ,cell.key,cell.lower,cell.upper
            };
            auto volume=ImplicitTopologyAccess::volume(std::make_shared<const FragmentVolumeData>(FragmentVolumeData{
                key,std::move(scope),OrderedVolumeRef(TransverseUnionVolumeAddress{
                    owner,component
                })
            }));
            auto id=ImplicitTopologyAccess::id<ImplicitFragmentTag>(c.identity,component);
            const auto& material=actual;
            std::size_t material_payload=w.sum(8,w.sum(material.material.value.size(),material.confirmed.size()));for(const auto& tag:material.confirmed)material_payload=w.sum(material_payload,tag.value.size());w.record(material_payload);
            out.fragments.push_back({
                id,key,out.cells[actual.cell].id,material.material,material.confirmed,std::move(volume),std::nullopt,{
                }
            });
            b.relation();
            out.cells[actual.cell].fragments.push_back(id);
        }
        std::map<std::size_t,std::size_t> features;
        for(std::size_t i=0;i<c.features.size();++i){
            const auto& feature=c.features[i].geometry.finite;
            if(!feature.physical)continue;
            b.limit(out.features.size(),b.request.limits.maximum_features,"TOPOLOGY_FEATURE_BUDGET");
            w.record(feature.key.size()+8);
            auto geometry=ImplicitTopologyAccess::feature(std::make_shared<const FeatureGeometryData>(FeatureGeometryData{
                feature.key,OrderedFeatureRef(TransverseUnionFeatureAddress{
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
                w.node();
                if(old==value)return;
            }
            b.relation();
            values.push_back(value);
        };
        for(std::size_t fi=0;fi<c.faces.size();++fi){
            const auto& actual=c.faces[fi];
            const auto& face=actual.finite;
            std::optional<GridFaceKey> grid;
            if(face.plane){
                w.record(1024);
                grid=std::get<TransversePhysicalEmbedding>(a.charts[*face.plane].embedding).grid_face;
            }
            std::optional<CellKey> cell;
            if(actual.cell){
                w.record(1024);
                cell=a.cells[*actual.cell].key;
            }
            w.record(face.key.size()+16);
            auto geometry=BoundaryAccess::face(std::make_shared<const PreparationFaceData>(PreparationFaceData{
                nullptr,{
                    fi
                },face.key,OrderedFaceRef(TransverseUnionFaceAddress{
                    owner,fi
                }),std::move(grid),std::move(cell),std::nullopt,a.definition_identity
            }));
            ImplicitFaceDirection direction;
            direction.kind=actual.role==FaceRole::MaterialInterface?ImplicitDirectionKind::Piecewise:ImplicitDirectionKind::GridAxis;
            if(direction.kind==ImplicitDirectionKind::GridAxis)direction.axis=std::get<TransversePhysicalEmbedding>(a.charts[*face.plane].embedding).chart.normal_axis;
            auto fid=ImplicitTopologyAccess::id<ImplicitFaceTag>(c.identity,fi);
            std::size_t face_payload=w.sum(face.key.size(),w.sum(face.tags.size(),8));for(const auto& tag:face.tags)face_payload=w.sum(face_payload,tag.value.size());w.record(face_payload);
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
                    const auto& curve=c.features[edge.feature].geometry.finite;
                    support_internal::require(curve.endpoints.size()==2&&(edge.parameter_direction==1||edge.parameter_direction==-1),"TRANSVERSE_BRANCH_ENDPOINT","actual open canonical end occurrences required");
                    const std::size_t e=outgoing?(edge.parameter_direction>0?0:1):(edge.parameter_direction>0?1:0);
                    support_internal::require(curve.endpoints[e]==occurrence.feature,"TRANSVERSE_BRANCH_ENDPOINT","point must resolve its actual canonical complete-curve end");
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
            for(auto internal:actual.internal){
                auto feature=out.features.at(features.at(internal)).id;
                b.relation();record.internal_features.push_back(feature);
            }
            w.record();
            out.faces.push_back(std::move(record));
        }
        for(const auto& row:features){
            auto& formal=out.features[row.second];
            const auto& raw=c.features[row.first].geometry;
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
            support_internal::require(!raw.closed||formal.boundary_features.empty(),"TRANSVERSE_CLOSED_ENDS","closed curves have no artificial formal endpoints");
        }
        for(const auto& point:out.point_uses)for(const auto& branch:point.branches){
            const auto& edge=out.edge_uses.at(branch.use.ordinal());
            const auto& curve=out.features.at(edge.feature.ordinal());
            support_internal::require(edge.face==point.face&&branch.end_occurrence<curve.boundary_features.size()&&curve.boundary_features[branch.end_occurrence]==point.feature,"TRANSVERSE_BRANCH_ENDPOINT","canonical branch endpoint must be its actual formal point");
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
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
