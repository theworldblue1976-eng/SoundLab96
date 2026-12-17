#pragma once
#include <cmath>
#include <istream>
namespace sl96 {
// Opt-in character controls; no new MIDI CC. Accent velocity is a portable
// convention, not a reconstruction of the hardware accent circuit.
struct VoiceCharacter {
 bool enabled=false;
 int accentThreshold=0, acidPole=0;
 double accentGain=0, accentOct=0, postDrive=1;
 double formantMix=0, f1=700, f2=1800, q=3, sweep=0;
 double ringMix=0, ringRatio=2.71;
 bool valid()const noexcept {
  auto in=[](double x,double a,double b){return std::isfinite(x)&&x>=a&&x<=b;};
  return accentThreshold>=0&&accentThreshold<=127&&(acidPole==0||acidPole==1)&&in(accentGain,0,.8)&&in(accentOct,0,2)&&in(postDrive,1,4)&&in(formantMix,0,1)&&in(f1,100,4000)&&in(f2,300,8000)&&f1<f2&&in(q,.7,8)&&in(sweep,0,1)&&in(ringMix,0,.5)&&in(ringRatio,.25,8);
 }
 bool read(std::istream& s){VoiceCharacter p;if(!(s>>p.accentThreshold>>p.accentGain>>p.accentOct>>p.acidPole>>p.postDrive>>p.formantMix>>p.f1>>p.f2>>p.q>>p.sweep>>p.ringMix>>p.ringRatio)||!p.valid())return false;p.enabled=true;*this=p;return true;}
};
}
