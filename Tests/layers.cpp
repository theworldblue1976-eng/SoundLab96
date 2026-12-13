#include "Core.hpp"
#include <iostream>
#include <stdexcept>
using namespace sl96;
void check(bool b){if(!b)throw std::runtime_error("layer test failure");}
soundlab96::Sample fixture(int root,double hz){soundlab96::Sample s;s.rate=44100;s.channels=1;s.root=root;s.pcm.resize(44100);for(size_t i=0;i<s.pcm.size();++i)s.pcm[i]=float(.5*std::sin(2*pi*hz*i/s.rate));return s;}
int main(){auto s=fixture(60,261.625565),t=fixture(60,523.25113);
 for(double sr:{44100.,48000.,96000.}){
  Part a,b,c;a.sr=b.sr=c.sr=sr;a.p.synthGain=0;b.p.synthGain=.5;c.p.synthGain=0;
  SampleLayer layer;layer.asset=&s;layer.gain=.7;check(a.setLayer(0,layer));check(b.setLayer(0,layer));layer.asset=&t;layer.velLow=90;check(b.setLayer(1,layer));check(c.setLayer(0,layer));
  a.on(72,100);b.on(72,100);c.on(72,80);check(a.voices[0].layers[0].player.active());check(b.voices[0].layers[1].player.active());check(!c.voices[0].layers[0].player.active());check(!a.setLayer(0,layer));
  double ea=0,eb=0,ec=0;for(int i=0;i<int(sr*.1);++i){double l=0,r=0,x=0,y=0,z=0,w=0;a.sample(l,r);b.sample(x,y);c.sample(z,w);check(std::isfinite(l)&&std::isfinite(r)&&std::isfinite(x)&&std::isfinite(y));ea+=l*l+r*r;eb+=x*x+y*y;ec+=z*z+w*w;}
  check(ea>0&&eb>0&&ec==0);check(std::abs(a.voices[0].layers[0].player.position-8820)<5);a.bend=12;double pos=a.voices[0].layers[0].player.position;for(int i=0;i<int(sr*.01);++i){double l=0,r=0;a.sample(l,r);}check(std::abs(a.voices[0].layers[0].player.position-pos-1764)<5);
  a.off(72);b.off(72);for(int i=0;i<int(sr);++i){double l=0,r=0;a.sample(l,r);b.sample(l,r);}check(!a.voices[0].active&&!b.voices[0].active);check(a.setLayer(0,layer));
  Part m;m.sr=sr;m.p.mono=true;m.p.synthGain=0;layer.asset=&s;check(m.setLayer(0,layer));m.on(60,100);for(int i=0;i<100;++i){double l=0,r=0;m.sample(l,r);}auto old=m.voices[0].layers[0].player.position;m.on(72,100);check(m.voices[0].layers[0].player.position==old);m.off(72);check(m.voices[0].note==60);
  Part p;p.sr=sr;p.poly=2;check(p.setLayer(0,layer));for(int i=60;i<65;++i)p.on(i,100);int n=0;for(auto& v:p.voices)n+=v.active;check(n==2);
  std::cout<<sr<<" Hz: shared pitch, bend, release, velocity zones, legato, allocation passed\n";
 }}
