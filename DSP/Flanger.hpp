#pragma once
#include <vector>
#include <cmath>
#include <algorithm>
namespace sl96 {
struct Flanger {
 std::vector<double> l,r;size_t pos=0;double phase=0,sr;
 explicit Flanger(double rate):l(size_t(rate*.012)+4),r(l.size()),sr(rate){}
 double tap(const std::vector<double>& b,double frames)const noexcept{
  double t=double(pos)-frames;if(t<0)t+=b.size();auto i=size_t(t);return b[i]+(b[(i+1)%b.size()]-b[i])*(t-i);
 }
 void sample(double& a,double& b,double wet)noexcept{
  if(wet<=0)return;constexpr double tau=6.283185307179586;
  double x=tap(l,sr*(.003+.0025*std::sin(phase))),y=tap(r,sr*(.003+.0025*std::sin(phase+tau*.25)));
  l[pos]=a+.25*x;r[pos]=b+.25*y;pos=(pos+1)%l.size();phase+=tau*.18/sr;if(phase>=tau)phase-=tau;
  a+=(x-a)*wet*.45;b+=(y-b)*wet*.45;
 }
};
}
