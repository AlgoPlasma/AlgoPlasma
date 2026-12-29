// SPDX-License-Identifier: GPL-3.0-only
#include "cylindrical_height_meridian.hpp"
#include "cylindrical_height_arithmetic.hpp"
#include "cylindrical_height_wave.hpp"
#include "cylindrical_nodal.hpp"
#include <map>

namespace algoplasma::geometry::implicit::detail {
namespace meridian {
using namespace height_arithmetic;
using Id=std::size_t;
using Trait=std::optional<Id>;
using Class=CylindricalHeightTrim;
using Point=MeridianKnot;
using Level=MeridianLevel;
using Type=MeridianKind;
using Address=std::array<Id,2>;
using Slots=std::array<Trait,2>;
constexpr char where[]="cylindrical circular meridian";
inline void require(bool condition,const char* message){
    if(!condition)fail("CYLINDRICAL_MERIDIAN_PROOF",message,where);
}
inline int wave_compare(const Level& a,const Level& b){
    charge_comparison();
    const auto& high=a.event?a.event->high:a.base;
    const auto& top=b.event?b.event->high:b.base;
    if(high<b.base)return -1;
    if(top<a.base)return 1;
    if((!a.event&&!b.event&&a.base==b.base)||(a.event&&a.event==b.event))return 0;
    fail("CYLINDRICAL_HEIGHT_WAVE_UNRESOLVED","native cap events overlap at the available precision",where);
}
inline int order(const Level& a,const Level& b,const Exact& exact){
    charge_comparison();
    if(a.branch==0)return quadratic_sign(exact.add(a.base,-b.base),-b.branch,b.radicand,exact);
    if(b.branch==0)return quadratic_sign(exact.add(a.base,-b.base),a.branch,a.radicand,exact);
    require(a.base==b.base,"events must share one certified centre");
    if(a.branch!=b.branch)return a.branch;
    return a.radicand==b.radicand?0:a.radicand>b.radicand?a.branch:-a.branch;
}
inline int compare(const Level& a,const Rational& b,const Exact& exact){
    return order(a,{cylindrical_rational_value(b)},exact);
}
inline int radial_order(const Rational& r2,const Level& a,const Exact& exact){
    // Physical radii are nonnegative. Squaring calls for one radical only.
    const auto base=exact.add(exact.mul(a.base,a.base),exact.add(a.radicand,-r2));
    return -quadratic_sign(base,exact.mul(2*a.branch,a.base),a.radicand,exact);
}
inline bool before(const CylindricalMeridian& m,const Point& a,const Point& b,const Exact& exact){
    const bool upper=compare(a.z,m.height_center,exact)>=0;
    if(upper!=(compare(b.z,m.height_center,exact)>=0))return upper;
    return upper?order(a.r,b.r,exact)>0:order(a.r,b.r,exact)<0;
}
inline int material_sign(const CylindricalMeridian& m,const CylindricalPointAddress& p,const Exact& exact){
    const auto dz=exact.add(p.height(),-m.height_center);
    const auto base=exact.add(exact.add(exact.mul(m.radius_center,m.radius_center),exact.mul(dz,dz)),exact.add(p.radius_squared,-m.square));
    return quadratic_sign(base,-exact.mul(2,m.radius_center),p.radius_squared,exact);
}
inline bool on(const Point& x,const CylindricalPointAddress& p,const Exact& exact){
    return !radial_order(p.radius_squared,x.r,exact)&&!compare(x.z,p.height(),exact);
}

// A strict exterior point has a path to a strict exterior corner: increase
// each absolute offset from the centre without decreasing the other one.
// Within one rectangle the disk is convex. Adjacent outside witnesses
// connect across a side exactly when the complete side misses the disk.
// Opposite quadrants also connect if a coordinate of the rectangle is
// strictly one-sided and its two far corners have a free segment.
struct Section {
    std::vector<Id> components;
    std::array<Trait,5> rows{}; // Four distinct exterior corners and the convex disk.
    std::map<Id,Id> owner;
    std::vector<MeridianUse> frame;
    std::vector<Id> arcs;
    std::map<Id,Id> lower;
};
struct Wall {
    int axis;
    Id knot,interval;
    bool inside;
};
struct Cut {
    std::shared_ptr<CylindricalMeridian> data=std::make_shared<CylindricalMeridian>();
    CylindricalPureTopology& out;
    CylindricalHeightSupport& height;
    const CylindricalGrid& grid;
    const std::vector<Rational>& radius;
    const std::vector<Rational>& levels;
    const Exact exact;
    CylindricalMeridian& m=*data;
    Id nr,nz;
    std::vector<Section> cells;
    std::map<std::array<Id,3>,std::vector<Id>> walls;
    std::map<Id,Wall> carrier;
    std::vector<Id> events;

