#include "../DSP/ProductionLatency.hpp"
#include "../DSP/BankEdit.hpp"
#include "../DSP/ProductionEngine.hpp"
#include <cassert>
#include <iostream>
int main(int argc,char** argv){
    sl96::ProductionLatency delay;
    for(int i=0;i<64;++i){
        double l=i==0?1.:0.,r=-l;delay.process(l,r,false);
        assert(l==(i==16?1.:0.)&&r==-l);
    }
    double wet=0.25,right=-0.5;delay.process(wet,right,true);
    assert(wet==0.25&&right==-0.5);
    assert(argc==2);
    std::ifstream input(argv[1]);std::ostringstream s;s<<input.rdbuf();
    sl96::BankEdit edit(s.str());
    assert(edit.text()==s.str());
    auto original=edit.lines[1];edit.set(0,5,"1234.125");edit.set(0,41,"0.125");
    assert(original==edit.lines[1]);
    sl96::BankEdit recall(edit.text());assert(recall.fields[0][5].value=="1234.125");
    for(auto invalid:{"NaN","-1","1 2","999999","inf","0.1x"}){
        bool rejected=false;
        try{edit.set(1,14,invalid);}catch(const std::exception&){rejected=true;}
        assert(rejected);
    }
    for(int rate:{44100,48000,96000}){
        sl96::ProductionEngine engine(rate);std::istringstream bank(recall.text());
        assert(engine.load(bank)&&engine.e.parts[0].p.cut==1234.125&&engine.fx[0].delay==.125);
    }
    std::cout<<"Bank edit round trip passed\n";
}
