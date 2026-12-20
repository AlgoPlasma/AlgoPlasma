// SPDX-License-Identifier: GPL-3.0-only
#include "analysis_batch.hpp"
#include "mother_geometry_detail.hpp"
#include <bitset>
#include "quadratic_storage.hpp"
#include "convex_connectivity.hpp"
#include "separable_partition.hpp"
#include "implicit_logic_detail.hpp"
#include "ordered_root_relation_algebra.hpp"
#include "parallel_tasks.hpp"
#include <algorithm>
#include <cstdint>
#include <gmpxx.h>
#include <limits>
#include <stdexcept>
#include <thread>
#include <type_traits>

namespace algoplasma::geometry::implicit::detail {
namespace quad {
using namespace root_relation;
void ensure(bool ok,const char* why){
    mother_require(ok,"CONNECTIVITY_QUADRATIC_UNRESOLVED",why);
}
void bound(std::size_t value,std::size_t ceiling,const char* code){
    mother_require(value<=ceiling,code,"quadratic connectivity capacity exceeded");
}
std::size_t times(std::size_t a,std::size_t b){
    if(b)bound(a,std::numeric_limits<std::size_t>::max()/b,"MOTHER_RECORD_OVERFLOW");
    return a*b;
}

std::optional<Quadratic> lower(const CheckedDefinition& def,const SourceId& source,Algebra& math){
    Lowering lowering(def,math);
    const auto fraction=lowering.source(source);
    return decode(fraction,lowering);
}
std::optional<Quadratic> decode(const Fraction& fraction,const Lowering& lowering){
    const auto constant=[](const root_relation::Polynomial& p){return p.size()==1&&p.begin()->first==root_relation::Exponent{};};
    // Never erase a pole, even when normalization or an outer zero would
    // cancel its contribution to the sign polynomial.
    if(!constant(fraction.denominator)||fraction.denominator.begin()->second!=1)return {};
    for(const auto& divisor:lowering.divisors)if(!constant(divisor.numerator))return {};
    Quadratic result;
    for(const auto& [exponents,value]:fraction.numerator){
        int axis=-1;
        for(int i=0;i<3;++i)if(exponents[i]){
            if(axis!=-1||exponents[i]>2)return {};
            axis=i;
        }
        if(axis<0)result.constant=value;
        else (exponents[axis]==2?result.square:result.linear)[axis]=value;
    }
    // A nonconstant restriction along every axis excludes whole zero
    // walls/edges. Extrusions use the established transverse certificates.
    for(int i=0;i<3;++i)if(result.linear[i]==0&&result.square[i]==0)return {};
    return result;
}

template<class T> struct Samples {
    std::array<T,3> values{}; // lower endpoint, then optional turn, then upper endpoint
    unsigned last=1;
    T low{},high{};
};
template<class T> struct Table {
    std::array<std::vector<Samples<T>>,3> cells;
    std::array<std::vector<std::pair<T,T>>,3> blocks;
};

// Evaluate each one-dimensional term exactly at the real grid knots and
// its possible critical point. A common positive scale preserves all signs.
Table<mpz_class> samples(const Quadratic& p,const ExactGridDescriptor& grid,QuadraticConnectivity& mesh,
                         Algebra& math,AnalysisWork& work,bool& small){
    Table<Q> raw;
    auto& w=math.work;
    mpz_class scale=1;
    bool critical=true;
    Q stationary_value=0;
    for(int a=0;a<3;++a){
        const auto& edges=grid.exact_edges[a];
        auto value=[&](const Q& x){
            auto t=math.multiply(x,math.add(p.linear[a],math.multiply(p.square[a],x)));
            return a==0?math.add(t,p.constant):t;
        };
        const auto begin=w.derived(edges.front()),end=w.derived(edges.back());
        std::optional<Q> turn;
        if(p.square[a]!=0){
            const auto q=math.divide(math.negate(p.linear[a]),math.multiply(2,p.square[a]));
            if(begin<=q&&q<=end){
                turn=q;mesh.stationary[a]=w.text(q);
                stationary_value=math.add(stationary_value,value(q));
            }
        }
        critical=critical&&bool(turn);
        auto x=begin,fx=value(x);
        mother_record(work,times(12,edges.size()));
        raw.cells[a].reserve(edges.size()-1);
        for(std::size_t i=1;i<edges.size();++i){
            charge_node();
            const auto next=w.derived(edges[i]);
            auto& s=raw.cells[a].emplace_back();
            s.values[0]=fx;
            if(turn&&x<*turn&&*turn<next)s.values[s.last++]=value(*turn);
            x=next;fx=value(next);s.values[s.last]=fx;
            for(unsigned j=0;j<=s.last;++j){
                const auto& q=s.values[j];
                mpz_lcm(scale.get_mpz_t(),scale.get_mpz_t(),mpq_denref(q.mpq()));
                bound(mpz_sizeinbase(scale.get_mpz_t(),2),math.limits.derived_bits,"QUADRATIC_SCALE_LIMIT");
            }
        }
    }
    ensure(!critical||stationary_value!=0,"the zero level contains a stationary point");
    Table<mpz_class> result;
    small=true;
    for(int a=0;a<3;++a){
        result.cells[a].reserve(raw.cells[a].size());
        for(const auto& raw_cell:raw.cells[a]){
            charge_node();
            auto& s=result.cells[a].emplace_back();
            s.last=raw_cell.last;
            for(unsigned j=0;j<=s.last;++j){
                const auto& q=raw_cell.values[j];
                auto& v=s.values[j];
                mpz_divexact(v.get_mpz_t(),scale.get_mpz_t(),mpq_denref(q.mpq()));
                mpz_mul(v.get_mpz_t(),v.get_mpz_t(),mpq_numref(q.mpq()));
                auto bits=mpz_sizeinbase(v.get_mpz_t(),2);
                bound(bits+2,math.limits.derived_bits,"QUADRATIC_SCALE_LIMIT");
                small=small&&bits<=60&&mpz_fits_slong_p(v.get_mpz_t());
            }
        }
    }
    return result;
}

Table<std::int64_t> compact(const Table<mpz_class>& big,AnalysisWork& work){
    Table<std::int64_t> table;
    for(int a=0;a<3;++a){
        mother_record(work,times(6,big.cells[a].size()));
        table.cells[a].reserve(big.cells[a].size());
        for(const auto& old:big.cells[a]){
            auto& s=table.cells[a].emplace_back();s.last=old.last;
            for(unsigned j=0;j<=s.last;++j)s.values[j]=old.values[j].get_si();
        }
    }
    return table;
}
template<class T> void ranges(Table<T>& table,AnalysisWork& work){
    for(int a=0;a<3;++a){
        mother_record(work,times(2,table.cells[a].size()/width+1));
        auto& blocks=table.blocks[a];
        for(std::size_t i=0;i<table.cells[a].size();++i){
            auto& s=table.cells[a][i];
            s.low=s.high=s.values[0];
            for(unsigned j=1;j<=s.last;++j){
                charge_comparison();charge_comparison();
                s.low=std::min(s.low,s.values[j]);s.high=std::max(s.high,s.values[j]);
            }
            if(i%width==0)blocks.emplace_back(s.low,s.high);
            else{
                charge_comparison();charge_comparison();
                blocks.back().first=std::min(blocks.back().first,s.low);
                blocks.back().second=std::max(blocks.back().second,s.high);
            }
        }
    }
}

template<class T> int sign(const T& x,const T& y,const T& z){
    const T v=x+y+z;
    return v<0?-1:v>0?1:0;
}

// On each monotone subbox, u_i = a_i*x_i^2 + b_i*x_i is a homeomorphism
// onto an interval. In u coordinates the interface is exactly a plane.
// Test the corners of these boxes, never just the eight host corners.
struct Lattice {
    Byte split=0,signs[27]{};
    template<class T> Lattice(const Table<T>& table,const LocalIndex& p){
        const auto& x=table.cells[0][p[0]];
        const auto& y=table.cells[1][p[1]];
        const auto& z=table.cells[2][p[2]];
        split=(x.last-1)+2*(y.last-1)+4*(z.last-1);
        for(unsigned i=0;i<=x.last;++i)
            for(unsigned j=0;j<=y.last;++j)
                for(unsigned k=0;k<=z.last;++k){
                    const int s=sign(x.values[i],y.values[j],z.values[k]);
                    signs[i+3*j+9*k]=s<0?1:s>0?2:0;
                }
    }
    // Bits of atom select upper halves. Fixed axes select a wall or a seam.
    Byte range(unsigned atom,unsigned fixed,unsigned high)const{
        constexpr unsigned offsets[]={0,1,3,4,9,10,12,13};
        Byte mask=0;
        for(unsigned corner=0;corner<8;++corner)
            if((corner&fixed)==high)mask|=signs[offsets[atom]+offsets[corner]];
        return mask;
    }
};

class Partition {
    Byte mask[8]{},parent[3][8]{};
    Byte root(unsigned s,Byte i)const{
        while(parent[s][i]!=i)i=parent[s][i];
        return i;
    }
    void join(unsigned s,Byte a,Byte b){
        a=root(s,a);b=root(s,b);
        parent[s][std::max(a,b)]=std::min(a,b);
    }
public:
    explicit Partition(const Lattice& grid,unsigned fixed=0,unsigned high=0){
        for(Byte i=0;i<8;++i){
            if((i&~grid.split)||(i&fixed)!=(high&grid.split))continue;
            mask[i]=grid.range(i,fixed,high);
            ensure(mask[i],"constant zero restriction");
            for(unsigned s=0;s<3;++s)parent[s][i]=i;
            for(unsigned bit=1;bit<8;bit*=2)if((i&bit)&&!(fixed&bit)){
                const Byte seam=grid.range(i,fixed|bit,high);
                // Strict signs imply a relatively open connection. A volume
                // EB continues through a seam only along a nonzero arc.
                for(unsigned s=0;s<2;++s)if(seam&(1u<<s))join(s,i,i^bit);
                if(!fixed&&seam==3)join(2,i,i^bit);
            }
        }
    }
    unsigned pieces(Byte members)const{return std::bitset<8>(members).count();}
    std::array<Byte,2> anchors_for(Byte part)const{return {part,part};}
    template<class F> void components(unsigned s,F f)const{
        Byte members[8]{};
        for(Byte i=0;i<8;++i)if(s==2?mask[i]==3:bool(mask[i]&(1u<<s)))
            members[root(s,i)]|=1u<<i;
        for(Byte i=0;i<8;++i)if(members[i])f(i,members[i]);
    }
};

Partition partition(const Lattice& grid,unsigned fixed=0,unsigned high=0){
    return Partition(grid,fixed,high);
}
EnvelopeParts partition(const EnvelopeCut& grid,unsigned fixed=0,unsigned high=0){
    return grid.parts(fixed,high);
}

template<class Cut> void bodies(const Cut& grid,Event& event){
    event.split=grid.split;
    if constexpr(std::is_same_v<Cut,EnvelopeCut>)event.split|=Byte(grid.diagonal<<3);
    const auto volume_parts=partition(grid);
    for(unsigned s=0;s<2;++s){
        auto& owner=event.owner[s];owner.fill(absent);
        volume_parts.components(s,[&](Byte,Byte members){
            for(unsigned i=0;i<8;++i)if(members&(1u<<i))owner[i]=event.count;
            ++event.count;
        });
        if(!s)event.negative_count=event.count;
    }
    volume_parts.components(2,[&](Byte first,Byte members){
        const auto anchor=volume_parts.anchors_for(first);
        const auto lo=event.owner[0][anchor[0]],hi=event.owner[1][anchor[1]];
        ensure(lo<event.negative_count&&hi>=event.negative_count&&hi<event.count,"EB missing a side");
        for(unsigned i=0;i<8;++i)if(members&(1u<<i)){
            const auto pair=volume_parts.anchors_for(Byte(i));
            ensure(event.owner[0][pair[0]]==lo&&event.owner[1][pair[1]]==hi,"EB changes owners");
        }
        event.interface.add(lo,hi,members);
    });
    ensure(event.count&&((event.count>1)==bool(event.interface.count)),"incomplete volume partition");
}

// Count and publication use the same physical walls and seam partitions.
// During counting the neighboring body records do not yet exist.
template<class Cut,class F> void each_wall(const Cut& grid,const QuadraticConnectivity& mesh,
                                const LocalIndex& n,const LocalIndex& p,F visit){
    for(int a=0;a<3;++a)for(unsigned upper=0;upper<2;++upper){
        const unsigned fixed=1u<<a;
        auto q=p;
        std::optional<LocalIndex> low,high;
        if(upper){
            low=p;
            if(++q[a]<n[a])high=q;
        }else{
            high=p;
            if(q[a]){--q[a];low=q;}
            if(low&&mesh.touches(*low))continue;
        }
        visit(2*a+upper,fixed,low,high,partition(grid,fixed,upper?fixed:0));
    }
}

template<class Cut> void walls(const Cut& grid,Event& event,const QuadraticConnectivity& mesh,
           const LocalIndex& n,const LocalIndex& p){
    each_wall(grid,mesh,n,p,[&](unsigned slot,unsigned fixed,const auto& left,const auto& right,const auto& wall){
        auto& group=event.walls[slot];
        std::optional<Cell> low,high;
        if(left)low=mesh.cell(*left);
        if(right)high=mesh.cell(*right);
        for(unsigned s=0;s<2;++s)wall.components(s,[&](Byte first,Byte members){
            const auto owners=[&](unsigned atom){
                const unsigned tangent=atom&~fixed;
                const unsigned near=low&&low->event?(low->event->split&fixed):0;
                return std::pair{low?low->local(s,tangent|near):absent,
                                 high?high->local(s,tangent):absent};
            };
            const auto pair=owners(first);
            for(unsigned i=0;i<8;++i)if(members&(1u<<i))
                ensure(owners(i)==pair,"connected opening changes owners");
            group.add(pair.first,pair.second,members);
        });
        ensure(group.count,"missing physical wall");
    });
}

// The caller owns the accounting ledger. Workers only use immutable integers
// and disjoint output slots. Complete each phase before reading its neighbors.
template<class F> void parallel(std::size_t count,std::size_t workers,AnalysisWork& work,F task){
    if(!count)return;
    mother_record(work,times(count,6));
    if(!workers)fail("PARALLEL_WORKERS","worker count must be positive","parallel execution");
    // Each block is independent. Schedule contiguous ranges to bound queue
    // traffic on large grids while leaving work for faster threads to steal.
    // Keep the logical work charge above independent of the worker count.
    constexpr std::size_t batches_per_worker=16;
    const auto span=1+(count-1)/workers/batches_per_worker;
    const auto batches=1+(count-1)/span;
    const auto result=run_parallel_tasks(batches,workers,[&](std::size_t i,std::size_t){
        const auto begin=i*span;
        const auto end=begin+std::min(span,count-begin);
        for(auto j=begin;j<end;++j)task(j);
        return true;
    });
    if(result.launch_error)fail("PARALLEL_THREAD_START","failed to start a topology worker","connectivity");
    for(const auto& error:result.errors)if(error)std::rethrow_exception(error);
    ensure(result.actual_workers==result.effective_workers,"incomplete worker phase");
}

template<class F> void each_cell(LocalIndex origin,const LocalIndex& n,F f){
    const auto end=[&](unsigned a){return origin[a]+std::min(width,n[a]-origin[a]);};
    for(auto i=origin[0];i<end(0);++i)
        for(auto j=origin[1];j<end(1);++j)
            for(auto k=origin[2];k<end(2);++k)f(LocalIndex{i,j,k});
}

// Bounded by one block. Keep offsets in construction scratch so every
// later pass visits only zero-touching cells, even near an isolated contact.
struct Plan {
    std::array<std::uint16_t,volume> offsets{};
    std::size_t count=0,extra=0,interfaces=0,unique_walls=0,subdivisions=0,uses=0,pieces=0,bindings=0;
    template<class F> void each(LocalIndex origin,F apply)const{
        for(std::size_t i=0;i<count;++i){
            const std::size_t k=offsets[i];
            apply(i,LocalIndex{origin[0]+k/width/width,origin[1]+k/width%width,origin[2]+k%width});
        }
    }
    template<class Cut> void measure(const Cut& grid,const QuadraticConnectivity& mesh,const LocalIndex& n,const LocalIndex& p){
        const auto cells=partition(grid);
        unsigned bodies=0;
        for(unsigned s=0;s<2;++s)cells.components(s,[&](Byte,Byte){++bodies;});
        ensure(bodies!=0,"missing body");
        extra+=bodies-1;
        cells.components(2,[&](Byte,Byte members){
            ++interfaces;
            bindings+=std::bitset<8>(members).count();
        });
        each_wall(grid,mesh,n,p,[&](unsigned,unsigned,const auto& left,const auto& right,const auto& wall){
            unsigned openings=0;
            for(unsigned s=0;s<2;++s)wall.components(s,[&](Byte,Byte members){
                ++openings;
                pieces+=wall.pieces(members);
            });
            ensure(openings!=0,"missing opening");
            ++unique_walls;subdivisions+=openings-1;
            uses+=(openings-1)*(1+(left&&right));
        });
    }
};

template<class T> struct Single {
    const Table<T>& table;
    std::size_t range_cost()const{return 2;}
    std::size_t cut_cost()const{return 0;}
    Lattice cut(const LocalIndex& p)const{return Lattice(table,p);}
    int classify(const LocalIndex& p,bool block)const{
        const auto range=[&](unsigned a){
            if(block)return table.blocks[a][p[a]/width];
            const auto& s=table.cells[a][p[a]];
            return std::pair<T,T>{s.low,s.high};
        };
        const auto x=range(0),y=range(1),z=range(2);
        if(sign(x.first,y.first,z.first)>0)return positive;
        return sign(x.second,y.second,z.second)<0?negative:0;
    }
};

// Return the first cell needing an alternative certificate, if any.
template<class Field> std::optional<LocalIndex> construct(const Field& field,QuadraticConnectivity& mesh,
                                     ConnectivityData& data,const MaterialTopologyRequest& request,AnalysisWork& work){
    const auto& n=data.grid.cell_shape;
    const auto& limits=request.limits;
    auto& stats=data.stats;
    const auto workers=std::min<std::size_t>(request.worker_count,std::max(1u,std::thread::hardware_concurrency()));
    // worker_count is a ceiling. Very short phases cannot amortize the
    // cost of starting a thread per tile. Scale by work in this phase.
    const auto lanes=[&](std::size_t items,std::size_t grain){
        return std::min(workers,items?1+(items-1)/grain:1);
    };
    std::size_t total=1;
    for(unsigned a=0;a<3;++a){
        mesh.shape[a]=1+(n[a]-1)/width;
        total=times(total,mesh.shape[a]);
    }
    // A strict sign over a closed block proves every cell and face inside
    // it. Only blocks touching zero require an index per constituent cell.
    bound(total,mesh.blocks.max_size(),"TOPOLOGY_RELATION_BUDGET");
    bound(total,limits.maximum_relations,"TOPOLOGY_RELATION_BUDGET");
    mother_record(work,times(total,3));
    charge_analysis_batch(work,total,times(total,field.range_cost()));
    mesh.blocks.resize(total);
    parallel(total,lanes(total,32768),work,[&](std::size_t i){
        const auto origin=mesh.origin(i);
        mesh.blocks[i].code=field.classify(origin,true);
    });
    std::vector<std::size_t> mixed;mixed.reserve(total);
    std::size_t cells=0;
    for(std::size_t i=0;i<total;++i)if(!mesh.blocks[i].code){
        mixed.push_back(i);
        const auto origin=mesh.origin(i);
        std::size_t size=1;
        for(unsigned a=0;a<3;++a)size*=std::min(width,n[a]-origin[a]);
        cells+=size;
    }
    stats.template_cells=mother_sum(total-mixed.size(),cells);
    bound(stats.template_cells,limits.maximum_relations,"TOPOLOGY_RELATION_BUDGET");
    mother_record(work,times(mixed.size(),2*volume+10));
    charge_analysis_batch(work,cells,times(cells,field.range_cost()));
    std::vector<Plan> plans(mixed.size());
    parallel(mixed.size(),lanes(cells,32768),work,[&](std::size_t i){
        auto& plan=plans[i];
        auto& b=mesh.blocks[mixed[i]];
        b.detail=std::make_unique<Detail>();
        each_cell(mesh.origin(mixed[i]),n,[&](const LocalIndex& p){
            const int c=field.classify(p,false);
            const auto local=offset(p);
            b.detail->codes[local]=c?c:static_cast<int>(plan.count);
            if(!c)plan.offsets[plan.count++]=static_cast<std::uint16_t>(local);
        });
    });
    std::size_t events=0;
    for(const auto& plan:plans)events+=plan.count;
    // An envelope certificate is two bytes per candidate. Keep it for
    // both publication passes. Single quadratics retain the stack lattice.
    using Cut=decltype(field.cut(LocalIndex{}));
    constexpr bool cache=std::is_same_v<Cut,EnvelopeCut>;
    std::vector<EnvelopeCut> proofs;
    std::vector<std::size_t> starts;
    std::vector<Byte> rejected;
    if constexpr(cache){
        mother_record(work,mother_sum(events,times(mixed.size(),2)));
        starts.reserve(mixed.size());rejected.resize(mixed.size());
        std::size_t next=0;
        for(const auto& plan:plans){starts.push_back(next);next+=plan.count;}
        proofs.resize(events);
    }
    mother_record(work,times(events,27));
    charge_analysis_batch(work,events,times(events,field.cut_cost()));
    parallel(mixed.size(),lanes(events,2048),work,[&](std::size_t i){
        plans[i].each(mesh.origin(mixed[i]),[&](std::size_t j,const LocalIndex& p){
            auto cut=field.cut(p);
            if constexpr(cache){
                proofs[starts[i]+j]=cut;
                if(cut.diagonal>EnvelopeCut::monotone){rejected[i]=1;return;}
            }
            plans[i].measure(cut,mesh,n,p);
        });
    });
    // In deterministic block/row order, distinguish a missing dominance
    // proof from a vertex requiring a different incident-sector proof.
    if constexpr(cache)for(std::size_t i=0;i<plans.size();++i)if(rejected[i]){
        std::optional<LocalIndex> needs_partition;
        plans[i].each(mesh.origin(mixed[i]),[&](std::size_t j,const LocalIndex& p){
            const auto reason=proofs[starts[i]+j].diagonal;
            if(reason<=EnvelopeCut::monotone||needs_partition)return;
            if(reason==EnvelopeCut::unproved){needs_partition=p;return;}
            const auto& offset=data.grid.original.first_cell;
            const auto at=[&](int a){return std::to_string(offset[a]+static_cast<std::int64_t>(p[a]));};
            fail("CONNECTIVITY_ENVELOPE_UNRESOLVED",reason==EnvelopeCut::vertex_zero?
                 "a vertex is exactly on the envelope":"cannot certify every branch and sign partition",
                 "quadratic envelope cell "+at(0)+","+at(1)+","+at(2));
        });
        if(needs_partition)return needs_partition;
    }
    const auto certified=[&](std::size_t i,std::size_t j,const LocalIndex& p){
        if constexpr(cache)return proofs[starts[i]+j];
        else return field.cut(p);
    };
    stats.fragments=stats.cells;
    stats.faces=stats.derived_faces=data.grid.face_count;
    stats.incidences=times(stats.cells,6);
    std::size_t pieces=0,bindings=0;
    for(const auto& sum:plans){
        stats.fragments=mother_sum(stats.fragments,sum.extra);
        stats.faces=mother_sum(stats.faces,sum.interfaces+sum.subdivisions);
        stats.incidences=mother_sum(stats.incidences,2*sum.interfaces+sum.uses);
        ensure(stats.derived_faces>=sum.unique_walls,"duplicate wall");
        stats.derived_faces-=sum.unique_walls;
        pieces=mother_sum(pieces,sum.pieces+sum.bindings);
        bindings=mother_sum(bindings,sum.bindings);
    }
    stats.stored_faces=stats.faces-stats.derived_faces;
    bound(stats.fragments,limits.maximum_fragments,"TOPOLOGY_FRAGMENT_BUDGET");
    bound(stats.faces,limits.maximum_faces,"TOPOLOGY_FACE_BUDGET");
    bound(stats.incidences,limits.maximum_incidences,"TOPOLOGY_INCIDENCE_BUDGET");
    bound(mother_sum(stats.template_cells,stats.stored_faces),limits.maximum_relations,"TOPOLOGY_RELATION_BUDGET");
    bound(pieces,limits.maximum_pieces,"TOPOLOGY_PIECE_BUDGET");
    bound(bindings,limits.maximum_source_bindings,"TOPOLOGY_SOURCE_BINDING_BUDGET");

    // The two owner arrays, seven groups and their patch masks are bounded
    // by the eight monotone subboxes. Each pass uses a 27-vertex lattice.
    mother_record(work,times(events,1+16+7*9+2*27));
    charge_analysis_batch(work,times(events,2),0);
    parallel(mixed.size(),lanes(events,4096),work,[&](std::size_t i){
        auto& rows=mesh.blocks[mixed[i]].detail->events;
        rows.resize(plans[i].count);
        plans[i].each(mesh.origin(mixed[i]),[&](std::size_t j,const LocalIndex& p){
            bodies(certified(i,j,p),rows[j]);
        });
    });
    parallel(mixed.size(),lanes(events,2048),work,[&](std::size_t i){
        auto& rows=mesh.blocks[mixed[i]].detail->events;
        plans[i].each(mesh.origin(mixed[i]),[&](std::size_t j,const LocalIndex& p){
            walls(certified(i,j,p),rows[j],mesh,n,p);
        });
    });
    return std::nullopt;
}

template<class T> T checked(Result<T> result){
    rethrow_numeric_environment_failure(result.diagnostics);
    if(!result){
        const auto& d=result.diagnostics.front();
        fail(d.code,d.message,d.location);
    }
    return std::move(*result.value);
}
} // namespace quad

bool try_quadratic_connectivity(const CheckedDefinition& def,const SourceId& source,
        const MaterialTopologyRequest& request,ConnectivityData& data,AnalysisWork& work){
    geometry_internal::Ledger ledger(work);
    // Only the caller's cumulative record budget applies to this adapter.
    ledger.limits.proof_records=std::numeric_limits<std::size_t>::max();
    RootRelationLimits limits;
    root_relation::Algebra math(limits,ledger.w);
    std::optional<quad::Quadratic> p;
    std::optional<quad::Envelope> envelope;
    std::vector<quad::Quadratic> forms;
    try{
        envelope=quad::lower_envelope(def,source,data.grid,math,forms);
        if(!envelope)p=quad::lower(def,source,math);
    }catch(const root_relation::NonCertificate&){mother_check(work);}
    std::optional<convex::Field> partition;
    if(!p&&!envelope){
        partition=convex::lower(def,source,math);
        mother_check(work);
        if(!partition)partition=convex::lower_profiles(def,source,math);
        mother_check(work);
        if(!partition)return false;
    }
    mother_string(work,source.value);
    auto mesh=std::make_shared<QuadraticConnectivity>(def,source);
    for(auto s:{Sign::Negative,Sign::Positive}){
        auto label=quad::checked(interpret_with_work(def,{{source,s,Domain::Valid,{}}},work));
        if(!label.query.diagnostics.empty()){
            const auto& d=label.query.diagnostics.front();
            fail(d.code,d.message,d.location);
        }
        quad::ensure(label.complete&&label.query.state==MaterialState::Interior&&label.query.material,
                     "source sign has no unique material");
        data.labels.push_back(std::move(label.query));
    }
    quad::ensure(data.labels[0].material!=data.labels[1].material,"source does not separate two materials");
    if(envelope){
        const auto unresolved=std::visit([&](const auto& field){
            mesh->envelope=true;mesh->maximum=field.maximum;
            return quad::construct(field,*mesh,data,request,work);
        },*envelope);
        if(unresolved){
            // Nothing has been published. Retain the work charges and
            // the strict sign certificates until exact clipping finishes.
            envelope.reset();
            partition=convex::lower(def,source,math);
            mother_check(work);
            if(!partition){
                const auto& first=data.grid.original.first_cell;
                const auto at=[&](int i){return std::to_string(first[i]+static_cast<std::int64_t>((*unresolved)[i]));};
                fail("CONNECTIVITY_ENVELOPE_UNRESOLVED","cannot certify every branch and sign partition",
                     "quadratic envelope cell "+at(0)+","+at(1)+","+at(2));
            }
        }
    }else if(p){
        bool small=false;
        quad::Table<mpz_class> raw;
        try{raw=quad::samples(*p,data.grid,*mesh,math,work,small);}
        catch(const root_relation::NonCertificate& e){
            mother_check(work);
            fail(e.diagnostic.code,e.diagnostic.message,e.diagnostic.location);
        }
        if(small){
            auto table=quad::compact(raw,work);raw={};
            quad::ranges(table,work);
            quad::construct(quad::Single<std::int64_t>{table},*mesh,data,request,work);
        }else{
            quad::ranges(raw,work);
            quad::construct(quad::Single<mpz_class>{raw},*mesh,data,request,work);
        }
    }
    if(partition){
        // An undecided cut does not invalidate strict whole-block or
        // whole-cell bounds. Reuse only those completed sign proofs.
        convex::StrictCellSign prior;
        if(!mesh->blocks.empty())prior=[&](const LocalIndex& p)->std::optional<unsigned>{
            const auto& block=mesh->block(p);
            const auto code=block.detail?block.detail->codes[quad::offset(p)]:block.code;
            if(code==quad::negative)return 0;
            if(code==quad::positive)return 1;
            return {};
        };
        convex::assemble(def,source,std::move(*partition),request,data,ledger.w,prior);
    }
    if(data.stats.fragments>data.stats.cells){
        for(const auto& selector:def.input().surfaces)
            if(selector.source==source)mother_string(work,selector.tag.value);
        const auto side=[&](unsigned s){
            const auto& id=data.labels[s].material;
            mother_string(work,id->value);
            return SurfaceSideEvidence{SurfaceSideKind::KnownMaterial,id};
        };
        mother_record(work,4);
        auto tags=quad::checked(surfaces_with_work(def,source,side(0),side(1),work));
        quad::ensure(tags.complete,"incomplete EB surface labels");
        mesh->tags=std::move(tags.tags);
    }
    if(data.convex){
        if(data.stats.fragments>data.stats.cells){
            mother_record(work,1);
            data.surfaces.push_back({false,{0,1},std::move(mesh->tags)});
        }
    }else{
        if(p)mesh->forms.push_back(std::move(*p));
        else mesh->forms=std::move(forms);
        data.quadratic=std::move(mesh);
    }
    return true;
}

QuadraticCellView quadratic_cell(const QuadraticConnectivity& mesh,LocalIndex p){
    return mesh.cell(p).view();
}

void walk_quadratic(const ConnectivityData& data,const FragmentAddress* body,void* context,
                    void(*callback)(void*,const ConnectivityFace&,unsigned)){
    static const std::vector<SurfaceTag> empty;
    const auto& mesh=*data.quadratic;
    const auto& n=data.grid.cell_shape;
    const auto emit=[&](const ConnectivityFace& face){
        if(!body){callback(context,face,0);return;}
        for(unsigned s=0;s<2;++s){
            const auto& owner=face.sides[s];
            if(owner&&owner->cell==body->cell&&owner->local==body->local)callback(context,face,s);
        }
    };
    const auto visit=[&](LocalIndex p){
        const auto cell=mesh.cell(p);
        if(body&&body->local>=cell.view().count)throw std::out_of_range("material connectivity local fragment");
        auto physical=data.grid.original.first_cell;
        for(int a=0;a<3;++a)physical[a]+=static_cast<std::int64_t>(p[a]);
        for(int a=0;a<3;++a)for(unsigned upper=0;upper<2;++upper){
            if(!body&&p[a]&&!upper)continue;
            auto anchor=physical;
            if(upper)++anchor[a];
            const bool lower=p[a]+upper>0,higher=p[a]+upper<n[a];
            auto low=anchor;
            if(lower)--low[a];
            auto q=p;
            const auto* left=cell.event;
            const auto* right=cell.event;
            if(!upper){
                if(lower)--q[a];
                left=lower?mesh.cell(q).event:nullptr;
            }else if(!left){
                ++q[a];right=higher?mesh.cell(q).event:nullptr;
            }
            const auto* group=left?&left->walls[2*a+1]:right?&right->walls[2*a]:nullptr;
            const auto role=lower&&higher?FaceRole::OrdinaryChannel:FaceRole::PhysicalExterior;
            const unsigned count=group?group->count:1;
            for(unsigned i=0;i<count;++i){
                std::array<std::optional<FragmentAddress>,2> sides{};
                if(lower)sides[0]=FragmentAddress{low,group?std::size_t(group->parts[i].low):0};
                if(higher)sides[1]=FragmentAddress{anchor,group?std::size_t(group->parts[i].high):0};
                emit({{anchor,a,i},role,sides,nullptr,empty});
            }
        }
        if(!cell.event)return;
        const auto& group=cell.event->interface;
        for(unsigned i=0;i<group.count;++i){
            const auto& part=group.parts[i];
            emit({{physical,3,i},FaceRole::MaterialInterface,
                  {FragmentAddress{physical,part.low},FragmentAddress{physical,part.high}},
                  &mesh.source,mesh.tags});
        }
    };
    if(body){visit(data.checked(body->cell));return;}
    for(std::size_t i=0;i<n[0];++i)
        for(std::size_t j=0;j<n[1];++j)
            for(std::size_t k=0;k<n[2];++k)visit({i,j,k});
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-12-17 16:25 +0800 | Kunpeng Zhong | create (Codex-assisted)
// 2026-12-17 16:32 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-18 12:11 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-18 12:18 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-18 12:33 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-19 23:51 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 00:02 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 00:13 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 00:17 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 00:28 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 01:46 +0800 | Kunpeng Zhong | edit (Codex-assisted)
