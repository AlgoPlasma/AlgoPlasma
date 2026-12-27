// SPDX-License-Identifier: GPL-3.0-only
#include "moment_cases.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <set>
#include <vector>

namespace {
using namespace moment_cases;
using Role=g::FaceRole;
using Stack=PreparedHierarchy<CylindricalMLHierarchy>;
constexpr double tolerance=5e-11;
double worst=0;
void verify(double value,double expected,double scale){
    near(value,expected,scale,tolerance);
    worst=std::max(worst,std::abs(value-expected)/scale);
}

// Three shells around the axis. Below z=2, the two end bands are
// disjoint walls. Above the outlet all three radial bands communicate.
const std::array<double,4> radius{0,.25,.75,1};
Stack make_stack(){
    const auto f=definition("(max(abs(z-1),abs(r/.25))-1)*(1-max(abs(z-1),abs((r-1)/.25)))",
                            Coordinates::RPhiZ);
    const std::vector<std::string> r{"0",".25",".75","1"},z0{"1","2","3"},
        z1{"1","1.5","2","2.5","3"},z2{"1","1.25","1.5","1.75","2","2.25","2.5","2.75","3"};
    const std::vector<CylindricalGridView> grids{
        {"coarse","0",{0,0},r,z0,FullTurnUniformSectors{4}},
        {"middle","1",{1,0},r,z1,FullTurnUniformSectors{8}},
        {"fine","2",{2,0},r,z2,FullTurnUniformSectors{16}}};
    std::vector<FineCellPresence> middle,fine;
    for(int i=0;i<3;++i)for(int j=0;j<16;++j)for(int k=0;k<2;++k){
        if(j<8)middle.push_back({{i,j,k},true});
        fine.push_back({{i,j,2+k},true});
    }
    const std::vector<CylindricalMLCoverageView> coverage{{{1,2,2},middle},{{1,2,2},fine}};
    auto request=MomentRequest{};
    request.rz=MomentDegrees{};
    const auto graph=take(build_ml_material_topology(f,grids,coverage,options()));
    return take(prepare_moments(graph,request));
}

// Manufactured field F = k (2x,3y,w), w=z-1, k=1+x/8-y/4+w/2.
// Re-expand both affine factors at the centre of this finite face.
// Angular channels carry nonzero flux since the x and y rates differ.
// In RZ use k=1+r/8+w/2 and F=k (2r,0,w), with cylindrical divergence.
template<std::size_t N>double flux(const FaceMoments<N>& m){
    auto c=m.center();c[N-1]-=1;
    constexpr std::array<unsigned,3> axes=N==3?std::array<unsigned,3>{0,1,2}:
                                                std::array<unsigned,3>{0,2,0};
    const std::array<double,3> alpha{2,3,1},beta{.125,-.25,.5};
    double k=1,out=0;
    for(std::size_t j=0;j<N;++j)k+=beta[axes[j]]*c[j];
    const auto n=take(m.normal({}));
    for(std::size_t i=0;i<N;++i){
        const auto axis=axes[i];
        std::array<unsigned,N> p{};
        p[i]=1;
        double part=k*(c[i]*n[axis]+take(m.normal(p))[axis]);
        for(std::size_t j=0;j<N;++j){
            std::array<unsigned,N> q{};
            q[j]=1;
            const double linear=take(m.normal(q))[axis];
            ++q[i];
            part+=beta[axes[j]]*(c[i]*linear+take(m.normal(q))[axis]);
        }
        out+=alpha[axis]*part;
    }
    return out;
}

// Independent sector integrals. Physical measure is r dr dphi dz.
struct Integral {
    double volume=0,x=0,y=0,r=0,w=0,square=0;
    void add(double a,double b,double phi,double end,double c,double d){
        const auto width=end-phi,height=d-c;
        const auto area=(b*b-a*a)*width/2,radial=(b*b*b-a*a*a)/3;
        volume+=area*height;
        x+=radial*height*(std::sin(end)-std::sin(phi));
        y+=radial*height*(std::cos(phi)-std::cos(end));
        r+=radial*height*width;
        w+=area*height*(c+d)/2;
        square+=area*height*((a*a+b*b)/2+(c*c+c*d+d*d)/3);
    }
    double divergence()const{return 6*volume+x-2.25*y+3.5*w;}
    double cylindrical_divergence()const{return 5*volume+.875*r+3*w;}
    double average()const{return 1+(.125*x-.25*y+.5*w+square)/volume;}
};

Integral sector(const HierarchyCellRecord& cell){
    const auto& index=cell.key.index;
    const auto i=index[0],j=index[1],k=index[2];
    const double dz=std::ldexp(1.,-int(cell.key.layer.ml)),da=pi*dz/2;
    Integral result;
    result.add(radius.at(i),radius.at(i+1),j*da,(j+1)*da,k*dz,(k+1)*dz);
    return result;
}

template<std::size_t N>double shifted(const VolumeMoments<N>& row,unsigned i,double origin,unsigned degree){
    std::array<unsigned,N> p{};
    const double c=row.center()[i]-origin;
    p[i]=1;
    const auto first=take(row.at(p))+c*take(row.at({}));
    if(degree==1)return first;
    p[i]=2;
    return take(row.at(p))+2*c*first-c*c*take(row.at({}));
}

// Return the integral of the scalar 1+x/8-y/4+w/2+r^2+w^2 from its cell average.
double volume(const LayerMoments& table,HierarchyFragmentId id,const Integral& ref){
    const auto xyz=take(table.volume(id));
    const auto rz=take(table.rz_volume(id));
    const auto v=take(xyz.at({}));
    verify(v,ref.volume,ref.volume);
    verify(take(rz.at({})),ref.volume,ref.volume);
    const auto x=shifted(xyz,0,0,1),y=shifted(xyz,1,0,1),w=shifted(xyz,2,1,1);
    verify(x,ref.x,v);verify(y,ref.y,v);verify(w,ref.w,2*v);
    verify(shifted(rz,0,0,1),ref.r,v);
    verify(shifted(rz,1,1,1),ref.w,2*v);
    const auto q=shifted(xyz,0,0,2)+shifted(xyz,1,0,2)+shifted(xyz,2,1,2);
    verify(q,ref.square,5*v);
    verify(shifted(rz,0,0,2)+shifted(rz,1,1,2),ref.square,5*v);
    const auto average=1+(.125*x-.25*y+.5*w+q)/v;
    verify(average,ref.average(),ref.average());
    return v*average;
}

struct Balance {
    std::vector<double> net,rz,formal,active;
    explicit Balance(const HierarchyLevel& layer)
        :net(layer.fragments().size()),rz(net.size()),formal(net.size()),active(net.size()){}
    void add(const HierarchyLevel& level,HierarchyFragmentId id,int sigma,double value,double radial){
        expect(level.fragment(id)&&(sigma==1||sigma==-1),"invalid signed incidence");
        net.at(id.ordinal())+=sigma*value;
        rz.at(id.ordinal())+=sigma*radial;
    }
    void check(HierarchyFragmentId id,const Integral& ref)const{
        verify(net.at(id.ordinal()),ref.divergence(),10*ref.volume);
        verify(rz.at(id.ordinal()),ref.cylindrical_divergence(),10*ref.volume);
    }
};

// The active traversal keeps the direct rows of each host and replaces
// their artificial window caps by the common pieces published by ML.
struct Count {
    unsigned openings=0,walls=0,exterior=0;
};
void assemble_native(const LayerMoments& data,Balance& sum,Count* active=nullptr){
    const auto& layer=data.topology();
    for(std::size_t i=0;i<layer.faces().size();++i){
        const auto& face=layer.faces()[i];
        if(active&&face.ml_interface){
            // Formal patches can be aggregates. They supply a separate
            // restriction witness, with no contribution to the active sum.
            for(const auto& side:face.sides)if(side.fragment&&side.layer&&side.layer->ml==layer.layer().ml){
                const auto& owner=*take(layer.fragment(*side.fragment));
                if(!layer.cells()[owner.cell].covered)
                    sum.formal.at(owner.id.ordinal())+=side.sigma*flux(take(data.face(i)));
            }
            continue;
        }
        std::size_t direct=0,uses=0;
        for(const auto& end:face.sides)if(end.fragment){
            ++uses;
            const auto body=take(layer.fragment(*end.fragment));
            if(!layer.cells().at(body->cell).covered)++direct;
        }
        if(active&&!direct)continue;
        expect(!active||direct==uses,"active and inherited ends on an unmarked face");
        if(face.role==Role::PhysicalExterior)expect(uses==1,"invalid host exterior");
        else expect(uses==2&&face.sides[0].sigma==-face.sides[1].sigma,"unpaired internal face");
        if(active){
            if(face.role==Role::OrdinaryChannel)++active->openings;
            else if(face.role==Role::MaterialInterface)++active->walls;
            else ++active->exterior;
        }
        const double value=flux(take(data.face(i))),radial=flux(take(data.rz_face(i)));
        for(const auto& end:face.sides)if(end.fragment)sum.add(layer,*end.fragment,end.sigma,value,radial);
    }
}

void active(const Stack& stack){
    const auto& graph=stack.topology();
    expect(graph.levels().size()==3,"ML host count");
    Count native;
    std::vector<Balance> sums;
    for(const auto& host:graph.levels()){
        sums.emplace_back(host);
        assemble_native(take(stack.level(host.layer().ml)),sums.back(),&native);
    }
    // One angular opening per leaf, two radial openings in each
    // upper sector and one internal axial opening per fine column.
    expect(native.openings==132+2*4+3*16&&native.walls==2*(8+2*16)&&native.exterior==44+3*(4+8),
           "ordinary, material or exterior face multiplicity");
    std::set<std::array<int,3>> slots;
    double opening=0,wall=0;
    for(std::size_t row=0;row<graph.interface_pieces().size();++row){
        const auto& p=graph.interface_pieces()[row];
        const auto& coarse=p.sides[0];
        const auto& fine=p.sides[1];
        const int ml=coarse.active.layer.ml;
        expect((ml==0||ml==1)&&fine.active.layer.ml==2,"wrong active ML pairing");
        const auto& ijk=fine.original.volume.scope().cell.index;
        const int i=ijk[0],j=ijk[1];
        expect(i>=0&&i<3&&j>=0&&j<16&&ijk[2]==(ml==0?3:2)&&slots.insert({ml,i,j}).second,
               "duplicate or wrong physical window tile");
        const auto& address=coarse.original.volume.scope().cell.index;
        expect(address[0]==i&&address[1]==j/(ml==0?4:2)&&address[2]==(ml==0?1:0),
               "wrong active donor on coarse side");
        const bool eb=ml==0&&i!=1;
        expect(p.role==(eb?Role::MaterialInterface:Role::OrdinaryChannel),"wrong physical join role");
        const auto xyz=take(stack.interface_piece(row));
        const auto rz=take(stack.rz_interface_piece(row));
        // The wall source decreases at z=2 in both end bands. Ordinary
        // openings retain the increasing grid direction.
        const int reference=eb?-1:1;
        verify(take(xyz.normal({}))[2],reference*take(xyz.area({})),take(xyz.area({})));
        verify(take(rz.normal({}))[2],reference*take(rz.area({})),take(rz.area({})));
        const double value=flux(xyz),radial=flux(rz);
        const auto trace=take(graph.intermediate_sources(row));
        expect(trace.size()==(ml==0?1u:0u),"wrong skip provenance");
        if(!trace.empty()){
            const auto& inherited=trace[0].inherited;
            const auto& mid=graph.levels()[1];
            const auto& cell=mid.cells().at(take(mid.fragment(inherited.fragment))->cell);
            expect(inherited.layer.ml==1&&cell.covered&&cell.key.index==ConnectivityIndex{i,j/2,1},
                   "wrong intermediate donor");
        }
        const double w=ml==0?1:.5;
        Integral cap;
        cap.add(radius[i],radius[i+1],j*pi/8,(j+1)*pi/8,0,1);
        verify(take(xyz.area({})),cap.volume,cap.volume);
        verify(take(rz.area({})),cap.volume,cap.volume);
        verify(take(xyz.area({1,0,0}))+xyz.center()[0]*cap.volume,cap.x,cap.volume);
        verify(take(xyz.area({0,1,0}))+xyz.center()[1]*cap.volume,cap.y,cap.volume);
        verify(take(rz.area({1,0}))+rz.center()[0]*cap.volume,cap.r,cap.volume);
        (eb?wall:opening)+=take(xyz.area({}));
        for(unsigned s=0;s<2;++s){
            const auto& side=p.sides[s];
            const auto& end=side.active;
            const auto& host=graph.levels().at(end.layer.ml);
            const auto& body=*take(host.fragment(end.fragment));
            const auto& donor=*take(graph.active_source(end.layer.ml));
            const auto& use=*take(donor.incidence(side.original.occurrence));
            const auto& leaf=host.cells().at(body.cell);
            expect(!leaf.covered&&leaf.key==side.original.volume.scope().cell&&
                   use.fragment==side.original.fragment&&use.face==side.original.original_face&&
                   body.roots.size()==1&&body.roots.front().fragment==use.fragment,
                   "inactive or unrelated ML endpoint");
            expect(take(graph.opposite(row,end.fragment)).fragment==p.sides[1-s].active.fragment,
                   "incorrect opposite active endpoint");
            const int outward=(ml==0?-1:1)*(s==0?1:-1);
            const int sigma=side.original.sigma;
            expect(side.original.donor_grid_sigma==outward&&sigma==outward*reference,
                   "wrong donor or reference direction");
            verify(sigma*take(xyz.normal({}))[2],outward*cap.volume,cap.volume);
            verify(sigma*take(rz.normal({}))[2],outward*cap.volume,cap.volume);
            const double truth=outward*w*((1+w/2)*cap.volume+cap.x/8-cap.y/4);
            verify(sigma*value,truth,2*cap.volume);
            auto& owner=sums[end.layer.ml];
            verify(sigma*radial,outward*w*((1+w/2)*cap.volume+cap.r/8),2*cap.volume);
            owner.add(host,end.fragment,sigma,value,radial);
            owner.active.at(end.fragment.ordinal())+=sigma*value;
        }
    }
    expect(slots.size()==96,"incomplete active contact tiling");
    verify(opening,1.5*pi,2*pi);verify(wall,.5*pi,pi);
    unsigned leaves=0;
    double total=0;
    for(const auto& host:graph.levels()){
        const auto level=take(stack.level(host.layer().ml));
        for(const auto& body:host.fragments()){
            const auto& cell=host.cells().at(body.cell);
            if(cell.covered)continue;
            const auto ref=sector(cell);
            const bool low=!host.layer().ml||cell.key.index[0]==1;
            expect(body.material.value==(low?"low":"high"),"wrong physical band label");
            total+=volume(level,body.id,ref);
            const auto& result=sums[host.layer().ml];
            const auto index=body.id.ordinal();
            result.check(body.id,ref);
            verify(result.active.at(index),result.formal.at(index),ref.volume*std::ldexp(2.,host.layer().ml));
            ++leaves;
        }
    }
    expect(leaves==132,"wrong active inventory");
    Integral domain;domain.add(0,1,0,2*pi,0,2);
    verify(total,domain.volume*domain.average(),domain.volume*domain.average());
}

// Restrict averages by physical volume. The source cells need not have
// equal width or coincident expansion centres.
double scalar_mass(const LayerMoments& data,HierarchyFragmentId id){
    const auto xyz=take(data.volume(id));
    const auto w=shifted(xyz,2,1,1),v=take(xyz.at({}));
    double result=v+shifted(xyz,0,0,1)/8-shifted(xyz,1,0,1)/4+w/2;
    for(int i=0;i<3;++i)result+=shifted(xyz,i,i==2?1:0,2);
    return result;
}

void restrict_cells(const LayerMoments& child,const LayerMoments& parent){
    const auto& from=child.topology();
    const auto& to=parent.topology();
    expect(to.source()&&to.source()->identity_key()==from.identity_key(),"wrong immediate layer");
    std::vector<int> times(from.fragments().size());
    for(const auto& part:to.fragments()){
        if(part.children.empty()){
            expect(!to.layer().mg&&!to.cells().at(part.cell).covered,"missing children");
            continue;
        }
        double sum=0;
        for(const auto& item:part.children){
            const auto& row=*take(from.fragment(item.fragment));
            expect(item.layer.ml==from.layer().ml&&item.layer.mg==from.layer().mg&&row.material==part.material,
                   "stale child or cross-material restriction");
            ++times.at(row.id.ordinal());
            sum+=scalar_mass(child,row.id);
        }
        verify(scalar_mass(parent,part.id),sum,sum);
    }
    expect(std::all_of(times.begin(),times.end(),[](int n){return n==1;}),"child covered more or less than once");
}

// Each MG operation partitions the preceding face table into surviving
// and internalized openings. A retained patch may be one of many sharing
// the same two coarse owners.
void restrict_faces(const LayerMoments& child,const LayerMoments& parent){
    const auto& source=child.topology();
    const auto& target=parent.topology();
    std::vector<int> used(source.faces().size());
    std::vector<HierarchyFragmentId> owners(source.fragments().size());
    for(const auto& body:target.fragments())for(const auto& address:body.children)
        owners.at(address.fragment.ordinal())=body.id;
    for(const auto i:target.internalized_source_faces()){
        const auto& face=source.faces().at(i);
        expect(face.role==Role::OrdinaryChannel&&face.sides[0].fragment&&face.sides[1].fragment&&
               face.sides[0].sigma==-face.sides[1].sigma,"removed a non-channel");
        const auto left=owners.at(face.sides[0].fragment->ordinal());
        const auto right=owners.at(face.sides[1].fragment->ordinal());
        expect(left==right,"eliminated channel still connects different parents");
        ++used.at(i);
    }
    for(std::size_t j=0;j<target.faces().size();++j){
        const auto& f=target.faces()[j];
        const auto atoms=take(target.immediate_face_sources(j));
        expect(atoms.size()==1&&f.source_face&&atoms[0].face_row==*f.source_face,
               "missing adjacent MG support");
        const auto& link=atoms[0];
        const auto& before=source.faces().at(link.face_row);
        expect(f.role==before.role&&f.original_face==before.original_face&&std::abs(link.source_to_face_sign)==1,
               "changed support provenance");
        for(const auto& side:before.sides)if(side.fragment){
            const auto id=owners.at(side.fragment->ordinal());
            const auto sigma=side.sigma*link.source_to_face_sign;
            expect(std::any_of(f.sides.begin(),f.sides.end(),[&](const auto& end){
                return end.fragment==id&&end.sigma==sigma;
            }),"retained support went to the wrong parent or sign");
        }
        ++used.at(link.face_row);
        const auto fine=take(child.face(link.face_row)),coarse=take(parent.face(j));
        const double area=take(fine.area({}));
        verify(take(coarse.area({})),area,area);
        verify(flux(coarse),link.source_to_face_sign*flux(fine),5*area);
    }
    expect(std::all_of(used.begin(),used.end(),[](int n){return n==1;}),"missing or repeated MG source face");
}

// Band 1 communicates with all three upper sectors. Bands 0 and 2
// below the outlet stay disconnected even after both MG steps.
Integral component(int band,int sector,int count){
    Integral ref;
    const double delta=2*pi/count,a=delta*sector,b=delta*(sector+1);
    ref.add(radius[band],radius[band+1],a,b,0,1);
    if(band==1)ref.add(0,1,a,b,1,2);
    return ref;
}

LayerMoments coarsen(const LayerMoments& previous,int n){
    const auto mg=previous.topology().layer().mg+1;
    const std::vector<std::string> radial{"0","1"},axial{"1","3"};
    const auto first=mg==1?-7:11;
    const CylindricalGridView target{"reduced",std::to_string(mg),{0,mg},radial,axial,
        FullTurnUniformSectors{static_cast<unsigned>(n)},{2,first,-4}};
    auto params=options();
    params.budget.maximum_evaluations=0;
    const std::array<std::size_t,3> ratio=mg==1?std::array<std::size_t,3>{3,2,2}:
                                                std::array<std::size_t,3>{1,2,1};
    const MGCoarseningOptions step{ratio,"physical aggregate",params.budget,params.limits};
    const auto graph=take(coarsen_material_topology(previous.topology(),target,step));
    const auto table=take(prepare_moments(previous,graph));
    expect(graph.consumption().evaluations==0&&table.report().mapping_points==0&&
           table.report().integrated_faces==0,"inherited chart was regenerated");
    restrict_cells(previous,table);
    restrict_faces(previous,table);
    Balance balance(graph);
    assemble_native(table,balance);

    expect(graph.fragments().size()==std::size_t(3*n),"wrong number of connected coarse bodies");
    std::set<std::pair<int,int>> seen;
    std::set<std::array<std::int64_t,4>> leaves;
    for(const auto& part:graph.fragments()){
        const auto& group=graph.cells().at(part.cell);
        const int j=group.key.index[1]-first;
        const bool plasma=part.material.value=="low";
        expect(j>=0&&j<n&&group.fragments.size()==3&&!part.roots.empty(),"invalid coarse sector");
        expect(plasma||part.material.value=="high","unknown MG material");
        const int band=plasma?1:part.roots.front().volume.scope().cell.index[0];
        expect(band>=0&&band<3&&(band==1)==plasma&&seen.insert({band,j}).second,"merged or duplicated wall");
        for(const auto& root:part.roots){
            const auto& key=root.volume.scope().cell;
            const auto ml=key.layer.ml;
            const auto& p=key.index;
            expect(ml<=2&&key.layer.mg==0,"invalid root layer");
            const int regions=4<<ml;
            expect(p[0]>=0&&p[0]<3&&p[1]>=0&&p[1]<regions&&p[1]*n/regions==j&&
                   (ml==2?(p[2]==2||p[2]==3):p[2]==(ml==0?1:0))&&
                   (ml?band==p[0]:plasma)&&leaves.insert({ml,p[0],p[1],p[2]}).second,
                   "incorrect active MG leaf");
        }
        const auto truth=component(band,j,n);
        volume(table,part.id,truth);
        balance.check(part.id,truth);
    }
    expect(leaves.size()==132,"MG root count");
    return table;
}

void exercise(const Stack& stack){
    active(stack);
    const auto top=take(stack.level(0));
    const auto middle=take(stack.level(1));
    const auto fine=take(stack.level(2));
    restrict_cells(fine,middle);
    restrict_cells(middle,top);
    const auto first=coarsen(top,2);
    const auto last=coarsen(first,1);
    expect(!prepare_moments(top,last.topology()),"MG0 skipped MG1");
}
}
int main()try{
    const auto stack=make_stack();
    exercise(stack);
    std::cout<<"ML/MG signed hierarchy, maximum scaled defect "<<worst<<'\n';
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}

// 2026-12-27 14:05 +0800 | Kunpeng Zhong | create (Codex-assisted)
