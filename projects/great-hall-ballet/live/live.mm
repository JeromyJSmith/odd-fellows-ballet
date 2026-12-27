// The live show's renderer. Reads cues, one per line, on stdin and writes packets to stdout:
//   4-byte little-endian length, 1 type byte ('J' = JPEG picture, 'S' = JSON status), payload.
// live WIDTH HEIGHT                    real time, 30 pictures a second
// live WIDTH HEIGHT --script FILE N    N frames as fast as possible as raw RGB; FILE holds "FRAME cue" lines
#import <Metal/Metal.h>
#import <ImageIO/ImageIO.h>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <fstream>
#include <iostream>
#include <memory>
#include <mutex>
#include <thread>
#define pi scene_pi
#include "../src/39/theatre.hpp"
#include "show.hpp"
#undef pi
#include "../src/39/metal/gpu.hpp"
static void put(char type,const void*p,uint32_t n){
 uint32_t len=n;if(fwrite(&len,4,1,stdout)!=1||fputc(type,stdout)==EOF||fwrite(p,1,n,stdout)!=n||fflush(stdout))exit(0);} // reader has gone
// Planar YUV 4:2:0, BT.601 video range, which is what WebRTC encoders take.
static void yuv(const uint8_t*p,int w,int h,vector<uint8_t>&o){
 o.resize(size_t(w)*h*3/2);uint8_t*y=o.data(),*u=y+size_t(w)*h,*v=u+size_t(w/2)*(h/2);
 for(int j=0;j<h;j++)for(int i=0;i<w;i++){const uint8_t*c=p+(size_t(j)*w+i)*3;*y++=uint8_t((66*c[0]+129*c[1]+25*c[2]+128+4096)>>8);}
 for(int j=0;j<h;j+=2)for(int i=0;i<w;i+=2){const uint8_t*a=p+(size_t(j)*w+i)*3,*b=a+size_t(w)*3;int s[3];for(int k=0;k<3;k++)s[k]=(a[k]+a[k+3]+b[k]+b[k+3]+2)>>2;
  *u++=uint8_t((-38*s[0]-74*s[1]+112*s[2]+128+32768)>>8);*v++=uint8_t((112*s[0]-94*s[1]-18*s[2]+128+32768)>>8);}
}
static NSData*jpeg(const void*rgb,int w,int h){
 static CGColorSpaceRef space=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
 CGDataProviderRef src=CGDataProviderCreateWithData(nullptr,rgb,size_t(w)*h*3,nullptr);
 CGImageRef im=CGImageCreate(w,h,8,24,w*3,space,CGBitmapInfo(kCGImageAlphaNone),src,nullptr,false,kCGRenderingIntentDefault);
 NSMutableData*out=[NSMutableData data];
 CGImageDestinationRef d=CGImageDestinationCreateWithData((__bridge CFMutableDataRef)out,CFSTR("public.jpeg"),1,nullptr);
 CGImageDestinationAddImage(d,im,(__bridge CFDictionaryRef)@{(__bridge id)kCGImageDestinationLossyCompressionQuality:@.86});
 bool ok=CGImageDestinationFinalize(d);CFRelease(d);CGImageRelease(im);CGDataProviderRelease(src);if(!ok)die("JPEG failed");return out;}
