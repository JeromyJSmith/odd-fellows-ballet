// A piano that is lowered on two green straps and then wakes up: a rubber-hose character who plays himself.
// The cabinet and the slings follow style 112 (recipes/112-piano), the bending limbs and pie-cut eyes style 433 (recipes/433-rubber-hose).
#pragma once
#include "men.hpp"
namespace L{
using namespace D;
struct Piano{
 float X0=-.97f;static constexpr float Z0=-7.10f,high=5.2f,ready=5,song=20; // the tune starts 5 s after the cue, as in voice/music.py
 int mode=0;float T=0,played=-1,w=0;bool again=false,go=false; // 0 away, 1 comes down, 2 here, 3 goes up
 bool any()const{return mode>0;}bool playing()const{return played>=0&&w>=played&&w<played+song;}
 float front(float x)const{return any()?mix(-6.75f,-6.40f,smooth((1.15f-abs(x-X0))/.35f)):-9;} // dancers stay on this side of him
 void come(float side=-1){if(mode==0){X0=.97f*side;mode=1;T=0;played=w+ready;go=false;}else if(mode==3)again=true;else{go=false;if(!playing()&&played<=w)played=w+ready;}}
 void leave(){if(mode)go=true;}
 void step(float h){w+=h;if(!mode)return;T+=h;
  if(mode==1&&T>ready){mode=2;T=0;}if(mode==2&&go){mode=3;T=0;go=false;played=-1;}
  if(mode==3&&T>4.4f){mode=0;if(again){again=false;come(X0>0?1:-1);}}}
 // pie-cut eye: a black disc with a wedge missing, on a white ball
 static void eye(const Prop&p,V at,float open,float cut){const V ink=rgb(0x17121a);
  p.egg(GLAZE,at-Z*.012f,{.098f,.128f*open+.012f,.022f},ink,{},22);p.egg(MATTE,at,{.086f,.116f*open+.002f,.030f},rgb(0xfffaf0),{},22);
  if(open>.2f)p.d.grid(GLAZE,28,5,[&](float u,float v){float a=cut+.42f+(tau-.84f)*u,r=.004f+v;V q{.052f*r*cs(a),.078f*open*r*sn(a),.031f-.010f*r*r};return Vertex{p(at+V{0,-.018f,0}+q),ink,q};});}
 static void hose(const Prop&p,V a,V b,V c,V e,float r){const V ink=rgb(0x17121a);
  p.d.loft(GLAZE,29,14,[&](float u){return Vertex{p(bez(a,b,c,e,u)),ink,gray(r*(.94f+.22f*sq(u-.52f)))};});}
 static void glove(const Prop&h,float o,float curl){const V milk=rgb(0xfbf6ea),ink=rgb(0x2a2228);
  h.egg(CLOTH,{0,.012f,.02f},{.060f,.036f,.066f},milk,{},16);h.ring(CLOTH,{0,.012f,-.045f},M{},.040f,.017f,milk,20,7);
  for(int k=0;k<3;k++){float x=(k-1)*.036f;V a{x,.014f,.065f},b{x*1.25f,.020f-.018f*curl,.115f},c{x*1.3f,-.004f-.040f*curl,.150f-.012f*curl};h.rod(CLOTH,a,b,.021f,milk,10);h.rod(CLOTH,b,c,.021f,milk,10,.018f);h.egg(CLOTH,c,V{1,1,1}*.0185f,milk,{},10);
   h.rod(MATTE,{x*.8f,.046f,.000f},{x*.9f,.044f,.042f},.0045f,ink,5);}
  h.rod(CLOTH,{-o*.045f,.005f,.01f},{-o*.092f,.012f,.062f},.022f,milk,10,.018f);h.egg(CLOTH,{-o*.092f,.012f,.062f},V{1,1,1}*.019f,milk,{},10);}
 void draw(Stage&g,float t)const{
  if(!mode)return;
  const V wood=rgb(0x9a5b32),deep=rgb(0x5b311d),gilt=rgb(0xe9b44c),ivory=rgb(0xfff4dc),ink=rgb(0x17121a),belt=rgb(0x2c8a78),stitch=rgb(0xe8cd92);
  const float land=3.4f;float down=mode==1?sat(T/land):1,up=mode==3?sat((T-1.2f)/3.1f):0,y=high*(sq(1-down)*(1-down)*.85f+(1-down)*.15f)+high*sq(up)*(1.2f-.2f*up);
  float alive=mode==1?smooth((T-3.6f)/.8f):mode==3?1-smooth(T/.7f):1,arms=mode==1?smooth((T-3.9f)/.7f):alive;
  float sling=mode==1?1-smooth((T-3.6f)/.9f):mode==3?smooth(T/1.0f):0; // 1: the straps are round him
  float hung=mode==1?smooth((land-T)/.5f):mode==3?smooth((T-1.1f)/.5f):0,since=mode==1?T-land:9;
  float thump=since>0?expf(-5*since)*cs(15*since):0,swing=hung*(.05f*sn(w*1.9f)+(mode==1?.24f*(1-down):.20f*up));
  bool play=playing();float beat=(w-played)*2; // 120 beats a minute
  float now=play?beat:w*1.1f,push=play?1.f:.25f,bop=alive*push*sq(sn(pi*now)),end=played+song,bow=alive*smooth((w-end)/.35f)*(1-smooth((w-end-1.1f)/.5f)),wind=played>w&&mode==2?1.f:0.f;
  if(played<0){bow=0;wind=0;}
  float legs=mix(.17f,.56f,alive);
  Prop root{g,{X0+.10f*hung*sn(w*1.3f),deck+y,Z0},ry(.10f)};
  float tall=1-.10f*thump-.045f*bop,wide=1+.07f*thump+.02f*bop,lean=swing+alive*push*.045f*sn(pi*now+.4f);
  Prop p=root.sub({0,legs-.03f*bop-.05f*max(0.f,thump),0},rz(lean)*rx(.20f*bow)*M{{wide,0,0},{0,tall,0},{0,0,1}});
  auto B=[&](V c,V e,V col,int m=WOOD,float b=.13f){p.box(m,c,e,col,b,20);};
  auto slab=[&](V c,V e,V col,int m){V q[8];for(int i=0;i<8;i++)q[i]=p(c+V{i&1?e.x:-e.x,i&2?e.y:-e.y,i&4?e.z:-e.z});
   tile(g,m,q[4],q[5],q[7],q[6],col);tile(g,m,q[6],q[7],q[3],q[2],col);tile(g,m,q[5],q[1],q[3],q[7],col);tile(g,m,q[0],q[4],q[6],q[2],col);};
  // cabinet
  B({0,.55f,0},{.640f,.545f,.165f},wood);B({0,1.105f,.005f},{.690f,.035f,.200f},wood);B({0,1.066f,.005f},{.665f,.016f,.185f},gilt,METAL);B({0,.035f,.01f},{.680f,.045f,.200f},wood);B({0,.088f,.01f},{.662f,.012f,.187f},gilt,METAL);
  B({0,.830f,.160f},{.555f,.190f,.014f},deep);B({0,.270f,.160f},{.545f,.140f,.014f},deep);
  for(float o:{-1.f,1.f}){
   for(float v:{1.012f,.648f})p.rod(METAL,{-.548f,v,.176f},{.548f,v,.176f},.0075f,gilt,8);p.rod(METAL,{o*.548f,.648f,.176f},{o*.548f,1.012f,.176f},.0075f,gilt,8);
   for(float v:{.405f,.135f})p.rod(METAL,{-.535f,v,.176f},{.535f,v,.176f},.006f,gilt,8);p.rod(METAL,{o*.535f,.135f,.176f},{o*.535f,.405f,.176f},.006f,gilt,8);
   B({o*.625f,.520f,.265f},{.042f,.085f,.165f},wood); // cheeks
   for(int k=0;k<7;k++){static const float r[]={.050f,.030f,.040f,.026f,.034f,.046f,.052f};p.egg(k%2?METAL:WOOD,{o*.615f,.11f+.052f*k,.345f},{r[k],.032f,r[k]},k%2?gilt:wood,{},14);}
   p.pipe(METAL,[&](float u){float a=u*5.2f,r=.052f*(1-.75f*u);return V{o*(.455f-r*cs(a)),.27f+r*sn(a)*1.3f,.180f};},.0065f,gilt,20,6);}
  B({0,.455f,.250f},{.640f,.036f,.165f},wood);B({0,.420f,.250f},{.625f,.010f,.155f},gilt,METAL);
  // the keys are his teeth: the ones being struck go down
  for(int k=0;k<24;k++){float x=(k-11.5f)*.0483f,hit=0;if(play){int c=int(floorf(beat*2));float f=beat*2-c;for(int j=0;j<2;j++)if(j||c%2==0)if(k==(j?13+int(hash32(uint32_t(c*3+1))%9):2+int(hash32(uint32_t(c*5+2))%8)))hit=1-f;}
   slab({x,.500f-.016f*hit,.305f},{.0228f,.018f,.105f},ivory*(.95f+.05f*(k%3==0)),GLAZE);int j=k%7;if(j!=2&&j!=6&&k<23)slab({x+.024f,.524f-.012f*hit,.268f},{.0125f,.014f,.064f},ink,GLAZE);}
  p.rod(CLOTH,{-.58f,.527f,.198f},{.58f,.527f,.198f},.012f,rgb(0xb0263a),8);
  // face
  if(alive>.02f){float lid=fmodf(w+.6f,3.3f)<.14f?.12f:1;float happy=play?.10f*bop:0;float look=play?-pi*.5f+.5f*sn(w*1.4f):.7f+.9f*sn(w*.7f);
   for(float o:{-1.f,1.f}){eye(p,{o*.150f,.838f,.178f},alive*lid*(1-.75f*bow),look);
    float by=1.0f+happy*.4f+.02f*wind;p.pipe(GLAZE,[&](float u){float a=(u-.5f)*2;return V{o*.150f+.085f*a,by-.032f*a*a,.186f};},.012f*alive,ink,12,7);
    p.egg(MATTE,{o*.335f,.735f,.172f},{.052f*alive,.034f*alive,.010f},rgb(0xe0705a),{},14);}
   p.egg(GLAZE,{0,.765f,.185f},{.030f*alive,.036f*alive,.030f},ink,{},14);
  }
  // limbs, drawn on twos: they bend one way, then the other, and the hands arrive late
  float tw=floorf(w*15)/15,bt=play?(tw-played)*2:tw*1.1f,late=bt-.16f;
  for(float o:{-1.f,1.f}){
   V hip=p({o*.36f,.02f,.04f});float tap=alive*(play?max(0.f,sn(pi*(bt+(o>0?1:0)))):0)*.07f;V toe=root({o*(.40f+.05f*alive),.055f+tap,.12f});
   Prop wd{g,{},{}};V side=root.R*V{o*(.10f+.10f*bop+.05f*thump),0,.05f};float leg=min(1.f,alive*1.2f);
   if(leg>.05f){hose(wd,hip,mix(hip,toe,.33f)+side*leg,mix(hip,toe,.7f)-side*.3f*leg,toe+Y*.05f,.036f*leg);Prop s{g,toe,root.R*ry(o*.35f)*rx(-tap*4)};
    s.ring(CLOTH,{0,.055f,0},rx(pi/2),.040f*leg,.018f*leg,rgb(0xfbf6ea),20,7);s.egg(GLAZE,{0,0,.055f},V{.072f,.058f,.125f}*leg,rgb(0xb0263a),{},20);s.egg(MATTE,{0,-.036f,.058f},V{.076f,.020f,.132f}*leg,ivory,{},20);}
   if(arms<.03f)continue;
   V sh{o*.650f,.80f,.03f};bool strike=play;float st=o>0?bt*2:bt,ph=st-floorf(st),lift=strike?sq(sn(pi*ph)):0;uint32_t n=uint32_t(max(0.f,floorf(st)));
   float kx=o>0?.10f+.30f*rnd(n*7+3):-.44f+.30f*rnd(n*5+1),kn=o>0?.10f+.30f*rnd(n*7+10):-.44f+.30f*rnd(n*5+6),e=smooth((ph-.35f)/.6f);
   V keys{mix(kx,kn,e),.560f+.13f*lift,.355f},rest{o*(.86f+.03f*sn(bt*pi)),.47f+.05f*sn(late*pi+o),.16f},cheer{o*(.88f+.06f*sn(w*7)),1.42f+.05f*sn(w*9+o),.10f};
   V hand=play?keys:rest;if(wind>0){float a=smooth(sat((played-w-.4f)/.5f))*smooth(sat((ready-(played-w))/.5f));hand=mix(keys,cheer,a);}if(played<0&&mode==3)hand=mix(cheer,rest,.2f);
   if(!play&&played>=0&&w>=end){float a=smooth((w-end)/.3f)*(1-smooth((w-end-1.2f)/.6f));hand=mix(hand,V{o*.80f,.40f,.32f},a);} // his bow
   hand=mix(sh+V{o*.05f,0,.03f},hand,arms);float s1=sn(pi*bt+(o>0?0:pi)),s2=sn(pi*late+(o>0?0:pi));
   V m=sh+V{o*(.40f+.10f*s1),(.10f+.26f*s1)*arms,.10f}*arms,q=hand+V{o*(.30f-.08f*s2),(-.12f-.24f*s2),.14f}*arms;
   M gr=(play||wind>0?ry(-o*.25f)*rx(.30f-.5f*lift):rz(-o*.3f)*rx(hand.y>1?-1.2f:.7f));V wrist=hand-gr.z*.06f;
   hose(p,sh,m,q,wrist,.033f*mix(.5f,1.f,arms));p.egg(GLAZE,sh,V{1,1,1}*.052f,ink,{},14);Prop h=p.sub(hand,gr);if(arms>.4f)glove(h,o,play?1-lift:.4f);}
  // slings and beam
  if(sling>.001f){float rise=(1-sling)*4.5f;Prop b=root.sub({0,legs,0},rz(lean));float top=1.62f+rise;
   b.box(WOOD,{0,top,0},{.60f,.030f,.045f},deep,.15f,16);for(float o:{-1.f,1.f})b.ring(METAL,{o*.42f,top,0},ry(pi/2),.045f,.012f,gilt,20,6);b.rod(THREAD,{0,top,0},{0,top+6,0},.016f,stitch,8);b.ring(METAL,{0,top+.06f,0},M{},.040f,.012f,gilt,20,6);
   auto band=[&](V a,V c){V x=b.R*X*.034f;V u=b(a),v=b(c);tile(g,CLOTH,u-x,u+x,v+x,v-x,belt);for(float k:{-.75f,.75f})b.rod(CLOTH,a+X*(k*.034f),c+X*(k*.034f),.004f,stitch,5);};
   for(float o:{-1.f,1.f})for(float z:{-1.f,1.f}){float x=o*.42f,f=z>0?.425f:.205f;V a{x,top,z*.01f},s{x,(z>0?.95f:1.15f)+rise,z*(z>0?.30f:.21f)},m{x,.42f+rise,z*f},e{x,-.018f+rise,z*.21f};
    band(a,s);band(s,m);band(m,e);if(sling>.97f&&z>0)band(e,{x,-.018f,-.21f});}}
 }
};
}
