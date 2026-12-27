// SPDX-License-Identifier: GPL-3.0-only
#include "moments_detail.hpp"
#include <gmpxx.h>
#include <limits>

namespace algoplasma::geometry::implicit::detail {
namespace {
// Each field is a table of FINAL physical values. Equal one-dimensional
// factors only share indices, and the temporary factors die before G.Q.
// In particular, decimal widths can agree while the rounded-centre offsets
// differ. A single Cartesian product of all row shapes would duplicate even
// the zeroth moments whenever one high-degree entry changes.
using Factors=std::array<std::vector<Real>,9>;
using Axes=std::array<std::array<Factors,2>,3>;

void fill_axis(MomentWork& w,MomentTensor& tensor,Factors& factors,
               const std::vector<std::string>& edges,int axis,bool point,unsigned degree){
    auto& output=tensor.grid[axis][point];
    const auto n=edges.size()-1+point;
    w.charge(n*sizeof(MomentTensor::Coordinate));
    output.reserve(n);
    for(unsigned i=0;i<=degree;++i)factors[i].reserve(n);
    std::array<std::map<Real,std::size_t>,9> ids;
    std::size_t entries=0;
    for(std::size_t j=0;j<n;++j){
        w.point();
        const mpq_class low(edges[j]),high(edges[j+1-point]);
        const auto center=double(integration::number(mpq_class((low+high)/2).get_str()));
        if(!std::isfinite(center))reject("MOMENT_RANGE","nonfinite grid centre",w.location);
        const mpq_class l=low-mpq_class(center),h=high-mpq_class(center);
        mpq_class left=1,right=1;
        MomentTensor::Coordinate x{center,{}};
        for(unsigned i=0;i<=degree;++i){
            // Exact power primitive, including tiny odd terms. A grid knot
            // has point mass one in the normal direction of a wall.
            mpq_class moment;
            if(point)moment=left;
            left*=l;
            right*=h;
            if(!point)moment=(right-left)/(i+1);
            const Real f=integration::number(moment.get_str());
            if(!std::isfinite(f)||(moment!=0&&!f))
                reject("MOMENT_RANGE","Cartesian factor outside working range",w.location);
            auto [it,inserted]=ids[i].emplace(f,factors[i].size());
            if(inserted){
                w.workspace(++entries*(sizeof(Real)+6*sizeof(void*)));
                factors[i].push_back(f);
            }
            x.id[i]=it->second;
        }
        output.push_back(x);
    }
}

void prepare_regular(MomentWork& w,CartesianRows& rows,const ExactGridDescriptor& grid){
    rows.first=grid.original.first_cell;
    w.charge(sizeof(MomentTensor));
    auto table=std::make_shared<MomentTensor>();
    const auto p=*w.request.xyz;
    table->degrees=p;
    const unsigned surface=std::max(p.area,p.normal);
    Axes factors;
    std::size_t temporary=0;
    for(int d=0;d<3;++d)for(int point=0;point<2;++point){
        const unsigned degree=point?surface:std::max(p.volume,surface);
        const auto& edges=grid.exact_edges[d];
        const auto bytes=(degree+1)*(edges.size()-1+point)*sizeof(Real);
        w.charge(bytes);
        temporary+=bytes;
        fill_axis(w,*table,factors[d][point],edges,d,point,degree);
    }
    for(int axis=-1;axis<3;++axis){
        // A complete regular volume needs no recovered boundary. Only the
        // exceptional shells stored below require a private normal degree.
        const unsigned degree=axis<0?p.volume:surface;
        auto& fields=table->fields[axis+1];
        w.charge(terms(3,degree)*sizeof(MomentTensor::Column));
        fields.resize(terms(3,degree));
        powers(3,degree,[&](Power power,std::size_t j){
            auto& column=fields[j];
            const auto& a=factors[0][axis==0][power[0]];
            const auto& b=factors[1][axis==1][power[1]];
            const auto& c=factors[2][axis==2][power[2]];
            // Cardinalities are bounded by the corresponding lattice extents.
            const auto count=a.size()*b.size()*c.size();
            if(count>w.request.maximum_bytes/sizeof(double))
                reject("MOMENT_BUDGET","moment storage limit reached",w.location);
            w.charge(count*sizeof(double));
            column.stride={b.size()*c.size(),c.size(),1};
            column.values.reserve(count);
            for(Real x:a)for(Real y:b)for(Real z:c){
                const Real value=x*y*z;
                const double rounded=double(value);
                if(!std::isfinite(rounded)||(!rounded&&x&&y&&z))
                    reject("MOMENT_RANGE","regular moment outside binary64 range",w.location);
                if(value){
                    const double relative=double(std::abs((value-rounded)/value));
                    if(relative>w.request.tolerance)
                        reject("MOMENT_ACCURACY","regular rounding exceeds requested tolerance",w.location);
                    w.report.maximum_estimated_error=std::max(w.report.maximum_estimated_error,relative);
                }
                column.values.push_back(rounded);
            }
        });
    }
    w.report.storage_bytes-=temporary;
    rows.regular=std::move(table);
}

Key address(const ConnectivityFace& f){return {f.key.anchor,f.key.axis,f.key.local};}
constexpr std::size_t entry_bytes=sizeof(std::pair<const Key,MomentPair>)+4*sizeof(void*);
std::string name(const Key& key){
    const auto& [a,axis,local]=key;
    return std::string(axis<0?"fragment/":"face/")+std::to_string(a[0])+","+std::to_string(a[1])+","+
        std::to_string(a[2])+"/"+std::to_string(axis)+"/"+std::to_string(local);
}

// An immutable compact graph already tells us how many patches cannot be
// skipped. Bound only mandatory work, with no assumption about refinement.
void check_minimum(MomentWork& w,const MaterialConnectivity& graph,const ExactGridDescriptor& grid,
                   unsigned degree){
    using integration::Chart;
    auto remaining=w.request.maximum_points-w.report.mapping_points;
    const auto spend=[&](const char* kind,std::size_t count,std::size_t cost){
        if(count>remaining/cost)
            reject("MOMENT_BUDGET","mapping point limit below mandatory patch work ("+std::string(kind)+
                "="+std::to_string(count)+", cost="+std::to_string(cost)+
                ", remaining="+std::to_string(remaining)+")",w.location);
        remaining-=count*cost;
    };
    // fill_axis visits every interval and every knot once. Include both
    // in the total required from the caller, even for a wholly regular grid.
    std::size_t regular=0;
    const auto room=std::numeric_limits<std::size_t>::max();
    for(const auto& edges:grid.exact_edges){
        for(const auto n:{edges.size()-1,edges.size()}){
            if(n>room-regular)reject("MOMENT_BUDGET","grid point count overflows",w.location);
            regular+=n;
        }
    }
    const auto counts=integration::compact_minimum(graph);
    const auto a=Chart::coarse_order,b=Chart::fine_order;
    const auto p=gauss(Chart::polynomial_order(degree)).size();
    if(counts.nodal_triangles){
        const auto faces=counts.polynomial,triangles=*counts.nodal_triangles;
        const auto cost=p*p;
        if(faces>room-regular||triangles>(room-regular-faces)/cost)
            reject("MOMENT_BUDGET","required nodal mapping point count overflows",w.location);
        const auto required=regular+faces+cost*triangles;
        if(required>remaining)
            reject("MOMENT_BUDGET","nodal mapping requires "+std::to_string(required)+
                   " points for "+std::to_string(regular)+" grid entries, "+
                   std::to_string(faces)+" faces and "+std::to_string(triangles)+
                   " triangles, remaining "+std::to_string(remaining),w.location);
        return;
    }
    spend("grid",regular,1);
    // Each nonempty exceptional surface also needs one expansion centre.
    spend("strips",counts.strips,1+a*a+b*b);
    spend("fibers",counts.fibers,1+(a+b)*gauss(Chart::fiber_order(degree)).size());
    spend("polynomial",counts.polynomial,1+p*p);
    spend("curved_flags",counts.curved_flags,a*a+b*b);
    spend("mixed_triangles",counts.mixed_triangles,(a+b)*p);
}

struct CutRows {
    MomentWork& w;
    CartesianRows& rows;
    const MaterialConnectivity& graph;
    std::size_t extra_cells=0,extra_faces=0;

