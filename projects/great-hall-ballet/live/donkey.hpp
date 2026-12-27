// A donkey that comes in by the hall's own door, on the left, and leaves the same way. Its rider is in show.hpp (ride()).
#pragma once
#include "men.hpp"
namespace L{
using namespace D;
struct Donkey{
 static constexpr float away=-6.9f,back=.80f; // where it waits, outside the door; height of its back
 bool on=false,flee=false;float x=away,turn=0,gait=0,moving=0,rear=0,bray=0,was=away,wasTurn=0; // turn: 0 comes in, 1 goes out
 // The way from the door over the low step and up on the stage.
 static float line(float x){if(x>-3.2f)return -5.46f;if(x<-5.45f)return -6.85f+.97f*(x+5.45f);
  float u=(x+5.45f)/2.25f,v=1-u;return -6.85f*(1+2*u)*v*v+.97f*2.25f*u*v*v-5.46f*u*u*(3-2*u);}
 static float ground(float x){auto edge=[&](float e){return smooth((x-e+.30f)/.34f);};auto hop=[&](float e){return .13f*sq(max(0.f,1-sq((x-e+.10f)/.42f)));};
  return .14f*edge(-4.6f)+(deck-.14f)*edge(-2.82f)+hop(-4.6f)+hop(-2.82f);}
 static V spot(float x){return{x,ground(x),line(x)};}
 static float heading(float x){return atan2f(.02f,line(x+.01f)-line(x-.01f));}
 float yaw()const{float h=heading(x);return mix(h,h-pi,turn);} // turns round towards the house
 M frame()const{return ry(yaw())*rx(-.55f*rear);}
 V bob()const{return Y*(.022f*moving*abs(sn(gait*tau)));}
 V origin()const{V hind{0,0,-.32f};M r=ry(yaw());return spot(x)+bob()+r*hind-frame()*hind;} // rears up on its hind legs
 V seat()const{return origin()+frame()*V{0,back,-.02f};}
 void come(){on=true;flee=false;x=was=away;turn=wasTurn=rear=bray=0;}
 void step(float h){if(!on)return;
  if(flee){turn=min(1.f,turn+h/.9f);if(turn>.6f)x-=2.1f*h;rear*=expf(-6*h);bray=0;if(x<=away)on=flee=false;}
  float go=abs(x-was)*(x<-3.2f?1.35f:1)+abs(turn-wasTurn)*.9f;gait+=go/.78f;moving=mix(moving,min(1.f,go/h/.6f),1-expf(-10*h));was=x;wasTurn=turn;}
 void draw(Stage&g,float t)const{
  if(!on)return;Prop p{g,origin(),frame()};
  const V coat=rgb(0x928c98),pale=rgb(0xe2d8cc),dark=rgb(0x463f4a),pink=rgb(0xdca0a0),red=rgb(0xb82a3c),gilt=rgb(0xe0aa3c),hide=rgb(0x6a4128);
  p.egg(CLOTH,{0,.61f,0},{.185f,.190f,.44f},coat);p.egg(CLOTH,{0,.63f,.27f},{.165f,.195f,.20f},coat);p.egg(CLOTH,{0,.63f,-.28f},{.180f,.195f,.21f},coat);
  p.egg(CLOTH,{0,.52f,.02f},{.150f,.125f,.36f},pale);
  p.egg(CLOTH,{0,.638f,-.02f},{.203f,.185f,.205f},red);for(float z:{-.17f,.13f})p.ring(CLOTH,{0,.632f,z},M{},.182f,.018f,gilt,30,6); // blanket
  p.egg(CLOTH,{0,.815f,-.03f},{.115f,.035f,.165f},hide);p.egg(CLOTH,{0,.845f,.12f},{.05f,.045f,.03f},hide);
  for(int k=0;k<4;k++){ // a trot: opposite corners move together
   float o=k&1?1.f:-1.f,z=k<2?.29f:-.29f,a=gait+(k==0||k==3?0:.5f);a-=floorf(a);float swing=a<.5f?1-4*a:4*a-3,up=a<.5f?0:.13f*sn((a-.5f)*tau);
   V hip{o*.105f,.52f,z},foot{o*.105f,.055f+up*moving,z+.16f*swing*moving};if(k<2){foot.y+=.20f*rear;foot.z+=.12f*rear;}
   V knee=lk(hip,foot,.245f,.235f,{0,0,k<2?1.f:-1.f});p.rod(CLOTH,hip,knee,.070f,coat,12,.048f);p.egg(CLOTH,knee,V{1,1,1}*.050f,coat,{},12);p.rod(CLOTH,knee,foot,.046f,mix(coat,pale,.35f),12,.040f);
   p.egg(GLAZE,foot+V{0,-.022f,.012f},{.050f,.036f,.058f},dark,{},14);}
  float nod=.10f*moving*sn(gait*tau*2)-.45f*bray,sway=.05f*sn(t*1.3f);V n0{0,.70f,.34f},n1{0,1.03f+.03f*bray,.56f};
  p.rod(CLOTH,n0,n1,.135f,coat,18,.095f);
  for(int i=0;i<9;i++){float u=i/8.f;p.egg(CLOTH,mix(n0,n1,u)+V{0,.105f-.015f*u,-.085f+.01f*u},{.030f,.062f,.045f},dark,rx(-.5f+.25f*sn(i*2.1f)),10);}
  float side=clamp(-yaw()*.42f,-.62f,.62f);Prop h=p.sub(n1+V{0,.03f,.04f},ry(side+sway)*rx(.42f+nod)); // looks at the house
  h.egg(CLOTH,{0,.02f,.02f},{.118f,.122f,.150f},coat);h.egg(CLOTH,{0,-.015f,.17f},{.088f,.090f,.130f},mix(coat,pale,.55f));h.egg(CLOTH,{0,-.025f,.245f},{.092f,.080f,.080f},pale);
  float jaw=max(0.f,bray);h.egg(CLOTH,{0,-.085f-.05f*jaw,.205f},{.066f,.030f,.082f},pale,rx(.45f*jaw));if(jaw>.05f){h.egg(MATTE,{0,-.070f-.02f*jaw,.225f},{.055f,.028f*jaw,.070f},rgb(0x8a2f3a));for(float o:{-.018f,.018f})h.egg(GLAZE,{o,-.062f,.295f},{.017f,.022f,.010f},rgb(0xfbf4e2),{},8);}
  else h.pipe(THREAD,[](float u){float a=(u-.5f)*2;return V{.060f*a,-.068f+.022f*a*a,.300f-.035f*a*a};},.0045f,dark,12,6);
  for(float o:{-1.f,1.f}){
   h.egg(GLAZE,{o*.034f,.000f,.312f},{.011f,.015f,.008f},dark,{},8);
   float lid=fmodf(t+.3f,3.7f)<.13f?.12f:1;h.egg(EYE,{o*.092f,.052f,.085f},{.026f,.034f*lid,.030f},rgb(0xfaf6ee),{},14);h.egg(GLAZE,{o*.108f,.052f,.098f},{.013f,.022f*lid,.018f},rgb(0x241a1c),{},12);h.egg(BRIGHT,{o*.118f,.062f,.106f},V{1,1,1}*(.005f*lid),{255,255,255},{},6);
   float flick=.10f*sn(t*2.3f+o*1.7f)+.10f*moving*sn(gait*tau*2+o);Prop e=h.sub({o*.062f,.105f,-.035f},rz(-o*(.24f+flick))*rx(-.18f-.35f*rear));
   e.egg(CLOTH,{0,.150f,0},{.042f,.175f,.026f},coat,{},16);e.egg(CLOTH,{0,.145f,.014f},{.026f,.135f,.018f},pink,{},14);e.egg(CLOTH,{0,.295f,0},{.021f,.036f,.018f},dark,{},10);
   p.rod(CLOTH,V{o*.10f,.93f,.16f},n1+V{o*.09f,-.03f,.10f},.008f,red,6);}
  h.ring(CLOTH,{0,-.012f,.175f},M{},.092f,.011f,red,26,6);
  for(int i=0;i<5;i++)h.egg(CLOTH,{(i-2)*.020f,.130f-.004f*abs(i-2),.035f+.012f*(i&1)},{.018f,.020f,.055f},dark,rx(.55f),8);
  float w=.16f*sn(t*3.1f)+.12f*moving*sn(gait*tau);V a{0,.70f,-.46f},b{w*.5f,.55f,-.60f},c{w,.38f,-.60f};
  p.pipe(CLOTH,[&](float u){return mix(mix(a,b,u),mix(b,c,u),u);},.026f,coat,10,8,.016f);p.egg(CLOTH,c+V{0,-.03f,0},{.038f,.085f,.038f},dark,{},12);
 }
};
}
