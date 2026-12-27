// The Metal renderer: draws, shades and prints a Stage that the C++ scene code has filled.
// Used by the film (main.mm) and the live show (../../../live/live.mm).
#pragma once
#include "shared.h"
#include <mach-o/dyld.h>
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
 Gpu&g;Stage d;vector<uint32_t> index,cast;size_t fixedV=0,fixedF=0,fixedCast=0;
 id<MTLBuffer> verts,faces,all,casters,depths,image,work,out;id<MTLTexture> ids,view,sun;
 Slot(Gpu&gpu,char letter,int w,int h):g(gpu),d(letter,32,18){
  // Stage was built tiny because its CPU framebuffers are unused; give the scene the real size.
  d.w=w;d.h=h;d.rw=w*d.ss;d.rh=h*d.ss;d.sz=Stage::shadowSize(w);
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
 // Copies what changed. The first `fixed` bytes are the room: they are sent once per buffer.
 void fill(id<MTLBuffer> __strong&b,const void*p,size_t bytes,size_t fixed=0){
  if(!b||b.length<bytes){b=buffer(bytes*5/4,false);fixed=0;}
  if(bytes>fixed)memcpy((char*)b.contents+fixed,(const char*)p+fixed,bytes-fixed);}
 template<class Scene> id<MTLCommandBuffer> submit(int f,Scene scene){
  d.frame=f;scene(d);
  size_t keepV=fixedV,keepF=fixedF,keepCast=fixedCast;
  auto corners=[](vector<uint32_t>&to,const Face&q){to.insert(to.end(),{uint32_t(q.a),uint32_t(q.b),uint32_t(q.c)});};
  auto casts=[](const Face&q){return !(q.m&NOCAST)&&q.m!=FOG&&q.m!=BRIGHT&&q.m!=LAMP;};
  if(!fixedF&&d.fixedFaces){
   fixedV=d.fixedVerts;fixedF=d.fixedFaces;index.clear();cast.clear();
   for(size_t k=0;k<fixedF;k++){corners(index,d.faces[k]);if(casts(d.faces[k]))corners(cast,d.faces[k]);}
   fixedCast=cast.size();}
  index.resize(fixedF*3);cast.resize(fixedCast);
  for(size_t k=fixedF;k<d.faces.size();k++){corners(index,d.faces[k]);if(casts(d.faces[k]))corners(cast,d.faces[k]);}
  fill(verts,d.verts.data(),d.verts.size()*sizeof(Vertex),keepV*sizeof(Vertex));
  fill(faces,d.faces.data(),d.faces.size()*sizeof(Face),keepF*sizeof(Face));
  size_t nAll=index.size(),nCast=cast.size();
  fill(all,index.data(),nAll*4,keepF*12);fill(casters,cast.data(),nCast*4,keepCast*4);
  Uniforms u{d.cam.eye,d.cam.axes.x,d.cam.axes.y,d.cam.axes.z,d.light.x,d.light.y,d.light.z,d.center,
   d.sky,d.ground,d.key,d.edge,d.fogColour,d.zenith,d.horizon,d.camEye,{d.spot[0],d.spot[1],d.spot[2]},d.spotTint,d.washTint,{d.spotI[0],d.spotI[1],d.spotI[2]},
   d.spotR,d.house,d.windows,d.wash,d.haze,d.near,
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

