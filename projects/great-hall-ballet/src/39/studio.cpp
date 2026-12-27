#include "theatre.hpp"
#include "lens.hpp"
#include "d.hpp"
void Stage::run(int f){
 frame=f;verts.clear();faces.clear();
 D::shoot(*this);
 raster<true>();raster<false>();resolve();print();
}
int main(int argc,char**argv){
 if(argc!=6)return 2;
 Stage s(argv[1][0],atoi(argv[2]),atoi(argv[3]));
 for(int k=0;k<atoi(argv[5]);k++)s.run(atoi(argv[4])+k);
 return 0;
}
