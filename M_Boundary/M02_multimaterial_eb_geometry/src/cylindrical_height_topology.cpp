// SPDX-License-Identifier: GPL-3.0-only
#include "cylindrical_height_detail.hpp"
#include "cylindrical_height_profile_detail.hpp"
#include "implicit_equivalence.hpp"
#include "implicit_logic_detail.hpp"
#include "cylindrical_height_meridian.hpp"
#include "cylindrical_nodal.hpp"
#include "cylindrical_quadric.hpp"
#include "cylindrical_numeric_detail.hpp"
#include <algorithm>
#include <map>
#include <set>

namespace algoplasma::geometry::implicit::detail {
std::shared_ptr<const Prepared> numerical(std::shared_ptr<const Definition>);
namespace {
using Trim=CylindricalHeightTrim;
using Span=CylindricalHeightSpan;
using Sides=std::array<std::optional<std::size_t>,2>;
using Location=CylindricalLocation;
constexpr int axial=static_cast<int>(CylindricalAxis::Axial);
constexpr int radial=static_cast<int>(CylindricalAxis::Radial);
constexpr int angular=static_cast<int>(CylindricalAxis::Angular);
constexpr std::array<Trim,2> trims{Trim::Below,Trim::Above};
constexpr const char* location="cylindrical height topology";
[[noreturn]] void relay(const Diagnostic& d){fail(d.code,d.message,d.location);}
template<class T>T take(Result<T> result){
    if(!result)relay(result.diagnostics.front());
    return std::move(*result.value);
}
class Layout {
public:
    Layout(CylindricalPureTopology& out,CylindricalHeightSupport& height,AnalysisWork& work,
        const std::vector<bool>* active):out(out),height(height),work_(work),active_(active){}
    void run(){
        charge_record(2*out.grid.cells.size());
        body_rows.resize(out.grid.cells.size());
        if(height.proof.radial){crossed();return;}
        if(height.proof.angular){angular_crossed();return;}
        if(height.proof.chord){
            if(height.proof.law.axial==0)extrude_regions();
            else if(height.proof.chord->rings.empty())chord_crossed();
            else if(height.proof.chord->joined_regions())chord_multiple();
            else chord_regions();
            return;
        }
        for(std::size_t i=0;i<out.grid.cells.size();++i){
            charge_node();
            if(!active_cell(i))continue;
            const auto slab=out.grid.cells[i].offset[axial];
            const bool cut=slab==height.proof.slab;
            if(slab<=height.proof.slab)fragment(i,0,cut?Trim::Below:Trim::Whole);
            if(slab>=height.proof.slab)fragment(i,1,cut?Trim::Above:Trim::Whole);
            if(cut){
                auto sides=body_rows[i];
                if(height.proof.law.axial<0)std::swap(sides[0],sides[1]);
                publish(Trim::Surface,i,sides);
            }
        }
        for(std::size_t i=0;i<out.grid.faces.size();++i){
            charge_node();
            const auto& face=out.grid.faces[i];
            if(!active_face(face))continue;
            if(face.key.axis==axial){
                opening(Trim::Whole,i,face.knot<=height.proof.slab?0:1);
            }else{
                const auto slab=face.tangential_cells[1];
                if(slab==height.proof.slab){
                    opening(Trim::Below,i,0);
                    opening(Trim::Above,i,1);
                }else opening(Trim::Whole,i,slab<height.proof.slab?0:1);
            }
        }
    }
private:
    CylindricalPureTopology& out;
    CylindricalHeightSupport& height;
    AnalysisWork& work_;
    const std::vector<bool>* active_;
    std::vector<Sides> body_rows;