int main(int argc,char**argv){@autoreleasepool{
 if(argc!=3&&!(argc==6&&!strcmp(argv[3],"--script"))&&!(argc==4&&!strcmp(argv[3],"--resume")))return fprintf(stderr,"usage: live WIDTH HEIGHT [--script FILE FRAMES | --resume]\n"),2;
 int w=atoi(argv[1]),h=atoi(argv[2]);if(w<64||h<64||w>4096||h>4096||w%2||h%2)return 2;
 Gpu g;Slot slot(g,'d',w,h);auto show=make_unique<L::Show>();
 auto draw=[&](int f){id<MTLCommandBuffer> cb=slot.submit(f,[&](Stage&s){show->shoot(s);});[cb waitUntilCompleted];
  if(cb.status!=MTLCommandBufferStatusCompleted)die("GPU frame failed",cb.error);};
 if(argc==6){
  ifstream in(argv[4]);if(!in)die("Cannot read script");multimap<int,string> cues;int f;string line;
  while(in>>f&&getline(in,line))cues.emplace(f,line);
  int n=atoi(argv[5]);const char*trace=getenv("TRACE"),*only=getenv("EVERY");int every=only?max(1,atoi(only)):1;
  for(int k=0;k<n;k++)@autoreleasepool{
   for(auto[a,b]=cues.equal_range(k);a!=b;a++)show->tell(a->second);
   show->step();
   if(trace){printf("%d %s",k,show->now.empty()?"-":show->now.c_str());
    int n_=atoi(trace)>1?6:3;for(int i=0;i<n_;i++){auto&q=show->p[i];for(V v:{q.mark,q.base,q.head,q.hand[0],q.hand[1],q.elbow[0],q.elbow[1],q.knee[0],q.knee[1],q.tip[0],q.tip[1]})printf("|%.4f,%.4f,%.4f",v.x,v.y,v.z);}
    for(int i=0;i<n_;i++){auto&q=show->d[i];printf("|%d,%d,%.3f",q.on,int(q.air),q.spin);if(n_>3)printf(",%d,%d",int(show->here(i)),int(q.close));}printf("\n");}
   else if(k%every==0){draw(k);if(fwrite(slot.out.contents,3,size_t(w)*h,stdout)!=size_t(w)*h)return 1;}
  }
  return 0;
 }
 // Taking over from a running show: "C FRAME CUE" lines give its history, "S FRAME" catches up without drawing, "G" goes live.
 int first=0;if(argc==4){multimap<int,string> past;string line;bool warm=false;
  while(getline(cin,line)){if(line=="G")break;int n=0,at=0;
   if(line[0]=='C'&&sscanf(line.c_str(),"C %d %n",&n,&at)==1)past.emplace(n,line.substr(at));
   else if(line[0]=='S'&&sscanf(line.c_str(),"S %d",&n)==1){for(;first<n;first++)@autoreleasepool{for(auto[a,b]=past.equal_range(first);a!=b;a++)show->tell(a->second);show->step();}
    if(!warm){draw(first);warm=true;}string s=to_string(first);put('R',s.data(),uint32_t(s.size()));}}
  if(!cin)return 0;
  for(auto[a,b]=past.equal_range(first);a!=b;a++)show->tell(a->second);}
 mutex m;condition_variable wake;bool halt=false;deque<string> inbox;bool paused=false,gone=false,raw=false,pictures=true;vector<uint8_t> planes;
 thread([&]{string line;while(getline(cin,line)){lock_guard l(m);if(line=="halt")halt=true;else if(line=="pause")paused=true;else if(line=="play")paused=false;else if(line=="raw on"||line=="raw off")raw=line=="raw on";else if(line=="jpeg on"||line=="jpeg off")pictures=line=="jpeg on";else if(line.size()<400&&inbox.size()<64)inbox.push_back(line);wake.notify_all();}
  {lock_guard l(m);gone=true;}wake.notify_all();}).detach();
 using C=chrono::steady_clock;auto due=C::now();const auto gap=chrono::nanoseconds(int64_t(1e9/L::rate));string said;double load=0;
 for(int f=first;;f++)@autoreleasepool{
  bool wantRaw,wantJpeg;
  {unique_lock l(m);if(paused&&!gone&&!halt){wake.wait(l,[&]{return !paused||gone||halt;});due=C::now();}if(gone)_Exit(0);
   wantRaw=raw;wantJpeg=pictures;while(!inbox.empty()){string c=to_string(f)+" "+inbox.front();put('C',c.data(),uint32_t(c.size()));show->tell(inbox.front());inbox.pop_front();}
   if(halt){string s=to_string(f);put('H',s.data(),uint32_t(s.size()));_Exit(0);}}
  auto a=C::now();show->step();draw(f);NSData*j=wantJpeg?jpeg(slot.out.contents,w,h):nil;if(wantRaw)yuv((const uint8_t*)slot.out.contents,w,h,planes);
  load=load*.95+.05*chrono::duration<double,milli>(C::now()-a).count();
  if(j)put('J',j.bytes,uint32_t(j.length));if(wantRaw)put('Y',planes.data(),uint32_t(planes.size()));
  if(f%10==0){string s=show->status();s.pop_back();s+=",\"frame\":"+to_string(f)+",\"ms\":"+to_string(load)+"}";put('S',s.data(),uint32_t(s.size()));}
  due+=gap;auto n=C::now();if(due<n-2*gap)due=n;else this_thread::sleep_until(due);
 }
}}
