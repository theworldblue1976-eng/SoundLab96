#pragma once
#include <array>
#include <algorithm>
#include <cmath>

namespace sl96 {
// Six stable all-pass stages, stereo LFO offset. No feedback or allocation.
// A wet amount of zero preserves the input; the caller owns smoothing.
struct PhrasePhaser {
    std::array<double,6> left{},right{};
    double phase=0;
    static constexpr double tau=6.2831853071795864769;
    static double channel(double x,std::array<double,6>& memory,double coefficient) noexcept {
        for(auto& state:memory){
            const double y=-coefficient*x+state;
            state=x+coefficient*y;
            x=y;
        }
        return x;
    }
    void sample(double& l,double& r,double rate,double wet) noexcept {
        if(!(rate>=8000))return;
        wet=std::clamp(wet,0.,1.);
        const auto coefficient=[&](double offset){
            double hz=350.*std::pow(6.,.5+.5*std::sin(phase+offset));
            double g=std::tan(.5*tau*std::min(hz,rate*.4)/rate);
            return (1.-g)/(1.+g);
        };
        const double a=channel(l,left,coefficient(0.)),b=channel(r,right,coefficient(tau*.25));
        l+=(a-l)*wet*.65;r+=(b-r)*wet*.65;
        phase+=tau*.22/rate;if(phase>=tau)phase-=tau;
    }
};
inline double chorusWithBoost(double factory,double boost) noexcept {
    factory=std::clamp(factory,0.,1.);boost=std::clamp(boost,0.,1.);
    return factory+(1.-factory)*boost;
}
}
