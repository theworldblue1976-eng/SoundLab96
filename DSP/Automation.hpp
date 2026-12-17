#pragma once
#include <algorithm>
#include <cmath>
#include <array>
namespace sl96 {
// Per-channel absolute MIDI controls. Unseen CCs preserve the original patch.
struct SmoothedCC {
 bool seen=false; double value=0,target=0;
 void set(double x,double initial) noexcept {if(!seen){seen=true;value=initial;}target=x;}
 void tick(double alpha) noexcept {if(seen){value+=(target-value)*alpha;if(std::abs(target-value)<1e-8)value=target;}}
};
struct Automation {
 SmoothedCC cutoff,resonance,reverb,width,release,decay,attack,delay,lfoRate,lfoDepth,waveform,highpass,phaser,chorusBoost;
 std::array<SmoothedCC,8> macros{};
 double macro(int i)const noexcept{return macros[i].value;}
 bool macroActive()const noexcept{for(auto& m:macros)if(m.value!=0)return true;return false;}
 void setMacro(int i,double normalized)noexcept{if(i<0||i>=8||!std::isfinite(normalized))return;double x=std::clamp(normalized,0.,1.);macros[i].set((i==0||i==5||i==6)?2*x-1:x,0.);}
 static double bipolar(int v)noexcept{return v<=64?(v-64)/64.:(v-64)/63.;}
 double lfoPhase=0;
 static double expRange(int v,double lo,double hi) noexcept{return lo*std::pow(hi/lo,std::clamp(v,0,127)/127.);}
 static double cutoffHz(int v) noexcept{return 40.*std::pow(450.,std::clamp(v,0,127)/127.);}
 static double widthGain(int v) noexcept{return v<=64?std::clamp(v,0,64)/64.:1.+.5*(std::clamp(v,64,127)-64)/63.;}
 void cc(int n,int v,double baseCut,double baseRes,double baseRelease=.15,double baseDecay=.18,double baseAttack=.012,int baseWave=0,double baseDelay=0) noexcept {
  v=std::clamp(v,0,127);
  if(n>=20&&n<=27){int i=n-20;macros[i].set((i==0||i==5||i==6)?bipolar(v):v/127.,0.);return;}
  if(n==12)phaser.set(v/127.,0.);
  else if(n==13)chorusBoost.set(v/127.,0.);
  else if(n==74)cutoff.set(std::log(cutoffHz(v)),std::log(std::max(25.,baseCut)));
  else if(n==71)resonance.set(.92*v/127.,std::clamp(baseRes,0.,1.));
  else if(n==91)reverb.set(v/127.,0.);
  else if(n==93)width.set(widthGain(v),1.);
  else if(n==72)release.set(std::log(expRange(v,.005,3.)),std::log(std::max(.005,baseRelease)));
  else if(n==75)decay.set(std::log(expRange(v,.005,3.)),std::log(std::max(.005,baseDecay)));
  else if(n==73)attack.set(std::log(expRange(v,.001,2.)),std::log(std::max(.001,baseAttack)));
  else if(n==94)delay.set(v/127.,baseDelay);
  else if(n==76)lfoRate.set(std::log(expRange(v,.05,12.)),std::log(1.));
  else if(n==77)lfoDepth.set(2.*v/127.,0.);
  else if(n==70)waveform.set(3.*v/127.,baseWave);
  else if(n==80)highpass.set(v/127.,0.);
 }
 void tick(double sr) noexcept {bool anyMacro=false;for(auto& m:macros)anyMacro|=m.seen;if(!anyMacro&&!phaser.seen&&!chorusBoost.seen&&!cutoff.seen&&!resonance.seen&&!reverb.seen&&!width.seen&&!release.seen&&!decay.seen&&!attack.seen&&!delay.seen&&!lfoRate.seen&&!lfoDepth.seen&&!waveform.seen&&!highpass.seen)return;double alpha=1-std::exp(-1/(.015*sr));for(auto& m:macros)m.tick(alpha);phaser.tick(alpha);chorusBoost.tick(alpha);cutoff.tick(alpha);resonance.tick(alpha);reverb.tick(alpha);width.tick(alpha);release.tick(alpha);decay.tick(alpha);attack.tick(alpha);delay.tick(alpha);lfoRate.tick(alpha);lfoDepth.tick(alpha);waveform.tick(alpha);highpass.tick(alpha);if(lfoDepth.seen||macros[3].seen){lfoPhase+=std::exp(lfoRate.seen?lfoRate.value:std::log(macro(3)>0?.4:1.))/sr;lfoPhase-=std::floor(lfoPhase);}}
 double cut(double base)const noexcept{return (cutoff.seen?std::exp(cutoff.value):base)*std::exp2(3*macro(0)+.7*macro(2));}
 double res(double base)const noexcept{return resonance.seen?resonance.value:base;}
 double rel(double base)const noexcept{if(macro(6)==0&&macro(2)==0&&macro(1)==0)return release.seen?std::exp(release.value):base;return std::min(6.,(release.seen?std::exp(release.value):base)*std::exp2(2*macro(6)-1.5*macro(2)+macro(1)));}
 double dec(double base)const noexcept{return (decay.seen?std::exp(decay.value):base)*std::exp2(macro(6)-macro(2));}
 double atk(double base)const noexcept{return std::max(.001,(attack.seen?std::exp(attack.value):base)*std::exp2(-macro(2)));}
 double lfo()const noexcept{return ((lfoDepth.seen?lfoDepth.value:0.)+.8*macro(3))*std::sin(6.283185307179586*lfoPhase);}
};
}
