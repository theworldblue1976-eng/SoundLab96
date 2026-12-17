#include "Effects.hpp"
#include <iostream>
#include <set>
#include <stdexcept>
#include <string>
using namespace sl96;
void check(bool b){if(!b)throw std::runtime_error("gate regression");}
int main(){
 std::set<std::string> ids;check(gatePatternCount==48);
 for(auto& p:gatePatterns){check(ids.insert(p.id).second);check(std::strlen(p.steps)>=2&&std::strlen(p.steps)<=32&&std::strlen(p.steps)%2==0);for(auto c= p.steps;*c;++c)check(*c>='0'&&*c<='9');}
 for(double sr:{44100.,48000.,96000.}){
  TranceGate g;double l=.25,r=-.12;g.sample(l,r,sr,false);check(l==.25&&r==-.12);
  check(!g.configure(48,1,.25,.8,0,3,8,0,false));
  check(!g.configure(0,1,.25,.8,0,NAN,8,0,false));
  check(g.configure(1,1,.25,1,.2,3,8,0,false));
  check(g.level(0)==1&&g.level(.29)==1&&g.level(.301)==0);
  check(g.level(4.01)==1&&g.level(-.1)==0);
  g.tempo(146);g.position(0);g.sample(l,r,sr,false);double before=g.beat;
  g.tempo(132);g.sample(l,r,sr,false);check(std::abs(g.beat-before-132/(60*sr))<1e-12);
  // All patterns: finite, bounded, and real time-domain variation.
  for(int p=0;p<gatePatternCount;++p){
   TranceGate t;t.select(p);t.targetDepth=t.depth=1;t.tempo(146);double min=1,max=0,diff=0;
   for(int i=0;i<int(sr*4);++i){l=r=1;t.sample(l,r,sr,false);check(l>=0&&l<=1&&r>=0&&r<=1&&std::isfinite(l)&&std::isfinite(r));min=std::min(min,l);max=std::max(max,l);diff+=std::abs(l-r);}
   check(max-min>.2);if(gatePatterns[p].offset)check(diff>sr*.01);else check(diff==0);
   t.cc(28,0);for(int i=0;i<int(sr*.4);++i){l=.25;r=-.12;t.sample(l,r,sr,false);}check(l==.25&&r==-.12);
  }
  Effects pre(sr),post(sr),dry(sr);Automation cc;
  check(pre.gate.configure(1,1,.25,1,0,3,8,0,false));check(post.gate.configure(1,1,.25,1,0,3,8,0,true));
  pre.gate.position(.4);post.gate.position(.4);cc.cc(91,127,1000,.2);double difference=0;
  for(int i=0;i<int(sr*.5);++i){cc.tick(sr);double x=.2*std::sin(2*pi*440*i/sr);l=r=x;double a=x,b=x;pre.controlled(l,r,cc);post.controlled(a,b,cc);difference+=(l-a)*(l-a);}
  check(difference>.001);l=.2;r=-.1;Automation none;dry.controlled(l,r,none);check(l==.2&&r==-.1);
  std::cout<<sr<<" Hz: 48 patterns, swing, stereo, tempo, exact neutral and FX routing passed\n";
 }
}
