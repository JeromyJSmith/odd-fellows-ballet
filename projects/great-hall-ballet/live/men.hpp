// The second cast: three men as storybook puppets, on the same joints as the ballerinas.
// 0 floral shirt and fringed vest, 1 hat, long hair and round glasses, 2 puffer jacket.
#pragma once
#include "../src/39/cast.hpp"
namespace D{
const V hairOf[3]={rgb(0x4a2c1a),rgb(0x6e4a30),rgb(0x745c46)},shoeOf[3]={rgb(0xe9ded0),rgb(0x2a2024),rgb(0x6f8092)},tightsOf[3]={rgb(0x2c2a33),rgb(0x26232c),rgb(0x2f3038)};
const V menMain[3]={rgb(0x232a45),rgb(0x2b262e),rgb(0x1d1e24)},cream=rgb(0xe9d8ba),leather=rgb(0x6b3a22),linen=rgb(0xe8d6bd),sage=rgb(0x86b3a2),ruddy=rgb(0xeeb091),silver=rgb(0xb9b2a6),ginger=rgb(0xa8743f);
// Where a partner's toes go, in the head's frame.
inline V crownOf(int style){return style==1?V{0,.322f,-.070f}:style==0?V{0,.262f,-.03f}:V{0,.225f,-.045f};}
inline V floralPrint(V base,float a,float b){ // big pale leaves and flowers on a dark ground; a and b in cells
 int i=int(floorf(a)),j=int(floorf(b));V c=base;
 for(int di=-1;di<=1;di++)for(int dj=-1;dj<=1;dj++){
  uint32_t k=uint32_t(((i+di)%9+9)%9*131+(j+dj)*977+5000);
  float x=a-(i+di+.5f+.5f*(rnd(k)-.5f)),y=b-(j+dj+.5f+.5f*(rnd(k+1)-.5f)),r=sqrtf(x*x+y*y),t=atan2f(y,x)+rnd(k+2)*tau;
  float petal=.27f+.17f*cosf(5*t);if(r<petal)c=mix(rnd(k+3)>.45f?linen:rgb(0xb98f6a),rgb(0x7a3b34),s(.20f,.04f,r)*.85f);
  else if(abs(sn(t*1.5f))<.16f&&r<.62f)c=mix(c,rgb(0xa98d72),.8f);
 }
 return c;
}
template<class F>void shell(const Prop&h,int mat,int nu,int nv,F f,bool closed=true){ // f(angle from the front, along)
 h.d.grid(mat,nu,nv,[&](float u,float v){Vertex q=f(closed?tau*u:u,v);q.p=h(q.p);return q;},closed);}
// Long hair with weight. The top of each lock is fixed to the head; four points below it swing, drag in the air,
// keep their length and rest on the body. Stepped once per picture from the first, so the same cues give the same hair.
struct Mane{
 static constexpr int locks=60;struct Lock{int layer;float k,ang;uint32_t id;};
 V at[locks][4],old[locks][4],hold[locks][7],base;bool live=false;
 static Lock lock(int n){int layer=n/30,j=n%30/2;float k=n%2?1.f:-1.f;return{layer,k,(layer?.80f:.86f)+(j+(layer?.5f:0))/14.5f*2.28f,uint32_t(j*13+layer*401+(k>0)*977)};}
 static void rest(const Puppet&p,const Lock&l,V*q){ // how it is combed: q[0..3] down the head, q[4..6] over the shoulder
  V skull0=p.head;M turn=p.skull;float r=l.layer?1.f:.94f,x=l.k*sn(l.ang),z=cs(l.ang),front=s(-.05f,.45f,z),down=mix(.02f,.13f,rnd(l.id+1))-.05f*front;
  auto head=[&](float y,float rad){return skull0+turn*V{x*rad*r,y,z*rad*.95f*r-.012f};};
  auto chest=[&](float y,float w,float o){return p.base+p.body*V{x*w,y,o};};
  float over=mix(-.135f,.128f,front),wide=mix(.105f+.085f*sn(l.ang),.150f-.055f*s(.45f,.70f,z),front),lie=front>.5f?1.f:-1.f;
  q[0]=head(.115f,.142f);q[1]=head(.045f,.164f);q[2]=head(-.050f,.172f);q[3]=head(-.135f,.158f);
  q[4]=chest(.415f,wide*1.04f,over);q[5]=chest(.245f,wide*1.02f,over+lie*.048f);q[6]=chest(down,wide*.98f,over+lie*.042f);
 }
 static V clear(const Puppet&p,V shift,V v){ // out of the body, the arms and the head
  V g0=v-p.base-shift,c{dot(p.body.x,g0),dot(p.body.y,g0),dot(p.body.z,g0)};
  if(c.y>-.10f&&c.y<.47f){float rx=mix(.198f,.150f,s(.36f,.47f,c.y)),rz=mix(.150f,.115f,s(.36f,.47f,c.y)),e=sqrtf(sq(c.x/rx)+sq(c.z/rz));
   if(e<1&&e>1e-4f){c.x/=e;c.z/=e;v=p.base+shift+p.body*c;}}
  for(int j=0;j<2;j++){V a=p.shoulder[j]+shift,ab=p.elbow[j]-p.shoulder[j];float u=sat(dot(v-a,ab)/max(1e-6f,dot(ab,ab)));V g=v-a-ab*u;float l=len(g);if(l<.078f&&l>1e-4f)v+=g*(.078f/l-1);}
  V g=v-p.head-shift;float l=len(g);if(l<.165f&&l>1e-4f)v+=g*(.165f/l-1);
  g=v-p.head-shift;V c1{dot(p.skull.x,g),dot(p.skull.y,g),dot(p.skull.z,g)}; // under the brim, also upside down
  if(c1.y>.045f&&sq(c1.x)+sq(c1.z)<sq(.36f))v+=p.skull.y*(.045f-c1.y);
  return v;
 }
 void step(const Puppet&p,float h){
  V now[locks][7];for(int n=0;n<locks;n++)rest(p,lock(n),now[n]);
  if(!live||len(p.base-base)>.6f){for(int n=0;n<locks;n++)for(int i=0;i<4;i++)at[n][i]=old[n][i]=now[n][3+i];copy(&now[0][0],&now[0][0]+locks*7,&hold[0][0]);base=p.base;live=true;return;}
  const int parts=6;const float d=h/parts,comb[4]={320,90,42,30};float keep=expf(-3.6f*d); // comb: how firmly each point keeps its style
  for(int k=1;k<=parts;k++){float f=float(k)/parts;V shift=(base-p.base)*(1-f);
   for(int n=0;n<locks;n++){
    V root=mix(hold[n][2],now[n][2],f),w[4];for(int i=0;i<4;i++)w[i]=mix(hold[n][3+i],now[n][3+i],f);
    for(int i=0;i<4;i++){V v=(at[n][i]-old[n][i])*keep;old[n][i]=at[n][i];at[n][i]+=v+((w[i]-at[n][i])*comb[i]-Y*(i?15.f:0.f))*(d*d);}
    for(int pass=0;pass<3;pass++){for(int i=0;i<4;i++){
      V&b=at[n][i];V a=i?at[n][i-1]:root,g=b-a;float want=len(now[n][3+i]-now[n][2+i]),l=max(1e-5f,len(g));V fix=g*(1-want/l);
      if(i){at[n][i-1]+=fix*.35f;b=b-fix*.65f;}else b=b-fix;}
     for(int i=1;i<4;i++)at[n][i]=clear(p,shift,at[n][i]);}
   }}
  copy(&now[0][0],&now[0][0]+locks*7,&hold[0][0]);base=p.base;
 }
};
void manFace(Prop h,const Puppet&p,int st,const Prop&body,const Mane*mane=nullptr){
 V hair=hairOf[st];float thick=st==0?.96f:st==1?.34f:.90f,blink=p.blink;const V skin=st==2?ruddy:D::skin;
 h.d.globe(CAST,96,60,[&](V q,float u,float v){
  float rouge=bell(abs(q.x),.56f,.18f)*bell(q.y,-.12f,.17f)*s(.32f,.65f,q.z)*.55f;
  // Beard: jaw and chin, up in front of the ears, open round the mouth.
  float jaw=s(-.30f,-.44f,q.y+.32f*s(.45f,.95f,abs(q.x))*-1.f)*s(-.25f,.1f,q.z),side=s(.80f,.90f,abs(q.x))*s(.22f,.05f,q.y)*s(-.3f,.0f,q.z);
  float mouth=bell(q.x,0,.30f)*bell(q.y,-.46f,.085f)*s(.5f,.8f,q.z);
  float b=sat(max(jaw,side)*(1-mouth)),grain=.5f+.5f*noise(q*34.f);b=b*thick*(st==1?.55f+.45f*grain:.86f+.14f*grain);
  V c=mix(mix(skin,bloom,rouge),(st==2?mix(mix(hair,ginger,.45f),silver,s(-.52f,-.86f,q.y+.10f*(grain-.5f))*.85f):hair)*(.86f+.2f*grain),b),r=q*V{(.158f+.010f*q.y)*(st==1?.955f-.075f*s(.1f,-.9f,q.y):st==2?.965f-.05f*s(.1f,-.9f,q.y):1),.180f+(st==1?.014f:st==2?.017f:0)*s(0,-1,q.y),.151f}*(1+.055f*b*(st==1?.2f:1));
  return Vertex{h(r),c,r};
 });
 for(float k:{-1.f,1.f}){
  Prop g=h.sub({k*.061f,.014f,.138f},ry(k*.338f));float open=(st==2?.0135f:.024f)*(1-blink)+.005f;
  g.egg(EYE,{0,0,0},{.019f,.001f+open,.014f},black);if(st==2&&blink<.6f){g.egg(EYE,{0,.001f,.0065f},{.0135f,min(.0135f,open*.8f),.0088f},rgb(0x6f93ad),{},16);g.egg(EYE,{0,.001f,.0118f},{.0062f,min(.0066f,open*.5f),.0044f},black,{},12);}g.egg(BRIGHT,{-.006f,.009f,.012f},{.0045f,.0045f,.004f},porcelain,{},10);
  g.pipe(CAST,[&](float t){return V{(2*t-1)*.034f,.014f+.012f*sn(t*pi)-.012f*blink,.012f};},.0032f,black);
  g.pipe(HAIR,[&](float t){return V{(2*t-1)*.042f,.050f+.015f*sn(t*pi),-.001f};},st==0?.0085f:.0060f,st==1?mix(skin,hair,.75f):st==2?mix(skin,hair,.8f):hair*.8f,16,7);
  if(st!=1)h.egg(CAST,{k*.157f,-.012f,-.010f},{.018f,.036f,.024f},skin);
 }
 h.egg(CAST,{0,-.024f,.150f},{.021f,.032f,.021f},mix(skin,bloom,.18f));
 { // an open grin
  float g=sat(p.smile),wide=(st==2?.049f:.040f)+.012f*g;auto at=[&](float x,float y,float out){float zz=sqrtf(max(0.f,1-sq(x/.160f)-sq(y/.182f)));return V{x,y,.151f*zz*1.03f+out};};
  auto lip=[&](float t,float drop){float x=(2*t-1)*wide;return at(x,-.074f+.014f*g*sq(2*t-1)-drop*(1-sq(2*t-1)),.004f);};
  float open=.006f+(st==2?.024f:.017f)*g;
  h.d.grid(GLAZE,20,6,[&](float u,float v){V q=mix(lip(u,0),lip(u,open),v);return Vertex{h(q+Z*.0015f),v>.86f?rgb(0x5a1f22):porcelain,q};});
  h.pipe(CAST,[&](float t){return lip(t,-.001f);},.0036f,rgb(0xa8524a),18,7);h.pipe(CAST,[&](float t){return lip(t,open);},.0055f,rgb(0xc26a5f),18,7);
 }
 for(float k:{-1.f,1.f}) // moustache
  h.pipe(HAIR,[&](float t){return V{k*(.003f+(st==2?.052f:.060f)*t),-.057f-.004f*t-.022f*t*t*t,.149f-.024f*t*t};},st==1?.0098f:.0115f,st==2?ginger:mix(skin,hair,st==1?.72f:.95f),14,8,st==1?.0065f:.008f);
 if(st==2){ // bristles: ginger on the lip, brown on the jaw, silver at the chin
  auto skinAt=[&](V q){return q*V{(.158f+.010f*q.y)*(.965f-.05f*s(.1f,-.9f,q.y)),.180f+.017f*s(0,-1,q.y),.151f};};
  for(int j=0;j<300;j++){float a=(rnd(j*5+1)*2-1)*1.42f,y=-mix(.34f+.10f*bell(a,0,.5f),.97f,powf(rnd(j*5+2),.8f)),w=sqrtf(max(0.f,1-y*y));
   if(abs(a)<.40f&&y>-.62f)continue;V q{w*sn(a),y,w*cs(a)},o=skinAt(q),n=norm(q*1.1f+V{0,-.75f,.10f});float L=mix(.014f,.027f,s(-.45f,-.95f,y))*(.7f+.6f*rnd(j*5+3)),g=s(-.46f,-.92f,y+.42f*(rnd(j*5+4)-.5f))*s(1.25f,.45f,abs(a));
   V c=mix(mix(hair,ginger,.55f*rnd(j*5+5)),silver*1.05f,g)*(.80f+.38f*rnd(j*5+6));o=o*.985f;
   h.pipe(HAIR,[&](float t){return o+n*(L*t)+V{0,-.010f*t*t,0};},.0078f,c,4,5,.0012f);}
  for(int j=0;j<46;j++){float x=(j/45.f*2-1),r=rnd(j*7+900);V o{x*.052f,-.047f-.010f*x*x,.150f-.020f*x*x},e=o+V{x*.024f+.006f*(r-.5f),-.0175f-.006f*r-.011f*x*x,.004f-.006f*x*x};
   h.pipe(HAIR,[&](float t){return mix(o,e,t)+Z*(.006f*sn(pi*t));},.0066f,ginger*(.80f+.42f*rnd(j*7+901)),5,5,.0014f);}
 }
 if(st==1){ // round wire glasses, a long mane, the hat
  for(float k:{-1.f,1.f}){h.ring(METAL,{k*.063f,.012f,.166f},ry(k*.20f),.040f,.0028f,gold,36,6);
   h.rod(METAL,{k*.103f,.018f,.156f},{k*.158f,.016f,.0f},.0026f,gold,6);}
  h.rod(METAL,{-.024f,.018f,.172f},{.024f,.018f,.172f},.0026f,gold,6);
  h.egg(HAIR,{0,.030f,-.036f},{.160f,.150f,.140f},hair*.8f,{},32);
  float t0=p.f*.09f;
  for(int id_=0;id_<Mane::locks;id_++){
   Mane::Lock l=Mane::lock(id_);V q[7];Mane::rest(p,l,q);if(mane&&mane->live)for(int i=0;i<4;i++)q[3+i]=mane->at[id_][i];
   float phase=tau*rnd(l.id+2),amp=.010f+.008f*rnd(l.id+3);V side=body.R*V{l.k*cs(l.ang),0,-sn(l.ang)},outward=body.R*V{l.k*sn(l.ang),0,cs(l.ang)};
   V tone=hair*(l.layer?.86f+.34f*rnd(l.id+4):.62f);
   h.d.loft(HAIR,38,9,[&](float u){ // a soft wave that grows towards the tip
    float x=u*6;int i=min(5,int(x));float f=x-i;V A=q[max(0,i-1)],B=q[i],C=q[i+1],D=q[min(6,i+2)];
    V c=(B*2+(C-A)*f+(A*2-B*5+C*4-D)*(f*f)+(B*3-A-C*3+D)*(f*f*f))*.5f;
    float w=s(.18f,.75f,u);c+=side*(amp*1.5f*w*sn(u*15+phase))+outward*(amp*w*sn(u*13+phase*1.7f+t0));
    float taper=powf(sat(1.01f-u),.30f)*(.72f+.28f*s(0,.45f,u));return Vertex{c,tone*(1.06f-.18f*u),{.0330f*taper+.002f,.0135f*taper+.002f,0}};},outward);
  }
  Prop hat=h.sub({0,.084f,-.012f},rx(-.13f)*rz(.04f));
  shell(hat,CLOTH|NOCAST,72,12,[&](float a,float v){float r=mix(.135f,.345f,v),lift=.016f*v*v*sq(sn(a))-.022f*sq(v)*sq(cs(a))-.010f*v;
   return Vertex{V{r*sn(a),lift,r*1.03f*cs(a)},cream*(1-.05f*v),{r*sn(a),0,r*cs(a)}};});
  shell(hat,CLOTH,56,26,[&](float a,float v){float u=min(1.f,v/.78f),top=s(.78f,1,v),r=mix(.170f,.118f,u*u)*(1-top);
   float pinch=1-.36f*u*sq(sn(a))*s(-.5f,.75f,cs(a));
   float y=.235f*u-.050f*top*bell(sn(a)*(1-top),0,.45f)-.014f*u*cs(a)-.012f*u*sq(sn(a));
   return Vertex{V{r*pinch*sn(a),y,r*1.08f*cs(a)},cream,{r*sn(a),y,r*cs(a)}};});
  hat.ring(CLOTH,{0,.024f,0},rx(pi/2),.170f,.0130f,rgb(0xb89a72),48,7);
 }else if(st==0){ // thick, wind-blown, swept to one side
  h.egg(HAIR,{.004f,.094f,-.030f},{.174f,.132f,.162f},hair,{},36,.05f);
  for(int j=0;j<44;j++){
   float a=(j-22)*.12f,r=rnd(j*17),up=.158f+.062f*r;
   V a0{.135f*sn(a)-.035f,.118f+.045f*cs(a*.6f),.098f*cs(a)-.012f},b0{a0.x*1.12f+.055f+.05f*r,up+.055f*cs(a*.5f),a0.z*1.10f+.012f},c0{b0.x+.052f+.03f*rnd(j+90),b0.y-.040f-.03f*rnd(j+40),b0.z*.80f-.045f};
   h.pipe(HAIR,[&](float t){return bez(a0,b0,c0,t);},.026f,hair*(.78f+.5f*rnd(j*3+1)),12,7,.005f);}
  for(float k:{-1.f,1.f})h.egg(HAIR,{k*.153f,.030f,.018f},{.021f,.060f,.040f},hair,{},14);
 }else{ // parted near the middle: up off a high forehead, then down past the ears on both sides
  h.egg(HAIR,{0,.058f,-.046f},{.158f,.130f,.132f},hair*.8f,{},32);h.egg(HAIR,{0,-.010f,-.052f},{.153f,.120f,.122f},hair*.72f,{},28);
  for(int j=0;j<7;j++){float r=rnd(j*3+77),k=j&1?1.f:-1.f;h.pipe(HAIR,[&](float t){return bez(V{-.022f-k*.012f,.150f+.006f*j,.094f-.022f*j},V{-.012f+k*.004f,.236f+.008f*r,.080f-.024f*j},V{k*(.055f+.02f*r),.205f,.060f-.026f*j},t);},.0135f,hair*(.85f+.4f*r),12,6,.003f);}
  for(int layer=0;layer<2;layer++)for(float k:{-1.f,1.f})for(int j=0;j<17;j++){
   uint32_t id=uint32_t(j*17+layer*311+(k>0)*733+9);float a=(j+(layer?.5f:0))/16.5f,ang=.98f+a*2.10f,z=mix(.092f,-.118f,a),ro=rnd(id),ou=layer?1.f:.95f;
   float x=k*sn(ang),c=cs(ang),top=.182f*sqrtf(max(.05f,1-sq(z/.158f)));
   V q[5]={{-.022f+k*.003f,top+.010f,z},{-.016f+k*(.050f+.012f*ro),top+.022f+.012f*ro*(1-.4f*a),z*1.02f+.008f*(1-a)},{x*(.134f+.010f*ro)*ou,.120f+.010f*ro,c*.134f-.010f},{x*(.166f+.010f*rnd(id+5))*ou,.014f,c*(.158f+.012f*rnd(id+6))-.012f},{x*(.150f+.036f*rnd(id+1))*ou,-.050f-.075f*rnd(id+2)-.030f*s(.3f,.9f,a),c*(.146f+.026f*rnd(id+7))-.012f}};
   V tone=hair*(layer?.84f+.42f*rnd(id+3):.66f),out=h.R*V{x,.3f,c};
   h.d.loft(HAIR,26,8,[&](float u){float g=u*4;int i=min(3,int(g));float f=g-i;V A=q[max(0,i-1)],B=q[i],C=q[i+1],E=q[min(4,i+2)];
    V w=(B*2+(C-A)*f+(A*2-B*5+C*4-E)*(f*f)+(B*3-A-C*3+E)*(f*f*f))*.5f;w.x+=k*.010f*sn(u*7+tau*rnd(id+4))*u;w.z+=.008f*sn(u*6+tau*rnd(id+8))*u;
    float taper=powf(sat(1.01f-u),.62f)*(.70f+.42f*bell(u,.45f,.3f));return Vertex{h(w),tone*(1.10f-.22f*u),{.0225f*taper+.0015f,.0100f*taper+.0015f,0}};},out);}
 }
}
void man(Stage&d,Puppet&p,int st,bool tutu,const Mane*mane=nullptr){
 Prop w{d},h{d,p.base,p.body};V main=p.bodice,tights=tightsOf[st];
 const int cloth=CLOTH;const V skin=st==2?ruddy:D::skin;
 for(int i=0;i<2;i++){
  V sh=p.shoulder[i],e=p.elbow[i],a=p.hand[i];
  auto sleeve=[&](V from,V to,float r0,float r1,float puff,float cell){
   M ax=orient(to-from);float L=len(to-from);Prop q{d,from,ax};
   shell(q,cloth,40,26,[&](float an,float v){float r=mix(r0,r1,v)*sqrtf(max(.02f,min({1.f,v*9,(1-v)*14})))*(1+puff*(sqrtf(abs(sn(v*pi*4)))-.6f));
    V c=st==0?floralPrint(main,an/tau*4,(v*L+i)*cell):main;return Vertex{V{r*sn(an),r*cs(an),v*L},c,V{r*an,v*L,0}};});};
  w.egg(cloth,sh,V{.077f,.072f,.076f}*(st==2?1.06f:1),main);
  if(st==0){w.limb(CAST,sh,e,.055f,.043f,skin);sleeve(sh,mix(sh,e,.92f),.079f,.080f,0,9);w.egg(WOOD,e,{.042f,.044f,.043f},gold);w.limb(CAST,e,a,.045f,.031f,skin);}
  else{sleeve(sh,e,st==2?.074f:.066f,st==2?.063f:.054f,0,0);w.egg(cloth,e,gray(st==2?.062f:.053f),main);sleeve(e,a,st==2?.063f:.054f,st==2?.046f:.041f,0,0);
   if(st==2&&i){V n=norm(cross(e-sh,Z)),at=mix(sh,e,.52f)+n*(dot(n,X)>0?.068f:-.068f);w.egg(BRIGHT,at,{.010f,.020f,.018f},rgb(0x3f8fc4),{},12);w.egg(BRIGHT,at+V{.004f,-.004f,.002f},{.009f,.010f,.012f},porcelain,{},10);}}
  w.ring(METAL,a,orient(a-e),.034f,.008f,gold);
  V dir=norm(a-e+Y*.076f),tr=norm(cross(dir,Z));w.egg(CAST,a+dir*.04f,{.036f,.026f,.062f},skin,orient(dir));
  for(int j=0;j<4;j++){V f=a+dir*.074f+tr*((j-1.5f)*.015f);w.rod(CAST,f,f+dir*(.045f-.011f*abs(j-1.4f))+tr*((j-1.5f)*.006f),.009f,skin,7,.006f);}
  w.rod(CAST,a+dir*.031f,a+dir*.069f-tr*.048f,.013f,skin,7,.007f);
  V hp=p.hip[i],k=p.knee[i],c=p.ankle[i],t=p.tip[i];
  w.limb(CLOTH,hp,k,.099f,.063f,tights);w.egg(CLOTH,k,{.059f,.060f,.058f},tights);
  w.shape(CLOTH,k,c,[&](float u){float r=cue(u,{{0,.058f},{.30f,.071f},{.7f,.045f},{1,.036f}});return Vertex{{},tights,gray(r)};},Z,18,18);
  w.egg(SILK,c,{.041f,.042f,.044f},shoeOf[st]);w.limb(SILK,c,t,.046f,.039f,shoeOf[st]);w.egg(SILK,t,{.034f,.025f,.033f},shoeOf[st]*.9f);
 }
 h.egg(CLOTH,{0,-.015f,-.004f},{.158f,.105f,.122f},tights,{},26);
 auto girth=[&](float u){return cue(u,{{0,.176f},{.25f,.152f},{.68f,.194f},{.86f,.188f},{1,.095f}});};
 shell(h,cloth,st==1?80:170,st==1?64:110,[&](float a,float v){ // shirt, tunic or jacket
  if(st==2)a-=.82f*sn(a);float r=girth(v),open=st==2&&cs(a)>0?.40f*s(.52f,1.f,v)-abs(sn(a)):-1;r=r*(st==2?(open>0?1.f:1.055f):1)+(v<.05f?.006f:0);
  float hem=(1-s(0,.16f,v))*.012f*sn(a*7);V c=st==0?floralPrint(main,a/tau*9,v*5.2f):open>0?sage*(.95f+.08f*noise(V{a*30,v*60,2})):main;if(st==2&&v>.5f)c=mix(c,rgb(0x6c6e76),bell(open,-.012f,.014f));
  if(st==2&&open<=0&&cs(a)>0&&abs(v-(.80f+.10f*abs(sn(a))))<.007f&&abs(sn(a))>.45f)c=rgb(0x4b4d55); // a seam over the chest
  if(st!=0&&(st==1||v<.53f)&&abs(sn(a))<.030f&&cs(a)>0)c=st==2?rgb(0x4a4c58):rgb(0x17141a); // zip or placket
  return Vertex{V{(r+hem)*sn(a),-.105f+.565f*v,(r*.70f+hem)*cs(a)},c,V{a*r,v*.56f,0}};});
 h.limb(CAST,{0,.405f,0},{0,.585f,.013f},.075f,.060f,skin);
 if(st==0){ // open collar, leather vest, studs and fringe
  for(float k:{-1.f,1.f}){h.pipe(CLOTH,[&](float t){return bez(V{k*.075f,.470f,-.03f},V{k*.105f,.455f,.075f},V{k*.022f,.330f,.137f},t);},.021f,linen*.92f,16,8,.010f);
   h.egg(CAST,{0,.405f,.094f},{.045f,.060f,.030f},skin,{},16);
   shell(h,WOOD,34,30,[&](float u,float v){float a=k*mix(.50f+.24f*s(.45f,0,v),pi,u),r=girth(.10f+.80f*v)*1.075f+.006f;
    if(v>.62f)r*=1-.10f*s(.62f,1,v)*0;return Vertex{V{r*sn(a),-.06f+.452f*v,r*.72f*cs(a)},leather*(.92f+.16f*noise(V{a*5,v*9,k})),V{a*.2f,v*.45f,0}};},false);
   for(int j=0;j<5;j++){float v=.40f+.105f*j,a=k*(.56f+.02f*j),r=girth(.10f+.80f*v)*1.09f+.008f;h.egg(METAL,{r*sn(a),-.06f+.452f*v,r*.72f*cs(a)},{.0095f,.0095f,.008f},rgb(0xe4ddcf),{},10);}
   for(int j=0;j<15;j++){float a=k*mix(.76f,2.9f,j/14.f),r=girth(.10f)*1.09f,L=.115f+.045f*rnd(j*5+3)+.03f*(j<4),fl=.05f*p.whirl+.012f*sn(p.f*.12f+j);
    h.pipe(WOOD,[&](float t){return V{(r+fl*t*t+.012f*t)*sn(a),-.052f-L*t,(r*.72f+fl*t*t+.012f*t)*cs(a)};},.0085f,leather*(.8f+.35f*rnd(j)),7,5,.004f);}}
 }else if(st==2){ // the tee's neckline and a turned-down collar
  h.pipe(CLOTH,[&](float u){float a=tau*u;return V{.098f*sn(a),.440f-.030f*cs(a),.082f*cs(a)+.004f};},.0095f,sage*.86f,40,7);
  for(float k:{-1.f,1.f})shell(h,CLOTH,26,14,[&](float u,float v){float a=k*mix(.62f,pi,u),f=1-u,over=smooth(v); // stands, then folds outward
   float r=mix(.104f,.172f+.030f*sq(f),over),y=.468f+.034f*sn(min(1.f,v*1.5f)*pi)*1.f-(.050f+.060f*sq(f))*over;
   return Vertex{V{r*sn(a),y,(r*.80f)*cs(a)+.010f*f},v>.93f?rgb(0x5b5d66):main*1.35f,V{a*r,v*.12f,0}};},false);
 }
 manFace(h.sub({0,.674f,.026f},ry(p.headYaw)*rx(p.headPitch)*rz(p.headTilt)),p,st,h,mane);
 if(tutu)for(int j=0;j<3;j++){
  auto fab=[&](float u,float t){float a=tau*u+.036f*j,rp=sn(19*a+1.18f*j+.69f*t),r=.150f+t*(.28f+.028f*j)+.024f*t*rp;
   return V{r*sn(a),.030f-.045f*j-.069f*t-.059f*t*t+sq(t)*(.041f*rp+.05f*sn(4*a+p.f*.112f)+.10f*p.whirl),r*cs(a)};};
  d.grid(SILK,152,22,[&](float u,float v){return Vertex{h(fab(u,v)),v>.926f?gold:j==0?p.tulle:j==1?porcelain:mix(p.tulle,main,.4f),{u*2.7f,v*.41f,0}};},true);
  h.pipe(METAL,[&](float u){return fab(u,1);},.008f,gold,150,6);}
}
}