    Cut(CylindricalPureTopology& out,CylindricalHeightSupport& height,AnalysisWork& work,bool nodal=false)
        :out(out),height(height),grid(out.grid),radius(grid.radial_edges),levels(grid.axial_edges),
        exact(work.budget.line.maximum_coefficient_bits),nr(radius.size()-1),nz(levels.size()-1){
        const auto& f=height.proof.law;
        charge_record(9*nr*nz);
        cells.resize(nr*nz);
        if(nodal){m.orientation=1;return;}
        if(f.harmonic!=0){
            m.profile=CylindricalMeridian::Profile{exact.div(-f.constant,f.axial),exact.div(-f.harmonic,f.axial),f.frequency};
            m.orientation=f.axial>0?1:-1;
            m.source_law=f;
            return;
        }
        const auto twice=exact.mul(2,f.axial_squared);
        m.radius_center=exact.div(-f.radial,twice);
        m.height_center=exact.div(-f.axial,twice);
        m.square=exact.add(exact.add(exact.mul(m.radius_center,m.radius_center),exact.mul(m.height_center,m.height_center)),-exact.div(f.constant,f.axial_squared));
        m.orientation=f.axial_squared>0?1:-1;
        if(m.square<=0||m.radius_center<0||(m.radius_center!=0&&exact.mul(m.radius_center,m.radius_center)<=m.square))
            fail("CYLINDRICAL_HEIGHT_EXPRESSION","a rotating disk needs positive radius and a regular axis or a full annular gap",f.source.value);
    }
    Id knot(Point v){
        charge_record(9);
        if(v.source){charge_record();events.push_back(m.knots.size());}
        m.knots.push_back(std::move(v));return m.knots.size()-1;
    }
    Id index(Id r,Id z)const{return r*nz+z;}
    Id corner(Id r,Id z)const{return r*(nz+1)+z;}
    Id region(bool inside){
        const auto id=m.regions.size();
        charge_record(6);
        m.regions.push_back({inside,{},{}});
        return id;
    }
    int sign(const Rational& r,const Rational& z)const{
        const auto x=exact.add(r,-m.radius_center),y=exact.add(z,-m.height_center);
        return CORE::sign(exact.add(exact.add(exact.mul(x,x),exact.mul(y,y)),-m.square));
    }
    const Level& along(int axis,Id point)const{return axis==0?m.knots[point].z:m.knots[point].r;}
    void line(int axis,Id k,Id interval){
        charge_node();
        const auto& fixed=axis==0?radius[k]:levels[k];
        const auto& knots=axis==0?levels:radius;
        const auto& centre=axis==0?m.height_center:m.radius_center;
        const auto offset=exact.add(fixed,-(axis==0?m.radius_center:m.height_center));
        const auto remaining=exact.add(m.square,-exact.mul(offset,offset));
        const Id start=axis==0?corner(k,interval):corner(interval,k);
        const Id stop=axis==0?corner(k,interval+1):corner(interval+1,k);
        auto left=start;
        auto& pieces=walls[{Id(axis),k,interval}];
        const auto append=[&](Id right){
            charge_node();charge_record(12);
            const auto& root=along(axis,left);
            const bool inside=m.knots[left].source?compare(root,centre,exact)<0:
                sign(m.knots[left].r.base,m.knots[left].z.base)<0;
            const auto id=m.curves.size();
            carrier.emplace(id,Wall{axis,k,interval,inside});
            pieces.push_back(id);
            m.curves.push_back({axis==0?Type::Vertical:Type::Horizontal,Address{left,right},axis==0&&fixed==0});
            if(k){
                const auto row=axis==0?index(k-1,interval):index(interval,k-1);
                cells.at(row).frame.push_back({id,axis==0?1:-1});
            }
            if(k<(axis==0?nr:nz)){
                const auto row=axis==0?index(k,interval):index(interval,k);
                cells.at(row).frame.push_back({id,axis==0?-1:1});
            }
            left=right;
        };
        charge_comparison();
        if(remaining>=0)for(int side:{-1,1}){
            if(remaining==0&&side<0)continue;
            Level root{centre,remaining,remaining==0?0:side};
            if(compare(root,knots[interval],exact)<=0||compare(root,knots[interval+1],exact)>=0)continue;
            append(knot(axis==0?Point{{fixed},root,true}:Point{root,{fixed},true}));
        }
        append(stop);
    }
    // The first CCW jet selects the next cell. A vanishing first
    // derivative is a tangent and uses the sign of the second derivative.
    Trait interval(const std::vector<Rational>& values,const Level& root,int direction){
        const auto it=std::lower_bound(values.begin(),values.end(),root,[&](const Rational& a,const Level& b){
            return compare(b,a,exact)>0;
        });
        if(it==values.end())return {};
        if(compare(root,*it,exact)==0&&direction>0){
            if(std::next(it)==values.end())return {};
            return static_cast<Id>(it-values.begin());
        }
        if(it==values.begin())return {};
        return static_cast<Id>(it-values.begin()-1);
    }
    void arc(const Point& p,std::optional<Address> ends){
        charge_node();
        const auto x=compare(p.r,m.radius_center,exact),y=compare(p.z,m.height_center,exact);
        const auto i=interval(radius,p.r,y?-y:-x);
        const auto j=interval(levels,p.z,x?x:-y);
        if(!i||!j)return;
        const auto row=m.curves.size();
        charge_record(6);
        m.curves.push_back({Type::Arc,ends});
        cells[index(*i,*j)].arcs.push_back(row);
    }
    void arrange(){
        for(Id i=0;i<=nr;++i)for(Id j=0;j<=nz;++j){
            charge_node();charge_comparison();
            knot({{radius[i]},{levels[j]},sign(radius[i],levels[j])==0});
        }
        for(Id i=0;i<=nr;++i)for(Id j=0;j<nz;++j)line(0,i,j);
        for(Id i=0;i<nr;++i)for(Id j=0;j<=nz;++j)line(2,j,i);
        // All true wall contacts are retained. A closed loop with no wall
        // incidence is a genuine closed curve, with no auxiliary chart seam.
        std::sort(events.begin(),events.end(),[&](auto a,auto b){return before(m,m.knots[a],m.knots[b],exact);});
        if(events.empty())arc({{m.radius_center,m.square,1},{m.height_center},true},{});
        for(Id j=0;j<events.size();++j){
            const auto first=events[j],last=events[(j+1)%events.size()];
            arc(m.knots[first],Address{first,last});
        }
        for(Id i=0;i<nr;++i)for(Id k=0;k<nz;++k)partition(i,k);
    }
    void partition(Id i,Id k){
        auto& cell=cells[index(i,k)];
        std::array<Id,4> parent{0,1,2,3};
        const auto find=[&](Id q){
            while(parent[q]!=q){charge_node();q=parent[q];}return q;
        };
        const auto corner_slot=[&](Id vertex){
            const auto& p=m.knots[vertex];
            require(!p.r.branch&&!p.z.branch,"an exterior witness must be a true grid corner");
            return Id(p.r.base==radius[i+1])+2*Id(p.z.base==levels[k+1]);
        };
        for(auto use:cell.frame){
            charge_node();const auto& edge=m.curves[use.curve];
            const auto& ends=*edge.endpoints;
            if(!carrier.at(use.curve).inside&&!m.knots[ends[0]].source&&!m.knots[ends[1]].source)
                parent[find(corner_slot(ends[1]))]=find(corner_slot(ends[0]));
        }
        const auto owner=[&](Id phase){
            const auto root=phase==4?phase:find(phase);
            auto& row=cell.rows[root];
            if(!row){
                charge_record();row=region(root==4);
                cell.components.push_back(*row);
            }
            return *row;
        };
        for(Id q=0;q<4;++q){
            if(sign(radius[i+q%2],levels[k+q/2])<=0)continue;
            const auto id=owner(q);cell.rows[q]=id;
            m.regions[id].corners[q]=true;
        }
        const auto use_edge=[&](Id id,MeridianUse use){
            charge_record(4);
            m.regions[id].boundary.push_back(use);
            if(m.curves[use.curve].kind!=Type::Arc||use.direction<0)cell.owner.emplace(use.curve,id);
        };
        for(auto use:cell.frame){
            charge_node();const auto& edge=m.curves[use.curve];
            const auto& ends=*edge.endpoints;
            if(carrier.at(use.curve).inside)use_edge(owner(4),use);
            else{
                const auto id=m.knots[ends[0]].source?ends[1]:ends[0];
                require(!m.knots[id].source,"a positive exterior wall must reach a strict host corner");
                use_edge(owner(corner_slot(id)),use);
            }
        }
        for(auto id:cell.arcs){
            charge_node();const auto& curve=m.curves[id];
            use_edge(owner(4),{id,1});
            const auto corner_for=[&](bool radial){
                if(!curve.endpoints)return 1;
                const auto& p=m.knots[(*curve.endpoints)[0]];
                const auto x=compare(p.r,m.radius_center,exact),y=compare(p.z,m.height_center,exact);
                return radial?(x?x:-y):(y?y:x);
            };
            const Id q=(corner_for(true)>0)+2*(corner_for(false)>0);
            require(cell.rows[q].has_value(),"the open circular arc lacks a strict exterior witness");
            use_edge(*cell.rows[q],{id,-1});
        }
        require(!cell.components.empty(),"a positive-area meridian host has no owner");
    }

