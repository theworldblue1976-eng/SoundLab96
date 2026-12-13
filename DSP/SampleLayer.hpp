#pragma once
#include "../Core/SampleVoice.h"
#include <array>
namespace sl96 {
struct SampleLayer {
 const soundlab96::Sample* asset=nullptr;
 int low=0, high=127, velLow=1, velHigh=127;
 double gain=.5, cents=0, pan=0;
 size_t loopStart=0,loopEnd=0,fade=0;
 bool valid() const noexcept {
  auto in=[](double x,double a,double b){return std::isfinite(x)&&x>=a&&x<=b;};
  return (!loopEnd|| (asset&&loopStart<loopEnd&&loopEnd<=asset->frames()&&fade>=2&&fade<=(loopEnd-loopStart)/3))&&low>=0&&high<=127&&low<=high&&velLow>=1&&velHigh<=127&&velLow<=velHigh&&in(gain,0,1)&&in(cents,-2400,2400)&&in(pan,-1,1)&&(!asset||((asset->channels==1||asset->channels==2)&&asset->rate>=8000&&asset->rate<=192000&&asset->root>=0&&asset->root<=127&&asset->frames()>=2));
 }
};
struct LayerVoice {
 soundlab96::Voice player;
 double stepPerHz=0,left=0,right=0;size_t loopStart=0,loopEnd=0,fade=0;
 void start(const SampleLayer& s,int note,int velocity,double sr) noexcept {
  if(!s.asset||s.gain==0||note<s.low||note>s.high||velocity<s.velLow||velocity>s.velHigh)return;
  player.start(*s.asset,s.asset->root,sr,1.f,true);
  loopStart=s.loopStart;loopEnd=s.loopEnd;fade=s.fade;player.attack=1;player.env=1; // shared synth envelope controls amplitude
  stepPerHz=double(s.asset->rate)/sr/ (440*std::exp2((s.asset->root-69)/12.))*std::exp2(s.cents/1200.);
  left=s.gain*std::sqrt(1-s.pan);right=s.gain*std::sqrt(1+s.pan);
 }
 void mix(double hz,double& l,double& r) noexcept {
  if(!player.active())return;
  player.step=stepPerHz*hz;
  if(!std::isfinite(player.step)||player.step<=0){player.stop();return;}
  const auto& s=*player.sample;double pos=player.position;
  if(loopEnd&&pos>=loopEnd)pos=double(loopStart+fade)+std::fmod(pos-loopEnd,double(loopEnd-loopStart-fade));
  if(pos>=s.frames()-1){player.stop();return;}
  // 16-tap raised-cosine windowed sinc with rate-dependent lowpass.
  auto read=[&](double at,unsigned ch){double sum=0,norm=0;auto center=static_cast<int64_t>(at);double cutoff=std::min(1.,.94/player.step);
   for(int k=-7;k<=8;++k){auto idx=center+k;double d=at-double(idx);if(std::abs(d)>=8)continue;double a=3.14159265358979323846*d*cutoff;double w=(std::abs(a)<1e-10?cutoff:cutoff*std::sin(a)/a)*(.5+.5*std::cos(3.14159265358979323846*d/8));norm+=w;if(idx>=0&&uint64_t(idx)<s.frames())sum+=s.pcm[size_t(idx)*s.channels+ch]*w;}return std::abs(norm)>1e-9?sum/norm:0.;};
  auto channel=[&](unsigned ch){double x=read(pos,ch);if(loopEnd&&pos>=loopEnd-fade){double a=(pos-(loopEnd-fade))/fade;x=x*(1-a)+a*read(loopStart+pos-(loopEnd-fade),ch);}if(!loopEnd)x*=std::min(1.,(s.frames()-1-pos)/std::max(1.,player.step*64));return x;};
  l+=channel(0)*left;r+=channel(s.channels-1)*right;player.position=pos+player.step;
 }
};
}
