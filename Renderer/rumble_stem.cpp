#include "KickRumble.hpp"
#include <fstream>
#include <iostream>
#include <string>
#include <exception>
#include <limits>
#include <cstdint>
int main(int argc,char** argv){
 // Native little-endian float64 pairs: signed mono kick, positive detector.
 if(argc!=4)return 2;
 try{
  const uint16_t endian=1;
  if(sizeof(double)!=8||!std::numeric_limits<double>::is_iec559||*reinterpret_cast<const unsigned char*>(&endian)!=1)return 2;
  std::size_t end=0;double sr=std::stod(argv[1],&end);if(argv[1][end])return 2;
  sl96::KickRumble fx(sr);
  std::ifstream in(argv[2],std::ios::binary);std::ofstream out(argv[3],std::ios::binary|std::ios::trunc);
  if(!in||!out)return 3;
  double pair[2],wet;uint64_t frames=0;
  while(in.read(reinterpret_cast<char*>(pair),sizeof pair)){
   if(!std::isfinite(pair[0])||!std::isfinite(pair[1])||std::abs(pair[0])>1||pair[1]<0||pair[1]>1)return 4;
   wet=fx.sample(pair[0],pair[1]);if(!std::isfinite(wet)||std::abs(wet)>1)return 4;
   out.write(reinterpret_cast<const char*>(&wet),sizeof wet);++frames;
  }
  if(!in.eof()||in.gcount()!=0||!frames)return 4;
  out.flush();return out?0:3;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 2;}
}