    // Partition a bounded radial graph by every actual cap equation. Each
    // inverse is isolated on one signed half-turn. Consecutive events
    // classify the entire open interval by the certified outgoing slab;
    // quadrature nodes and sample signs never determine adjacency.
    void wave(AnalysisWork& work){
        const auto& chart=*m.profile;
        const auto& A=chart.amplitude;
        const auto& q=chart.frequency;
        const auto bits=work.budget.line.maximum_coefficient_bits;
        CylindricalMpfrEnvironment numeric(where);
        const auto event=[&](MeridianLevel::Inverse cut){
            charge_node();charge_record(8);
            const auto bounds=meridian_wave_bounds(cut,std::min<std::size_t>(192,bits/4),work);
            if(bounds[0]==bounds[1])return Level{bounds[0]};
            cut.low=cylindrical_rational_value(bounds[0]);cut.high=cylindrical_rational_value(bounds[1]);
            return Level{bounds[0],{},0,std::make_shared<const MeridianLevel::Inverse>(std::move(cut))};
        };
        const auto phase=[&](const Rational& r){return exact.mul(q,r);};
        const auto fixed=[&](const Rational& r){
            return event({{},{},A,chart.datum,phase(r),false});
        };
        const auto floor=[](const Rational& value){
            charge_comparison();
            if(value<0||value>std::numeric_limits<unsigned>::max())
                fail("CYLINDRICAL_HEIGHT_EXPRESSION","the radial phase exceeds finite half-turn indexing",where);
            Integer n;mpz_fdiv_q(n.get_mp(),mpq_numref(value.get_mp()),mpq_denref(value.get_mp()));
            return mpz_get_ui(n.get_mp());
        };
        struct Station {
            Level r;
            Trait vertex,cap;
            Id band; // Number of actual knots strictly below the open graph after this event.
        };
        charge_record(12*(nr+1));
        std::vector<Station> native;
        for(Id i=0;i<=nr;++i){
            const auto h=fixed(radius[i]);
            const auto angle=phase(radius[i]);
            const auto turn=floor(angle);
            const auto rising=(A<0)!=(turn%2);
            Station station{{radius[i]},{},{},0};
            for(Id k=0;k<=nz;++k){
                charge_node();
                const auto order=wave_compare(h,{levels[k]});
                if(order>0||(order==0&&rising))++station.band;
                const auto vertex=knot({{radius[i]},{levels[k]},order==0});
                if(order==0){station.vertex=vertex;station.cap=k;}
            }
            native.push_back(std::move(station));
        }
        // All native corners precede the inserted trace knots so that
        // corner(i,k) has the same address on both adjacent openings.
        for(auto& station:native){
            if(!station.vertex&&station.band&&station.band<=nz)
                station.vertex=knot({station.r,fixed(station.r.base),true});
        }
        std::vector<std::vector<Station>> stations(nr);
        for(Id i=0;i<nr;++i){
            charge_node();charge_record(12);
            auto& row=stations[i];row.push_back(native[i]);
            const auto first=floor(phase(radius[i])),last=floor(phase(radius[i+1]));
            for(Id n=first;n<=last;++n){
                charge_node();charge_comparison();
                const bool rising=(A<0)!=(n%2);
                for(Id k=0;k<=nz;++k){
                    charge_node();charge_comparison();charge_comparison();
                    const auto y=exact.div(exact.add(levels[k],-chart.datum),A);
                    if(y>1||y<-1)continue;
                    const Rational t=n%2?-y:y;
                    // t=-1 is the far stationary point. The next half-turn
                    // owns that same actual event once via t=+1.
                    if(t==-1)continue;
                    const auto shift=Rational(static_cast<unsigned long>(n));
                    Level r;
                    if(t==1||t==0||t==Rational(1)/2||t==Rational(-1)/2){
                        const Rational root=t==1?Rational(0):t==0?Rational(1)/2:t>0?Rational(1)/3:Rational(2)/3;
                        r.base=exact.div(exact.add(shift,root),q);
                    }else r=event({{},{},q,shift,t,true});
                    if(wave_compare(r,native[i].r)<=0||wave_compare(r,native[i+1].r)>=0)continue;
                    charge_record(8);
                    const auto id=knot({r,{levels[k]},true});
                    row.push_back({r,id,k,k+rising});
                }
            }
            std::sort(row.begin()+1,row.end(),[](const auto& a,const auto& b){return wave_compare(a.r,b.r)<0;});
            row.push_back(native[i+1]);
        }
        std::map<Id,Id> fiber;
        const auto opening=[&](int axis,Id k,Id interval,Id a,Id b,bool low,Id projection){
            charge_node();charge_record(16);
            const auto id=m.curves.size();
            carrier.emplace(id,Wall{axis,k,interval,low});fiber.emplace(id,projection);
            walls[{Id(axis),k,interval}].push_back(id);
            m.curves.push_back({axis==0?Type::Vertical:Type::Horizontal,Address{a,b},axis==0&&radius[k]==0});
            if(k)cells[axis==0?index(k-1,interval):index(interval,k-1)].frame.push_back({id,axis==0?1:-1});
            if(k<(axis==0?nr:nz))cells[axis==0?index(k,interval):index(interval,k)].frame.push_back({id,axis==0?-1:1});
        };
        for(Id i=0;i<=nr;++i)for(Id k=0;k<nz;++k){
            const auto& row=native[i];
            const auto a=corner(i,k),b=corner(i,k+1);
            if(row.vertex&&!row.cap&&row.band==k+1){
                opening(0,i,k,a,*row.vertex,true,0);
                opening(0,i,k,*row.vertex,b,false,0);
            }else{
                const bool below=row.cap?k<*row.cap:k+1<row.band;
                opening(0,i,k,a,b,below,0);
            }
        }
        for(Id i=0;i<nr;++i){
            const auto& column=stations[i];
            const Id count=column.size()-1;
            for(Id k=0;k<=nz;++k){
                auto left=corner(i,k);
                Id first=0;
                for(Id t=1;t<=count;++t){
                    charge_node();
                    if(t<count&&column[t].cap!=k)continue;
                    const auto right=t==count?corner(i+1,k):*column[t].vertex;
                    opening(2,k,i,left,right,column[first].band>k,first);
                    first=t;left=right;
                }
            }
            for(Id k=0;k<nz;++k){
                auto& cell=cells[index(i,k)];
                std::array<std::vector<Trait>,2> volumes;
                for(Id side=0;side<2;++side){
                    charge_record(count);volumes[side].resize(count);
                    for(Id t=0;t<count;++t){
                        charge_node();
                        const auto& station=column[t];
                        const auto active_band=k+1;
                        if(side?station.band>active_band:station.band<active_band)continue;
                        // Strict openings connect volumes. A radial pinch at
                        // a true cap root separates their positive-area parts.
                        const bool continues=t&&volumes[side][t-1]&&station.cap!=k+side;
                        const auto component=continues?*volumes[side][t-1]:region(side==0);
                        if(!continues){charge_record();cell.components.push_back(component);}
                        volumes[side][t]=component;
                        charge_record(12);
                        m.regions[component].slices.push_back({station.r,column[t+1].r,levels[k],levels[k+1],
                            station.band==active_band});
                    }
                }
                const auto attach=[&](Id owner,MeridianUse use){
                    charge_record(6);
                    m.regions[owner].boundary.push_back(use);
                    cell.owner.emplace(use.curve,owner);
                };
                for(auto use:cell.frame){
                    charge_node();
                    const auto& wall=carrier.at(use.curve);
                    const Id t=wall.axis==2?fiber.at(use.curve):wall.knot==i?0:count-1;
                    const auto owner=volumes[!wall.inside][t];
                    require(owner.has_value(),"a radial profile side must adjoin the actual positive-area chamber");
                    attach(*owner,use);
                }
                for(Id t=0;t<count;++t)if(column[t].band==k+1){
                    charge_node();charge_record(8);
                    const auto id=m.curves.size();
                    const auto first=column[t].vertex,last=column[t+1].vertex;
                    require(first&&last,"a physical profile span has two actual original endpoints");
                    m.curves.push_back({Type::Wave,Address{*first,*last}});
                    cell.arcs.push_back(id);
                    const auto lower=*volumes[0][t],upper=*volumes[1][t];
                    cell.lower.emplace(id,lower);
                    attach(lower,{id,-1});attach(upper,{id,1});
                    cell.owner[id]=upper;
                }
            }
        }
    }

