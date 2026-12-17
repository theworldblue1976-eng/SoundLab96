#pragma once
#include "Core.hpp"
#include <vector>
namespace sl96 {
// Allocates in prepare/constructor only; sample() is allocation-free.
struct Effects {
 double sr,phase=0,chorus=0,delay=0;size_t pos=0;std::vector<double> l,r;
 explicit Effects(double rate):sr(rate),l(size_t(rate)+2),r(l.size()){}
 double tap(const std::vector<double>& b,double frames)const{double at=double(pos)-clamp(frames,1.,double(b.size()-2));if(at<0)at+=b.size();size_t i=size_t(at);double f=at-i;return b[i]*(1-f)+b[(i+1)%b.size()]*f;}
 void sample(double& a,double& b){if(chorus==0&&delay==0)return;double c1=tap(l,sr*(.018+.003*std::sin(phase))),c2=tap(r,sr*(.018+.003*std::sin(phase+2*pi/3)));double d1=tap(l,sr*.3082),d2=tap(r,sr*.3082);l[pos]=a+d2*.30*delay;r[pos]=b+d1*.30*delay;pos=(pos+1)%l.size();phase+=2*pi*.31/sr;if(phase>2*pi)phase-=2*pi;a=a*(1-.35*chorus)+c1*chorus*.45+d2*delay*.55;b=b*(1-.35*chorus)+c2*chorus*.45+d1*delay*.55;}
};
}
