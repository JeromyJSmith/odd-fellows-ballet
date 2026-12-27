// The show without its picture: plays a script and prints every movement (see trace.hpp).
// Plain C++, so it also runs on Linux. "bash build.sh --moves DIR" builds it as DIR/live for the tests.
#include <cstring>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#define pi scene_pi
#include "../src/39/theatre.hpp"
#include "show.hpp"
#undef pi
#include "trace.hpp"
int main(int argc,char**argv){
 const char*trace=getenv("TRACE");
 if(argc!=6||strcmp(argv[3],"--script")||!trace)return fprintf(stderr,"usage: TRACE=1 live WIDTH HEIGHT --script FILE FRAMES   (this build draws no picture)\n"),2;
 ifstream in(argv[4]);if(!in)return fprintf(stderr,"Cannot read script\n"),1;multimap<int,string> cues;int f;string line;
 while(in>>f&&getline(in,line))cues.emplace(f,line);
 auto show=make_unique<L::Show>();int n=atoi(argv[5]);
 for(int k=0;k<n;k++){for(auto[a,b]=cues.equal_range(k);a!=b;a++)show->tell(a->second);show->step();traceLine(*show,k,trace);}
}
