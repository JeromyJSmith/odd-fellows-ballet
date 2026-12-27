// Memory layouts shared by the C++ host and the Metal shaders.
#pragma once
#ifdef __METAL_VERSION__
typedef packed_float3 P3;
typedef uint U32;
#else
typedef V P3;
typedef uint32_t U32;
#endif
struct GpuVertex{P3 p,col,uv,n;};
struct GpuFace{int a,b,c,m;};
struct Uniforms{
 P3 eye,ax,ay,az;                 // camera
 P3 lx,ly,lz,center;              // light frame
 P3 sky,ground,key,edge,fogColour,zenith,horizon,camEye,spot[3],spotTint,washTint;
 float spotI[3],spotR,house,windows,wash,haze,near;
 float focal,shadowScale,softness,focus,aperture,keep,ambient,fill;
 float fogStart,fogEnd,fogAmount,grain,vignette,aoStrength,exposure,bloom;
 int w,h,rw,rh,sz,frame,control;
};
// Depth ranges mapped into [0,1] for the hardware depth buffer.
#define NEAR_Z .05f
#define SHADOW_RANGE 64.f
