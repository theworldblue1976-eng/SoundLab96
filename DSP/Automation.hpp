#pragma once
#include <algorithm>
#include <cmath>
namespace sl96 {
// Per-channel absolute MIDI controls. Unseen CCs preserve the original patch.
struct SmoothedCC {
 bool seen=false; double value=0,target=0;
 void set(double x,double initial) noexcept {if(!seen){seen=true;value=initial;}target=x;}
 void tick(double alpha) noexcept {if(seen){value+=(target-value)*alpha;if(std::abs(target-value)<1e-8)value=target;}}
};
struct Automation {
 SmoothedCC cutoff,resonance,reverb,width,phaser,chorusBoost;
 static double cutoffHz(int v) noexcept{return 40.*std::pow(450.,std::clamp(v,0,127)/127.);}
 static double widthGain(int v) noexcept{return v<=64?std::clamp(v,0,64)/64.:1.+.5*(std::clamp(v,64,127)-64)/63.;}
 void cc(int n,int v,double baseCut,double baseRes) noexcept {
  v=std::clamp(v,0,127);
  if(n==74)cutoff.set(std::log(cutoffHz(v)),std::log(std::max(25.,baseCut)));
  else if(n==71)resonance.set(.92*v/127.,std::clamp(baseRes,0.,1.));
  else if(n==91)reverb.set(v/127.,0.);
  else if(n==93)width.set(widthGain(v),1.);
  else if(n==12)phaser.set(v/127.,0.);
  else if(n==13)chorusBoost.set(v/127.,0.);
 }
 void tick(double sr) noexcept {if(!cutoff.seen&&!resonance.seen&&!reverb.seen&&!width.seen&&!phaser.seen&&!chorusBoost.seen)return;double alpha=1-std::exp(-1/(.015*sr));cutoff.tick(alpha);resonance.tick(alpha);reverb.tick(alpha);width.tick(alpha);phaser.tick(alpha);chorusBoost.tick(alpha);}
 double cut(double base)const noexcept{return cutoff.seen?std::exp(cutoff.value):base;}
 double res(double base)const noexcept{return resonance.seen?resonance.value:base;}
};
}
