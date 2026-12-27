// Prints where every joint is, one line a frame. The tests read it. Used by live.mm and rehearse.cpp.
#pragma once
#include <cstdio>
#include <cstdlib>
inline void traceLine(L::Show&show,int k,const char*trace){
 printf("%d %s",k,show.now.empty()?"-":show.now.c_str());
    int n_=atoi(trace)>1?6:3;for(int i=0;i<n_;i++){auto&q=show.p[i];for(V v:{q.mark,q.base,q.head,q.hand[0],q.hand[1],q.elbow[0],q.elbow[1],q.knee[0],q.knee[1],q.tip[0],q.tip[1]})printf("|%.4f,%.4f,%.4f",v.x,v.y,v.z);}
    for(int i=0;i<n_;i++){auto&q=show.d[i];printf("|%d,%d,%.3f",q.on,int(q.air),q.spin);if(n_>3)printf(",%d,%d",int(show.here(i)),int(q.close));}printf("\n");
}
