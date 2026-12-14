#pragma once
#include <cmath>
#include <algorithm>
namespace sl96::drum {
// Opt-in models; no sample loading, no nonlinear drive, fixed per-voice state.
struct DarkPercussion {
 double lo=0,hi=0,lo2=0;
 static constexpr double tau=6.283185307179586;
 double filtered(double n,double sr,double low,double high) noexcept {
  lo+=(1-std::exp(-tau*std::min(high,sr*.4)/sr))*(n-lo);
  hi+=(1-std::exp(-tau*std::min(low,sr*.4)/sr))*(lo-hi);
  lo2+=(1-std::exp(-tau*std::min(high,sr*.4)/sr))*((lo-hi)-lo2);
  return lo2;
 }
 static double mode(double t,double sr,double hz,double decay,double phase=0) noexcept {
  if(hz>=sr*.42)return 0;
  return std::sin(tau*hz*t+phase)*std::exp(-t/decay);
 }
 static double pulse(double t,double at,double duration) noexcept {
  const double u=(t-at)/duration;return u>=0&&u<1?std::sin(3.141592653589793*u):0;
 }
 double render(int model,double t,double sr,double n,double hz,double sweep,double pd,double decay,double noise,double tone,double click,double vel) noexcept {
  const double d=std::max(.008,decay),brightness=std::clamp(tone,0.,1.);
  double x=0;
  const double attack=std::min(1.,t/.0008),hf=1500+4200*brightness;
  switch(model){
   case 1: case 2: { // hand-struck membrane, fixed inharmonic modes + separate slap
    const double body=mode(t,sr,hz,d*.32)+.48*mode(t,sr,hz*1.593,d*.19,.22)+.28*mode(t,sr,hz*2.135,d*.12,.7)+.13*mode(t,sr,hz*2.917,d*.065,1.1)+.09*mode(t,sr,hz*3.598,d*.045);
    const double slap=filtered(n,sr,model==1?380:650,hf)*std::exp(-t/(model==1?.013:.009));
    x=.68*body*(1-.28*noise)+slap*(.24+.65*noise+click)*(.65+.35*vel);break;
   }
   case 3: { // snare: body and independently decaying wire noise
    double body=.68*mode(t,sr,hz,d*.19)+.32*mode(t,sr,hz*1.61,d*.12,.2);
    double wire=filtered(n,sr,180+100*brightness,hf)*std::exp(-t/(d*.29));
    x=(1-noise)*body+noise*1.5*wire+click*wire*std::exp(-t/.008);break;
   }
   case 4: { // clap: clustered hands plus tail, no pitched tom or sharp noise spike
    double env=.56*pulse(t,0,.009)+.75*pulse(t,.010,.009)+.9*pulse(t,.021,.011)+.38*std::exp(-t/(d*.28));
    x=filtered(n,sr,420,hf)*env*1.65;break;
   }
   case 5: case 6: { // metal: inharmonic partials + band-shaped wash, low modes stay distinct
    double metal=0;const double ratios[]={1.,1.42,1.79,2.29,2.63,3.17,3.77,4.41,5.19};
    for(int i=0;i<9;++i)metal+=mode(t,sr,hz*ratios[i],d*(.43-.034*i),.31*i)*(.32/(1+.24*i));
    double wash=filtered(n,sr,model==5?850:1450,hf+1100)*std::exp(-t/(d*.32));
    x=(1-noise)*metal+noise*1.25*wash+click*wash*std::exp(-t/.012);break;
   }
   case 7: { // tom retains gentle pitch fall; unlike conga, mainly one body mode
    const double phase=tau*(hz*t+sweep*pd*(1-std::exp(-t/pd)));
    const double body=std::sin(phase)*std::exp(-t/(d*.29));
    const double tap=filtered(n,sr,260,hf)*std::exp(-t/.017);
    x=.85*(1-noise)*body+.18*mode(t,sr,hz*1.48,d*.14)+(.18+noise+click)*tap;break;
   }
   case 8: { // wood / rim: short resonances, no pitch dive
    x=.55*mode(t,sr,hz,d*.12)+.32*mode(t,sr,hz*2.17,d*.075,.3)+.19*mode(t,sr,hz*3.41,d*.05,.6)+(.25+noise)*filtered(n,sr,480,hf)*std::exp(-t/.009);break;
   }
   case 9: { // shaker: filtered grain noise, slight irregular double stroke
    double env=(1-std::exp(-t/.004))*std::exp(-t/(d*.28))*(.8+.2*std::sin(tau*37*t));
    x=1.5*filtered(n,sr,1600,hf+1100)*env;break;
   }
   case 10: { // muted bell, separate rigid modes
    x=.64*mode(t,sr,hz,d*.28)+.42*mode(t,sr,hz*1.52,d*.17)+.18*mode(t,sr,hz*2.41,d*.09)+.15*filtered(n,sr,500,hf)*std::exp(-t/.01);break;
   }
   case 11: { // electronic muted percussion: band noise and short lower-mid resonance
    x=.40*mode(t,sr,hz,d*.19)+.23*mode(t,sr,hz*1.83,d*.10)+(.45+noise)*filtered(n,sr,320,hf)*std::exp(-t/(d*.20));break;
   }
  }
  // Linear output; only new models use this branch. No hidden normalization.
  return x*attack*vel;
 }
};
}
