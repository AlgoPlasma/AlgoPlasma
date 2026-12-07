#include "eb/eb_boundary.hpp"
#include "eb/eb_geometry.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace eb::parallel;

namespace {

void check(bool ok,const char* message) {
  if (!ok) throw std::runtime_error(message);
}

struct Measure {
  double owned=0,volume=0,wall=0,closure=0;
};

Measure measure(const LocalGeometry& g,MPI_Comm comm) {
  Measure local;
  for (int k=g.box_lo[2]; k<=g.box_hi[2]; ++k)
    for (int j=g.box_lo[1]; j<=g.box_hi[1]; ++j)
      for (int i=g.box_lo[0]; i<=g.box_hi[0]; ++i) {
        if (!g.partition.owns(i,j,k)) continue;
        ++local.owned;
        const auto& cell=*g.cell_at(i,j,k);
        local.volume+=cell.volume;
        local.wall+=cell.boundary.area;
        if (cell.boundary.area==0) continue;
        const std::array<int,3> pos{i,j,k};
        Vec3 closure=cell.boundary.area_vector;
        for (int axis=0;axis<3;++axis) {
          const auto low=g.face_surface(axis,pos[axis],pos[(axis+1)%3],pos[(axis+2)%3]);
          const auto high=g.face_surface(axis,pos[axis]+1,pos[(axis+1)%3],pos[(axis+2)%3]);
          closure[axis]+=high.area-low.area;
        }
        local.closure=std::max(local.closure,norm(closure)/(g.h*g.h));
      }
  const std::array<double,3> in{local.owned,local.volume,local.wall};
  std::array<double,3> out{};
  MPI_Allreduce(in.data(),out.data(),3,MPI_DOUBLE,MPI_SUM,comm);
  Measure result{out[0],out[1],out[2],0.0};
  MPI_Allreduce(&local.closure,&result.closure,1,MPI_DOUBLE,MPI_MAX,comm);
  return result;
}

void test_analytic(MPI_Comm comm,bool weighted) {
  constexpr int n=16;
  constexpr double slope=0.17;
  CaseDefinition plane;
  plane.name="oblique-wall";
  plane.level=[](const Vec3& p){return p[2]-slope*p[0]+0.08;};
  const auto g=build_local_geometry(n,EBCase::ExternalAnalytic,false,4,comm,2,
                                    weighted,nullptr,true,&plane);
  const auto total=measure(g,comm);
  const double area=std::sqrt(1.0+slope*slope);
  check(total.owned==n*n*n,"analytic partition must own every cell once");
  check(std::abs(total.volume-0.58)<2e-11,"oblique cut volume disagrees");
  check(std::abs(total.wall-area)<2e-11,"oblique wall area disagrees");
  check(total.closure<2e-10,"oblique cut area vectors fail closure");

  const Vec3 gradient{0.13,-0.27,0.43};
  const Vec3 normal=Vec3{slope,0.0,-1.0}/area;
  const auto value=[gradient](const Vec3& p){return 1.2+dot(p,gradient);};
  double local_area=0.0,local_error=0.0;
  for (const auto& wall:build_wall_stencils(g)) {
    const auto id=wall.cell_id;
    check(g.partition.owns(id%n,(id/n)%n,id/n/n),"foreign wall owner");
    check(dot(wall.outward_normal,normal)>1.0-1e-11,"wall normal points the wrong way");
    double derivative=wall.wall_coefficient*value(wall.point);
    for (const auto& [cell,coefficient]:wall.cell_coefficients) {
      const auto* sample=g.cell_at(cell%n,(cell/n)%n,cell/n/n);
      check(sample && sample->active(),"wall stencil samples an inactive cell");
      derivative+=coefficient*value(g.center(cell%n,(cell/n)%n,cell/n/n));
    }
    local_area+=wall.normal_area;
    local_error=std::max(local_error,std::abs(derivative-dot(gradient,normal)));
  }
  double global_area=0.0,global_error=0.0;
  MPI_Allreduce(&local_area,&global_area,1,MPI_DOUBLE,MPI_SUM,comm);
  MPI_Allreduce(&local_error,&global_error,1,MPI_DOUBLE,MPI_MAX,comm);
  check(std::abs(global_area-area)<2e-11,"wall stencils omitted an owned wall");
  check(global_error<2e-10,"wall derivative fails on an affine field");

  CaseDefinition rectangle;
  rectangle.level=[](const Vec3&){return 1.0;};
  rectangle.domain_cells={8,12,16};
  const auto rectangular=build_local_geometry(n,EBCase::ExternalAnalytic,false,4,comm,2,
                                              weighted,nullptr,true,&rectangle);
  const auto box=measure(rectangular,comm);
  check(rectangular.domain_cells==rectangle.domain_cells,"rectangular extent lost");
  check(box.owned==8*12*16 && std::abs(box.volume-0.375)<2e-12,
        "rectangular partition or volume incorrect");
  check(box.wall==0.0 && build_wall_stencils(rectangular).empty(),
        "all-gas rectangle has an embedded wall");

  // Regression: equivalent scaled sphere level functions (f vs 10*f) must
  // refine cut cells and open faces consistently and preserve Gauss closure.
  CaseDefinition sphere_unit;
  sphere_unit.name="sphere-1x";
  sphere_unit.level=[](const Vec3& p){return norm(p)-0.25;};
  CaseDefinition sphere_scaled;
  sphere_scaled.name="sphere-10x";
  sphere_scaled.level=[](const Vec3& p){return 10.0*(norm(p)-0.25);};
  const auto gs1=build_local_geometry(16,EBCase::ExternalAnalytic,false,4,comm,1,
                                      weighted,nullptr,true,&sphere_unit);
  const auto gs10=build_local_geometry(16,EBCase::ExternalAnalytic,false,4,comm,1,
                                       weighted,nullptr,true,&sphere_scaled);
  const auto m1=measure(gs1,comm);
  const auto m10=measure(gs10,comm);
  check(m1.closure<1e-11,"unit sphere cut area vectors fail closure");
  check(m10.closure<1e-11,"10x scaled sphere cut area vectors fail closure");
  check(std::abs(m1.volume-m10.volume)<1e-12,"10x scaled sphere changed volume");
  check(std::abs(m1.wall-m10.wall)<1e-12,"10x scaled sphere changed wall area");

  // Regression: when alignment leaves an MPI rank with zero owned cells,
  // its local box must stay empty even with a positive halo.
  int size=1;
  MPI_Comm_size(comm,&size);
  if (size>=2 && !weighted) {
    CaseDefinition all_gas;
    all_gas.name="empty-rank-check";
    all_gas.level=[](const Vec3&){return 1.0;};
    const auto small=build_local_geometry(4,EBCase::ExternalAnalytic,false,4,comm,4,
                                          false,nullptr,true,&all_gas);
    const bool owns_any=small.partition.hi[0]>=small.partition.lo[0] &&
                        small.partition.hi[1]>=small.partition.lo[1] &&
                        small.partition.hi[2]>=small.partition.lo[2];
    if (!owns_any) {
      check(small.empty(),"empty MPI rank must report empty()");
      check(!small.in_box(0,0,0),"empty MPI rank must report in_box(0,0,0)==false");
      check(small.cell_at(0,0,0)==nullptr,"empty MPI rank cell_at must return nullptr");
      check(build_wall_stencils(small).empty(),"empty MPI rank wall stencils must be empty");
    }
    const auto small_total=measure(small,comm);
    check(small_total.owned==4*4*4,"empty-rank partition lost cells");
  }
}

void test_sdf(MPI_Comm comm,const std::string& path) {
  const SampledSdfInput input{eb::SampledSdf::open(path)};
  const auto g=build_local_geometry(16,EBCase::SampledSdf,false,4,comm,1,false,&input,true);
  const auto total=measure(g,comm);
  const double radius=0.25;
  const double expected=1.0-(4.0/3.0)*std::acos(-1.0)*radius*radius*radius;
  check(total.owned==16*16*16,"SDF partition lost cells");
  check(total.wall>0.5 && std::abs(total.volume-expected)<0.003,"sampled sphere geometry disagrees");
}

}  // namespace

int main(int argc,char** argv) {
  int support=0,rank=0;
  MPI_Init_thread(&argc,&argv,MPI_THREAD_FUNNELED,&support);
  MPI_Comm_rank(MPI_COMM_WORLD,&rank);
  try {
    check(support>=MPI_THREAD_FUNNELED,"MPI_THREAD_FUNNELED required");
    if (argc==3 && std::string(argv[1])=="--sdf") test_sdf(MPI_COMM_WORLD,argv[2]);
    else test_analytic(MPI_COMM_WORLD,argc==2 && std::string(argv[1])=="--weighted");
    if (rank==0) std::cout<<"geometry and local wall checks passed\n";
  } catch (const std::exception& error) {
    std::cerr<<"rank "<<rank<<" "<<error.what()<<'\n';
    MPI_Abort(MPI_COMM_WORLD,1);
  }
  MPI_Finalize();
}

// M01 contribution history (Git author dates; edit times include timezone).
// 2026-11-15 22:19 +08:00 | Zhe Liu | git c67a98f
// 2026-11-29 14:20 +08:00 | Zhe Liu | edit (Codex-assisted)
