// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "integration_support.hpp"
#include <algoplasma/geometry/moments.hpp>
#include <algorithm>
#include <cmath>
#include <cfenv>
#include <map>
#include <tuple>

namespace algoplasma::geometry::implicit::detail {
using integration::Real;
using integration::Vec;
using Power=std::array<unsigned,3>;
using Row=std::array<Real,4>; // (scalar,nx,ny,nz)

inline std::size_t terms(unsigned d,unsigned p) {
    return d==2?(p+1)*(p+2)/2:(p+1)*(p+2)*(p+3)/6;
}
inline std::size_t offset(unsigned d,Power a) {
    const auto q=a[0]+a[1]+a[2],k=q-a[0];
    return (q?terms(d,q-1):0)+(d==2?k:k*(k+1)/2+a[2]);
}
template<class F> void powers(unsigned d,unsigned p,F use) {
    std::size_t n=0;
    for(unsigned q=0;q<=p;++q)for(unsigned k=0;k<=q;++k)
        for(unsigned l=0;l<=(d==2?0:k);++l)use(Power{q-k,k-l,l},n++);
}

struct MomentBlock {
    unsigned dim,degree;
    MomentDegrees requested;
    std::array<double,3> center{};
    std::vector<double> scalar;
    // Per-column lossless storage. Flat faces often have exact zeros
    // and a signed copy of the area column, even at the private degrees.
    std::vector<double> normal;
    std::array<int,3> column{};
    bool face=false;
    double component(std::size_t j,int k)const noexcept {
        const auto c=column[k];
        if(c>1)return normal[(c-2)*scalar.size()+j];
        if(!c)return 0;
        return c>0?scalar[j]:-scalar[j];
    }
    std::array<double,3> vector(std::size_t j)const noexcept {
        return {component(j,0),component(j,1),component(j,2)};
    }
    // Absolute defects scaled by radius^degree, separated by measure.
    double radius=0,area_error=0;
    std::array<double,3> normal_error{};
    double flux_error=0; // errors of x_i n_i with one less radius power
};
using StoredBlock=std::shared_ptr<const MomentBlock>;
using MomentPair=std::array<StoredBlock,2>; // Cartesian, RZ
using Key=std::tuple<ConnectivityIndex,int,std::size_t>;
struct MomentTensor {
    struct Coordinate {double center;std::array<std::size_t,9> id;};
    struct Column {std::array<std::size_t,3> stride;std::vector<double> values;};
    MomentDegrees degrees;
    std::array<std::array<std::vector<Coordinate>,2>,3> grid;
    std::array<std::vector<Column>,4> fields;

    double read(int axis,const std::array<std::size_t,3>& position,const Power& power,std::size_t term)const{
        const auto& column=fields[axis+1][term];
        std::size_t index=0;
        for(int d=0;d<3;++d)
            index+=column.stride[d]*grid[d][axis==d][position[d]].id[power[d]];
        return column.values[index];
    }
};
struct CartesianRows {
    ConnectivityIndex first;
    std::shared_ptr<const MomentTensor> regular;
    std::map<Key,MomentPair> exceptions;
};
struct MomentTable {
    MomentRequest request;
    MomentReport report;
    std::vector<MomentPair> volumes,faces;
    std::shared_ptr<const CartesianRows> cartesian;
    const std::string* identity=nullptr; // pinned by the graph in PreparedMoments
};
struct MomentStack {
    std::map<unsigned,LayerMoments> levels;
    using Address=std::pair<unsigned,std::size_t>;
    using Native=std::pair<std::string_view,std::size_t>;
    std::map<Native,Address> active;
    std::vector<MomentPair> pieces;
    std::vector<unsigned char> material;
    MomentReport report;
};
struct MomentAccess {
    template<class G> static PreparedMoments<G> graph(const G& g,std::shared_ptr<const MomentTable> t){
        return {g,std::move(t)};
    }
    template<class G> static PreparedHierarchy<G> stack(const G& g,std::shared_ptr<const MomentStack> t){
        return {g,std::move(t)};
    }
    template<class G> static const MomentTable& table(const PreparedMoments<G>& g){return *g.table_;}
    template<class View> static Result<View> cartesian(const MomentTable&,const Key&,unsigned);
    template<class View> static Result<View> read(const std::vector<MomentPair>&,std::size_t,unsigned);
};
struct MomentFailure {Diagnostic diagnostic;};
[[noreturn]] inline void reject(std::string code,std::string message,std::string where){
    throw MomentFailure{{std::move(code),std::move(message),std::move(where)}};
}
struct MomentWork {
    MomentRequest request;
    MomentReport report;
    const void* checked_cylindrical_grid=nullptr; // immutable, owned by the input graph
    std::size_t chart_workspace=0; // live chart arrays during a single face integration
    std::string location="moments";
    Real refinement=1; // local quadrature safety factor, never affects the publication tolerance
    explicit MomentWork(const MomentRequest&);
    void charge(std::size_t bytes);
    void workspace(std::size_t bytes);
    void point();
    template<class F> void families(F operation) {
        if(request.xyz)operation(0,3,*request.xyz);
        if(request.rz)operation(1,2,*request.rz);
    }
};

struct Contribution {const MomentPair* moments; int sign;};
using Contributions=std::vector<Contribution>;
MomentPair integrate(MomentWork&,const integration::Surface&);
PreparedMoments<MaterialConnectivity> prepare_cartesian(MomentWork&,const MaterialConnectivity&);
MomentPair aggregate(MomentWork&,const Contributions&,bool face);
MomentPair recover(MomentWork&,const Contributions&);
void check_closure(MomentWork&,const Contributions&,const MomentPair&);
const std::vector<std::pair<Real,Real>>& gauss(unsigned);
void append_revolution(MomentWork&,const integration::Revolution&,MomentBlock&,std::vector<Row>&);
MomentPair native(MomentWork&,const GeometricFaceRef&,const ImplicitFaceDirection&);

/// Internal checked envelope for one complete publication.
class MomentEnvironment {
    std::fenv_t saved_{};
public:
    MomentEnvironment();
    ~MomentEnvironment();
};
template<class ResultType,class Build>
Result<ResultType> publish(const MomentRequest& req,Build build) {
    try {
        MomentEnvironment environment;
        MomentWork work(req);
        const auto failure=[&](Diagnostic d)->Result<ResultType>{
            d.message+=" (points="+std::to_string(work.report.mapping_points)+
                ", splits="+std::to_string(work.report.subdivisions)+
                ", peak bytes="+std::to_string(work.report.peak_bytes)+")";
            return {std::nullopt,{std::move(d)}};
        };
        try{return {build(work),{}};}
        catch(const integration::MissingSupport& e){
            return failure({"MOMENT_SUPPORT_UNAVAILABLE",e.what(),work.location});
        }catch(const MomentFailure& e){
            return failure(e.diagnostic);
        }catch(const std::bad_alloc&){
            return failure({"MOMENT_BUDGET","moment allocation failed",work.location});
        }
    }catch(const MomentFailure& e){return {std::nullopt,{e.diagnostic}};}
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-12-26 18:43 +0800 | Kunpeng Zhong | create (Codex-assisted)