    std::shared_ptr<const CylindricalMeridian> publish(){
        const auto& rules=height.proof.materials;
        std::map<std::pair<Id,Id>,Id> owners;
        for(Id host=0;host<grid.cells.size();++host){
            charge_node();const auto [r,j,z]=grid.cells[host].offset;
            for(auto id:cells[index(r,z)].components){
                charge_node();
                const bool negative=m.regions[id].inside==(m.orientation>0);
                const auto& label=rules[negative?0:1];
                const auto row=out.fragments.size();
                charge_record(8+label.material.value.size()+label.region.value.size());
                out.fragments.push_back({host,label.material,label.region,row});
                // Below is defined by the sign of the axial coefficient,
                // including the case of a vanishing linear z term.
                const bool below=negative==(height.proof.law.axial>0);
                height.volumes.push_back(m.nodal?Class::Whole:below?Class::Below:Class::Above);
                owners.emplace(std::pair{host,id},row);
                m.bodies.push_back(id);
            }
        }
        const auto emit=[&](Class trim,Id carrier,const Slots& sides,MeridianSweep piece){
            charge_node();charge_record(10);
            height.faces.push_back({trim,carrier,sides});
            m.faces.push_back(piece);
        };
        for(Id host=0;host<grid.cells.size();++host){
            const auto [r,j,z]=grid.cells[host].offset;
            auto& cell=cells[index(r,z)];
            for(auto arc:cell.arcs){
                const auto interior=(m.profile||m.nodal)?cell.lower.at(arc):*cell.rows[4],exterior=cell.owner.at(arc);
                Slots sides{owners.at({host,interior}),owners.at({host,exterior})};
                if(m.orientation<0)std::swap(sides[0],sides[1]);
                emit(Class::Surface,host,sides,{j,arc,interior});
            }
        }
        for(Id row=0;row<grid.faces.size();++row){
            const auto& face=grid.faces[row];
            const auto axis=face.key.axis;
            const auto carrier=*std::find_if(face.occurrences.begin(),face.occurrences.end(),[](const auto& use){return use.has_value();});
            const auto [i,j,k]=grid.cells[carrier->cell].offset;
            const auto& cell=cells.at(index(i,k));
            const auto opening=[&](Trait edge,Id region){
                Slots sides;
                for(Id a=0;a<2;++a)if(const auto& use=face.occurrences[a]){
                    const auto& offset=grid.cells[use->cell].offset;
                    const auto& adjacent=cells[index(offset[0],offset[2])];
                    const auto chamber=edge?adjacent.owner.at(*edge):region;
                    sides[a]=owners.at({use->cell,chamber});
                }
                if(m.nodal&&edge&&m.curves[*edge].kind==Type::Segment){
                    // The common trace vanishes on the whole host wall.
                    // Retain its actual grid carrier and both incident cells.
                    if(out.fragments[*sides[0]].material!=rules[0].material)std::swap(sides[0],sides[1]);
                    emit(Class::Surface,row,sides,{j,edge,region});
                    return;
                }
                emit(Class::Whole,row,sides,{edge?j:face.knot,edge,region});
            };
            if(axis==1){
                for(auto id:cell.components)opening({},id);
            }else{
                const auto& pieces=walls.at({Id(axis),face.knot,axis==0?k:i});
                for(auto edge:pieces)opening(edge,cell.owner.at(edge));
            }
        }
        return data;
    }
};

// Clip the two RZ simplices in exact coordinates. Identify a root by
// its pair of original nodes, including on shared background walls.
struct NodalCut {
    Cut& cut;
    CylindricalMeridian& m;
    const Exact& exact;
    std::vector<Rational> samples;
    std::map<Address,Id> roots,wall_curves;
    std::map<Address,std::array<Rational,2>> witnesses;
    std::map<Id,Address> first_use;

