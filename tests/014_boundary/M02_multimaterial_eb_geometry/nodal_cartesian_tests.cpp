// SPDX-License-Identifier: GPL-3.0-only
#include "moment_cases.hpp"
#include <algoplasma/geometry/level_set.hpp>
#include <algoplasma/geometry/topology_resources.hpp>
#include <limits>

namespace {
using namespace moment_cases;
template<class Sample>
NodalLevelSet field(const MaterialTopologyRequest& r,Sample sample){
    NodalLevelSet f;
    f.grid_id=r.grid.id;
    f.grid_version=r.grid.version;
    f.geometry_version=r.geometry_version;
    f.negative={"low"};f.positive={"high"};
    f.tags={{"coating"}};
    for(auto& x:r.grid.edges[0])for(auto& y:r.grid.edges[1])for(auto& z:r.grid.edges[2])
        f.values.push_back(sample(std::stod(x),std::stod(y),std::stod(z)));
    return f;
}

struct Sums {
    double volume=0,area=0,x=0,xx=0;
    std::array<double,3> normal{};
};

Sums verify(const MaterialConnectivity& graph){
    const auto moments=take(prepare_moments(graph));
    Sums s;
    const auto& grid=graph.grid();
    std::size_t bodies=0,faces=0,uses=0;
    for(std::size_t i=1;i<grid.edges[0].size();++i)
    for(std::size_t j=1;j<grid.edges[1].size();++j)
    for(std::size_t k=1;k<grid.edges[2].size();++k){
        const std::array<std::size_t,3> knot{i,j,k};
        auto p=grid.first_cell;
        double expected=1;
        for(int a=0;a<3;++a){
            p[a]+=knot[a]-1;
            expected*=std::stod(grid.edges[a][knot[a]])-std::stod(grid.edges[a][knot[a]-1]);
        }
        const auto cells=graph.fragments_at(p);
        double total=0;
        for(std::size_t l=0;l<cells.size();++l){
            ++bodies;
            const auto id=cells[l].address;
            const auto row=take(moments.volume(id));
            const auto measure=take(row.at({}));
            expect(measure>0,"empty volume component");
            total+=measure;
            if(cells[l].material.value=="low"){
                s.volume+=measure;s.x+=first(row,0);s.xx+=second(row,0);
            }
            // Check every local closure, even for several pieces of one material.
            std::array<double,3> net{};
            double flux=0;
            graph.for_each_incident(id,[&](const auto& face,unsigned side){
                ++uses;
                const auto m=take(moments.face(face.key));
                const auto n=take(m.normal({}));
                for(int a=0;a<3;++a)net[a]+=(side?-1:1)*n[a];
                flux+=(side?-1:1)*normal_xx(m);
            });
            for(auto value:net)near(value,0);
            near(flux,measure);
        }
        near(total,expected);
    }
    graph.for_each_face([&](const ConnectivityFace& face){
        ++faces;
        const auto row=take(moments.face(face.key));
        expect(take(row.area({}))>0,"zero-area face");
        if(face.role!=g::FaceRole::MaterialInterface)return;
        expect(face.source&&face.source->value=="phi"&&face.surface_tags.at(0).value=="coating","provenance");
        s.area+=take(row.area({}));
        const auto n=take(row.normal({}));
        for(int a=0;a<3;++a)s.normal[a]+=n[a];
        for(int a=0;a<2;++a){
            const auto id=face.sides[a].value();
            expect(graph.fragments_at(id.cell)[id.local].material.value==(a?"high":"low"),"swapped owners");
        }
    });
    const auto& stats=graph.statistics();
    expect(bodies==stats.fragments&&uses==stats.incidences&&faces==stats.faces,"incorrect graph counts");
    return s;
}

void masks(){
    auto r=cube();
    for(int mask=0;mask<256;++mask){
        auto f=field(r,[&](int x,int y,int z){return mask&(1<<(4*x+2*y+z))?-1.:1.;});
        const auto graph=take(build_material_topology(f,r,ConnectivityOnly{}));
        // For equal +/- magnitudes, the sum of the k negative barycentric
        // coordinates on a uniform simplex has the Beta(k,4-k) law.
        const double fraction[]={0,.125,.5,.875,1};
        double expected=0;
        for(unsigned i:{1u,2u,4u})for(unsigned j:{1u,2u,4u})if(i!=j){
            int negatives=0;
            for(auto v:{0u,i,i+j,7u})negatives+=f.values[v]<0;
            expected+=fraction[negatives]/6;
        }
        f.values.clear();
        near(verify(graph).volume,expected);
        NormalQueryRequest request;
        request.budget=r.budget;
        const auto at=take(graph.locate({},{Coordinates::XYZ,{"1/2","1/2","1/2"}},request));
        if((mask&1)!=((mask>>7)&1)){
            expect(at.fragments.size()==2&&!at.faces.empty(),"missing central interface");
            for(const auto& hit:at.faces)
                expect(hit.source&&!hit.reference_normals.empty(),"missing one-sided normal");
        }else expect(at.fragments.size()==1&&at.faces.empty(),"spurious central interface");
    }
}
void zero_patterns(){
    const auto r=cube();
    unsigned passed=0,refused=0;
    for(unsigned code=0;code<6561;++code){
        auto work=code;
        auto f=field(r,[&](int,int,int){
            const auto digit=work%3;
            work/=3;
            return static_cast<int>(digit)-1.;
        });
        bool invalid=false;
        double low=0;
        for(unsigned i:{1u,2u,4u})for(unsigned j:{1u,2u,4u})if(i!=j){
            const auto& v=f.values;
            const auto k=7u-i-j;
            // The two internal facets of this chain omit either the
            // first or second intermediate vertex. Opposite witnesses
            // lie in the two tetrahedra incident on the facet.
            if(v[0]==0&&v[7]==0){
                if(v[i+j]==0&&v[i]*v[j]>=0)invalid=true;
                if(v[i]==0&&v[i+j]*v[i+k]>=0)invalid=true;
            }
            int neg=0,pos=0;
            for(auto t:{0u,i,i+j,7u}){neg+=v[t]<0;pos+=v[t]>0;}
            // Zero barycentric weights drop out of the sign test.
            // The remaining normalized weights are still uniform.
            const auto mass=!neg?0.:!pos?1.:neg==pos?.5:
                neg==1?std::ldexp(1.,-pos):1-std::ldexp(1.,-neg);
            low+=mass/6;
        }
        const auto graph=build_material_topology(f,r,ConnectivityOnly{});
        if(invalid){
            ++refused;
            expect(!graph&&graph.diagnostics.at(0).code=="LEVEL_SET_ZERO_REGION","ambiguous zero set");
        }else{
            ++passed;
            if(!graph)throw std::runtime_error("unexpected pattern rejection "+std::to_string(code));
            near(verify(*graph.value).volume,low);
        }
    }
    std::cout<<"ternary patterns "<<passed<<" accepted, "<<refused<<" underdetermined\n";
}

void planes(){
    auto r=cube();
    const auto diagonal=field(r,[](double x,double y,double){return x-y;});
    const auto graph=take(build_material_topology(diagonal,r,ConnectivityOnly{}));
    const auto d=verify(graph);
    near(d.volume,.5);near(d.area,std::sqrt(2.));
    near(d.normal[0],1);near(d.normal[1],-1);
    auto at=take(graph.locate({},{Coordinates::XYZ,{"1/2","1/2","1/2"}}));
    expect(at.fragments.size()==2&&at.faces.size()==1&&at.faces[0].reference_normals.size()==1,
           "internal simplex facet counted twice");
    r.grid.edges[0]={"0",".25","1"};r.grid.edges[1]={"0",".125",".75","1"};
    r.grid.edges[2]={"0",".5","1"};
    r.grid.first_cell={-2,3,-1};
    r=take(make_topology_request(r.grid,"step","v",TopologyRoute::Connectivity));
    const auto aligned=field(r,[](double x,double,double){return .25-x;});
    const auto wall=take(build_material_topology(aligned,r,ConnectivityOnly{}));
    const auto a=verify(wall);
    near(a.volume,.75);near(a.area,1);near(a.normal[0],-1);
    near(a.x,(1-.25*.25)/2);near(a.xx,(1-.25*.25*.25)/3);
    for(int i:{-2,-1}){
        auto hit=take(wall.locate({i,4,0},{Coordinates::XYZ,{"1/4","1/2","3/4"}}));
        expect(hit.fragments.size()==1&&hit.faces.size()==1&&hit.faces[0].source,"aligned wall");
    }
    const auto plane=field(r,[](double x,double y,double z){return z-.5-.125*x+.25*y;});
    const auto p=verify(take(build_material_topology(plane,r,ConnectivityOnly{})));
    near(p.volume,.4375);near(p.area,std::sqrt(1+.125*.125+.25*.25));
    near(p.normal[0],-.125);near(p.normal[1],.25);near(p.normal[2],1);
    near(p.x,.375/2+.125/3);near(p.xx,.375/3+.125/4);
}

void split_wall(){
    auto r=cube();
    r.grid.edges[0]={"0","1","2"};
    auto f=field(r,[](double,double,double){return 1;});
    for(int cut:{0,1}){
        // The diagonal of the common x=1 wall has a zero trace. Each
        // strict half is an independent opening between the same bodies.
        f.values={cut?-1.:1.,1,1,1, 0,1,1,0, 1,1,1,1};
        const auto graph=take(build_material_topology(f,r,ConnectivityOnly{}));
        verify(graph);
        const auto moments=take(prepare_moments(graph));
        unsigned channels=0;
        graph.for_each_face([&](const auto& face){
            if(face.role!=g::FaceRole::OrdinaryChannel)return;
            ++channels;
            near(take(take(moments.face(face.key)).area({})),.5);
        });
        expect(channels==2,"zero trace silently merged two openings");
        const auto hit=take(graph.locate({1,0,0},{Coordinates::XYZ,{"1","1/2","1/2"}}));
        expect(hit.faces.size()==2,"both closures meet at the diagonal");
    }
}

void guards(){
    const auto r=cube();
    const auto input=field(r,[](double x,double,double){return x-.125;});
    const auto graph=take(build_material_topology(input,r,ConnectivityOnly{}));
    MomentRequest query;
    query.maximum_points=take(prepare_moments(graph,query)).report().mapping_points;
    const auto required=query.maximum_points;
    take(prepare_moments(graph,query));
    --query.maximum_points;
    const auto shortfall=prepare_moments(graph,query);
    expect(!shortfall&&shortfall.diagnostics.front().code=="MOMENT_BUDGET"&&
        shortfall.diagnostics.front().message.find("requires "+std::to_string(required)+" points")!=std::string::npos,
        "nodal map work must be known before integrating the first triangle");
    const auto refuse=[](const auto& f,const auto& req,const std::string& code){
        auto result=build_material_topology(f,req,ConnectivityOnly{});
        expect(!result&&!result.value&&result.diagnostics.at(0).code==code,"missing "+code);
    };
    auto f=input;f.grid_version="old";refuse(f,r,"LEVEL_SET_VERSION");
    f=input;f.values.pop_back();refuse(f,r,"LEVEL_SET_SHAPE");
    f=input;f.values[2]=std::numeric_limits<double>::quiet_NaN();refuse(f,r,"LEVEL_SET_SAMPLE");
    f=input;f.positive=f.negative;refuse(f,r,"LEVEL_SET_LABEL");
    f=input;f.values.assign(8,0);refuse(f,r,"LEVEL_SET_ZERO_REGION");
    f=field(r,[](double x,double y,double){return std::abs(x-y);});
    refuse(f,r,"LEVEL_SET_ZERO_REGION");
    auto cap=r;cap.limits.maximum_fragments=1;refuse(input,cap,"TOPOLOGY_FRAGMENT_BUDGET");
    cap=r;cap.limits.maximum_pieces=0;refuse(input,cap,"TOPOLOGY_PIECE_BUDGET");
    cap=r;cap.limits.maximum_source_bindings=0;refuse(input,cap,"TOPOLOGY_SOURCE_BUDGET");
    cap=r;cap.limits.maximum_relations=1;refuse(input,cap,"TOPOLOGY_RELATION_BUDGET");
    cap=r;cap.budget.maximum_records=1;
    expect(!build_material_topology(input,cap,ConnectivityOnly{}),"record cap ignored");
}
}
int main()try{
    masks();zero_patterns();planes();split_wall();guards();
    std::cout<<"nodal Cartesian closures, moments and guards passed\n";
    return 0;
}catch(const std::exception& e){
    std::cerr<<e.what()<<'\n';return 1;
}

// 2026-12-26 21:41 +0800 | Kunpeng Zhong | create (Codex-assisted)
