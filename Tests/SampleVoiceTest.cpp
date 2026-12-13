#include "../Core/SampleVoice.h"
#include <cassert>
#include <iostream>
int main(int argc,char** argv){
    assert(argc>1);
    for(int i=1;i<argc;++i){auto s=soundlab96::loadPCM(argv[i],60);assert(s.rate==44100&&s.frames()>100);
    soundlab96::Voice v;v.start(s,60,44100,.8f);
    double power=0;
    for(size_t i=0;i<s.frames()+20;++i){float l=0,r=0;v.render(l,r);assert(std::isfinite(l)&&std::isfinite(r));power+=l*l+r*r;}
    assert(power>0&&!v.active());
    v.start(s,72,44100,1);assert(v.step==2);
    v.noteOff();for(int i=0;i<2000;++i){float l=0,r=0;v.render(l,r);}assert(!v.active());
    bool rejected=false;try{(void)soundlab96::loadPCM("not_found.wav");}catch(...){rejected=true;}assert(rejected);
    }std::cout<<argc-1<<" PCM WAV and sampler voices passed\n";
}
