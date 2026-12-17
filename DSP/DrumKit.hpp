#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include "Transitions.hpp"
#include "DarkPercussion.hpp"
#include "CalibratedDrum.hpp"
namespace sl96::drum {
constexpr double pi=3.14159265358979323846;
enum class Kind { Kick, Snare, Clap, ClosedHat, OpenHat, Cymbal, Tom, Conga, Rim, Shaker, Cowbell, Perc, Crash, ReverseCrash, ReverseNoise, ReverseSnare };
enum class Source { Synth, Sample, Hybrid };
struct Patch {
 Kind kind=Kind::Kick; double hz=52, sweep=120, pitchDecay=.018, decay=.18, noise=.10, tone=.85, click=.12, drive=1.2, gain=.45, pan=0, blend=.5; int choke=0; Source source=Source::Synth; int character=0; DrumCalibration calibration;
};
inline Patch factory(Kind k) {
 Patch p; p.kind=k;
 switch(k){
 case Kind::Kick: break;
 case Kind::Snare:p={k,185,75,.012,.14,.76,.62,.20,1.3,.32};break;
 case Kind::Clap:p={k,170,0,.01,.13,.96,.53,.06,1.2,.30};break;
 case Kind::ClosedHat:p={k,380,0,.01,.043,.66,.85,.10,1.1,.19};p.choke=1;break;
 case Kind::OpenHat:p={k,380,0,.01,.27,.68,.82,.08,1.1,.19};p.choke=1;break;
 case Kind::Cymbal:p={k,315,0,.01,.85,.72,.77,.04,1.1,.19};break;
 case Kind::Tom:p={k,115,100,.045,.30,.10,.65,.08,1.1,.35};break;
 case Kind::Conga:p={k,220,70,.024,.20,.18,.72,.16,1.4,.28};break;
 case Kind::Rim:p={k,840,120,.008,.045,.28,.8,.25,1.4,.25};break;
 case Kind::Shaker:p={k,400,0,.01,.12,.98,.70,.04,1,.20};break;
 case Kind::Cowbell:p={k,540,0,.01,.17,.05,.6,.05,1.4,.24};break;
 case Kind::Perc:p={k,330,210,.025,.18,.32,.72,.18,1.5,.28};break;
 case Kind::Crash:case Kind::ReverseCrash:p={k,510,0,.01,1.644,.78,.85,.14,1.3,.28};break;
 case Kind::ReverseNoise:p={k,400,0,.01,1.644,1,.65,0,1.2,.26};break;
 case Kind::ReverseSnare:p={k,185,0,.01,.822,.78,.66,.08,1.2,.30};break;
 }
 return p;
}
inline bool valid(const Patch& p) {
 auto in=[](double x,double a,double b){return std::isfinite(x)&&x>=a&&x<=b;};
 return int(p.kind)>=0&&int(p.kind)<=15&&int(p.source)>=0&&int(p.source)<=2&&in(p.hz,25,2000)&&in(p.sweep,0,3000)&&in(p.pitchDecay,.001,1)&&in(p.decay,.008,int(p.kind)>=12?12:3)&&in(p.noise,0,1)&&in(p.tone,0,1)&&in(p.click,0,1)&&in(p.drive,.1,4)&&in(p.gain,0,1)&&in(p.pan,-1,1)&&in(p.blend,0,1)&&p.choke>=0&&p.choke<=16&&p.character>=0&&p.character<=11&&(p.character==0||int(p.kind)<12)&&
  (p.calibration.mode==0||(p.character==0&&p.source==Source::Synth&&p.calibration.valid()&&
    ((p.calibration.mode==1&&p.kind==Kind::Kick)||(p.calibration.mode==2&&(p.kind==Kind::ClosedHat||p.kind==Kind::OpenHat))||
     (p.calibration.mode==3&&p.kind==Kind::Perc)||(p.calibration.mode==4&&p.kind==Kind::Snare)||(p.calibration.mode==5&&p.kind==Kind::Clap))&&
    (p.calibration.mode!=1||p.hz+p.sweep<=3200)&&(p.calibration.mode!=3||p.hz*p.calibration.ratio<=3200)&&(p.calibration.mode!=4||(p.hz+p.sweep)*p.calibration.ratio<=3200)));
}
// SampleVoice adapter policy: start(pad, midi, rate, velocity), render(L,R),
// stop(), active(). It must not allocate or access files in these methods.
struct NoSample {
 bool start(int,int,double,float) noexcept{return false;}
 void render(float&,float&) noexcept{}
 void stop() noexcept{}
 bool active()const noexcept{return false;}
};
template<class SampleVoice=NoSample> struct Kit {
 struct Voice { Patch p; SampleVoice sample; bool active=false,synth=false; int pad=0; uint64_t age=0,stamp=0; uint32_t rng=1; double phase=0, phase2=0, lp=0, hp=0, last=0, level=0, fade=1; bool choking=false; DarkPercussion dark; CalibratedDrum calibrated; };
 std::array<Patch,128> pads{};
 std::array<bool,128> mapped{};
 std::array<Voice,32> voices{};
 double rate=48000;uint64_t serial=0;uint32_t seed=96;unsigned missingSamples=0,dropped=0;
 explicit Kit(double sr=48000,uint32_t s=96):rate(std::isfinite(sr)&&sr>=8000&&sr<=192000?sr:48000),seed(s){
  const int notes[]={36,38,39,42,46,49,45,64,37,70,56,75};
  for(int i=0;i<12;++i)set(notes[i],factory(Kind(i)));
 }
 bool set(int note,Patch p) noexcept {if(note<0||note>127||!valid(p))return false;if(p.calibration.mode==2)sl96::prepareBandlimitedWaves();pads[note]=p;mapped[note]=true;return true;}
 void on(int note,int velocity) noexcept {
  if(note<0||note>127||velocity<=0||!mapped[note])return;
  auto p=pads[note]; if(p.choke)for(auto& v:voices)if(v.active&&v.p.choke==p.choke)v.choking=true;
  Voice* v=nullptr;for(auto& a:voices)if(!a.active){v=&a;break;}
  if(!v){++dropped;return;} // bounded overload, no abrupt voice steal
  v->sample.stop();v->p=p;v->pad=note;v->age=0;v->stamp=++serial;v->rng=seed^uint32_t(serial*2654435761u);if(!v->rng)v->rng=1;
  v->dark={};v->calibrated={};if(p.calibration.mode)v->calibrated.prepare(p.calibration,rate,p.drive);v->phase=v->phase2=v->lp=v->hp=v->last=0;v->fade=1;v->choking=false;v->level=std::min(velocity,127)/127.;v->synth=p.source!=Source::Sample;
  bool has=false;if(p.source!=Source::Synth){has=v->sample.start(note,note,rate,float(v->level));if(!has)++missingSamples;}
  // Explicit sample-only silence on missing assets; hybrid falls back to synth.
  if(p.source==Source::Hybrid&&!has)v->p.source=Source::Synth;
  v->active=v->synth||has;
 }
 void sample(double& L,double& R) noexcept {
  for(auto& v:voices){if(!v.active)continue;const auto& p=v.p;double t=v.age++/rate;
   if(v.choking)v.fade=std::max(0.,v.fade-1/((p.calibration.mode?p.calibration.chokeSeconds:.003)*rate));
   if(v.fade==0){v.active=false;v.sample.stop();continue;}
   double a=0,b=0;
   if(v.synth&&int(p.kind)>=12){
    const auto count=uint64_t(std::llround(p.decay*rate));const auto frame=v.age-1;
    if(frame>=count)v.synth=false;
    else{double mix=p.source==Source::Hybrid?1-p.blend:1;
     a=transitionSignal(int(p.kind),frame,count,rate,v.rng,p.hz,p.tone,p.noise,p.drive,p.click)*v.level*mix;
     b=transitionSignal(int(p.kind),frame,count,rate,v.rng,p.hz,p.tone,p.noise,p.drive,p.click)*v.level*mix;}
   }else if(v.synth&&p.calibration.mode!=0){
    v.rng^=v.rng<<13;v.rng^=v.rng>>17;v.rng^=v.rng<<5;double n=double(v.rng)/2147483648.-1;
    const double length=std::max(p.decay,p.calibration.auxT60)*2+(p.calibration.mode==5?2.2*p.pitchDecay:0);
    if(t>length)v.synth=false;
    else{a=v.calibrated.render(p.calibration,t,rate,n,p.hz,p.sweep,p.pitchDecay,p.decay,p.noise,p.tone,p.click,p.drive,v.level);b=a;}
   }else if(v.synth&&p.character!=0){
    v.rng^=v.rng<<13;v.rng^=v.rng>>17;v.rng^=v.rng<<5;double n=double(v.rng)/2147483648.-1;
    if(t>p.decay*2){v.synth=false;}else{
     double mix=p.source==Source::Hybrid?1-p.blend:1;
     a=v.dark.render(p.character,t,rate,n,p.hz,p.sweep,p.pitchDecay,p.decay,p.noise,p.tone,p.click,v.level)*mix;b=a;
    }
   }else if(v.synth){
    v.rng^=v.rng<<13;v.rng^=v.rng>>17;v.rng^=v.rng<<5;double n=double(v.rng)/2147483648.-1;
    bool metal=p.kind==Kind::ClosedHat||p.kind==Kind::OpenHat||p.kind==Kind::Cymbal||p.kind==Kind::Shaker;
    double f=std::min(rate*.16,metal?p.hz*9:p.hz+p.sweep*std::exp(-t/p.pitchDecay));
    if(!metal)f=std::min(rate*.42,p.hz+p.sweep*std::exp(-t/p.pitchDecay));
    v.phase+=f/rate;v.phase-=std::floor(v.phase);v.phase2+=std::min(rate*.42,f*1.48)/rate;v.phase2-=std::floor(v.phase2);
    double sine=std::sin(2*pi*v.phase),sine2=std::sin(2*pi*v.phase2);
    double coeff=1-std::exp(-2*pi*std::min(rate*.42,350+10000*p.tone)/rate);v.lp+=coeff*(n-v.lp);double high=n-v.lp;
    double body=sine,texture=v.lp;double env=std::exp(-5*t/p.decay);
    switch(p.kind){
     case Kind::Kick: texture=v.lp*std::exp(-t*160);break;
     case Kind::Snare: body=.7*sine+.3*sine2;break;
     case Kind::Clap: body=0;texture=high+v.lp*.5;env*=.2+.65*std::exp(-std::abs(t-.009)*260)+.65*std::exp(-std::abs(t-.022)*230)+.65*std::exp(-t*220);break;
     case Kind::ClosedHat: case Kind::OpenHat: case Kind::Cymbal: case Kind::Shaker:
      body=.5*sine+.25*sine2+.25*std::sin(2*pi*(v.phase+v.phase2));texture=high;break;
     case Kind::Tom: case Kind::Conga: case Kind::Rim: case Kind::Cowbell: case Kind::Perc: body=.7*sine+.3*sine2;break;
     case Kind::Crash:case Kind::ReverseCrash:case Kind::ReverseNoise:case Kind::ReverseSnare:break;
    }
    double onset=std::min(1.,t/.0007),click=p.click*n*std::exp(-t*420);
    double x=std::tanh(p.drive*((1-p.noise)*body+p.noise*texture+click))*env*onset*v.level;
    if(t>p.decay*2){v.synth=false;x=0;}
    double mix=p.source==Source::Hybrid?1-p.blend:1;a=x*mix;b=a;
   }
   if(v.sample.active()){float l=0,r=0;v.sample.render(l,r);double mix=p.source==Source::Hybrid?p.blend:1;a+=l*mix;b+=r*mix;}
   if(!v.synth&&!v.sample.active())v.active=false;
   L+=a*p.gain*v.fade*std::sqrt(.5*(1-p.pan));R+=b*p.gain*v.fade*std::sqrt(.5*(1+p.pan));
  }
 }
};
}
