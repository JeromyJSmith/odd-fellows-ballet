// Metal host. Same command line and output as studio.cpp: render LETTER WIDTH HEIGHT FIRST COUNT.
// The scene is still built by the C++ in a.hpp to d.hpp; the GPU draws, shades and prints it.
#import <Metal/Metal.h>
#define pi scene_pi // Foundation declares its own pi
#include "../theatre.hpp"
#include "../a.hpp"
#include "../b.hpp"
#include "../c.hpp"
#include "../d.hpp"
#undef pi
#include "shared.h"
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <mach-o/dyld.h>
#include <mutex>
#include <thread>
static_assert(sizeof(GpuVertex)==sizeof(Vertex)&&sizeof(GpuFace)==sizeof(Face)&&sizeof(V)==12);

[[noreturn]] static void die(const char*what,NSError*e=nil){
 fprintf(stderr,"%s%s%s\n",what,e?": ":"",e?e.localizedDescription.UTF8String:"");exit(1);}

struct Gpu{
 id<MTLDevice> dev;id<MTLCommandQueue> queue;id<MTLRenderPipelineState> sun,eye;id<MTLDepthStencilState> nearest;
 id<MTLComputePipelineState> shade,lens,diffuse,print;
 Gpu(){
  dev=MTLCreateSystemDefaultDevice();if(!dev)die("No Metal device");
  queue=[dev newCommandQueueWithMaxCommandBufferCount:64];
  char path[4096];uint32_t n=sizeof path;if(_NSGetExecutablePath(path,&n))die("Path too long");
  NSError*e=nil;
  NSString*lib=[[@(path) stringByResolvingSymlinksInPath] stringByAppendingPathExtension:@"metallib"];
  id<MTLLibrary> L=[dev newLibraryWithURL:[NSURL fileURLWithPath:lib] error:&e];if(!L)die("Cannot load shaders",e);
  auto draw=[&](NSString*v,NSString*f){
   MTLRenderPipelineDescriptor*d=[MTLRenderPipelineDescriptor new];NSError*e=nil;
   d.vertexFunction=[L newFunctionWithName:v];d.depthAttachmentPixelFormat=MTLPixelFormatDepth32Float;
   if(f){d.fragmentFunction=[L newFunctionWithName:f];d.colorAttachments[0].pixelFormat=MTLPixelFormatR32Uint;}
   id<MTLRenderPipelineState> p=[dev newRenderPipelineStateWithDescriptor:d error:&e];if(!p)die("Pipeline failed",e);return p;};
  sun=draw(@"sunVertex",nil);eye=draw(@"eyeVertex",@"eyeFragment");
  auto compute=[&](NSString*k){NSError*e=nil;
   id<MTLComputePipelineState> p=[dev newComputePipelineStateWithFunction:[L newFunctionWithName:k] error:&e];if(!p)die("Pipeline failed",e);return p;};
  shade=compute(@"shadeKernel");lens=compute(@"lensKernel");diffuse=compute(@"diffuseKernel");print=compute(@"printKernel");
  MTLDepthStencilDescriptor*d=[MTLDepthStencilDescriptor new];d.depthCompareFunction=MTLCompareFunctionGreater;d.depthWriteEnabled=YES;
  nearest=[dev newDepthStencilStateWithDescriptor:d];
 }
};

