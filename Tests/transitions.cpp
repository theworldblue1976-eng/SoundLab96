#include "DrumKit.hpp"
#include <vector>
#include <iostream>
#include <stdexcept>
using namespace sl96::drum;
void check(bool x){if(!x)throw std::runtime_error("transition assertion");}
int main(){for(double sr:{44100.,48000.,96000.}){
 Kit<> a(sr),b(sr);auto p=factory(Kind::Crash);p.decay=.1;check(a.set(49,p));p.kind=Kind::ReverseCrash;check(b.set(80,p));a.on(49,100);b.on(80,100);
 size_t n=std::llround(sr*p.decay);std::vector<double> x(n),y(n);double first=0,last=0;
 for(size_t i=0;i<n;++i){double l=0,r=0;a.sample(x[i],l);b.sample(y[i],r);check(std::isfinite(x[i])&&std::isfinite(y[i])&&std::abs(y[i])<1);if(i<n/4)first+=y[i]*y[i];if(i>=3*n/4)last+=y[i]*y[i];}
 for(size_t i=0;i<n;++i)check(x[i]==y[n-1-i]);check(last>first*5&&last>0);
 double l=0,r=0;a.sample(l,r);b.sample(l,r);check(!a.voices[0].active&&!b.voices[0].active);
 for(auto k:{Kind::ReverseNoise,Kind::ReverseSnare}){auto q=factory(k);q.decay=.1;check(a.set(80,q));a.on(80,100);double power=0;for(size_t i=0;i<n+1;++i){l=r=0;a.sample(l,r);check(std::isfinite(l)&&std::abs(l)<1);power+=l*l;}check(power>0&&!a.voices[0].active);}
 std::cout<<sr<<" Hz: exact reverse, rising energy, finite termination passed\n";
}}
