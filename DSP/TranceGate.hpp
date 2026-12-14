#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
namespace sl96 {
struct GatePattern {const char* id;const char* steps;double beats,hold,swing;int offset;};
inline constexpr GatePattern gatePatterns[]={
#define GATE(id,steps,beats,hold,swing,offset) {id,steps,beats,hold,swing,offset},
#include "GatePatterns.inc"
#undef GATE
};
inline constexpr int gatePatternCount=int(sizeof(gatePatterns)/sizeof(gatePatterns[0]));
// Rhythmic VCA, not a threshold detector. No allocation; quarter-note phase.
struct TranceGate {
 int pattern=0,offset=0,length=16;
 bool post=false;
 double bpm=120,beat=0,step=.25,hold=.82,swing=0,attack=3,release=8;
 double depth=0,targetDepth=0,gainL=1,gainR=1;
 double cachedRate=0,cachedAttack=-1,cachedRelease=-1,a=0,r=0,d=0;
 bool select(int index) noexcept {
  if(index<0||index>=gatePatternCount)return false;
  pattern=index;const auto& p=gatePatterns[index];length=int(std::strlen(p.steps));
  step=p.beats;hold=p.hold;swing=p.swing;offset=p.offset;return true;
 }
 bool configure(int index,double dep,double beats,double h,double sw,double at,double rel,int stereo,bool after) noexcept {
  auto valid=[](double x,double lo,double hi){return std::isfinite(x)&&x>=lo&&x<=hi;};
  if(index<0||index>=gatePatternCount||!valid(dep,0,1)||!valid(beats,.0625,4)||!valid(h,.05,1)||!valid(sw,0,.45)||!valid(at,.5,200)||!valid(rel,.5,500)||stereo<0||stereo>=int(std::strlen(gatePatterns[index].steps)))return false;
  select(index);step=beats;hold=h;swing=sw;attack=at;release=rel;offset=stereo;post=after;targetDepth=depth=dep;gainL=gainR=1;return true;
 }
 void cc(int n,int value) noexcept {
  value=std::clamp(value,0,127);
  if(n==28)targetDepth=value/127.;
  if(n==29)select(std::min(value,gatePatternCount-1));
 }
 void tempo(double value) noexcept {if(std::isfinite(value)&&value>0&&value<=1000)bpm=value;}
 void position(double value) noexcept {if(std::isfinite(value)&&std::abs(value)<1e9)beat=value;}
 // Each pair lasts 2*step; swing extends the even step by sw*step.
 double level(double at,int shift=0)const noexcept{
  double cycle=step*length;
  double phase=at-cycle*std::floor(at/cycle);
  double pair=std::floor(phase/(2*step));
  double within=phase-pair*2*step;
  double boundary=step*(1+swing);
  bool odd=within>=boundary;
  double duration=odd?step*(1-swing):boundary;
  double local=odd?within-boundary:within;
  int i=(std::min(length-1,2*int(pair)+int(odd))+shift)%length;
  return local<duration*hold?(gatePatterns[pattern].steps[i]-'0')/9.:0.;
 }
 void sample(double& l,double& rr,double sr,bool after) noexcept{
  if(after!=post||!(sr>0))return;
  if(depth==0&&targetDepth==0){gainL=gainR=1;beat+=bpm/(60*sr);return;}
  if(sr!=cachedRate||attack!=cachedAttack||release!=cachedRelease){
   cachedRate=sr;cachedAttack=attack;cachedRelease=release;
   a=-std::expm1(-1000/(sr*attack));r=-std::expm1(-1000/(sr*release));d=-std::expm1(-1/(sr*.015));
  }
  auto approach=[](double& v,double target,double alpha){v+=(target-v)*alpha;if(std::abs(v-target)<1e-8)v=target;};
  approach(depth,targetDepth,d);
  double x=level(beat),y=level(beat,offset);
  approach(gainL,x,x>gainL?a:r);approach(gainR,y,y>gainR?a:r);
  l*=1-depth+depth*gainL;rr*=1-depth+depth*gainR;
  beat+=bpm/(60*sr);
 }
};
}