    explicit NodalCut(Cut& host):cut(host),m(host.m),exact(host.exact){}
    std::array<Rational,2> crossing(Id a,Id b){
        const auto t=exact.div(samples[a],exact.add(samples[a],-samples[b]));
        const auto blend=[&](const Rational& u,const Rational& v){return exact.add(u,exact.mul(t,exact.add(v,-u)));};
        const auto r=blend(m.knots[a].r.base,m.knots[b].r.base);
        const auto z=blend(m.knots[a].z.base,m.knots[b].z.base);
        charge_record(5);
        witnesses.emplace(Address{std::min(a,b),std::max(a,b)},std::array<Rational,2>{r,z});
        return {r,z};
    }
    Id root(Id a,Id b){
        const Address key{std::min(a,b),std::max(a,b)};
        if(auto it=roots.find(key);it!=roots.end())return it->second;
        const auto [r,z]=crossing(a,b);
        const auto id=cut.knot({{r},{z},true});
        charge_record(4);
        roots.emplace(key,id);
        return id;
    }

    struct Side {Id a,b,region;};
    // One component per sign on a triangle. Same-sign components join
    // across an actual diagonal span, never across just a common vertex.
    template<Id N>
    void clip(const std::array<Id,N>& tri,Section& cell,std::map<Address,Side>& edges,
              std::array<Trait,2>& joined){
        charge_node();charge_record(10);
        std::array<int,N> sign{};
        for(Id j=0;j<N;++j)sign[j]=CORE::sign(samples[tri[j]]);
        if(std::all_of(sign.begin(),sign.end(),[](int x){return x==0;}))
            fail("LEVEL_SET_FLAT","the field vanishes on a triangle of positive area","cylindrical meridian");
        for(Id side=0;side<2;++side){
            const int phase=side?1:-1;
            if(std::find(sign.begin(),sign.end(),phase)==sign.end())continue;
            const auto owner=joined[side]?*joined[side]:cut.region(side==0);
            if(!joined[side])cell.components.push_back(owner);
            if(sign[0]==phase||sign[2]==phase)joined[side]=owner;
            std::vector<Id> polygon;
            for(Id t=0;t<N;++t){
                const auto next=(t+1)%N;
                if(sign[t]*phase>=0)polygon.push_back(tri[t]);
                if(sign[t]*sign[next]<0)polygon.push_back(root(tri[t],tri[next]));
            }
            for(Id t=0;t<polygon.size();++t){
                charge_node();
                const auto a=polygon[t],b=polygon[(t+1)%polygon.size()];
                if(auto it=edges.find({b,a});it!=edges.end()&&it->second.region==owner)
                    edges.erase(it); // Remove a triangulation seam inside the open material.
                else edges.emplace(Address{a,b},Side{a,b,owner});
            }
        }
    }
    // The common cell diagonal starts at node a and ends at node c.
    // Both triangles are counterclockwise, so the negative boundary
    // direction rotates to the negative-to-positive reference normal.
    void arrange(Id i,Id k,NodalMeridian& support){
        const auto a=cut.corner(i,k),b=cut.corner(i+1,k),c=cut.corner(i+1,k+1),d=cut.corner(i,k+1);
        if(samples[a]==0&&samples[c]==0&&CORE::sign(samples[b])*CORE::sign(samples[d])>0)
            fail("LEVEL_SET_ZERO_REGION","a zero diagonal has the same phase on both sides","cylindrical meridian");
        auto& cell=cut.cells[cut.index(i,k)];
        const auto dr=exact.add(cut.radius[i+1],-cut.radius[i]);
        const auto dz=exact.add(cut.levels[k+1],-cut.levels[k]);
        const auto affine=[&](Id p,Id q,Id s,Id t){
            const auto x=exact.div(exact.add(samples[q],-samples[p]),dr);
            const auto y=exact.div(exact.add(samples[t],-samples[s]),dz);
            const auto intercept=exact.add(exact.add(samples[a],-exact.mul(x,cut.radius[i])),-exact.mul(y,cut.levels[k]));
            return NodalMeridian::Plane{x,y,intercept};
        };
        support.cells.push_back({affine(a,b,b,c),affine(d,c,a,d)});
        std::array<Trait,2> joined{};
        std::map<Address,Side> edges;
        const auto& planes=support.cells.back();
        if(planes[0].dr==planes[1].dr&&planes[0].dz==planes[1].dz){
            // A single plane has no physical event on the cell diagonal.
            if(CORE::sign(samples[a])*CORE::sign(samples[c])<0)crossing(a,c);
            clip<4>({a,b,c,d},cell,edges,joined);
        }else{
            clip<3>({a,b,c},cell,edges,joined);
            // Both triangles share the same diagonal. Keep its endpoints
            // in slots 0 and 2 and orient both polygons counterclockwise.
            clip<3>({c,d,a},cell,edges,joined);
        }
        const auto attach=[&](Id region,Id edge,int direction){
            charge_record(6);
            m.regions[region].boundary.push_back({edge,direction});
            cell.owner.emplace(edge,region);
        };
        for(const auto& [address,side]:edges){
            charge_node();
            const auto [u,v,owner]=side;
            const auto& p=m.knots[u];const auto& q=m.knots[v];
            const auto other=edges.find({v,u});
            if(other!=edges.end()){
                if(!m.regions[owner].inside)continue;
                const auto edge=m.curves.size();
                charge_record(10);
                m.curves.push_back({Type::Segment,Address{u,v}});
                cell.arcs.push_back(edge);
                cell.lower.emplace(edge,owner);
                attach(other->second.region,edge,-1);
                attach(owner,edge,1);
                continue;
            }
            const bool vertical=p.r.base==q.r.base;
            const int axis=vertical?0:2;
            const Id knot=vertical?i+(p.r.base==cut.radius[i+1]):k+(p.z.base==cut.levels[k+1]);
            const auto [it,added]=wall_curves.emplace(Address{std::min(u,v),std::max(u,v)},m.curves.size());
            const auto edge=it->second;
            if(added){
                charge_record(14);
                const bool forward=vertical?p.z.base<q.z.base:p.r.base<q.r.base;
                m.curves.push_back({vertical?Type::Vertical:Type::Horizontal,
                    forward?Address{u,v}:Address{v,u},vertical&&p.axis()});
                cut.walls[{Id(axis),knot,vertical?k:i}].push_back(edge);
            }else if(m.regions[owner].inside!=m.regions.at(first_use.at(edge)[0]).inside){
                // A zero trace coincides with a shared host wall. Give it
                // the negative boundary traversal before sector publication.
                auto& wall=m.curves[edge];
                wall.kind=Type::Segment;
                wall.endpoints=m.regions[owner].inside?Address{u,v}:Address{v,u};
                const auto [r,z]=first_use.at(edge);
                auto& boundary=m.regions[r].boundary.at(z);
                boundary.direction=m.regions[r].inside?1:-1;
            }else if(p.source&&q.source){
                fail("LEVEL_SET_ZERO_REGION","a zero host wall has the same phase on both sides","cylindrical meridian");
            }
            const auto ends=*m.curves[edge].endpoints;
            attach(owner,edge,ends[0]==u?1:-1);
            if(added)first_use.emplace(edge,Address{owner,m.regions[owner].boundary.size()-1});
        }
    }
    void build(const NodalLevelSet& field){
        charge_record(12*field.values.size());
        samples.reserve(field.values.size());
        for(Id i=0;i<=cut.nr;++i)for(Id k=0;k<=cut.nz;++k){
            charge_node();
            samples.push_back(binary(field.values[cut.corner(i,k)]));
            cut.knot({{cut.radius[i]},{cut.levels[k]},samples.back()==0});
        }
        auto support=std::make_shared<NodalMeridian>();
        charge_record(samples.size());
        support->signs.reserve(samples.size());
        for(const auto& v:samples)support->signs.push_back(static_cast<signed char>(CORE::sign(v)));
        support->cells.reserve(cut.nr*cut.nz);
        for(Id i=0;i<cut.nr;++i)for(Id k=0;k<cut.nz;++k)arrange(i,k,*support);
        charge_record(witnesses.size());
        support->cuts.assign(witnesses.begin(),witnesses.end());
        m.nodal=std::move(support);
    }
};
}

std::shared_ptr<const CylindricalMeridian> build_meridian(
    CylindricalPureTopology& out,CylindricalHeightSupport& support,AnalysisWork& work){
    CylindricalMpfrEnvironment environment("cylindrical finite meridian proof");
    meridian::Cut cut(out,support,work);
    if(cut.m.profile)cut.wave(work);
    else cut.arrange();
    return cut.publish();
}

std::shared_ptr<const CylindricalMeridian> build_nodal_meridian(CylindricalPureTopology& out,
    CylindricalHeightSupport& support,const NodalLevelSet& f,AnalysisWork& work){
    meridian::Cut cut(out,support,work,true);
    meridian::NodalCut(cut).build(f);
    return cut.publish();
}

CylindricalLocation nodal_location(const CylindricalMeridian& m,std::size_t region,
    const CylindricalPointAddress& p,AnalysisWork& work){
    using namespace meridian;
    using Loc=CylindricalLocation;
    const Exact exact(work.budget.line.maximum_coefficient_bits);
    int winding=0;
    for(auto use:m.regions.at(region).boundary){
        if(meridian_curve_location(m,use.curve,p,work)!=Loc::Outside)return Loc::Boundary;
        const auto ends=*m.curves[use.curve].endpoints;
        const auto& a=m.knots[ends[0]];const auto& b=m.knots[ends[1]];
        const bool above=a.z.base>p.height();
        if(above==(b.z.base>p.height()))continue;
        // Half-open ray crossing. Sign of the determinant is exact even
        // when the XYZ query has an irrational radius.
        const auto dz=exact.add(b.z.base,-a.z.base);
        const auto dr=exact.add(b.r.base,-a.r.base);
        const auto det=exact.add(exact.mul(dr,exact.add(p.height(),-a.z.base)),exact.mul(dz,a.r.base));
        if(quadratic_sign(det,-dz,p.radius_squared,exact)==(above?-1:1))
            winding+=above?-use.direction:use.direction;
    }
    return winding?Loc::Interior:Loc::Outside;
}

int meridian_radius_order(const Rational& square,const MeridianLevel& level,AnalysisWork& work){
    if(level.event){
        const auto& root=*level.event;
        const auto exact=height_arithmetic::Exact(work.budget.line.maximum_coefficient_bits);
        charge_comparison();charge_comparison();
        if(square<exact.mul(root.low,root.low))return -1;
        if(square>exact.mul(root.high,root.high))return 1;
        fail("CYLINDRICAL_HEIGHT_WAVE_UNRESOLVED","radius cannot be separated from an inverse-cosine cap",meridian::where);
    }
    return meridian::radial_order(square,level,height_arithmetic::Exact(work.budget.line.maximum_coefficient_bits));
}
int meridian_height_order(const Rational& z,const MeridianLevel& level,AnalysisWork& work){
    if(level.event){
        charge_comparison();charge_comparison();
        if(z<level.event->low)return -1;
        if(z>level.event->high)return 1;
        fail("CYLINDRICAL_HEIGHT_WAVE_UNRESOLVED","height cannot be separated from a trigonometric vertex",meridian::where);
    }
    return -meridian::compare(level,z,height_arithmetic::Exact(work.budget.line.maximum_coefficient_bits));
}

CylindricalLocation meridian_curve_location(const CylindricalMeridian& m,std::size_t row,
    const CylindricalPointAddress& p,AnalysisWork& work){
    using namespace meridian;
    using Loc=CylindricalLocation;
    const Exact exact(work.budget.line.maximum_coefficient_bits);
    const auto& curve=m.curves.at(row);
    charge_node();
    if(m.nodal){
        const auto& ends=*curve.endpoints;
        const auto& a=m.knots[ends[0]];const auto& b=m.knots[ends[1]];
        const auto dr=exact.add(b.r.base,-a.r.base),dz=exact.add(b.z.base,-a.z.base);
        const auto cross=exact.add(exact.mul(dr,exact.add(p.height(),-a.z.base)),exact.mul(dz,a.r.base));
        if(quadratic_sign(cross,-dz,p.radius_squared,exact))return Loc::Outside;
        const auto from=dz!=0?CORE::sign(exact.add(p.height(),-a.z.base)):radial_order(p.radius_squared,a.r,exact);
        const auto to=dz!=0?CORE::sign(exact.add(p.height(),-b.z.base)):radial_order(p.radius_squared,b.r,exact);
        return from==0||to==0?Loc::Boundary:from==to?Loc::Outside:Loc::Interior;
    }
    if(m.profile){
        const auto& ends=*curve.endpoints;
        const auto& a=m.knots[ends[0]];const auto& b=m.knots[ends[1]];
        const auto ra=meridian_radius_order(p.radius_squared,a.r,work),rb=meridian_radius_order(p.radius_squared,b.r,work);
        if(curve.kind==Type::Wave){
            if(ra<0||rb>0||cylindrical_height_sign(*m.source_law,p,work)!=Sign::Zero)return Loc::Outside;
            return !ra||!rb?Loc::Boundary:Loc::Interior;
        }
        const auto za=meridian_height_order(p.height(),a.z,work),zb=meridian_height_order(p.height(),b.z,work);
        if(curve.kind==Type::Vertical?(ra||za<0||zb>0):(za||ra<0||rb>0))return Loc::Outside;
        return (ra==0&&za==0)||(rb==0&&zb==0)?Loc::Boundary:Loc::Interior;
    }
    if(curve.kind==Type::Arc){
        if(material_sign(m,p,exact)!=0)return Loc::Outside;
        if(!curve.endpoints)return Loc::Interior;
    }
    const auto& ends=*curve.endpoints;
    const auto& a=m.knots[ends[0]];const auto& b=m.knots[ends[1]];
    if(on(a,p,exact)||on(b,p,exact))return Loc::Boundary;
    if(curve.kind==Type::Arc){
        const auto start_before=before(m,a,b,exact);
        const bool upper=p.height()>=m.height_center;
        const auto after=[&](const Point& v){
            const bool high=compare(v.z,m.height_center,exact)>=0;
            if(upper!=high)return high;
            const auto cmp=radial_order(p.radius_squared,v.r,exact);
            return upper?cmp<0:cmp>0;
        };
        const bool hit=start_before?(after(a)&&!after(b)):(after(a)||!after(b));
        return hit?Loc::Interior:Loc::Outside;
    }
    const bool hit=curve.kind==Type::Vertical?
        radial_order(p.radius_squared,a.r,exact)==0&&compare(a.z,p.height(),exact)<0&&compare(b.z,p.height(),exact)>0:
        compare(a.z,p.height(),exact)==0&&radial_order(p.radius_squared,a.r,exact)>0&&radial_order(p.radius_squared,b.r,exact)<0;
    return hit?Loc::Interior:Loc::Outside;
}
bool meridian_region_contains(const CylindricalMeridian& m,std::size_t row,const CylindricalPointAddress& point,AnalysisWork& work){
    using namespace meridian;
    const Exact exact(work.budget.line.maximum_coefficient_bits);
    if(m.nodal)return nodal_location(m,row,point,work)!=CylindricalLocation::Outside;
    const auto& region=m.regions.at(row);
    if(m.profile){
        const auto sign=cylindrical_height_sign(*m.source_law,point,work);
        if(sign!=Sign::Zero&&(sign==Sign::Negative)!=(region.inside==(m.orientation>0)))return false;
        return std::any_of(region.slices.begin(),region.slices.end(),[&](const auto& slice){
            charge_node();return meridian_radius_order(point.radius_squared,slice.low,work)>=0&&
                meridian_radius_order(point.radius_squared,slice.high,work)<=0;
        });
    }
    const auto sign=material_sign(m,point,exact);
    if(region.inside)return sign<=0;
    if(sign<0)return false;
    // Select the actual connected exterior chamber. On a zero contact
    // both incident exterior closures can have a genuine occurrence.
    if(!sign)for(auto use:region.boundary){
        charge_node();
        if(meridian_curve_location(m,use.curve,point,work)!=CylindricalLocation::Outside)return true;
    }
    if(!sign)return false;
    const auto x=radial_order(point.radius_squared,{cylindrical_rational_value(m.radius_center)},exact);
    const auto y=CORE::sign(point.height()-m.height_center);
    for(Id q=0;q<4;++q){
        charge_comparison();
        if(region.corners[q]&&(x==0||(x>0)==bool(q%2))&&(y==0||(y>0)==bool(q/2)))return true;
    }
    return false;
}
}

// 2026-12-27 14:18 +0800 | Kunpeng Zhong | create (Codex-assisted)