    bool active_cell(std::size_t row)const{return !active_||(*active_)[row];}
    bool active_face(const CylindricalFace& face)const{
        return !active_||(face.occurrences[0]&&active_cell(face.occurrences[0]->cell))||
            (face.occurrences[1]&&active_cell(face.occurrences[1]->cell));
    }
    std::size_t fragment(std::size_t cell,std::size_t side,Trim trim,std::optional<std::size_t> region={},
        std::optional<std::size_t> component={}){
        const auto row=out.fragments.size();
        const auto sign=height.proof.law.axial>0?side:1-side;
        const auto& label=height.proof.materials[sign];
        charge_record(4+label.material.value.size()+label.region.value.size());
        if(!region&&!component)body_rows[cell][side]=row;
        out.fragments.push_back({cell,label.material,label.region,row});
        height.volumes.push_back(trim);
        if(height.proof.chord&&!height.proof.chord->rings.empty()){
            charge_record();
            if(height.proof.chord->joined_regions())height.volume_chord_components.push_back(component);
            else height.volume_chord_regions.push_back(region);
        }
        return row;
    }
    void publish(Trim trim,std::size_t carrier,const Sides& sides,std::optional<Span> range={},std::optional<Span> trace={},
        std::optional<std::size_t> chord_edge={},std::optional<std::size_t> chord_region={},std::vector<std::size_t> chord_edges={},
        std::optional<std::size_t> chord_component={}){
        charge_record(4+(range?2:0)+(trace?2:0)+chord_edge.has_value()+chord_region.has_value()+chord_edges.size()+chord_component.has_value());
        height.faces.push_back({trim,carrier,sides,range,trace,chord_edge,chord_region,std::move(chord_edges),chord_component});
    }
    void opening(Trim trim,std::size_t carrier,std::size_t height_side,std::optional<Span> range={},std::optional<Span> trace={},
        std::optional<std::size_t> chord_edge={}){
        Sides sides;
        const auto& face=out.grid.faces[carrier];
        for(std::size_t side=0;side<2;++side)if(face.occurrences[side]&&active_cell(face.occurrences[side]->cell)){
            sides[side]=body_rows[face.occurrences[side]->cell][height_side];
            if(!sides[side])fail("CYLINDRICAL_HEIGHT_INCIDENCE","an actual height-trimmed opening is missing its physical owner",location);
        }
        publish(trim,carrier,sides,range,trace,chord_edge);
    }
    Span radial_cell(std::size_t r)const{
        const auto& knots=height.proof.radial->host_radial_knots;
        return {knots[r],knots[r+1]};
    }
    const Rational& knot_height(std::size_t native_r)const{
        return height.proof.radial->knots[native_r].height;
    }
    Span below_or_above(Span band,std::size_t cap,bool lower_height)const{
        const auto& z=out.grid.axial_edges[cap];
        const auto& left=knot_height(band.lower);
        const auto& right=knot_height(band.upper);
        charge_comparison();
        const bool rising=left<right;
        const auto& min=rising?left:right;
        const auto& max=rising?right:left;
        charge_comparison();charge_comparison();
        if(lower_height?min>=z:max<=z)return {0,0};
        if(lower_height?max<=z:min>=z)return band;
        const auto root=height.proof.radial->cap_radii[cap];
        if(!root||*root<=band.lower||*root>=band.upper)
            fail("CYLINDRICAL_HEIGHT_INCIDENCE","intersected axial cap lacks its certified interior circle",location);
        return rising==lower_height?Span{band.lower,*root}:Span{*root,band.upper};
    }
    std::array<Span,2> sides(Span band,std::size_t slab)const{
        return {below_or_above(band,slab,false),below_or_above(band,slab+1,true)};
    }
    static Span intersection(Span a,Span b){
        return {std::max(a.lower,b.lower),std::min(a.upper,b.upper)};
    }
    void crossed(){
        for(std::size_t i=0;i<out.grid.cells.size();++i){
            charge_node();
            if(!active_cell(i))continue;
            const auto& cell=out.grid.cells[i].offset;
            const auto region=sides(radial_cell(cell[radial]),cell[axial]);
            const auto surface=intersection(region[0],region[1]);
            for(unsigned s=0;s<2;++s)if(region[s])fragment(i,s,surface?trims[s]:Trim::Whole);
            if(surface){
                auto order=body_rows[i];
                if(height.proof.law.axial<0)std::swap(order[0],order[1]);
                publish(Trim::Surface,i,order,surface);
            }
        }
        for(std::size_t i=0;i<out.grid.faces.size();++i){
            charge_node();
            const auto& face=out.grid.faces[i];
            if(!active_face(face))continue;
            const auto& z=out.grid.axial_edges;
            if(face.key.axis==axial){
                const auto band=radial_cell(face.tangential_cells[0]);
                for(unsigned s=0;s<2;++s){
                    const auto range=below_or_above(band,face.knot,s==1);
                    if(range)opening(trims[s],i,s,range);
                }
            }else if(face.key.axis==radial){
                const auto k=face.tangential_cells[1];
                const auto& h=knot_height(height.proof.radial->host_radial_knots[face.knot]);
                charge_comparison();charge_comparison();
                if(h<=z[k])opening(Trim::Whole,i,1);
                else if(h>=z[k+1])opening(Trim::Whole,i,0);
                else{
                    opening(Trim::Below,i,0);
                    opening(Trim::Above,i,1);
                }
            }else{
                const auto region=sides(radial_cell(face.tangential_cells[0]),face.tangential_cells[1]);
                const auto trace=intersection(region[0],region[1]);
                for(unsigned s=0;s<2;++s)if(region[s])
                    opening(trims[s],i,s,region[s],trace?std::optional<Span>{trace}:std::nullopt);
            }
        }
    }
    static Span band(const CylindricalHeightAngularSector& sector,std::size_t side){
        return sector.bands[side]?Span{*sector.bands[side],*sector.bands[side]+1}:Span{0,0};
    }
    void angular_crossed(){
        const auto& partition=*height.proof.angular;
        for(std::size_t i=0;i<out.grid.cells.size();++i){
            charge_node();
            if(!active_cell(i))continue;
            const auto& cell=out.grid.cells[i].offset;
            const auto slab=cell[axial];
            const auto section=band(partition.sectors[cell[angular]],slab);
            fragment(i,slab,section?trims[slab]:Trim::Whole);
            if(!section)continue;
            fragment(i,1-slab,trims[1-slab]);
            auto sides=body_rows[i];
            if(height.proof.law.axial<0)std::swap(sides[0],sides[1]);
            publish(Trim::Surface,i,sides,section);
        }
        for(std::size_t i=0;i<out.grid.faces.size();++i){
            charge_node();
            const auto& face=out.grid.faces[i];
            if(!active_face(face))continue;
            const auto slab=face.tangential_cells[1];
            if(face.key.axis==axial){
                if(face.knot!=1){opening(Trim::Whole,i,face.knot==0?0:1);continue;}
                const auto& sector=partition.sectors[face.tangential_cells[1]];
                for(unsigned side=0;side<2;++side){
                    const auto section=band(sector,1-side);
                    if(section)opening(trims[side],i,side,section);
                }
            }else if(face.key.axis==radial){
                const auto& sector=partition.sectors[face.tangential_cells[0]];
                const auto trace=band(sector,slab);
                if(!trace){opening(Trim::Whole,i,slab);continue;}
                opening(trims[slab],i,slab,Span{sector.first,sector.last},trace);
                opening(trims[1-slab],i,1-slab,trace,trace);
            }else{
                const auto& sector=partition.sectors[face.knot];
                const bool cut=!partition.knots[sector.first].on_interface&&sector.bands[slab]==sector.first;
                opening(cut?trims[slab]:Trim::Whole,i,slab);
                if(cut)opening(trims[1-slab],i,1-slab);
            }
        }
    }
    // A horizontal projection can contain disjoint components of one sign.
    // Glue the two cells on an opening by the same finite edge or region.
    // A sign alone cannot address a component in an annulus.
    void extrude_regions(){
        const auto& cut=*height.proof.chord;
        using Owners=std::map<std::size_t,std::size_t>;
        struct Cell {std::vector<std::size_t> bodies;Owners lateral;};
        charge_record(2*out.grid.cells.size());
        std::vector<Cell> cells(out.grid.cells.size());
        for(std::size_t i=0;i<cells.size();++i){
            charge_node();
            if(!active_cell(i))continue;
            const auto& index=out.grid.cells[i].offset;
            const auto& areas=cut.rings[index[radial]][index[angular]];
            std::map<std::size_t,Sides> interfaces;
            for(std::size_t a=0;a<areas.size();++a){
                charge_node();charge_record();
                // For an extrusion, band 0 has F<0 and band 1 has F>0.
                const auto sign=areas[a].band;
                const auto body=fragment(i,1-sign,trims[1-sign],a);
                cells[i].bodies.push_back(body);
                for(const auto& use:areas[a].boundary){
                    charge_node();charge_record(3);
                    if(cut.edges[use.edge].kind==CylindricalHeightChordEdgeKind::Chord){
                        auto& slot=interfaces[use.edge][sign];
                        if(slot)fail("CYLINDRICAL_HEIGHT_INCIDENCE","duplicate chord owner",location);
                        slot=body;
                    }else if(!cells[i].lateral.emplace(use.edge,body).second){
                        fail("CYLINDRICAL_HEIGHT_INCIDENCE","ambiguous lateral owner",location);
                    }
                }
            }
            for(const auto& [edge,sides]:interfaces){
                charge_node();
                if(!sides[0]||!sides[1])
                    fail("CYLINDRICAL_HEIGHT_INCIDENCE","a vertical interface needs both clipped bodies",location);
                publish(Trim::Surface,i,sides,{},{},edge);
            }
        }
        for(std::size_t i=0;i<out.grid.faces.size();++i){
            charge_node();
            const auto& face=out.grid.faces[i];
            if(!active_face(face))continue;
            std::optional<std::size_t> host;
            const auto sides=[&](const auto& owner){
                Sides slots;
                for(unsigned side=0;side<2;++side)if(const auto& occurrence=face.occurrences[side]){
                    if(active_cell(occurrence->cell))slots[side]=owner(cells[occurrence->cell]);
                }
                return slots;
            };
            for(const auto& occurrence:face.occurrences)
                if(occurrence&&active_cell(occurrence->cell))host=occurrence->cell;
            if(!host)fail("CYLINDRICAL_HEIGHT_INCIDENCE","no cell on projected opening",location);
            if(face.key.axis==axial){
                const auto& areas=cut.rings[face.tangential_cells[0]][face.tangential_cells[1]];
                for(std::size_t a=0;a<areas.size();++a){
                    charge_node();
                    publish(trims[1-areas[a].band],i,sides([&](const Cell& c){return c.bodies.at(a);}),{},{},{},a);
                }
            }else for(const auto& entry:cells[*host].lateral){
                charge_node();
                const auto edge=entry.first;
                if(!cylindrical_chord_lateral_edge(cut.edges[edge],face))continue;
                const auto pair=sides([&](const Cell& c){
                    const auto owner=c.lateral.find(edge);
                    if(owner==c.lateral.end())
                        fail("CYLINDRICAL_HEIGHT_INCIDENCE","a shared lateral edge is missing its owner",location);
                    return owner->second;
                });
                publish(trims[1-cut.edges[edge].band],i,pair,{},{},edge);
            }
        }
    }
    void chord_crossed(){
        const auto& proof=*height.proof.chord;
        for(std::size_t i=0;i<out.grid.cells.size();++i){
            charge_node();
            if(!active_cell(i))continue;
            const auto& cell=out.grid.cells[i].offset;
            const auto slab=cell[axial];
            const bool cut=!proof.sectors[cell[angular]][slab].empty();
            fragment(i,slab,cut?trims[slab]:Trim::Whole);
            if(!cut)continue;
            fragment(i,1-slab,trims[1-slab]);
            auto sides=body_rows[i];
            if(height.proof.law.axial<0)std::swap(sides[0],sides[1]);
            publish(Trim::Surface,i,sides);
        }
        for(std::size_t i=0;i<out.grid.faces.size();++i){
            charge_node();
            const auto& face=out.grid.faces[i];
            if(!active_face(face))continue;
            if(face.key.axis==axial){
                if(face.knot!=proof.cap){opening(Trim::Whole,i,face.knot>proof.cap);continue;}
                for(std::size_t side=0;side<trims.size();++side)
                    if(!proof.sectors[face.tangential_cells[1]][1-side].empty())opening(trims[side],i,side);
                continue;
            }
            const auto slab=face.tangential_cells[1];
            bool cut=false;
            for(std::size_t j=0;j<proof.edges.size();++j){
                charge_node();
                const auto& edge=proof.edges[j];
                if(!cylindrical_chord_lateral_edge(edge,face)||edge.above!=static_cast<bool>(slab))continue;
                opening(trims[1-slab],i,1-slab,{},{},j);
                cut=true;
            }
            opening(cut?trims[slab]:Trim::Whole,i,slab);
        }
    }
    void chord_regions(){
        const auto& proof=*height.proof.chord;
        const auto regions=[&](std::size_t cell)->const auto&{
            const auto& index=out.grid.cells[cell].offset;
            return proof.rings[index[radial]][index[angular]];
        };
        charge_record(out.grid.cells.size());
        std::vector<std::vector<std::optional<std::size_t>>> clipped(out.grid.cells.size());
        for(std::size_t i=0;i<out.grid.cells.size();++i){
            charge_node();
            if(!active_cell(i))continue;
            const auto slab=out.grid.cells[i].offset[axial];
            const auto& window=regions(i);
            const auto on_slab=[&](const auto& region){charge_comparison();return region.band==slab;};
            const bool cut=std::any_of(window.begin(),window.end(),on_slab);
            const auto dominant=fragment(i,slab,cut?trims[slab]:Trim::Whole);
            charge_record(window.size());clipped[i].resize(window.size());
            for(std::size_t region=0;region<window.size();++region){
                if(!on_slab(window[region]))continue;
                const auto minor=fragment(i,1-slab,trims[1-slab],region);
                clipped[i][region]=minor;
                Sides sides;
                sides[slab]=dominant;sides[1-slab]=minor;
                if(height.proof.law.axial<0)std::swap(sides[0],sides[1]);
                publish(Trim::Surface,i,sides,{},{},{},region);
            }
        }
        const auto owner=[&](std::size_t cell,std::size_t support,bool above){
            std::optional<std::size_t> found;
            const auto& window=regions(cell);
            for(std::size_t i=0;i<window.size();++i){
                charge_node();
                if(window[i].band!=static_cast<std::size_t>(above))continue;
                for(const auto& use:window[i].boundary){
                    charge_node();
                    if(use.edge!=support)continue;
                    if(found||!clipped[cell][i])fail("CYLINDRICAL_HEIGHT_INCIDENCE",
                        "a lateral opening must have one actual clipped annular component on each side",location);
                    found=clipped[cell][i];
                }
            }
            if(!found)fail("CYLINDRICAL_HEIGHT_INCIDENCE","no component owns the finite lateral opening",location);
            return found;
        };
        for(std::size_t i=0;i<out.grid.faces.size();++i){
            charge_node();
            const auto& face=out.grid.faces[i];
            if(!active_face(face))continue;
            if(face.key.axis==axial){
                if(face.knot!=proof.cap){opening(Trim::Whole,i,face.knot>proof.cap);continue;}
                const auto& window=proof.rings[face.tangential_cells[0]][face.tangential_cells[1]];
                for(std::size_t region=0;region<window.size();++region){
                    const auto minor_slab=window[region].band;
                    const auto phase=1-minor_slab;
                    Sides sides;
                    for(std::size_t side=0;side<sides.size();++side){
                        const auto cell=face.occurrences[side]->cell;
                        if(!active_cell(cell))continue;
                        sides[side]=side==minor_slab?clipped[cell][region]:body_rows[cell][phase];
                        if(!sides[side])fail("CYLINDRICAL_HEIGHT_INCIDENCE",
                            "a finite annular cap opening must connect its actual active volume",location);
                    }
                    publish(trims[phase],i,sides,{},{},{},region);
                }
                continue;
            }
            const auto slab=face.tangential_cells[1];
            const auto& first=face.occurrences[0]?*face.occurrences[0]:*face.occurrences[1];
            std::vector<std::size_t> lateral;
            bool cut=false;
            for(const auto& region:regions(first.cell))for(const auto& use:region.boundary){
                charge_node();
                const auto& edge=proof.edges[use.edge];
                if(!cylindrical_chord_lateral_edge(edge,face))continue;
                charge_record();lateral.push_back(use.edge);
                if(edge.above!=static_cast<bool>(slab))continue;
                Sides sides;
                for(std::size_t side=0;side<2;++side)if(face.occurrences[side]&&active_cell(face.occurrences[side]->cell))
                    sides[side]=owner(face.occurrences[side]->cell,use.edge,edge.above);
                publish(trims[1-slab],i,sides,{},{},use.edge);
                cut=true;
            }
            if(lateral.empty())fail("CYLINDRICAL_HEIGHT_INCIDENCE","a real lateral carrier needs its finite annular edges",location);
            Sides dominant;
            for(std::size_t side=0;side<2;++side)if(face.occurrences[side]&&active_cell(face.occurrences[side]->cell))
                dominant[side]=body_rows[face.occurrences[side]->cell][slab];
            publish(cut?trims[slab]:Trim::Whole,i,dominant,{},{},{},{},std::move(lateral));
        }
    }
    void chord_multiple(){
        const auto& proof=*height.proof.chord;
        const auto regions=[&](std::size_t cell)->const auto&{
            const auto& index=out.grid.cells[cell].offset;
            return proof.rings[index[radial]][index[angular]];
        };
        const auto require=[](bool yes,const char* reason){
            if(!yes)fail("CYLINDRICAL_HEIGHT_INCIDENCE",reason,location);
        };
        struct Phase {
            std::vector<std::size_t> components;
            std::vector<std::optional<std::size_t>> owners;
        };
        const auto components=[&](std::size_t cell,std::size_t phase){
            const auto [r,j,slab]=out.grid.cells[cell].offset;
            const auto band=proof.slab_band(slab);
            return take(cylindrical_height_chord_components_with_work(proof,r,j,phase?0:band,
                phase?band:proof.caps.size(),work_));
        };
        charge_record(2*out.grid.cells.size());
        std::vector<std::array<Phase,2>> volumes(out.grid.cells.size());
        for(std::size_t cell=0;cell<out.grid.cells.size();++cell){
            if(!active_cell(cell)){charge_node();continue;}
            const auto [r,j,slab]=out.grid.cells[cell].offset;
            const auto band=proof.slab_band(slab);
            const auto& areas=regions(cell);
            for(std::size_t phase=0;phase<2;++phase){
                charge_node();
                auto selected=components(cell,phase);
                auto& data=volumes[cell][phase];
                charge_record(areas.size());data.owners.resize(areas.size());
                for(auto& component:selected){
                    const auto support=height.chord_components.size();
                    const auto body=fragment(cell,phase,trims[phase],{},support);
                    for(auto area:component.regions){charge_node();data.owners[area]=body;}
                    charge_record(2);data.components.push_back(support);height.chord_components.push_back(std::move(component));
                }
            }
            for(std::size_t a=0;a<areas.size();++a)if(areas[a].band==band){
                charge_node();
                Sides sides{volumes[cell][0].owners[a],volumes[cell][1].owners[a]};
                require(sides[0]&&sides[1],"an original surface patch needs its two actual clipped volumes");
                if(height.proof.law.axial<0)std::swap(sides[0],sides[1]);
                publish(Trim::Surface,cell,sides,{},{},{},a);
            }
        }
        const auto find_owner=[&](std::size_t cell,std::size_t phase,std::size_t edge){
            const auto& areas=regions(cell);
            std::optional<std::size_t> owner;
            for(std::size_t a=0;a<areas.size();++a)for(const auto& use:areas[a].boundary){
                charge_node();
                if(use.edge!=edge)continue;
                require(!owner&&volumes[cell][phase].owners[a],"a lateral patch needs one real projected owner on each side");
                owner=volumes[cell][phase].owners[a];
            }
            require(owner.has_value(),"the finite projected edge is absent from its actual lateral host");
            return owner;
        };
        const auto select_sides=[&](const CylindricalFace& face,const auto& owner){
            Sides sides;
            for(std::size_t side=0;side<2;++side)if(face.occurrences[side]&&active_cell(face.occurrences[side]->cell))
                sides[side]=owner(face.occurrences[side]->cell);
            return sides;
        };
        const auto cap_sides=[&](const CylindricalFace& face,std::size_t phase,const CylindricalHeightChordComponent& component){
            return select_sides(face,[&](std::size_t cell){
                const auto& owners=volumes[cell][phase].owners;
                const auto first=owners[component.regions.front()];
                require(first.has_value(),"a finite cap opening needs a real volume on each native side");
                for(auto area:component.regions){
                    charge_node();
                    require(owners[area]==first,"one connected cap opening reaches two distinct volumes on the same side");
                }
                return first;
            });
        };
        for(std::size_t i=0;i<out.grid.faces.size();++i){
            charge_node();
            const auto& face=out.grid.faces[i];
            if(!active_face(face))continue;
            if(face.key.axis==axial){
                if(proof.physical_end_bands()&&(!face.occurrences[0]||!face.occurrences[1])){
                    // A physical end has only one cell, but both phases may
                    // occupy parts of that face. Use its own threshold.
                    const auto [r,j]=face.tangential_cells;
                    const auto knot=face.knot;
                    for(std::size_t phase=0;phase<2;++phase){
                        auto caps=take(cylindrical_height_chord_components_with_work(proof,r,j,phase?0:knot+1,
                            phase?knot:proof.caps.size(),work_));
                        for(auto& cap:caps){
                            const auto sides=cap_sides(face,phase,cap);
                            const auto support=height.chord_components.size();
                            charge_record();
                            height.chord_components.push_back(std::move(cap));
                            publish(trims[phase],i,sides,{},{},{},{},{},support);
                        }
                    }
                    continue;
                }
                for(std::size_t phase=0;phase<2;++phase){
                    const auto& inner=face.occurrences[1-phase];
                    if(!inner)continue;
                    const auto opening=[&](std::size_t component){
                        const auto sides=cap_sides(face,phase,height.chord_components[component]);
                        const auto trim=face.occurrences[0]&&face.occurrences[1]?trims[phase]:Trim::Whole;
                        publish(trim,i,sides,{},{},{},{},{},component);
                    };
                    if(active_cell(inner->cell)){
                        for(const auto component:volumes[inner->cell][phase].components)opening(component);
                    }else{
                        // The original neighboring slab still determines the
                        // finite projection. Keep that geometric component
                        // without registering a material body on its side.
                        for(auto& component:components(inner->cell,phase)){
                            const auto row=height.chord_components.size();
                            charge_record();
                            height.chord_components.push_back(std::move(component));
                            opening(row);
                        }
                    }
                }
                continue;
            }
            const auto& first=face.occurrences[0]?*face.occurrences[0]:*face.occurrences[1];
            const auto slab=face.tangential_cells[1];
            const auto band=proof.slab_band(slab);
            std::map<std::size_t,std::size_t> starts;
            std::set<std::size_t> ends;
            for(const auto& area:regions(first.cell))for(const auto& use:area.boundary){
                charge_node();const auto& edge=proof.edges[use.edge];
                if(!cylindrical_chord_lateral_edge(edge,face))continue;
                charge_record(3);
                require(starts.emplace(edge.endpoints[0],use.edge).second&&ends.insert(edge.endpoints[1]).second,
                    "projected lateral intervals repeat their actual endpoint");
            }
            auto from=std::find_if(starts.begin(),starts.end(),[&](const auto& edge){charge_node();return !ends.count(edge.first);});
            require(from!=starts.end(),"the actual lateral host has no finite projected open chain");
            std::vector<std::size_t> ordered;
            while(from!=starts.end()&&ordered.size()<starts.size()){
                charge_node();charge_record();ordered.push_back(from->second);
                from=starts.find(proof.edges[from->second].endpoints[1]);
            }
            require(from==starts.end()&&ordered.size()==starts.size(),"the projected lateral chain does not cover its native face");
            for(std::size_t phase=0;phase<2;++phase){
                const auto eligible=[&](std::size_t edge){
                    if(const auto cap=proof.edges[edge].cap)return phase?slab>=*cap:slab<*cap;
                    const auto height_band=proof.edges[edge].band;
                    return phase?height_band<=band:height_band>=band;
                };
                for(std::size_t at=0;at<ordered.size();){
                    charge_node();
                    if(!eligible(ordered[at])){++at;continue;}
                    std::vector<std::size_t> pieces;
                    const auto sides=select_sides(face,[&](std::size_t cell){return find_owner(cell,phase,ordered[at]);});
                    do{
                        charge_node();charge_record();const auto edge=ordered[at++];pieces.push_back(edge);
                        require(select_sides(face,[&](std::size_t cell){return find_owner(cell,phase,edge);})==sides,
                            "one connected lateral patch must retain its actual adjacent volumes");
                        if(proof.point_caps[proof.edges[edge].endpoints[1]]==slab+phase)break;
                    }while(at<ordered.size()&&eligible(ordered[at]));
                    publish(trims[phase],i,sides,{},{},{},{},std::move(pieces));
                }
            }
        }
    }
};
CylindricalPointLocation trim_location(CylindricalPointLocation loc,const CylindricalHeightLaw& law,Trim trim,
    const CylindricalPointAddress& point,AnalysisWork& work){
    if(loc.location==Location::Outside||trim==Trim::Whole)return loc;
    const auto sign=cylindrical_height_sign(law,point,work);
    if(!cylindrical_height_contains(law,trim,sign))return {};
    if(sign==Sign::Zero&&trim!=Trim::Surface)loc.location=Location::Boundary;
    return loc;
}
bool chord_angles_contain(const CylindricalHeightChordPartition& chord,const std::array<std::size_t,2>& limits,
    const CylindricalPointAddress& point,AnalysisWork& work){
    if(point.axis())return true;
    const auto compare=[&](std::size_t end){
        return cylindrical_compare_chord_ray_with_work(chord.points[end],chord.discriminant_at(end),point,work);
    };
    return compare(limits[0])>=0&&compare(limits[1])<=0;
}
bool chord_region_contains(const CylindricalHeightProof& proof,std::size_t ring,std::size_t sector,
    std::size_t region,const CylindricalPointAddress& point,AnalysisWork& work){
    const auto& chord=*proof.chord;
    const auto& area=chord.rings[ring][sector][region];
    if(area.coordinate_limits){
        const auto compare=[&](std::size_t end){
            const auto row=(*area.coordinate_limits)[end];
            const auto& v=chord.points[row];
            const auto x=proof.law.profile->coordinate;
            return cylindrical_compare_chord_coordinate_with_work(v,chord.discriminant_at(row),x,point,work);
        };
        return compare(0)>=0&&compare(1)<=0;
    }
    return chord_angles_contain(chord,area.angular_limits,point,work);
}
bool component_contains(const CylindricalHeightProof& proof,std::size_t ring,std::size_t sector,
    const CylindricalHeightChordComponent& component,const CylindricalPointAddress& point,AnalysisWork& work){
    const auto& mesh=*proof.chord;
    if(!proof.law.profile)return chord_angles_contain(mesh,component.angular_limits,point,work);
    // A periodic profile can have several disconnected portions of the
    // same strict sign on one ray. Follow the actual signed u-runs.
    return std::any_of(component.regions.begin(),component.regions.end(),[&](auto row){
        charge_node();return chord_region_contains(proof,ring,sector,row,point,work);
    });
}
}

bool cylindrical_height_is_axisymmetric(const CylindricalHeightProof& proof){
    const auto& law=proof.law;
    return !proof.meridian_profile()&&!proof.angular&&!proof.chord&&law.axial!=0&&law.x==0&&law.y==0&&law.anisotropy==0&&law.xy==0;
}
namespace {
Result<std::shared_ptr<const CylindricalPureTopology>> build_height(
    const CheckedDefinition& definition,const CylindricalGridRequest& request,AnalysisWork& work,
    const std::vector<bool>* active,HeightContact mode=HeightContact::Axisymmetric){
    try{
        AnalysisScope scope(work);
        if(work.failure)relay(*work.failure);
        auto grid=take(build_cylindrical_grid_with_work(request,work));
        if(active&&active->size()!=grid.cells.size())
            fail("CYLINDRICAL_HEIGHT_ACTIVE_CELLS","the activity mask must cover the actual height host lattice",request.id);
        auto candidate=prove_cylindrical_height_with_work(definition,grid,work);
        std::shared_ptr<const Prepared> original;
        if(!candidate&&!work.failure&&candidate.diagnostics.front().code=="CYLINDRICAL_HEIGHT_EXPRESSION"&&
           definition.input().coordinates==Coordinates::XYZ){
            // An equivalent implicit function certifies support and orientation
            // only. Source values and unconstrained derivatives belong to F.
            const auto sources=take(rule_sources_with_work(definition,work));
            const auto& radius=grid.radial_edges.back();
            charge_evaluation();charge_evaluation();
            const auto xy=outward(-radius,radius);
            const auto z=outward(grid.axial_edges.front(),grid.axial_edges.back());
            auto view=equivalent_field(definition,sources.sources.at(0),{xy,xy,z},work);
            const auto& ast=SupportAccess::definition(definition);
            if(&SupportAccess::definition(view)!=&ast){
                candidate=prove_cylindrical_height_with_work(view,grid,work);
                if(candidate){
                    candidate.value->definition=definition;
                    charge_record(3*ast.nodes.size());
                    auto owner=std::make_shared<CheckedDefinition>(definition);
                    original=numerical(std::shared_ptr<const Definition>(std::move(owner),&ast));
                }
            }
        }
        auto proof=take(std::move(candidate));
        const auto source=SupportAccess::definition(definition).functions.at(proof.law.source.value);
        if(active){
            if(mode==HeightContact::CompleteCaps){
                if(!proof.angular&&!cylindrical_height_chord_has_radial_intervals(proof))
                    fail("CYLINDRICAL_HEIGHT_ACTIVE_SUPPORT",
                        "axial activity requires a certified diameter or chord cap on the full host",request.id);
            }else if(!cylindrical_height_is_axisymmetric(proof)){
                if(mode!=HeightContact::RectangularBlock||!proof.chord||proof.chord->rings.empty()||
                    !cylindrical_height_chord_has_radial_intervals(proof))
                    fail("CYLINDRICAL_HEIGHT_ACTIVE_SUPPORT",mode==HeightContact::Axisymmetric?
                        "activity at a height contact requires a certified axisymmetric height":
                        "a rectangular block needs a certified axisymmetric height or annular chord partition",request.id);
            }
        }
        charge_record(3);
        auto height=std::make_shared<CylindricalHeightSupport>(CylindricalHeightSupport{std::move(proof),{},{}});
        CylindricalPureTopology out{definition,std::move(grid),std::move(original),{source},{},{},{},0};
        if(height->proof.eccentric())height->polar=polar::build(out,*height,work);
        else if(height->proof.meridian_profile())height->meridian=build_meridian(out,*height,work);
        else Layout(out,*height,work,active).run();
        out.height=std::move(height);
        return success(std::make_shared<const CylindricalPureTopology>(std::move(out)));
    }catch(const Failure& e){return failure<std::shared_ptr<const CylindricalPureTopology>>(e);}
}
}
Result<std::shared_ptr<const CylindricalPureTopology>> build_cylindrical_height_with_work(
    const CheckedDefinition& definition,const CylindricalGridRequest& request,AnalysisWork& work){
    return build_height(definition,request,work,nullptr);
}
Result<std::shared_ptr<const CylindricalPureTopology>> build_cylindrical_active_height_with_work(
    const CheckedDefinition& definition,const CylindricalGridRequest& request,const std::vector<bool>& active,AnalysisWork& work,
    HeightContact mode){
    return build_height(definition,request,work,&active,mode);
}
Sign cylindrical_height_sign(const CylindricalHeightLaw& law,const CylindricalPointAddress& point,AnalysisWork& work){
    const auto original=take(cylindrical_height_at_with_work(law,point,work));
    if(original.sign==Sign::Unresolved)relay(original.diagnostics.front());
    return original.sign;
}
bool cylindrical_height_contains(const CylindricalHeightLaw& law,Trim trim,Sign sign) noexcept {
    if(sign==Sign::Zero||trim==Trim::Whole)return true;
    if(trim==Trim::Surface||sign==Sign::Unresolved)return false;
    const auto below=law.axial>0?Sign::Negative:Sign::Positive;
    return (sign==below)==(trim==Trim::Below);
}
bool cylindrical_chord_lateral_edge(const CylindricalHeightChordEdge& edge,const CylindricalFace& face) noexcept {
    using Kind=CylindricalHeightChordEdgeKind;
    return (face.key.axis==radial&&edge.kind==Kind::Circle&&edge.carrier==face.tangential_cells[0]&&
        (!edge.radial||*edge.radial==face.knot))||
        (face.key.axis==angular&&edge.kind==Kind::Ray&&edge.carrier==face.knot&&
        (!edge.radial||*edge.radial==face.tangential_cells[0]));
}
int cylindrical_chord_radius_order(const CylindricalHeightProof& proof,const CylindricalGrid& grid,
    std::size_t row,const CylindricalPointAddress& point,AnalysisWork& work){
    const auto& partition=*proof.chord;
    const auto& vertex=partition.points.at(row);
    charge_comparison();
    if(vertex.radius_squared)return point.radius_squared<*vertex.radius_squared?-1:point.radius_squared>*vertex.radius_squared?1:0;
    if(vertex.contact){
        const auto k=vertex.contact->law->coordinate;
        const auto order=cylindrical_compare_chord_coordinate_with_work(vertex,0,k,point,work);
        return order*CORE::sign(vertex.contact->u[0]);
    }
    const auto& cap=grid.axial_edges.at(*partition.point_caps.at(row));
    auto on_cap=point;
    on_cap.original.values[axial]=cylindrical_rational_value(cap);
    const auto sign=cylindrical_height_sign(proof.law,on_cap,work);
    if(sign==Sign::Zero)return 0;
    // The derivative along the certified positive root ray has the
    // opposite sign from the form at the axis.
    const auto derivative=-CORE::sign(proof.law.axial*cap+proof.law.constant);
    return sign==Sign::Positive?derivative:-derivative;
}
CylindricalLocation cylindrical_chord_edge_location(const CylindricalHeightProof& proof,const CylindricalGrid& grid,
    std::size_t row,const CylindricalPointAddress& point,AnalysisWork& work,const std::array<std::size_t,2>* limits){
    const auto& partition=*proof.chord;
    const auto& edge=partition.edges.at(row);
    const auto j=edge.carrier;
    const auto& endpoints=limits?*limits:edge.endpoints;
    using Kind=CylindricalHeightChordEdgeKind;
    charge_node();
    if(edge.kind==Kind::Ray){
        if(!point.axis()&&(!point.angular_knot||point.angular!=j))return Location::Outside;
        const auto lo=cylindrical_chord_radius_order(proof,grid,endpoints[0],point,work);
        if(lo<0)return Location::Outside;
        const auto hi=cylindrical_chord_radius_order(proof,grid,endpoints[1],point,work);
        if(hi>0)return Location::Outside;
        return lo==0||hi==0?Location::Boundary:Location::Interior;
    }
    if(point.axis()){
        if(edge.kind==Kind::Chord&&(partition.points[endpoints[0]].axis()||partition.points[endpoints[1]].axis()))
            return Location::Boundary;
        return Location::Outside;
    }
    if(point.angular!=j&&!(point.angular_knot&&point.angular==(j+1)%point.sectors))return Location::Outside;
    const auto angular_location=[&](bool forward){
        const auto compare=[&](std::size_t id){
            return cylindrical_compare_chord_ray_with_work(partition.points[id],partition.discriminant_at(id),point,work);
        };
        const auto lo=compare(endpoints[!forward]);
        if(lo<0)return Location::Outside;
        const auto hi=compare(endpoints[forward]);
        if(hi>0)return Location::Outside;
        return lo==0||hi==0?Location::Boundary:Location::Interior;
    };
    if(edge.kind==Kind::Chord){
        const auto& outer=edge.radial?grid.radial_edges[*edge.radial+1]:grid.radial_edges.back();
        const Rational hi2=outer*outer;
        charge_comparison();
        if(point.radius_squared>hi2)return Location::Outside;
        Rational lo2=0;
        if(edge.radial){
            const auto& inner=grid.radial_edges[*edge.radial];
            charge_comparison();
            lo2=inner*inner;
            if(point.radius_squared<lo2)return Location::Outside;
        }
        auto cap_point=point;
        cap_point.original.values[axial]=cylindrical_rational_value(grid.axial_edges[edge.cap.value_or(partition.cap)]);
        if(cylindrical_height_sign(proof.law,cap_point,work)!=Sign::Zero)return Location::Outside;
        if(proof.law.profile){
            // Equal cap levels can belong to distinct cosine half-periods.
            // Once the transverse address agrees, the fixed chord in this
            // host quadrant is monotone in physical radius.
            const auto i=endpoints[0];
            if(cylindrical_compare_chord_coordinate_with_work(partition.points[i],partition.discriminant_at(i),
                proof.law.profile->coordinate,point,work)!=0)return Location::Outside;
            // The active coordinate is constant along the chord. A
            // nonzero chord in one quadrant is strictly ordered by angle.
            // A chord on the coordinate axis has two fixed-radius ends.
            const bool radial_ends=partition.points[i].radius_squared&&partition.points[endpoints[1]].radius_squared;
            const auto compare=[&](std::size_t k){
                return radial_ends?cylindrical_chord_radius_order(proof,grid,k,point,work):
                    cylindrical_compare_chord_ray_with_work(partition.points[k],partition.discriminant_at(k),point,work);
            };
            const auto lo=compare(i);
            const auto hi=compare(endpoints[1]);
            if(lo*hi>0)return Location::Outside;
            return !lo||!hi?Location::Boundary:Location::Interior;
        }
        if(proof.law.anisotropy!=0&&!partition.parabolic_coordinate)return angular_location(true);
        if(proof.law.axial*cap_point.height()+proof.law.constant==0&&!partition.parabolic_coordinate){
            charge_comparison();charge_comparison();
            const auto& end=partition.points[endpoints[1]];
            if(cylindrical_compare_chord_ray_with_work(end,partition.discriminant_at(endpoints[1]),point,work))
                return Location::Outside;
            return point.radius_squared==hi2||point.radius_squared==lo2?
                Location::Boundary:Location::Interior;
        }
        if(grid.shape[1]!=4){
            if(partition.parabolic_coordinate){
                const auto& end=partition.points[endpoints[0]];
                const auto branch=end.ray?end.ray->quadratic_branch:end.squared_xy->sign[*partition.parabolic_coordinate];
                return angular_location(branch>0);
            }
            return angular_location(proof.law.axial*cap_point.height()+proof.law.constant<0);
        }
        if(!edge.radial)return point.angular_knot||point.radius_squared==hi2?Location::Boundary:Location::Interior;
        const auto axis=partition.parabolic_coordinate?1-*partition.parabolic_coordinate:(proof.law.y!=0?0u:1u);
        const bool increasing=partition.parabolic_coordinate?axis==1:(axis==0?proof.law.y<0:proof.law.x>0);
        const auto compare=[&](std::size_t direction){
            const auto v=endpoints[direction];
            return cylindrical_compare_chord_coordinate_with_work(partition.points[v],partition.discriminant_at(v),axis,point,work);
        };
        const auto lo=compare(increasing?0:1),hi=compare(increasing?1:0);
        if(lo<0||hi>0)return Location::Outside;
        return lo==0||hi==0?Location::Boundary:Location::Interior;
    }
    const auto& radius=edge.radial?grid.radial_edges[*edge.radial]:grid.radial_edges.back();
    charge_comparison();
    if(point.radius_squared!=radius*radius)return Location::Outside;
    if(proof.law.profile||grid.shape[1]!=4)return angular_location(true);
    const auto low=endpoints[j<2?1:0],high=endpoints[j<2?0:1];
    const auto lo=cylindrical_compare_chord_coordinate_with_work(partition.points[low],partition.discriminant_at(low),0,point,work);
    if(lo<0)return Location::Outside;
    const auto hi=cylindrical_compare_chord_coordinate_with_work(partition.points[high],partition.discriminant_at(high),0,point,work);
    if(hi>0)return Location::Outside;
    return lo==0||hi==0?Location::Boundary:Location::Interior;
}
Result<CylindricalPointLocation> cylindrical_height_volume_with_work(const CylindricalPureTopology& topology,
    std::size_t fragment,const CylindricalPointAddress& point,AnalysisWork& work){
    try{
        const auto& body=topology.fragments.at(fragment);
        const auto loc=take(cylindrical_cell_location_with_work(topology.grid,body.cell,point,work));
        const auto& height=*topology.height;
        if(height.polar)return success(polar::in_body(height,fragment,point,loc,work));
        if(height.meridian&&height.meridian->nodal){
            auto selected=loc;
            if(loc.location!=Location::Outside){
                const auto& m=*height.meridian;
                const auto part=nodal_location(m,m.bodies.at(fragment),point,work);
                if(part==Location::Outside)selected={};
                else if(part==Location::Boundary){
                    // A full-turn axis is interior except where a true
                    // interface endpoint sweeps through that point.
                    if(!point.axis()||topology.grid.shape[1]!=1||
                       cylindrical_height_sign(nodal_trace(topology,point,work).plane,point,work)==Sign::Zero)
                        selected.location=Location::Boundary;
                }
            }
            return success(std::move(selected));
        }
        auto selected=trim_location(loc,height.proof.law,height.volumes.at(fragment),point,work);
        if(selected.location!=Location::Outside&&height.meridian&&
            !meridian_region_contains(*height.meridian,height.meridian->bodies.at(fragment),point,work))
            return success(CylindricalPointLocation{});
        if(selected.location!=Location::Outside&&!height.volume_chord_regions.empty())if(const auto region=height.volume_chord_regions[fragment]){
            const auto& native=topology.grid.cells[body.cell].offset;
            if(!chord_region_contains(height.proof,native[radial],native[angular],*region,point,work))selected={};
        }
        if(selected.location!=Location::Outside&&!height.volume_chord_components.empty()){
            const auto component=*height.volume_chord_components[fragment];
            const auto& p=topology.grid.cells[body.cell].offset;
            if(!component_contains(height.proof,p[radial],p[angular],height.chord_components[component],point,work))selected={};
        }
        return success(std::move(selected));
    }catch(const Failure& e){return failure<CylindricalPointLocation>(e);}
}
Result<CylindricalPointLocation> cylindrical_height_face_with_work(const CylindricalPureTopology& topology,
    std::size_t face,const CylindricalPointAddress& point,AnalysisWork& work){
    try{
        const auto& height=*topology.height;
        const auto& support=height.faces.at(face);
        // An interface can coincide with a physical RZ wall. In that
        // case both adjacent cells participate and carrier indexes a face.
        const bool aligned=height.meridian&&height.meridian->nodal&&support.trim==Trim::Surface&&
            topology.fragments[*support.fragments[0]].cell!=topology.fragments[*support.fragments[1]].cell;
        const auto loc=support.trim==Trim::Surface&&!aligned?
            take(cylindrical_cell_location_with_work(topology.grid,support.carrier,point,work)):
            take(cylindrical_face_location_with_work(topology.grid,support.carrier,point,work));
        if(height.polar)return success(polar::on_face(height,face,point,loc,work));
        if(loc.location!=Location::Outside&&height.meridian){
            const auto& m=*height.meridian;
            const auto& patch=m.faces.at(face);
            auto selected=loc;
            if(patch.curve){
                const auto part=meridian_curve_location(m,*patch.curve,point,work);
                if(part==Location::Outside)selected={};
                else if(part==Location::Boundary&&!(point.axis()&&topology.grid.shape[1]==1))
                    selected.location=Location::Boundary;
            }else if(m.nodal){
                const auto part=nodal_location(m,patch.region,point,work);
                if(part==Location::Outside)selected={};
                else if(part==Location::Boundary)selected.location=Location::Boundary;
            }else if(!meridian_region_contains(m,patch.region,point,work))selected={};
            else if(cylindrical_height_sign(height.proof.law,point,work)==Sign::Zero)
                selected.location=Location::Boundary;
            return success(std::move(selected));
        }
        if(loc.location!=Location::Outside&&support.chord_edge&&
            cylindrical_chord_edge_location(height.proof,topology.grid,*support.chord_edge,point,work)==Location::Outside)
            return success(CylindricalPointLocation{});
        auto selected=trim_location(loc,height.proof.law,support.trim,point,work);
        if(selected.location!=Location::Outside&&support.chord_region){
            const auto hosts=support.trim==Trim::Surface?
                std::array<std::size_t,2>{topology.grid.cells[support.carrier].offset[radial],topology.grid.cells[support.carrier].offset[angular]}:
                topology.grid.faces[support.carrier].tangential_cells;
            if(!chord_region_contains(height.proof,hosts[0],hosts[1],*support.chord_region,point,work))selected={};
        }
        if(selected.location!=Location::Outside&&support.chord_component){
            const auto& p=topology.grid.faces[support.carrier].tangential_cells;
            if(!component_contains(height.proof,p[0],p[1],height.chord_components[*support.chord_component],point,work))
                selected={};
        }
        if(selected.location!=Location::Outside&&!support.chord_edges.empty()&&height.proof.chord->joined_regions()&&
            std::none_of(support.chord_edges.begin(),support.chord_edges.end(),[&](std::size_t edge){
                return cylindrical_chord_edge_location(height.proof,topology.grid,edge,point,work)!=Location::Outside;
            }))selected={};
        return success(std::move(selected));
    }catch(const Failure& e){return failure<CylindricalPointLocation>(e);}
}
}

// 2026-12-26 21:41 +0800 | Kunpeng Zhong | edit (Codex-assisted)
