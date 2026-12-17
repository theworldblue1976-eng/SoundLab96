#pragma once
#include "Tape.hpp"
namespace sl96 {
// Same host latency for the legacy panel, production tape and dry production.
struct ProductionLatency {
    std::array<std::array<double,2>,Tape::latency> buffer{};
    size_t cursor=0;
    void process(double& l,double& r,bool hasTape)noexcept{
        if(hasTape)return;
        auto& slot=buffer[cursor];
        std::swap(slot[0],l);std::swap(slot[1],r);
        cursor=(cursor+1)%buffer.size();
    }
};
}
