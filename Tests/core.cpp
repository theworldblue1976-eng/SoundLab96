#include "Core.hpp"
#include "Effects.hpp"
#include "Drums.hpp"
#include <iostream>
#include <stdexcept>
using namespace sl96;
void check(bool b){if(!b)throw std::runtime_error("test failure");}
int main(){for(double sr:{44100.,48000.,96000.}){Engine a(sr),b(sr);for(auto* e:{&a,&b}){for(int c=0;c<8;++c){e->parts[c].p.unison=3;e->event(c,9,48+c,100);}}double energy=0;for(int i=0;i<sr/5;++i){double l,r,x,y;a.sample(l,r);b.sample(x,y);check(l==x&&r==y&&std::isfinite(l)&&std::isfinite(r));energy+=l*l+r*r;}check(energy>0);for(int c=0;c<8;++c)a.event(c,8,48+c,0);for(int i=0;i<sr;++i){double l,r;a.sample(l,r);}for(auto& p:a.parts)for(auto& v:p.voices)check(!v.active);Part m;m.sr=sr;m.p.mono=true;m.on(45,90);m.on(48,100);check(m.voices[0].note==48);m.off(48);check(m.voices[0].note==45&&m.voices[0].held);m.off(45);check(!m.voices[0].held);Part p;p.poly=2;for(int n=60;n<70;++n)p.on(n,100);int count=0;for(auto& v:p.voices)count+=v.active;check(count==2);std::cout<<sr<<" deterministic, 8 parts, release, mono fallback, voice limit OK\n";} }
