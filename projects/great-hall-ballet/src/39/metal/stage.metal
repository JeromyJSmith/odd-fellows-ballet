// GPU version of theatre.hpp (raster, shade, ao), lens.hpp (resolve) and print.
// The C++ renderer is the reference. material.hpp and pigment.hpp are shared with it.
#include <metal_stdlib>
using namespace metal;
#include "shared.h"
typedef float3 V;
enum Mat{ MATTE, GLAZE, EYE, BRIGHT, CLOTH, METAL, WOOD, THREAD, SILK, LAMP, FOG, PILE, FIBRE, MIRROR, SPANGLE, QUILT, NYLON, CAST, STAIN, BLACKWOOD, VARNISH, WET, GROG, PLANK, PLASTER, DRAPE, CARPET, TILE, WINDOW, HAIR };
constant uint NONE=0xffffffff;

static float sat(float x){return saturate(x);}
static float sq(float x){return x*x;}
static float smooth(float x){x=sat(x);return x*x*(3-2*x);}
static float s(float a,float b,float x){return smooth((x-a)/(b-a));}
static float pulse(float a,float b,float c,float d,float x){return s(a,b,x)*s(d,c,x);}
static float frac(float x){return x-floor(x);}
static float bell(float x){return exp(-x*x);}
static float bell(float a,float b,float c){return bell((a-b)/c);}
static float pow4(float x){return sq(sq(x));}
static float pow8(float x){return sq(pow4(x));}
static float pow16(float x){return sq(pow8(x));}
static float len2(V a){return dot(a,a);}
static V norm(V a){return a/sqrt(max(1e-19f,len2(a)));}
static V gray(float a){return V(a);}
static V rgb(uint c){return V(float((c>>16)&255),float((c>>8)&255),float(c&255));}
static V sqrt3(V a){return sqrt(max(V(0),a));}
static float sqrtf(float a){return sqrt(a);}
static float expf(float a){return exp(a);}
static float floorf(float a){return floor(a);}
static float len(V a){return length(a);}
// The weave patterns use large angles, where fast-math sine drifts.
static float sn(float a){return precise::sin(a);}
static float cs(float a){return precise::cos(a);}
static uint hash32(uint x){x^=x>>16;x*=0x7feb352dU;x^=x>>15;x*=0x846ca68bU;return x^(x>>16);}
static float bipolar(uint x){return 2*(float(hash32(x)>>8)*(1.f/16777216))-1;}
constant uint HX=0x25673u,HY=0x77395u,HZ=0x4159f71u;
static float noise2(float u,float v){
 float fa=floor(u),fb=floor(v);uint k=uint(int(fa))*HX+uint(int(fb))*HY;
 float x=smooth(u-fa),y=smooth(v-fb);
 return mix(mix(bipolar(k),bipolar(k+HX),x),mix(bipolar(k+HY),bipolar(k+HX+HY),x),y);
}
static float noise(V v){
 V f=floor(v);uint k=uint(int(f.x))*HX+uint(int(f.y))*HY+uint(int(f.z))*HZ;
 float x=smooth(v.x-f.x),y=smooth(v.y-f.y),z=smooth(v.z-f.z);
 float a=mix(mix(bipolar(k),bipolar(k+HX),x),mix(bipolar(k+HY),bipolar(k+HX+HY),x),y);k+=HZ;
 float b=mix(mix(bipolar(k),bipolar(k+HX),x),mix(bipolar(k+HY),bipolar(k+HX+HY),x),y);
 return mix(a,b,z);
}
constant float2 taps[16]={
 {.124f,.04f},{-.24f,-.18f},{.026f,.39f},{.334f,-.325f},{-.53f,.128f},
 {.49f,.294f},{-.157f,-.619f},{-.338f,.59f},{.691f,-.24f},{-.722f,-.353f},
 {.36f,.74f},{.23f,-.806f},{-.755f,.473f},{.92f,.14f},{-.56f,-.79f},{-.108f,.981f}};

