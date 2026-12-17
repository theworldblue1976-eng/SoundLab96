#pragma once
#include <array>
#include <cmath>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
namespace sl96 {
// Preserve all unrelated commands, including quoted paths and exact FX values.
struct BankEdit {
    inline static constexpr const char* labels[]={
        "Wave","Unison","Mode","Detune","Sub","Cutoff","Resonance","Drive","Attack","Decay",
        "Sustain","Release","Envelope","Width","Gain","Pulse width","Mono","Glide",
        "Phase","Tune 1","Tune 2","Cents 2","Mix 2","Wave 2","Filter attack","Filter decay",
        "Filter sustain","Filter release","Pitch","Pitch decay","PM","Ratio","Mod decay","PWM",
        "PWM Hz","Vibrato","Vibrato Hz","Vibrato delay","Noise","Noise Hz","Chorus","Delay"};
    struct Cell {size_t line=0,token=0;std::string value;};
    std::array<std::array<Cell,42>,8> fields{};
    std::vector<std::string> lines;
    static std::vector<std::string> split(const std::string& line) {
        std::istringstream s(line);s.imbue(std::locale::classic());
        std::vector<std::string> v;std::string token;
        while(s>>token)v.push_back(token);
        return v;
    }
    static double number(const std::string& value) {
        std::istringstream s(value);s.imbue(std::locale::classic());double v=0;
        if(!(s>>v)||!s.eof()||!std::isfinite(v))throw std::invalid_argument("Invalid number");
        return v;
    }
    explicit BankEdit(const std::string& text){
        if(text.size()>1048576)throw std::invalid_argument("Bank too large");
        std::istringstream in(text);std::string row;
        while(std::getline(in,row)){
            if(!row.empty()&&row.back()=='\r')row.pop_back();
            const auto idx=lines.size();lines.push_back(row);
            const auto v=split(row);
            auto bind=[&](size_t ch,size_t target,size_t token){
                number(v.at(token));fields.at(ch).at(target)={idx,token,v[token]};
            };
            if(idx<8){
                if(v.size()!=18)throw std::invalid_argument("Expected eight canonical rows");
                for(size_t j=0;j<18;++j)bind(idx,j,j);
            }else if(!v.empty()&&v[0]=="voiceext"){
                if(v.size()!=24)throw std::invalid_argument("Bad extension");
                const auto ch=std::stoul(v[1]);
                if(ch<1||ch>7)throw std::invalid_argument("Bad part");
                for(size_t j=0;j<22;++j)bind(ch-1,18+j,j+2);
            }else if(!v.empty()&&v[0]=="fx"){
                if(v.size()!=17)throw std::invalid_argument("Bad FX");
                for(size_t j=0;j<16;++j)bind(j/2,40+j%2,j+1);
            }
        }
        if(lines.size()<8)throw std::invalid_argument("Incomplete bank");
    }
    std::string text()const{
        std::string result;for(const auto& l:lines)result+=l+"\n";return result;
    }
    void set(size_t ch,size_t index,const std::string& value) {
        auto& cell=fields.at(ch).at(index);
        if(cell.value.empty())throw std::invalid_argument("Inactive field");
        const auto n=number(value);
        if(value.size()>32||value.find_first_of(" \t\r\n")!=std::string::npos||std::abs(n)>100000)
            throw std::invalid_argument("Out of range");
        if(index<18){
            constexpr double lo[]={0,1,0,0,0,25,0,0,0,0,0,0,-12,0,0,0,0,0};
            constexpr double hi[]={3,7,3,200,1,30000,1,10,10,10,1,10,12,1,1,1,1,10};
            if(n<lo[index]||n>hi[index]||((index<3||index==16)&&n!=std::floor(n)))
                throw std::invalid_argument("Voice range");
        }
        if(index>=40&&(n<0||n>1))throw std::invalid_argument("FX range");
        auto v=split(lines.at(cell.line));
        cell.value=value;v.at(cell.token)=value;
        auto& line=lines[cell.line];line.clear();
        for(const auto& t:v){if(!line.empty())line+=' ';line+=t;}
    }
};
}
