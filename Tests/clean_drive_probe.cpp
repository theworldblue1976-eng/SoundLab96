#include "CleanDrive.hpp"
#include <iostream>
int main(){sl96::CleanDrive d;for(int i=0;i<48000;++i){double x=.9*std::sin(6.283185307179586*7000*i/48000.);std::cout<<std::tanh(x*4)<<" "<<d.run(x,4)<<"\n";}}