// Everything one frame in flight needs. Each host thread owns one.
struct Slot{
 Gpu&g;Stage d;vector<uint32_t> index;
 id<MTLBuffer> verts,faces,all,casters,depths,image,work,out;id<MTLTexture> ids,view,sun;
 Slot(Gpu&gpu,char letter,int w,int h):g(gpu),d(letter,32,18){
  // Stage was built tiny because its CPU framebuffers are unused; give the scene the real size.
  d.w=w;d.h=h;d.rw=w*d.ss;d.rh=h*d.ss;d.sz=max(672,min(1536,w*3/2));
  auto tex=[&](MTLPixelFormat f,int x,int y){
   MTLTextureDescriptor*t=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:f width:x height:y mipmapped:NO];
   t.usage=MTLTextureUsageRenderTarget|MTLTextureUsageShaderRead;t.storageMode=MTLStorageModePrivate;
   id<MTLTexture> r=[g.dev newTextureWithDescriptor:t];if(!r)die("Out of GPU memory");return r;};
  ids=tex(MTLPixelFormatR32Uint,d.rw,d.rh);view=tex(MTLPixelFormatDepth32Float,d.rw,d.rh);sun=tex(MTLPixelFormatDepth32Float,d.sz,d.sz);
  size_t n=size_t(w)*h;
  depths=buffer(n*20,true);image=buffer(n*12,true);work=buffer(n*12,true);out=buffer(n*3,false);
 }
 id<MTLBuffer> buffer(size_t bytes,bool gpuOnly){
  id<MTLBuffer> b=[g.dev newBufferWithLength:max<size_t>(bytes,16) options:gpuOnly?MTLResourceStorageModePrivate:MTLResourceStorageModeShared];
  if(!b)die("Out of GPU memory");return b;}
 void fill(id<MTLBuffer> __strong&b,const void*p,size_t bytes){
  if(!b||b.length<bytes)b=buffer(bytes*5/4,false);
  if(bytes)memcpy(b.contents,p,bytes);}
 id<MTLCommandBuffer> submit(int f){
  d.frame=f;d.verts.clear();d.faces.clear();
  switch(d.id){case 'a':A::shoot(d);break;case 'b':B::shoot(d);break;case 'c':C::shoot(d);break;case 'd':D::shoot(d);break;default:die("Unknown letter");}
  fill(verts,d.verts.data(),d.verts.size()*sizeof(Vertex));fill(faces,d.faces.data(),d.faces.size()*sizeof(Face));
  index.clear();for(auto&q:d.faces)index.insert(index.end(),{uint32_t(q.a),uint32_t(q.b),uint32_t(q.c)});
  size_t nAll=index.size();fill(all,index.data(),nAll*4);
  index.clear();for(auto&q:d.faces)if(q.m!=FOG&&q.m!=BRIGHT&&q.m!=LAMP)index.insert(index.end(),{uint32_t(q.a),uint32_t(q.b),uint32_t(q.c)});
  size_t nCast=index.size();fill(casters,index.data(),nCast*4);
  Uniforms u{d.cam.eye,d.cam.axes.x,d.cam.axes.y,d.cam.axes.z,d.light.x,d.light.y,d.light.z,d.center,
   d.sky,d.ground,d.key,d.edge,d.fogColour,d.zenith,d.horizon,
   d.cam.focal,d.shadowScale,d.softness,d.focus,d.aperture,d.keep,d.ambient,d.fill,
   d.fogStart,d.fogEnd,d.fogAmount,d.grain,d.vignette,d.aoStrength,d.exposure,d.bloom,
   d.w,d.h,d.rw,d.rh,d.sz,f,control};
  id<MTLCommandBuffer> cb=[g.queue commandBuffer];
  auto pass=[&](id<MTLTexture> depth,id<MTLTexture> colour,id<MTLRenderPipelineState> p,id<MTLBuffer> idx,size_t n){
   MTLRenderPassDescriptor*r=[MTLRenderPassDescriptor renderPassDescriptor];
   r.depthAttachment.texture=depth;r.depthAttachment.clearDepth=0;r.depthAttachment.loadAction=MTLLoadActionClear;r.depthAttachment.storeAction=MTLStoreActionStore;
   if(colour){r.colorAttachments[0].texture=colour;r.colorAttachments[0].clearColor=MTLClearColorMake(4294967295.,0,0,0);
    r.colorAttachments[0].loadAction=MTLLoadActionClear;r.colorAttachments[0].storeAction=MTLStoreActionStore;}
   id<MTLRenderCommandEncoder> e=[cb renderCommandEncoderWithDescriptor:r];
   [e setRenderPipelineState:p];[e setDepthStencilState:g.nearest];[e setCullMode:MTLCullModeNone];[e setDepthClipMode:MTLDepthClipModeClamp];
   [e setVertexBuffer:verts offset:0 atIndex:0];[e setVertexBytes:&u length:sizeof u atIndex:1];
   if(n)[e drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:n indexType:MTLIndexTypeUInt32 indexBuffer:idx indexBufferOffset:0];
   [e endEncoding];};
  pass(sun,nil,g.sun,casters,nCast);pass(view,ids,g.eye,all,nAll);
  id<MTLComputeCommandEncoder> e=[cb computeCommandEncoder];
  [e setBytes:&u length:sizeof u atIndex:1];
  auto run=[&](id<MTLComputePipelineState> p){[e setComputePipelineState:p];
   [e dispatchThreads:MTLSizeMake(d.w,d.h,1) threadsPerThreadgroup:MTLSizeMake(p.threadExecutionWidth,p.maxTotalThreadsPerThreadgroup/p.threadExecutionWidth,1)];};
  [e setBuffer:verts offset:0 atIndex:0];[e setBuffer:faces offset:0 atIndex:2];[e setBuffer:depths offset:0 atIndex:3];
  [e setTexture:ids atIndex:0];[e setTexture:view atIndex:1];[e setTexture:sun atIndex:2];run(g.shade);
  [e setBuffer:image offset:0 atIndex:4];run(g.lens);
  int axis[2]={1,0};[e setBytes:axis length:8 atIndex:6];[e setBuffer:work offset:0 atIndex:5];run(g.diffuse);
  swap(axis[0],axis[1]);[e setBytes:axis length:8 atIndex:6];[e setBuffer:work offset:0 atIndex:4];[e setBuffer:image offset:0 atIndex:5];run(g.diffuse);
  [e setBuffer:image offset:0 atIndex:4];[e setBuffer:out offset:0 atIndex:5];run(g.print);
  [e endEncoding];[cb commit];return cb;
 }
};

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
   id<MTLCommandBuffer> cb=slot.submit(first+k);[cb waitUntilCompleted];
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
