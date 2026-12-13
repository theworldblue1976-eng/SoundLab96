#pragma once
#include <array>
#include <vector>
#include <cmath>
#include <algorithm>
namespace sl96 {
// Four damped feedback delay lines, orthogonal Hadamard mixing, stereo taps.
// Allocations only at prepare; creative algorithm, not a hardware emulation.
struct Space {
 std::array<std::vector<double>,4> lines;
 std::array<size_t,4> pos{};
 std::array<double,4> damp{};
 explicit Space(double sr){const double ms[]={.0297,.0371,.0411,.0437};for(int i=0;i<4;++i)lines[i].resize(std::max<size_t>(2,size_t(sr*ms[i])));}
 void sample(double& l,double& r,double wet) noexcept{
  std::array<double,4> x{};for(int i=0;i<4;++i){double z=lines[i][pos[i]];damp[i]+=.32*(z-damp[i]);x[i]=damp[i];}
  const double a=.5*(x[0]+x[1]+x[2]+x[3]),b=.5*(x[0]-x[1]+x[2]-x[3]),c=.5*(x[0]+x[1]-x[2]-x[3]),d=.5*(x[0]-x[1]-x[2]+x[3]);
  const double in[]={l*.42,r*.42,l*.42,-r*.42},fb[]={a,b,c,d};
  for(int i=0;i<4;++i){lines[i][pos[i]]=in[i]+.86*fb[i];pos[i]=(pos[i]+1)%lines[i].size();}
  l+=wet*.5*(x[0]+x[1]-x[2]+x[3]);r+=wet*.5*(x[0]-x[1]+x[2]+x[3]);
 }
};
}