// x and y in the C++ raster's pixel units, z = 1/distance.
static V projectEye(constant Uniforms&u,V p){
 V q=V(u.eye)-p;V t=V(-dot(q,V(u.ax)),-dot(q,V(u.ay)),dot(q,V(u.az)));
 float iz=1/max(.02f,t.z);
 return V(.5f*(u.rw-1)+u.focal*t.x*iz,.5f*(u.rh-1)-u.focal*t.y*iz,t.z>NEAR_Z?iz:-1);
}
static V projectSun(constant Uniforms&u,V p){
 V q=p-V(u.center);
 return V(dot(q,V(u.lx))*u.shadowScale+.5f*u.sz,dot(q,V(u.ly))*u.shadowScale+.5f*u.sz,dot(q,V(u.lz)));
}
// C++ samples at integer coordinates; the hardware samples half a pixel further on.
static float4 clip(V p,float w,float h,float z){return float4((p.x+.5f)*2/w-1,1-(p.y+.5f)*2/h,z,1);}

vertex float4 sunVertex(uint i[[vertex_id]],const device GpuVertex*verts[[buffer(0)]],constant Uniforms&u[[buffer(1)]]){
 V p=projectSun(u,verts[i].p);return clip(p,u.sz,u.sz,p.z/SHADOW_RANGE+.5f);
}
vertex float4 eyeVertex(uint i[[vertex_id]],const device GpuVertex*verts[[buffer(0)]],constant Uniforms&u[[buffer(1)]]){
 V p=projectEye(u,verts[i].p);
 if(p.z<0)return float4(NAN); // the C++ raster drops any triangle that touches the near plane
 return clip(p,u.rw,u.rh,p.z*NEAR_Z);
}
fragment uint eyeFragment(uint id[[primitive_id]]){return id;}

struct Shading{
 V lamp,sky,ground,key,edge,fogColour,center,lx,ly,ax,ay,az,camEye,spot[3];
 V spotTint,washTint;float spotI[3],spotR,house,windows,wash,haze,near,frame;
 float ambient,fill,fogStart,fogEnd,fogAmount,focus,focal,shadowScale,softness,aoStrength;
 int w,rw,rh,sz;bool control;
 depth2d<float,access::read> sun,view;
 Shading(constant Uniforms&u,depth2d<float,access::read> a,depth2d<float,access::read> b):
  lamp(u.lz),sky(u.sky),ground(u.ground),key(u.key),edge(u.edge),fogColour(u.fogColour),center(u.center),lx(u.lx),ly(u.ly),
  ax(u.ax),ay(u.ay),az(u.az),ambient(u.ambient),fill(u.fill),fogStart(u.fogStart),fogEnd(u.fogEnd),fogAmount(u.fogAmount),
  focus(u.focus),focal(u.focal),shadowScale(u.shadowScale),softness(u.softness),aoStrength(u.aoStrength),
  w(u.w),rw(u.rw),rh(u.rh),sz(u.sz),control(u.control!=0),sun(a),view(b){
  camEye=u.camEye;for(int i=0;i<3;i++){spot[i]=u.spot[i];spotI[i]=u.spotI[i];}
  spotTint=u.spotTint;washTint=u.washTint;spotR=u.spotR;house=u.house;windows=u.windows;wash=u.wash;haze=u.haze;near=u.near;frame=u.frame;}
 float sunAt(int x,int y)const{float d=sun.read(uint2(x,y));return d>0?(d-.5f)*SHADOW_RANGE:-1000;}
 float shade(V p,V N)const{
  p+=N*(1.47f/shadowScale);V r=p-center;
  V q=V(dot(r,lx)*shadowScale+.5f*sz,dot(r,ly)*shadowScale+.5f*sz,dot(r,lamp));
  int x=int(q.x+.5f),y=int(q.y+.5f);
  if(min(min(x,y),min(sz-x,sz-y))<30)return 1;
  float z=q.z+.75f/shadowScale;
  float blocker=max(sunAt(x,y),max(max(sunAt(x,y+4),sunAt(x,y-4)),max(sunAt(x+4,y),sunAt(x-4,y))))-z;
  if(blocker<0)return 1;
  float wid=min(24.f,1.15f+softness*shadowScale*blocker);
  float sum=0,bias=z+.19f*wid/shadowScale;
  for(int i=0;i<16;i++){
   float a=q.x+wid*taps[i].x,b=q.y+wid*taps[i].y;int j=int(a),k=int(b);
   float4 v=float4(sunAt(j,k)<=bias,sunAt(j+1,k)<=bias,sunAt(j,k+1)<=bias,sunAt(j+1,k+1)<=bias);
   sum+=mix(mix(v.x,v.y,frac(a)),mix(v.z,v.w,frac(a)),frac(b));
  }
  return sum*.0625f;
 }
 float ao(int x,int y,V n,float z)const{
  float invF=z/focal,world=min(.32f,24.f*invF*2*max(1.f,w/640.f)),radius=world/invF;
  V a=V(dot(n,ax),-dot(n,ay),dot(n,az));
  float sum=0;
  for(int i=0;i<16;i++){
   float k=max(1.9f,radius*dot(taps[i],taps[i]));
   int dx=int(round(taps[i].x*k)),dy=int(round(taps[i].y*k));
   if(uint(x+dx)>=uint(rw)||uint(y+dy)>=uint(rh))continue;
   float iz=view.read(uint2(x+dx,y+dy))/NEAR_Z;
   if(iz<=0)continue;
   V v=V(dx*invF,dy*invF,z-1/iz);
   float l=len2(v),c=dot(a,v);
   if(c<=0||l<1e-10f)continue;
   sum+=max(0.f,c/sqrt(l)-.055f)*sat(1-l/(world*world*2));
  }
  return max(.23f,1-aoStrength*(sum*.118f));
 }
 V material(int m,V p,V n,V eye,V col,V uv,int x,int y,float z)const{
 #include "../material.hpp"
 }
};

