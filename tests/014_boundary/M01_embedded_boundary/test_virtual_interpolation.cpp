#include "eb/virtual_interpolation.hpp"

#include <array>
#include <cmath>
#include <iostream>
#include <stdexcept>

using namespace eb::parallel;

namespace {

void check(bool ok,const char* message) {
  if (!ok) throw std::runtime_error(message);
}

}  // namespace

int main() {
  try {
    constexpr double h=0.05;
    const Vec3 normal{0.0,0.5,std::sqrt(0.75)};
    Surface wall;
    wall.area=2.0;
    wall.area_vector=normal*wall.area;
    wall.point={0.2,-0.1,0.3};
    for (double distance:{0.20*h,-0.15*h,0.0}) {
      const Vec3 target=wall.point-normal*distance;
      std::array<Vec3,8> centers{};
      std::array<double,8> values{};
      const double wall_value=2.5;
      for (int i=0;i<8;++i) {
        const Vec3 offset{0.5*(i&1 ? 1 : -1),0.5*(i&2 ? 1 : -1),
                          0.5*(i&4 ? 1 : -1)};
        centers[i]=target+offset*h;
        const double d=dot(wall.point-centers[i],normal);
        values[i]=wall_value+d*(1.7+0.3*offset[0]-0.2*offset[1]+0.4*offset[2]);
      }
      const auto interpolation=make_virtual_interpolation(wall,target,centers,8,h);
      check(interpolation.valid() && interpolation.order==VirtualInterpolationOrder::LinearSlope,
            "full-rank virtual interpolation did not use the local linear slope");
      check(std::abs(interpolation.apply(values,wall_value)-(wall_value+1.7*distance))<2e-13,
            "virtual interpolation fails on the boundary-constrained field");
      for (auto& value:values) value+=1.0;
      check(std::abs(interpolation.apply(values,wall_value+1.0)-(wall_value+1.0+1.7*distance))<2e-13,
            "reusing weights for a changed wall value failed");
      for (int i=0;i<2;++i) values[i]=wall_value+2.0*dot(wall.point-centers[i],normal);
      const auto fallback=make_virtual_interpolation(wall,target,centers,2,h);
      check(fallback.valid() && fallback.order==VirtualInterpolationOrder::NormalLinear,
            "rank-deficient samples did not fall back to a constant slope");
      check(std::abs(fallback.apply(values,wall_value)-(wall_value+2.0*distance))<2e-13,
            "constant-slope fallback is inaccurate");
    }
    const auto invalid=make_virtual_interpolation(Surface{},Vec3{},std::array<Vec3,8>{},8,h);
    check(!invalid.valid(),"zero-area surface must not produce a stencil");
    bool rejected=false;
    try { invalid.apply(std::array<double,8>{},0.0); }
    catch (const std::logic_error&) { rejected=true; }
    check(rejected,"invalid interpolation must reject evaluation");
    std::cout<<"virtual interpolation checks passed\n";
  } catch (const std::exception& error) {
    std::cerr<<error.what()<<'\n';
    return 1;
  }
}

// M01 contribution history (Git author dates; edit times include timezone).
// 2026-11-15 22:19 +08:00 | Zhe Liu | git c67a98f
// 2026-11-29 14:20 +08:00 | Zhe Liu | edit (Codex-assisted)
