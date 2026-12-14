#pragma once
#include "Core.hpp"
#include "Space.hpp"
#include <vector>
namespace sl96 {
// Allocates in prepare/constructor only; sample() is allocation-free.
struct Effects {
 double sr,phase=0,chorus=0,delay=0,delaySeconds=.3082;size_t pos=0;std::vector<double> l,r;Space space;Filter busL,busR,autoHpL,autoHpR;int chorusMode=0,hpf=0;double hpfL=0,hpfR=0,hpfPrevL=0,hpfPrevR=0;
 explicit Effects(double rate):sr(rate),l(size_t(rate)+2),r(l.size()),space(rate){}
 double tap(const std::vector<double>& b,double frames)const{double at=double(pos)-clamp(frames,1.,double(b.size()-2));if(at<0)at+=b.size();size_t i=size_t(at);double f=at-i;return b[i]*(1-f)+b[(i+1)%b.size()]*f;}
 void sample(double& a,double& b,double amount=-1){double wet=amount<0?delay:amount;if(chorus==0&&wet==0&&amount<0)return;double depth=chorusMode==2?.0045:.003,offset=chorusMode?pi:2*pi/3;double c1=tap(l,sr*(.018+depth*std::sin(phase))),c2=tap(r,sr*(.018+depth*std::sin(phase+offset)));double d1=tap(l,sr*delaySeconds),d2=tap(r,sr*delaySeconds);l[pos]=a+d2*.30*wet;r[pos]=b+d1*.30*wet;pos=(pos+1)%l.size();phase+=2*pi*(chorusMode==2?.68:.31)/sr;if(phase>2*pi)phase-=2*pi;a=a*(1-.35*chorus)+c1*chorus*.45+d2*wet*.55;b=b*(1-.35*chorus)+c2*chorus*.45+d1*wet*.55;}
 void controlled(double& a,double& b,const Automation& cc,bool drumBus=false){
  if(drumBus&&(cc.cutoff.seen||cc.resonance.seen)){double g=std::tan(pi*clamp(cc.cut(18000),25.,sr*.42)/sr),k=2-1.85*clamp(cc.res(.2),0.,1.);a=busL.run(a,g,k,0);b=busR.run(b,g,k,0);}
  if(hpf){const double hz[]={0,55,120,240};double pole=std::exp(-2*pi*hz[std::clamp(hpf,0,3)]/sr);hpfL=a-hpfPrevL+pole*hpfL;hpfR=b-hpfPrevR+pole*hpfR;hpfPrevL=a;hpfPrevR=b;a=hpfL;b=hpfR;}
  if(cc.highpass.seen){double x=cc.highpass.value,g=std::tan(pi*std::min(sr*.42,30.*std::pow(2000./30.,x))/sr),wet=std::min(1.,x*16);double l=autoHpL.run(a,g,1.414,2),r=autoHpR.run(b,g,1.414,2);a+=(l-a)*wet;b+=(r-b)*wet;}
  sample(a,b,cc.delay.seen?cc.delay.value:-1);
  if(cc.reverb.seen)space.sample(a,b,cc.reverb.value);
  if(cc.width.seen){double mid=(a+b)*.5,side=(a-b)*.5*cc.width.value;a=mid+side;b=mid-side;}
 }
};
}
