#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <istream>
#include "BandlimitedWave.hpp"
#include "CleanDrive.hpp"

namespace sl96::drum {
// Optional calibrated path. Existing dark/legacy voices are untouched.
// Time values are seconds, T60 is amplitude decay to 0.001, PM index radians.
struct DrumCalibration {
 int mode=0;
 double attack=.0005,auxHz=2800,q=.9,auxT60=.010,highpass=0,lowpass=9000,
        ratio=2.71,index=3,indexEnd=.3,chokeSeconds=.006;
 bool valid()const noexcept {
  auto in=[](double x,double a,double b){return std::isfinite(x)&&x>=a&&x<=b;};
  return mode>=1&&mode<=5&&in(attack,.0001,.02)&&in(auxHz,100,15000)&&
   in(q,.35,4)&&in(auxT60,.003,1)&&in(highpass,0,12000)&&
   in(lowpass,100,20000)&&highpass<lowpass&&in(ratio,.5,5)&&
   in(index,0,6)&&in(indexEnd,0,index)&&in(chokeSeconds,.004,.008);
 }
 bool read(std::istream& s) {
  return bool(s>>mode>>attack>>auxHz>>q>>auxT60>>highpass>>lowpass>>ratio>>index>>indexEnd>>chokeSeconds)&&valid();
 }
};
struct CalibratedDrum {
 static constexpr double tau=6.2831853071795864769, log1000=6.907755278982137;
 double phase=0,phase2=0,ic1=0,ic2=0,hp1=0,hp2=0,lp1=0,lp2=0;
 std::array<double,6> metalPhase{};
 double bpG=0,bpK=1,bpInv=1,hpCoeff=0,lpCoeff=0,driveNorm=1;
 sl96::CleanDrive driveState;
 static double env(double t,double t60) noexcept {return t>=0?std::exp(-log1000*t/t60):0;}
 static double attack(double t,double a) noexcept {return std::clamp(t/a,0.,1.);}
 static double freq(double t,double end,double span,double pd) noexcept {
  return end+span*std::exp(-t/pd);
 }
 static double step(double& phase,double hz,double sr) noexcept {
  double old=phase;phase+=hz/sr;phase-=std::floor(phase);return old;
 }
 void prepare(const DrumCalibration& c,double sr,double drive) noexcept {
  bpG=std::tan(3.141592653589793*std::min(c.auxHz,sr*.42)/sr);bpK=1/c.q;
  bpInv=1/(1+bpG*(bpG+bpK));
  hpCoeff=c.highpass>0?1-std::exp(-tau*std::min(c.highpass,sr*.42)/sr):0;
  lpCoeff=1-std::exp(-tau*std::min(c.lowpass,sr*.42)/sr);
  driveNorm=drive==1?1:1/std::tanh(drive);
 }
 double band(double x) noexcept {
  const double v1=(ic1+bpG*(x-ic2))*bpInv,v2=ic2+bpG*v1;
  ic1=2*v1-ic1;ic2=2*v2-ic2;return v1*bpK;
 }
 double shape(double x) noexcept {
  if(hpCoeff>0){hp1+=hpCoeff*(x-hp1);x-=hp1;hp2+=hpCoeff*(x-hp2);x-=hp2;}
  lp1+=lpCoeff*(x-lp1);lp2+=lpCoeff*(lp1-lp2);return lp2;
 }
 double render(const DrumCalibration& c,double t,double sr,double n,double hz,
               double sweep,double pd,double decay,double noise,double tone,
               double click,double drive,double velocity) noexcept {
  const double amplitude=env(t,decay),a=attack(t,c.attack);
  const double bp=band(n);
  double x=0;
  if(c.mode==1){ // integrated phase, no unbounded instantaneous-phase product
   double ph=step(phase,freq(t+.5/sr,hz,sweep,pd),sr);
   x=std::sin(tau*ph)*amplitude*a+bp*noise*env(t,c.auxT60)*a;
  }else if(c.mode==2){
   constexpr std::array<double,6> f={205,299,369,521,617,793};
   const auto& bank=sl96::bandlimitedWaveBank();double metal=0;
   for(unsigned i=0;i<f.size();++i){
    const double h=std::min(sr*.18,f[i]*hz/205.),p=step(metalPhase[i],h,sr);
    const double q=p<.5?p+.5:p-.5;
    metal+=(bank.sample(q,h/sr)-bank.sample(p,h/sr))/6.;
   }
   x=(metal*tone+bp*noise)*amplitude*a;
  }else if(c.mode==3){ // inharmonic PM bell
   const double carrier=step(phase,hz,sr),mod=step(phase2,hz*c.ratio,sr);
   // Limit high sidebands at extreme rates/ratios; not an alias certificate.
   const double available=std::max(0.,(.40*sr-hz)/(hz*c.ratio)-2.);
   const double ind=std::min(available,c.indexEnd+(c.index-c.indexEnd)*std::exp(-t/pd));
   x=(std::sin(tau*carrier+ind*std::sin(tau*mod))*amplitude+bp*noise*env(t,c.auxT60))*a;
  }else if(c.mode==4){ // snare: independent membrane and wire envelopes
   const double f=freq(t+.5/sr,hz,sweep,pd);
   const double p=step(phase,f,sr),q=step(phase2,f*c.ratio,sr);
   x=((std::sin(tau*p)+tone*std::sin(tau*q))*amplitude+bp*noise*env(t,c.auxT60))*a;
  }else if(c.mode==5){ // clap: internal flams, independent diffuse tail
   double burst=0;
   constexpr double weights[]={1.,.8,.64};
   for(int i=0;i<3;++i){const double u=t-i*pd;burst+=weights[i]*attack(u,c.attack)*env(u,c.auxT60);}
   const double tail=t-2.2*pd;
   x=bp*(burst+click*attack(tail,c.attack)*env(tail,decay))*noise;
  }
  x=shape(x);
  if(drive!=1.)x=driveState.run(x,drive)*driveNorm;
  return x*velocity;
 }
};
}
