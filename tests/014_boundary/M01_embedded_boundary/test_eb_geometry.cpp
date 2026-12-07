#include "eb/eb_boundary.hpp"
#include "eb/eb_geometry.hpp"
#include "eb/sampled_sdf.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
#include <unistd.h>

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
  CaseDefinition sphere_tiny;
  sphere_tiny.name="sphere-1e-8x";
  sphere_tiny.level=[](const Vec3& p){return 1e-8*(norm(p)-0.25);};
  const auto gs1=build_local_geometry(16,EBCase::ExternalAnalytic,false,4,comm,1,
                                      weighted,nullptr,true,&sphere_unit);
  const auto gs10=build_local_geometry(16,EBCase::ExternalAnalytic,false,4,comm,1,
                                       weighted,nullptr,true,&sphere_scaled);
  const auto gst=build_local_geometry(16,EBCase::ExternalAnalytic,false,4,comm,1,
                                      weighted,nullptr,true,&sphere_tiny);
  const auto m1=measure(gs1,comm);
  const auto m10=measure(gs10,comm);
  const auto mt=measure(gst,comm);
  check(m1.closure<1e-11,"unit sphere cut area vectors fail closure");
  check(m10.closure<1e-11,"10x scaled sphere cut area vectors fail closure");
  check(mt.closure<1e-11,"1e-8x scaled sphere cut area vectors fail closure");
  check(std::abs(m1.volume-m10.volume)<1e-12 && std::abs(m1.volume-mt.volume)<1e-12,
        "scaled sphere changed volume");
  check(std::abs(m1.wall-m10.wall)<1e-12 && std::abs(m1.wall-mt.wall)<1e-12,
        "scaled sphere changed wall area");

  // Built-in cases (including trim_covered=true) must also preserve closure.
  const auto g_cap=build_local_geometry(16,EBCase::Capacitor,true,2,comm,1,
                                        weighted,nullptr,true);
  check(measure(g_cap,comm).closure<1e-11,"Capacitor trim_covered fails closure");
  const auto g_ic=build_local_geometry(16,EBCase::InclinedCaps,false,0,comm,1,
                                       weighted,nullptr,true);
  check(measure(g_ic,comm).closure<1e-11,"InclinedCaps halo=0 fails closure");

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
      bool threw_oor=false;
      try { (void)small.vertex_level(0,0,0); }
      catch (const std::out_of_range&) { threw_oor=true; }
      check(threw_oor,"empty MPI rank vertex_level(0,0,0) must throw out_of_range");
      check(std::abs(small.face_surface(0,0,0,0).area-small.h*small.h)<1e-15,
            "empty MPI rank face_surface must still evaluate in-domain face safely");
    }
    const auto small_total=measure(small,comm);
    check(small_total.owned==4*4*4,"empty-rank partition lost cells");

    // Regression: when an unresolved thin cylinder (diameter ~1.1 cells on 16^3)
    // causes geometry construction to fail on ONLY ONE MPI rank (with halo=0),
    // every rank on comm must collectively throw std::runtime_error (including
    // when another rank has an empty partition) instead of hanging.
    CaseDefinition one_sided_thin_cyl;
    one_sided_thin_cyl.name="one-sided-thin-cylinder";
    one_sided_thin_cyl.level=[](const Vec3& p) {
      constexpr double radius=0.55/16.0;
      return std::hypot(p[0]-0.21875,p[1]-0.03125)-radius;
    };
    int caught=0;
    bool has_refine_hint=false;
    try {
      (void)build_local_geometry(16,EBCase::ExternalAnalytic,false,0,comm,1,
                                 false,nullptr,true,&one_sided_thin_cyl);
    } catch (const std::runtime_error& err) {
      caught=1;
      has_refine_hint=std::string(err.what()).find("refine the Cartesian grid")!=std::string::npos;
    }
    int total_caught=0;
    int all_hint=0;
    const int hint_flag=has_refine_hint ? 1 : 0;
    MPI_Allreduce(&caught,&total_caught,1,MPI_INT,MPI_SUM,comm);
    MPI_Allreduce(&hint_flag,&all_hint,1,MPI_INT,MPI_MIN,comm);
    check(total_caught==size,"MPI ranks did not collectively fail on unresolved geometry");
    check(all_hint==1,"collective MPI failure lost the grid refinement message");

    // Same collective failure check when at least one MPI rank owns 0 cells
    // (n=16 with alignment=16 leaves only one owning rank and empty peers).
    int empty_caught=0;
    try {
      (void)build_local_geometry(16,EBCase::ExternalAnalytic,false,4,comm,16,
                                 false,nullptr,true,&one_sided_thin_cyl);
    } catch (const std::runtime_error&) {
      empty_caught=1;
    }
    int total_empty_caught=0;
    MPI_Allreduce(&empty_caught,&total_empty_caught,1,MPI_INT,MPI_SUM,comm);
    check(total_empty_caught==size,"empty MPI rank missed collective build failure");

    // Once refined to 32^3 and 64^3, a thin cylinder of diameter 1.1/16 crossing
    // the MPI split plane must succeed with halo=0, close on all cells, and
    // match open areas on shared MPI faces.
    CaseDefinition crossing_thin_cyl;
    crossing_thin_cyl.name="crossing-thin-cylinder";
    crossing_thin_cyl.level=[](const Vec3& p) {
      constexpr double radius=0.55/16.0;
      const Vec3 axis{0.6,0.8,0.0};
      const Vec3 rel=p-Vec3{0.005,0.015,-0.01};
      const double axial=dot(rel,axis);
      return norm(rel-axis*axial)-radius;
    };
    for (const int fine_n : {32,64}) {
      const auto g_fine=build_local_geometry(fine_n,EBCase::ExternalAnalytic,false,0,
                                             comm,1,false,nullptr,true,&crossing_thin_cyl);
      const auto m_fine=measure(g_fine,comm);
      check(m_fine.owned==static_cast<double>(fine_n)*fine_n*fine_n,
            "refined thin-cylinder partition lost cells");
      check(m_fine.closure<1e-11,"refined thin-cylinder fails closure");
      if (size==2) {
        const int fq=fine_n/2;
        const int fcount=fine_n*fine_n;
        const double farea=g_fine.h*g_fine.h;
        std::vector<double> fl(static_cast<std::size_t>(fcount),0.0);
        std::vector<double> fr(static_cast<std::size_t>(fcount),0.0);
        for (int k=0; k<fine_n; ++k) {
          for (int j=0; j<fine_n; ++j) {
            const auto idx=static_cast<std::size_t>(k*fine_n+j);
            if (g_fine.partition.owns(fq-1,j,k)) fl[idx]=g_fine.face_surface(0,fq,j,k).area;
            if (g_fine.partition.owns(fq,j,k)) fr[idx]=g_fine.face_surface(0,fq,j,k).area;
          }
        }
        std::vector<double> gfl(static_cast<std::size_t>(fcount),0.0);
        std::vector<double> gfr(static_cast<std::size_t>(fcount),0.0);
        MPI_Allreduce(fl.data(),gfl.data(),fcount,MPI_DOUBLE,MPI_SUM,comm);
        MPI_Allreduce(fr.data(),gfr.data(),fcount,MPI_DOUBLE,MPI_SUM,comm);
        for (int idx=0; idx<fcount; ++idx) {
          const auto i=static_cast<std::size_t>(idx);
          check(std::abs(gfl[i]-gfr[i])<1e-13*farea,
                "refined thin-cylinder halo=0 shared MPI face areas disagree");
        }
      }
    }
  }

  // Regression: shared MPI faces must produce identical open areas across both
  // ranks even when halo=0, and agree with halo=1 while preserving closure.
  if (size==2 && !weighted) {
    constexpr int cn=16;
    const double ch=1.0/cn;
    const double face_area=ch*ch;
    auto check_shared_faces=[&](const CaseDefinition& cyl_case,const char* label) {
      const auto g0=build_local_geometry(cn,EBCase::ExternalAnalytic,false,0,comm,1,
                                         false,nullptr,true,&cyl_case);
      const auto g1=build_local_geometry(cn,EBCase::ExternalAnalytic,false,1,comm,1,
                                         false,nullptr,true,&cyl_case);
      const auto m0=measure(g0,comm);
      const auto m1=measure(g1,comm);
      check(m0.closure<1e-11,"halo=0 cylinder cut cells fail closure");
      check(m1.closure<1e-11,"halo=1 cylinder cut cells fail closure");
      check(std::abs(m0.volume-m1.volume)<1e-12,"halo=0 and halo=1 volumes disagree");
      check(std::abs(m0.wall-m1.wall)<1e-12,"halo=0 and halo=1 wall areas disagree");

      const int q=cn/2;
      const int count=cn*cn;
      std::vector<double> left0(static_cast<std::size_t>(count),0.0);
      std::vector<double> right0(static_cast<std::size_t>(count),0.0);
      std::vector<double> left1(static_cast<std::size_t>(count),0.0);
      std::vector<double> right1(static_cast<std::size_t>(count),0.0);
      for (int k=0; k<cn; ++k) {
        for (int j=0; j<cn; ++j) {
          const std::size_t idx=static_cast<std::size_t>(k*cn+j);
          if (g0.partition.owns(q-1,j,k)) {
            left0[idx]=g0.face_surface(0,q,j,k).area;
            left1[idx]=g1.face_surface(0,q,j,k).area;
          }
          if (g0.partition.owns(q,j,k)) {
            right0[idx]=g0.face_surface(0,q,j,k).area;
            right1[idx]=g1.face_surface(0,q,j,k).area;
          }
        }
      }
      std::vector<double> gl0(static_cast<std::size_t>(count),0.0);
      std::vector<double> gr0(static_cast<std::size_t>(count),0.0);
      std::vector<double> gl1(static_cast<std::size_t>(count),0.0);
      std::vector<double> gr1(static_cast<std::size_t>(count),0.0);
      MPI_Allreduce(left0.data(),gl0.data(),count,MPI_DOUBLE,MPI_SUM,comm);
      MPI_Allreduce(right0.data(),gr0.data(),count,MPI_DOUBLE,MPI_SUM,comm);
      MPI_Allreduce(left1.data(),gl1.data(),count,MPI_DOUBLE,MPI_SUM,comm);
      MPI_Allreduce(right1.data(),gr1.data(),count,MPI_DOUBLE,MPI_SUM,comm);
      int partial_faces=0;
      for (int idx=0; idx<count; ++idx) {
        const auto i=static_cast<std::size_t>(idx);
        check(std::abs(gl0[i]-gr0[i])<1e-13*face_area,
              (std::string(label)+": halo=0 shared MPI face open areas disagree").c_str());
        check(std::abs(gl0[i]-gl1[i])<1e-13*face_area &&
              std::abs(gr0[i]-gr1[i])<1e-13*face_area,
              (std::string(label)+": halo=0 and halo=1 shared face open areas disagree").c_str());
        if (gl0[i]>1e-9*face_area && gl0[i]<(1.0-1e-9)*face_area) ++partial_faces;
      }
      check(partial_faces>0,"shared MPI face regression must exercise cut faces");
    };

    // Off-center oblique cylinder and finite solid cylinder crossing x=0.
    CaseDefinition oblique_cyl;
    oblique_cyl.name="oblique-cylinder";
    oblique_cyl.level=[](const Vec3& p) {
      const Vec3 axis=Vec3{0.35,0.9,0.25}/std::sqrt(0.35*0.35+0.9*0.9+0.25*0.25);
      const Vec3 rel=p-Vec3{-0.03,0.02,-0.01};
      const double axial=dot(rel,axis);
      const double radial=norm(rel-axis*axial);
      return 0.21-radial;
    };
    check_shared_faces(oblique_cyl,"oblique-cylinder");

    // Resolved unit-gradient annular cylinder (R_in=0.25, R_out=0.315) grazing
    // the MPI split plane x=0 so all 4 face corners stay positive while the
    // refined face is ~78.96% open, and only the left adjacent cell triggers
    // cell_near_boundary (reproducing the halo=0 rank mismatch before the fix).
    CaseDefinition grazing_cyl;
    grazing_cyl.name="grazing-annular-cylinder";
    grazing_cyl.level=[](const Vec3& p) {
      const double r=std::hypot(p[0]+0.24959,p[1]-0.031);
      return std::min(r-0.25,0.315-r);
    };
    check_shared_faces(grazing_cyl,"grazing-annular-cylinder");
  }

  // Regression: a SampledSdf wall right next to the sampled domain boundary
  // (e.g. rounded box wall at x=0.499999 with SDF covering [-0.5, 0.5]) must
  // keep normal-derivative probes inside the sampled box instead of throwing.
  if (!weighted) {
    int rank=0;
    MPI_Comm_rank(comm,&rank);
    std::string path_str;
    if (rank==0) {
      const auto temp_path=std::filesystem::temp_directory_path()/
          ("eb_m01_rounded_box_edge_"+std::to_string(static_cast<long long>(::getpid()))+".sdf");
      path_str=temp_path.string();
      constexpr std::int64_t sn=33;
      const double ds=1.0/static_cast<double>(sn-1);
      const double radius=0.08;
      const double bx=0.499999-radius;
      const double by=0.42-radius;
      const double bz=0.42-radius;
      std::ostringstream header;
      header.imbue(std::locale::classic());
      header<<std::setprecision(17)
            <<"EB_SDF_V1\n"<<sn<<' '<<sn<<' '<<sn<<'\n'
            <<-0.5<<' '<<-0.5<<' '<<-0.5<<'\n'
            <<ds<<' '<<ds<<' '<<ds<<'\n';
      const std::string header_str=header.str();
      std::vector<unsigned char> payload(static_cast<std::size_t>(sn*sn*sn)*4);
      std::size_t offset=0;
      for (std::int64_t k=0; k<sn; ++k) {
        const double z=-0.5+static_cast<double>(k)*ds;
        for (std::int64_t j=0; j<sn; ++j) {
          const double y=-0.5+static_cast<double>(j)*ds;
          for (std::int64_t i=0; i<sn; ++i) {
            const double x=-0.5+static_cast<double>(i)*ds;
            const double qx=std::abs(x)-bx;
            const double qy=std::abs(y)-by;
            const double qz=std::abs(z)-bz;
            const double ox=std::max(qx,0.0);
            const double oy=std::max(qy,0.0);
            const double oz=std::max(qz,0.0);
            const double outside=std::sqrt(ox*ox+oy*oy+oz*oz);
            const double inside=std::min(std::max({qx,qy,qz}),0.0);
            const float value=static_cast<float>(radius-(outside+inside));
            std::uint32_t bits=0;
            std::memcpy(&bits,&value,sizeof(bits));
            for (int b=0; b<4; ++b) {
              payload[offset++]=static_cast<unsigned char>((bits>>(8*b))&0xffu);
            }
          }
        }
      }
      std::ofstream out(temp_path,std::ios::binary|std::ios::trunc);
      check(static_cast<bool>(out),"cannot create temporary rounded-box SDF");
      out.write(header_str.data(),static_cast<std::streamsize>(header_str.size()));
      out.write(reinterpret_cast<const char*>(payload.data()),
                static_cast<std::streamsize>(payload.size()));
      check(static_cast<bool>(out),"cannot write temporary rounded-box SDF");
    }
    int path_len=static_cast<int>(path_str.size());
    MPI_Bcast(&path_len,1,MPI_INT,0,comm);
    if (rank!=0) path_str.resize(static_cast<std::size_t>(path_len));
    MPI_Bcast(path_str.data(),path_len,MPI_CHAR,0,comm);
    MPI_Barrier(comm);
    try {
      const SampledSdfInput edge_input{eb::SampledSdf::open(path_str)};
      const auto g_edge=build_local_geometry(16,EBCase::SampledSdf,false,1,comm,1,
                                             false,&edge_input,true);
      const auto edge_total=measure(g_edge,comm);
      check(edge_total.owned==16*16*16,"near-edge rounded-box SDF partition lost cells");
      check(edge_total.volume>0.5 && edge_total.wall>3.0,
            "near-edge rounded-box SDF volume or wall area invalid");
      check(edge_total.closure<1e-11,"near-edge rounded-box SDF fails closure");
    } catch (...) {
      MPI_Barrier(comm);
      if (rank==0) std::filesystem::remove(path_str);
      throw;
    }
    MPI_Barrier(comm);
    if (rank==0) std::filesystem::remove(path_str);

    // Regression: when a sphere extends past the computational domain boundary
    // (e.g. x=0.503 while the 16^3 domain stops at 0.5) and the sampled SDF
    // covers out to 0.5625, boundary projection must use the actual sampled
    // range (and be unbounded for analytic level functions) rather than
    // clamping at 0.5 and failing.
    CaseDefinition crossing_sphere;
    crossing_sphere.name="domain-crossing-sphere";
    crossing_sphere.level=[](const Vec3& p){return 0.503-norm(p);};
    const auto g_cross_analytic=build_local_geometry(16,EBCase::ExternalAnalytic,false,1,
                                                     comm,1,false,nullptr,true,&crossing_sphere);
    check(measure(g_cross_analytic,comm).closure<1e-11,
          "analytic domain-crossing sphere fails closure");

    std::string ext_path_str;
    if (rank==0) {
      const auto ext_path=std::filesystem::temp_directory_path()/
          ("eb_m01_crossing_sphere_"+std::to_string(static_cast<long long>(::getpid()))+".sdf");
      ext_path_str=ext_path.string();
      constexpr std::int64_t sn=37;
      const double ds=1.125/static_cast<double>(sn-1);  // [-0.5625, 0.5625]
      std::ostringstream header;
      header.imbue(std::locale::classic());
      header<<std::setprecision(17)
            <<"EB_SDF_V1\n"<<sn<<' '<<sn<<' '<<sn<<'\n'
            <<-0.5625<<' '<<-0.5625<<' '<<-0.5625<<'\n'
            <<ds<<' '<<ds<<' '<<ds<<'\n';
      const std::string header_str=header.str();
      std::vector<unsigned char> payload(static_cast<std::size_t>(sn*sn*sn)*4);
      std::size_t offset=0;
      for (std::int64_t k=0; k<sn; ++k) {
        const double z=-0.5625+static_cast<double>(k)*ds;
        for (std::int64_t j=0; j<sn; ++j) {
          const double y=-0.5625+static_cast<double>(j)*ds;
          for (std::int64_t i=0; i<sn; ++i) {
            const double x=-0.5625+static_cast<double>(i)*ds;
            const float value=static_cast<float>(0.503-std::sqrt(x*x+y*y+z*z));
            std::uint32_t bits=0;
            std::memcpy(&bits,&value,sizeof(bits));
            for (int b=0; b<4; ++b) {
              payload[offset++]=static_cast<unsigned char>((bits>>(8*b))&0xffu);
            }
          }
        }
      }
      std::ofstream out(ext_path,std::ios::binary|std::ios::trunc);
      check(static_cast<bool>(out),"cannot create temporary crossing-sphere SDF");
      out.write(header_str.data(),static_cast<std::streamsize>(header_str.size()));
      out.write(reinterpret_cast<const char*>(payload.data()),
                static_cast<std::streamsize>(payload.size()));
      check(static_cast<bool>(out),"cannot write temporary crossing-sphere SDF");
    }
    int ext_len=static_cast<int>(ext_path_str.size());
    MPI_Bcast(&ext_len,1,MPI_INT,0,comm);
    if (rank!=0) ext_path_str.resize(static_cast<std::size_t>(ext_len));
    MPI_Bcast(ext_path_str.data(),ext_len,MPI_CHAR,0,comm);
    MPI_Barrier(comm);
    try {
      const SampledSdfInput ext_input{eb::SampledSdf::open(ext_path_str)};
      const auto g_ext=build_local_geometry(16,EBCase::SampledSdf,false,1,comm,1,
                                            false,&ext_input,true);
      const auto ext_total=measure(g_ext,comm);
      check(ext_total.owned==16*16*16,"crossing-sphere SDF partition lost cells");
      check(ext_total.volume>0.5 && ext_total.wall>2.5,
            "crossing-sphere SDF volume or wall area invalid");
      check(ext_total.closure<1e-11,"crossing-sphere SDF fails closure");
    } catch (...) {
      MPI_Barrier(comm);
      if (rank==0) std::filesystem::remove(ext_path_str);
      throw;
    }
    MPI_Barrier(comm);
    if (rank==0) std::filesystem::remove(ext_path_str);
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
