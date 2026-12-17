#include "ProductionEngine.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
#include <memory>
int main(int argc,char** argv){
 assert(argc==2);
 for(int rate:{44100,48000,96000}){
    auto engine=std::make_unique<sl96::ProductionEngine>(rate);
    std::ifstream bank(argv[1]);assert(engine->load(bank)&&!engine->drumMode);
    assert(engine->dispatch({0,0,15,500000,0},0));
    for(int ch=0;ch<7;++ch)assert(engine->dispatch({0,ch,9,45+ch*3,90},0));
    std::array<double,7> energy{};double peak=0;
    for(int i=0;i<rate/2;++i){
        double l=0,r=0;
        for(int ch=0;ch<7;++ch){double a,b;engine->samplePart(ch,a,b);assert(std::isfinite(a)&&std::isfinite(b));energy[ch]+=a*a+b*b;l+=a;r+=b;}
        peak=std::max({peak,std::abs(l),std::abs(r)});
    }
    for(auto x:energy)assert(x>1e-8);
    assert(peak<1);
    std::cout<<rate<<" Hz actual curated bank role energies:";
    for(auto x:energy)std::cout<<" "<<x;
    std::cout<<"; peak="<<peak<<"\n";
 }
}