struct Depth{float z,coc;packed_float3 light;};

// Shade once per distinct triangle under each pixel's four samples.
kernel void shadeKernel(uint2 at[[thread_position_in_grid]],constant Uniforms&u[[buffer(1)]],
  const device GpuVertex*verts[[buffer(0)]],const device GpuFace*faces[[buffer(2)]],device Depth*depths[[buffer(3)]],
  texture2d<uint,access::read> ids[[texture(0)]],depth2d<float,access::read> view[[texture(1)]],depth2d<float,access::read> sun[[texture(2)]]){
 Shading S(u,sun,view);
 uint id[4];float2 bary[4];float iw[4];bool used[4]={false,false,false,false};
 for(int k=0;k<4;k++){
  uint2 q=at*2+uint2(k&1,k>>1);id[k]=ids.read(q).x;bary[k]=0;iw[k]=0;
  if(id[k]==NONE)continue;
  GpuFace f=faces[id[k]];
  V a=projectEye(u,verts[f.a].p),b=projectEye(u,verts[f.b].p)-a,c=projectEye(u,verts[f.c].p)-a;
  float inv=1/(b.x*c.y-b.y*c.x);float2 d=float2(q)-a.xy;
  float s0=sat((d.x*c.y-d.y*c.x)*inv),t0=min(sat((d.y*b.x-d.x*b.y)*inv),1-s0);
  float z=a.z+s0*b.z+t0*c.z;
  iw[k]=z;bary[k]=float2(s0*(a.z+b.z),t0*(a.z+c.z))/z;
 }
 V sum=0;float closest=1000;
 for(int k=0;k<4;k++){
  if(used[k])continue;
  float2 st=bary[k];int n=1;
  for(int j=k+1;j<4;j++)if(!used[j]&&id[j]==id[k]){n++;st+=bary[j];used[j]=true;}
  int px=2*at.x+(k&1),py=2*at.y+(k>>1);
  if(id[k]==NONE){
   float a=float(px)/u.rw,b=float(py)/u.rh;
   sum+=mix(V(u.zenith),V(u.horizon),s(.0f,.84f,b))*(.96f+.09f*noise2(a*6,b*6))*float(n);continue;
  }
  st/=n;
  GpuFace f=faces[id[k]];GpuVertex A=verts[f.a],B=verts[f.b],C=verts[f.c];V l=V(1-st.x-st.y,st);
  V p=V(A.p)*l.x+V(B.p)*l.y+V(C.p)*l.z,N=norm(V(A.n)*l.x+V(B.n)*l.y+V(C.n)*l.z);
  V uv=V(A.uv)*l.x+V(B.uv)*l.y+V(C.uv)*l.z,col=V(A.col)*l.x+V(B.col)*l.y+V(C.col)*l.z;
  float z=1/iw[k];closest=min(closest,z);
  sum+=S.material(f.m&63,p,N,norm(V(u.eye)-p),col,uv,px,py,z)*float(n);
 }
 float defocus=max(0.f,abs(closest-u.focus)-u.keep);
 float blur=min(u.w*(29.f/1024.f),defocus/closest*u.aperture);
 depths[at.y*u.w+at.x]={closest,blur,packed_float3(sum*.25f)};
}
kernel void lensKernel(uint2 at[[thread_position_in_grid]],constant Uniforms&u[[buffer(1)]],
  const device Depth*depths[[buffer(3)]],device packed_float3*image[[buffer(4)]]){
 int x=at.x,y=at.y,i=y*u.w+x;Depth a=depths[i];float rad=a.coc;V c=a.light;
 if(rad>.56f){
  float wt=1;V b=c*c;
  for(int j=0;j<(rad<4?16:32);j++){
   float2 t=taps[j&15];if(j>=16)t=float2(-.843f*t.y+.537f*t.x,.843f*t.x+.537f*t.y);
   int dx=int(round(t.x*rad)),dy=int(round(t.y*rad));
   Depth q=depths[clamp(y+dy,0,u.h-1)*u.w+clamp(x+dx,0,u.w-1)];
   if(q.z<a.z-1&&q.coc<rad*.65f)continue;
   V l=q.light;float mass=1+max(0.f,l.y-210.f)*.005f;
   b+=l*l*mass;wt+=mass;
  }
  c=mix(c,sqrt3(b/wt),s(.56f,1.63f,rad));
 }
 image[i]=packed_float3(c);
}
// Two separable light-diffusion passes for the background only.
kernel void diffuseKernel(uint2 at[[thread_position_in_grid]],constant Uniforms&u[[buffer(1)]],
  const device Depth*depths[[buffer(3)]],const device packed_float3*from[[buffer(4)]],device packed_float3*to[[buffer(5)]],
  constant int2&axis[[buffer(6)]]){
 int2 p=int2(at);int i=p.y*u.w+p.x;float r=depths[i].coc;V c=from[i];
 if(r>2){
  float wt=1;
  for(int j=-5;j<=5;j++)if(j!=0){
   int2 q=clamp(p+axis*int(round(j*r*.092f)),int2(0),int2(u.w-1,u.h-1));int k=q.y*u.w+q.x;
   if(depths[k].coc>r*.5f){float g=1-.027f*j*j;c+=V(from[k])*g;wt+=g;}
  }
  c=c/wt;
 }
 to[i]=packed_float3(c);
}
kernel void printKernel(uint2 at[[thread_position_in_grid]],constant Uniforms&u[[buffer(1)]],
  const device packed_float3*image[[buffer(4)]],device uchar*out[[buffer(5)]]){
 int x=at.x,y=at.y,i=y*u.w+x;V c=image[i];
 if(u.bloom>0){
  V a=0;
  for(int j=0;j<16;j++){
   V e=image[clamp(y+int(taps[j].y*u.h*.025f),0,u.h-1)*u.w+clamp(x+int(taps[j].x*u.h*.025f),0,u.w-1)];
   a+=e*s(158,265,e.y);
  }
  c+=a*(u.bloom/16.f);
 }
 float vign=sq(x/float(u.w)-.5f)+sq(y/float(u.h)-.5f);
 c=c*(u.exposure*(1-u.vignette*vign));
 float grain=bipolar(uint(i)+uint(u.frame/3)*HZ)*u.grain;
 c=select(c,220+35*(1-exp(-(c-220)/35)),c>220);
 uchar3 q=uchar3(clamp(c+grain+.5f,0.f,255.f));
 out[i*3]=q.x;out[i*3+1]=q.y;out[i*3+2]=q.z;
}
