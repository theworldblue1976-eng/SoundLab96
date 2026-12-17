#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>
#include <ostream>

namespace sl96::wav {
inline void u16(std::ostream& out,std::uint16_t value) {
    out.put(static_cast<char>(value&255));out.put(static_cast<char>((value>>8)&255));
}
inline void u32(std::ostream& out,std::uint32_t value) {
    u16(out,static_cast<std::uint16_t>(value&65535));u16(out,static_cast<std::uint16_t>(value>>16));
}
inline bool header(std::ostream& out,int sampleRate,std::uint64_t frames,int bits) {
    if((bits!=16 && bits!=24 && bits!=32) || sampleRate<=0 || sampleRate>192000)return false;
    const auto block=static_cast<std::uint32_t>(2*(bits/8));
    const auto overhead=bits==32?48u:36u;
    if(frames>(std::numeric_limits<std::uint32_t>::max()-overhead)/block)return false;
    const auto bytes=static_cast<std::uint32_t>(frames*block);
    out.write("RIFF",4);u32(out,overhead+bytes);out.write("WAVEfmt ",8);u32(out,16);
    u16(out,bits==32?3:1);u16(out,2);u32(out,static_cast<std::uint32_t>(sampleRate));
    u32(out,static_cast<std::uint32_t>(sampleRate)*block);
    u16(out,static_cast<std::uint16_t>(block));u16(out,static_cast<std::uint16_t>(bits));
    if(bits==32){out.write("fact",4);u32(out,4);u32(out,static_cast<std::uint32_t>(frames));}
    out.write("data",4);u32(out,bytes);
    return static_cast<bool>(out);
}
inline bool frame(std::ostream& out,double left,double right,int bits) {
    if((bits!=16 && bits!=24 && bits!=32)||!std::isfinite(left)||!std::isfinite(right))return false;
    if(bits==32){
        for(double sample:{left,right}){float value=static_cast<float>(sample);if(!std::isfinite(value))return false;std::uint32_t raw;std::memcpy(&raw,&value,4);u32(out,raw);}
        return static_cast<bool>(out);
    }
    const auto scale=bits==24?8388607.0:32767.0;
    for(double sample:{left,right}) {
        const auto pcm=static_cast<std::uint32_t>(static_cast<std::int32_t>(
            std::lrint(std::clamp(sample,-1.0,1.0)*scale)));
        u16(out,static_cast<std::uint16_t>(pcm&65535u));
        if(bits==24)out.put(static_cast<char>((pcm>>16)&255u));
    }
    return static_cast<bool>(out);
}
}

