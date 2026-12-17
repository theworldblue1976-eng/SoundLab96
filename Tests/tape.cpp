#include "Effects.hpp"
#include <iostream>
#include <stdexcept>
using namespace sl96;
void check(bool b){if(!b)throw std::runtime_error("tape assertion");}
int main(){for(double sr:{44100.,48000.,96000.}){
 Tape t;double l=.25,r=-.12;t.sample(l,r,sr);check(l==.25&&r==-.12);
 check(!t.set(19,0,1,0));check(!t.set(6,0,NAN,0));check(t.set(6,.35,0,0,true));
 for(int i=0;i<64;++i){l=i==0?.5:0;r=-l;t.sample(l,r,sr);check(l==(i==Tape::latency?.5:0)&&r==-l);}
 Tape wet;check(wet.set(0,0,1,0,true));double max=0;int peak=-1;
 for(int i=0;i<128;++i){l=i==0?.001:0;r=l;wet.sample(l,r,sr);if(std::abs(l)>max){max=std::abs(l);peak=i;}check(l==r);}
 check(peak==Tape::latency);
 Tape a,b;check(a.set(18,.3,1,0,true));check(b.set(0,0,1,0,true));
 double p1=0,p2=0,dc=0,diff=0;
 for(int i=0;i<int(sr*.25);++i){l=.6*std::sin(2*pi*1000*i/sr);r=0;double x=l,y=0;a.sample(l,r,sr);b.sample(x,y,sr);check(std::isfinite(l)&&r==0&&y==0);if(i>sr*.05){p1+=l*l;p2+=x*x;dc+=l;diff+=(l-x)*(l-x);}}
 check(p1<p2*.5&&diff>1&&std::abs(dc)<sr*.001);
 check(a.set(6,.3,0,0));for(int i=0;i<int(sr*.4);++i){l=.1;r=.2;a.sample(l,r,sr);}
 check(std::abs(l-.1)<1e-10&&std::abs(r-.2)<1e-10);
 Effects e(sr);Automation cc;check(e.tape.set(12,.4,1,0,true));l=r=.2;e.controlled(l,r,cc);check(std::isfinite(l));
 std::cout<<sr<<" Hz: latency "<<peak<<", driven RMS ratio "<<std::sqrt(p1/p2)<<", bypass and isolation passed\n";
}}
