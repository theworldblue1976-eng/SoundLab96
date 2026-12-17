#pragma once
#include "DrumKit.hpp"
#include "../Core/SampleVoice.h"
namespace sl96::drum {
// Bank and its Sample objects must outlive the kit and all active voices.
// Assign bank pointers off the audio thread, only while the kit is stopped.
using SampleBank=std::array<const soundlab96::Sample*,128>;
struct LocalSampleVoice {
 const SampleBank* bank=nullptr;
 soundlab96::Voice voice;
 bool start(int pad,int,double rate,float velocity) noexcept {
  if(!bank||pad<0||pad>127||!(*bank)[pad])return false;
  const auto& s=*(*bank)[pad];
  voice.start(s,s.root,rate,velocity,true);
  if(voice.active())voice.attack=float(1/(.0002*rate)); // preserve drum transients
  return voice.active();
 }
 void render(float& l,float& r) noexcept{voice.render(l,r);}
 void stop() noexcept{voice.stop();}
 bool active()const noexcept{return voice.active();}
};
inline void bind(Kit<LocalSampleVoice>& kit,const SampleBank& bank) noexcept {
 for(auto& v:kit.voices){v.active=false;v.sample.stop();v.sample.bank=&bank;}
}
}
