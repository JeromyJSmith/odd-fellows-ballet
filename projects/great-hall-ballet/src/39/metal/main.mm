// Metal host. Same command line and output as studio.cpp: render LETTER WIDTH HEIGHT FIRST COUNT.
// The scene is still built by the C++ in d.hpp; the GPU draws, shades and prints it.
#import <Metal/Metal.h>
#define pi scene_pi // Foundation declares its own pi
#include "../theatre.hpp"
#include "../d.hpp"
#undef pi
#include "gpu.hpp"
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <thread>

int main(int argc,char**argv){@autoreleasepool{
 if(argc!=6)return 2;
 auto clock=[]{return chrono::duration<double>(chrono::steady_clock::now().time_since_epoch()).count();};
 double t0=clock();
 const char letter=argv[1][0];const int w=atoi(argv[2]),h=atoi(argv[3]),first=atoi(argv[4]),count=atoi(argv[5]);
 if(w<1||h<1||count<0)return 2;
 Gpu g;double t1=clock();
 const char*env=getenv("METAL_SLOTS");
 const int slots=max(1,min(count,env?atoi(env):8));
 atomic<int> next{0};mutex m;condition_variable cv;int turn=0;double busy=0;
 auto work=[&]{@autoreleasepool{
  Slot slot(g,letter,w,h);
  for(int k;(k=next++)<count;)@autoreleasepool{
   id<MTLCommandBuffer> cb=slot.submit(first+k,D::shoot);[cb waitUntilCompleted];
   if(cb.status!=MTLCommandBufferStatusCompleted)die("GPU frame failed",cb.error);
   unique_lock lock(m);cv.wait(lock,[&]{return turn==k;});
   busy+=cb.GPUEndTime-cb.GPUStartTime;
   if(fwrite(slot.out.contents,3,size_t(w)*h,stdout)!=size_t(w)*h)die("Write failed");
   turn++;cv.notify_all();
  }
 }};
 vector<thread> pool;for(int i=0;i<slots;i++)pool.emplace_back(work);
 for(auto&t:pool)t.join();
 if(fflush(stdout))die("Write failed");
 if(getenv("METAL_STATS"))fprintf(stderr,"setup %.0f ms, total %.0f ms, %.2f ms/frame, sum of GPU spans %.2f ms/frame\n",
  1e3*(t1-t0),1e3*(clock()-t0),1e3*(clock()-t1)/max(1,count),1e3*busy/max(1,count));
 return 0;
}}