    void face(const ConnectivityFace& f){
        const auto key=address(f);
        if(rows.exceptions.count(key))return;
        w.location=name(key);
        w.charge(entry_bytes);
        auto value=integrate(w,integration::compact_surface(graph,f));
        rows.exceptions.emplace(key,std::move(value));
        if(f.key.axis==3||f.key.local)++extra_faces;
    }
    void cell(ConnectivityIndex index,std::size_t count){
        extra_cells+=count-1;
        for(std::size_t local=0;local<count;++local){
            w.charge(entry_bytes);
            rows.exceptions.emplace(Key{index,-1,local},MomentPair{});
            graph.for_each_incident({index,local},[&](const auto& f,unsigned){face(f);});
        }
    }

    // A face can satisfy its own accuracy target yet dominate the relative
    // defect of a very small incident volume. Retry only the offending shell.
    // A changed shared face invalidates the earlier volume pass on both sides.
    void recover_all(){
        Contributions shell;
        auto faces=w.report.storage_bytes;
        for(unsigned pass=0;;++pass){
            bool changed=false;
            w.report.storage_bytes=faces;
            for(auto& [key,value]:rows.exceptions){
                const auto& [cell,axis,local]=key;
                if(axis!=-1)continue;
                w.location=name(key);
                const FragmentAddress body{cell,local};
                shell.clear();
                graph.for_each_incident(body,[&](const ConnectivityFace& f,unsigned side){
                    shell.push_back({&rows.exceptions.at(address(f)),side?-1:1});
                });
                const auto before=w.report.storage_bytes;
                try{
                    value=recover(w,shell);
                }catch(const MomentFailure& e){
                    if(pass>=2||(e.diagnostic.code!="MOMENT_ACCURACY"&&e.diagnostic.code!="MOMENT_CLOSURE"))throw;
                    w.report.storage_bytes=before;
                    w.refinement=pass?1.L/4096:1.L/64;
                    graph.for_each_incident(body,[&](const ConnectivityFace& f,unsigned){
                        const auto k=address(f);
                        const auto& prior=*rows.exceptions.at(k)[0];
                        const auto bytes=sizeof(prior)+(prior.scalar.size()+prior.normal.size())*sizeof(double);
                        w.location=name(k);
                        const auto start=w.report.storage_bytes;
                        auto revised=integrate(w,integration::compact_surface(graph,f));
                        faces=faces-bytes+(w.report.storage_bytes-start);
                        rows.exceptions.at(k)=std::move(revised);
                        --w.report.integrated_faces;
                        // The replacement coexists with the old row at peak.
                        w.report.storage_bytes-=bytes;
                    });
                    w.refinement=1;
                    changed=true;
                }
            }
            if(!changed)break;
            for(auto& [key,value]:rows.exceptions)if(std::get<1>(key)==-1)value={};
        }
    }
};
}

PreparedMoments<MaterialConnectivity> prepare_cartesian(MomentWork& w,const MaterialConnectivity& graph){
    const auto& stats=graph.statistics();
    if(w.request.rz)throw integration::MissingSupport("surface has no meridional family");
    // Refuse an impossible exception inventory before walking the sparse topology.
    const auto& grid=integration::compact_grid(graph);
    const auto p=*w.request.xyz;
    const auto minimum=[&](unsigned degree){
        return entry_bytes+sizeof(MomentBlock)+terms(3,degree)*sizeof(double);
    };
    if(stats.fragments<stats.cells||stats.faces<grid.face_count)
        throw integration::MissingSupport("inconsistent compact grid counts");
    if(stats.fragments-stats.cells>w.request.maximum_bytes/minimum(p.volume)||
       stats.faces-grid.face_count>w.request.maximum_bytes/minimum(std::max({p.area,p.normal,p.volume+1})))
        reject("MOMENT_BUDGET","moment storage limit reached",w.location);
    w.charge(sizeof(MomentTable)+sizeof(CartesianRows));
    auto table=std::make_shared<MomentTable>();
    auto rows=std::make_shared<CartesianRows>();
    check_minimum(w,graph,grid,std::max({p.area,p.normal,p.volume+1}));
    prepare_regular(w,*rows,grid);
    CutRows cut{w,*rows,graph};
    integration::compact_exceptions(graph,
        [&](auto index,auto n){cut.cell(index,n);},[&](const auto& f){cut.face(f);});
    if(stats.fragments-grid.cell_count!=cut.extra_cells||stats.faces-grid.face_count!=cut.extra_faces)
        throw integration::MissingSupport("incomplete compact partition");
    cut.recover_all();
    w.report.integrated_faces=stats.faces;
    table->request=w.request;
    table->report=w.report;
    table->cartesian=std::move(rows);
    return MomentAccess::graph(graph,table);
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-12-26 21:47 +0800 | Kunpeng Zhong | create (Codex-assisted)
