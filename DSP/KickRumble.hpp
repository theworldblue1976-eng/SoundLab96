#pragma once
#include "Space.hpp"
#include <stdexcept>
namespace sl96 {
// Opt-in mono wet return. Route only the isolated kick to source; detector is separate.
// No dry path, no new oscillator, no normalization, no changes to legacy FX.
// Fixed configuration at prepare; sample() allocates nothing.
class KickRumble {
 static double checkedRate(double sr) {
  if(!std::isfinite(sr)||sr<22050||sr>192000) throw std::invalid_argument("rumble sample rate");
  return sr;
 }
 double sr; Space space;
 double hpPole=0,lpAlpha=0,releasePole=0,depth=0,level=0,threshold=0;
 double hp1=0,hp2=0,prev1=0,prev2=0,lp1=0,lp2=0,env=0;
public:
 KickRumble(double rate,double highpass=35,double lowpass=150,double releaseMs=180,
            double duckDepth=.85,double returnGain=.4,double detectorThreshold=.25)
 :sr(checkedRate(rate)),space(sr) {
  if(!std::isfinite(highpass)||!std::isfinite(lowpass)||!std::isfinite(releaseMs)||
     !std::isfinite(duckDepth)||!std::isfinite(returnGain)||!std::isfinite(detectorThreshold)||
     highpass<15||lowpass<=highpass||lowpass>400||releaseMs<10||releaseMs>2000||
     duckDepth<0||duckDepth>1||returnGain<0||returnGain>1||
     detectorThreshold<=0||detectorThreshold>1) throw std::invalid_argument("rumble configuration");
  const double pi=3.14159265358979323846;
  hpPole=std::exp(-2*pi*highpass/sr);
  lpAlpha=1-std::exp(-2*pi*lowpass/sr);
  releasePole=std::exp(-1/(.001*releaseMs*sr));
  depth=duckDepth;level=returnGain;threshold=detectorThreshold;
 }
 double sample(double kick,double detector,double send=1) noexcept {
  // Closing send does not kill existing tail. Invalid external values fail silent.
  if(!std::isfinite(kick)||!std::isfinite(detector)||!std::isfinite(send)) return 0;
  double x=kick*std::clamp(send,0.,1.);
  double l=x,r=x;space.sample(l,r,1.);
  double wet=(l+r)*.5-x;
  hp1=wet-prev1+hpPole*hp1;prev1=wet;
  hp2=hp1-prev2+hpPole*hp2;prev2=hp1;
  lp1+=lpAlpha*(hp2-lp1);lp2+=lpAlpha*(lp1-lp2);
  env=std::max(std::abs(detector),env*releasePole);
  double gain=1-depth*std::min(1.,env/threshold);
  return level*gain*lp2;
 }
};
}
