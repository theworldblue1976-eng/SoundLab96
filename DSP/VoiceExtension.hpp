#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <istream>
namespace sl96 {
// Opt-in voice settings. Seconds, semitones, cents, Hz, linear gain, radians.
struct VoiceExtension {
 bool enabled=false;
 double phase=-1, tune1=0, tune2=0, cents2=0, mix2=0;
 int wave2=2;
 double fa=.001, fd=.10, fs=0, fr=.025;
 double pitch=0, pd=.10, pm=0, ratio=2, md=.08;
 double pwm=0, pwmHz=.4, vibrato=0, vibratoHz=5, vibratoDelay=.15;
 double noise=0, noiseHz=1600;
 bool valid() const noexcept {
  auto in=[](double x,double a,double b){return std::isfinite(x)&&x>=a&&x<=b;};
  return (phase==-1||in(phase,0,.999999999))&&in(tune1,-24,24)&&in(tune2,-36,36)&&in(cents2,-100,100)&&in(mix2,0,1)&&wave2>=0&&wave2<=3&&in(fa,0,5)&&in(fd,.001,8)&&in(fs,0,1)&&in(fr,.001,8)&&in(pitch,-48,48)&&in(pd,.001,8)&&in(pm,0,4)&&in(ratio,.25,8)&&in(md,.001,8)&&in(pwm,0,.4)&&in(pwmHz,.01,20)&&in(vibrato,0,100)&&in(vibratoHz,.01,20)&&in(vibratoDelay,0,5)&&in(noise,0,1)&&in(noiseHz,20,20000);
 }
 bool read(std::istream& s) {
  VoiceExtension q;
  if(!(s>>q.phase>>q.tune1>>q.tune2>>q.cents2>>q.mix2>>q.wave2>>q.fa>>q.fd>>q.fs>>q.fr>>q.pitch>>q.pd>>q.pm>>q.ratio>>q.md>>q.pwm>>q.pwmHz>>q.vibrato>>q.vibratoHz>>q.vibratoDelay>>q.noise>>q.noiseHz)||!q.valid())return false;
  q.enabled=true;*this=q;return true;
 }
};
struct ExtensionState {
 static constexpr double tau=6.2831853071795864769;
 double elapsed=0, env=0, osc2=0, modPhase=0, lp=0, pitchScale=1, pwOffset=0, pmOffset=0;
 bool attack=true;
 uint32_t rng=96;
 void reset(const VoiceExtension& p, uint64_t seed) noexcept {
  *this=ExtensionState{};osc2=p.phase>=0?p.phase:std::fmod(.013*(seed%31),1.);rng=uint32_t(seed*2654435761u)^96u;if(!rng)rng=1;
 }
 static double guard(double dt) noexcept {return std::clamp((.45-dt)/.05,0.,1.);}
 void tick(const VoiceExtension& p,double sr,bool held,double fundamental,double velocity) noexcept {
  if(!held){attack=false;env*=std::exp(-5/(p.fr*sr));}
  else if(attack){env=p.fa==0?1:std::min(1.,env+1/(p.fa*sr));if(env>=1)attack=false;}
  else env=p.fs+(env-p.fs)*std::exp(-5/(p.fd*sr));
  double semis=p.pitch!=0?p.pitch*std::exp(-5*elapsed/p.pd):0.;
  if(p.vibrato>0){double fade=std::clamp((elapsed-p.vibratoDelay)/.05,0.,1.);semis+=p.vibrato*.01*fade*std::sin(tau*p.vibratoHz*elapsed);}
  pitchScale=semis==0?1:std::exp2(semis/12.);
  pwOffset=p.pwm==0?0:p.pwm*std::sin(tau*p.pwmHz*elapsed);
  pmOffset=0;
  if(p.pm>0){
   double carrier=fundamental*pitchScale*std::exp2(p.tune1/12.);
   double dt=carrier*p.ratio/sr;
   // Conservative PM bandwidth fade, not a proof of alias-free modulation.
   double depth=p.pm*std::exp(-5*elapsed/p.md)*(.5+.5*velocity);
   pmOffset=depth*guard(carrier*(1+(depth+4)*p.ratio)/sr)*std::sin(tau*modPhase);
   modPhase+=std::min(dt,.45);modPhase-=std::floor(modPhase);
  }
  elapsed+=1/sr;
 }
 template<class Wave> double second(const VoiceExtension& p,double frequency,double sr,double pw,Wave wave) noexcept {
  if(p.mix2==0)return 0;
  double dt=frequency*std::exp2((p.tune2+p.cents2*.01)/12.)/sr;
  double x=guard(dt)*wave(p.wave2,osc2,std::clamp(dt,1e-8,.45),pw);
  osc2+=std::min(dt,.45);osc2-=std::floor(osc2);
  return x*p.mix2;
 }
 double texture(const VoiceExtension& p,double sr) noexcept {
  if(p.noise==0)return 0;
  rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;
  double n=double(rng)/2147483648.-1.;lp+=(1-std::exp(-tau*std::min(p.noiseHz,sr*.42)/sr))*(n-lp);
  return p.noise*lp;
 }
};
}
