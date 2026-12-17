#include "Core.hpp"
#include <chrono>
#include <iostream>
using namespace sl96;
int main(){for(double sr:{44100.,48000.,96000.})for(int count:{1,8})for(int voices:{1,8,16}){Engine e(sr);for(int c=0;c<count;++c){e.parts[c].p.unison=3;e.parts[c].p.gain=.015;for(int n=0;n<voices;++n)e.event(c,9,40+n,95);}auto t=std::chrono::steady_clock::now();double sum=0;int samples=int(sr*.12);for(int i=0;i<samples;++i){double l,r;e.sample(l,r);sum+=l*l+r*r;}double sec=std::chrono::duration<double>(std::chrono::steady_clock::now()-t).count();std::cout<<sr<<','<<count<<','<<voices<<','<<samples/sr/sec<<','<<sum<<'\n';}}
