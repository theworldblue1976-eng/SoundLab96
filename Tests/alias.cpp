#include "Core.hpp"
#include <iostream>
int main(){constexpr int n=65536;double dt=7919./n,p=0;for(int i=0;i<n;++i){std::cout<<2*p-1<<' '<<sl96::wave(0,p,dt)<<'\n';p+=dt;p-=std::floor(p);}}
