#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace sl96 {
struct PcmGuard {
 double peak=0;
 std::uint64_t clips=0, nonfinite=0;
 void observe(double l,double r) noexcept {
  for(double x:{l,r}) {
   if(!std::isfinite(x)){++nonfinite;continue;}
   peak=std::max(peak,std::abs(x));
   clips+=std::abs(x)>1.;
  }
 }
 bool ok() const noexcept {return clips==0&&nonfinite==0;}
};
}
