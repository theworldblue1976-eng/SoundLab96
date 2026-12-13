#pragma once
#include "../Core/SampleVoice.h"
#include <array>
namespace sl96 {
struct SampleLayer {
 const soundlab96::Sample* asset=nullptr;
 int low=0, high=127, velLow=1, velHigh=127;
 double gain=.5, cents=0, pan=0;
 bool valid() const noexcept {
  auto in=[](double x,double a,double b){return std::isfinite(x)&&x>=a&&x<=b;};
  return low>=0&&high<=127&&low<=high&&velLow>=1&&velHigh<=127&&velLow<=velHigh&&in(gain,0,1)&&in(cents,-2400,2400)&&in(pan,-1,1)&&(!asset||((asset->channels==1||asset->channels==2)&&asset->rate>=8000&&asset->rate<=192000&&asset->root>=0&&asset->root<=127&&asset->frames()>=2));
 }
};
struct LayerVoice {
 soundlab96::Voice player;
 double stepPerHz=0,left=0,right=0;
 void start(const SampleLayer& s,int note,int velocity,double sr) noexcept {
  if(!s.asset||s.gain==0||note<s.low||note>s.high||velocity<s.velLow||velocity>s.velHigh)return;
  player.start(*s.asset,s.asset->root,sr,1.f,true);
  player.attack=1;player.env=1; // shared synth envelope controls amplitude
  stepPerHz=double(s.asset->rate)/sr/ (440*std::exp2((s.asset->root-69)/12.))*std::exp2(s.cents/1200.);
  left=s.gain*std::sqrt(1-s.pan);right=s.gain*std::sqrt(1+s.pan);
 }
 void mix(double hz,double& l,double& r) noexcept {
  if(!player.active())return;
  player.step=stepPerHz*hz;float a=0,b=0;player.render(a,b);l+=a*left;r+=b*right;
 }
};
}
