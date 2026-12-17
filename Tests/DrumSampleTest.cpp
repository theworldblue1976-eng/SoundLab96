#include "../DSP/DrumSampleAdapter.hpp"
#include <iostream>
#include <stdexcept>
using namespace sl96::drum;
int main(){for(double sr:{44100.,48000.,96000.}){soundlab96::Sample s;s.rate=44100;s.channels=1;s.root=60;s.pcm.resize(4410);for(size_t i=0;i<s.pcm.size();++i)s.pcm[i]=float(.5*std::sin(2*pi*90*i/44100)*std::exp(-5.*i/s.pcm.size()));SampleBank bank{};bank[36]=&s;Kit<LocalSampleVoice> kit(sr);bind(kit,bank);auto p=factory(Kind::Kick);for(auto mode:{Source::Synth,Source::Sample,Source::Hybrid}){p.source=mode;kit.set(36,p);kit.on(36,110);double e=0;for(int i=0;i<int(sr);++i){double l=0,r=0;kit.sample(l,r);if(!std::isfinite(l)||!std::isfinite(r))throw std::runtime_error("nonfinite");e+=l*l+r*r;}if(e<=0||kit.missingSamples)throw std::runtime_error("source failure");for(auto& v:kit.voices)if(v.active)throw std::runtime_error("voice hung");std::cout<<sr<<" mode "<<int(mode)<<" energy "<<e<<"\n";}}}
