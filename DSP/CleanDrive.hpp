#pragma once
#include <array>
#include <cmath>
namespace sl96 {
// Opt-in nonlinear stage. 4x linear interpolation, tanh, 33-tap Blackman FIR
// decimation; four output-sample nominal delay. No allocations or hardware claim.
struct CleanDrive {
 std::array<double,33> z{};unsigned pos=0;double previous=0;
 static constexpr std::array<double,33> h={2.62549827206e-19, -6.89589757263e-05, -0.000150984330408, 0.000199352593649, 0.00142578609385, 0.00321911595634, 0.00387297893639, 0.000689620329927, -0.00795083546864, -0.019613912405, -0.0262210595705, -0.0162521792847, 0.019020319939, 0.0783687288312, 0.147513988047, 0.20345968938, 0.224976699855, 0.20345968938, 0.147513988047, 0.0783687288312, 0.019020319939, -0.0162521792847, -0.0262210595705, -0.019613912405, -0.00795083546864, 0.000689620329927, 0.00387297893639, 0.00321911595634, 0.00142578609385, 0.000199352593649, -0.000150984330408, -6.89589757263e-05, 2.62549827206e-19};
 double run(double x,double drive) noexcept {
  for(int i=1;i<=4;++i){z[pos]=std::tanh((previous+(x-previous)*(i*.25))*drive);pos=(pos+1)%z.size();}
  previous=x;double y=0;for(unsigned i=0;i<h.size();++i)y+=h[i]*z[(pos+h.size()-1-i)%h.size()];return y;
 }
};
}
