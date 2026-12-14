#pragma once
#include "Core.hpp"
#include "Space.hpp"
#include "PhraseModulation.hpp"
#include <vector>
namespace sl96 {
// Allocates in prepare/constructor only; sample() is allocation-free.
struct Effects {
 double sr,phase=0,chorus=0,delay=0;size_t pos=0;std::vector<double> l,r;Space space;PhrasePhaser phaser;Filter busL,busR;int chorusMode=0,hpf=0;double hpfL=0,hpfR=0,hpfPrevL=0,hpfPrevR=0;
 explicit Effects(double rate):sr(rate),l(size_t(rate)+2),r(l.size()),space(rate){}
 double tap(const std::vector<double>& b,double frames)const{double at=double(pos)-clamp(frames,1.,double(b.size()-2));if(at<0)at+=b.size();size_t i=size_t(at);double f=at-i;return b[i]*(1-f)+b[(i+1)%b.size()]*f;}
 void sample(double& a,double& b,double boost=0){const double ch=chorusWithBoost(chorus,boost);if(ch==0&&delay==0)return;double depth=chorusMode==2?.0045:.003,offset=chorusMode?pi:2*pi/3;double c1=tap(l,sr*(.018+depth*std::sin(phase))),c2=tap(r,sr*(.018+depth*std::sin(phase+offset)));double d1=tap(l,sr*.3082),d2=tap(r,sr*.3082);l[pos]=a+d2*.30*delay;r[pos]=b+d1*.30*delay;pos=(pos+1)%l.size();phase+=2*pi*(chorusMode==2?.68:.31)/sr;if(phase>2*pi)phase-=2*pi;a=a*(1-.35*ch)+c1*ch*.45+d2*delay*.55;b=b*(1-.35*ch)+c2*ch*.45+d1*delay*.55;}
 void controlled(double& a,double& b,const Automation& cc,bool drumBus=false){
  if(drumBus&&(cc.cutoff.seen||cc.resonance.seen)){double g=std::tan(pi*clamp(cc.cut(18000),25.,sr*.42)/sr),k=2-1.85*clamp(cc.res(.2),0.,1.);a=busL.run(a,g,k,0);b=busR.run(b,g,k,0);}
  if(hpf){const double hz[]={0,55,120,240};double pole=std::exp(-2*pi*hz[std::clamp(hpf,0,3)]/sr);hpfL=a-hpfPrevL+pole*hpfL;hpfR=b-hpfPrevR+pole*hpfR;hpfPrevL=a;hpfPrevR=b;a=hpfL;b=hpfR;}
  if(cc.phaser.seen)phaser.sample(a,b,sr,cc.phaser.value);
  sample(a,b,cc.chorusBoost.seen?cc.chorusBoost.value:0.);
  if(cc.reverb.seen)space.sample(a,b,cc.reverb.value);
  if(cc.width.seen){double mid=(a+b)*.5,side=(a-b)*.5*cc.width.value;a=mid+side;b=mid-side;}
 }
};
}
