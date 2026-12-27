// Snow on the stage and the snowman. The dancers' part is in show.hpp (build()); this is what falls, lies and stands.
#pragma once
#include "men.hpp"
#include <string>
#include <vector>
namespace L{
using namespace D;
using std::string;using std::vector;
struct Snow{
 struct Ball{V at;float r=0,roll=0;};
 static constexpr float R[3]={.42f,.31f,.22f},up[3]={.39f,.98f,1.42f}; // base, body, head: size and height of the middle above the deck
 bool falling=false,whole=false,stood=false;float since=-99,until=-99,cover=0; // cover: how much lies on the floor
 Ball ball[3];float face=0,nose=0,buttons=0,scarf=0,twigs=0,jolt=0,melt=-1;V place{0,deck,-6.02f};
 float faceGoal=0,noseGoal=0,buttonGoal=0,scarfGoal=0,twigGoal=0;
 void start(float t){if(!falling){if(t-until>9)since=t-3.5f;falling=true;}}
 void stop(float t){if(falling){falling=false;until=t;}}
 void fresh(){for(auto&b:ball)b={};face=nose=buttons=scarf=twigs=faceGoal=noseGoal=buttonGoal=scarfGoal=twigGoal=jolt=0;melt=-1;whole=stood=false;place={0,deck,-6.02f};began=-1;tutu=0;pose={};}
 // ---- he dances too: one move at a time, each starting and ending at rest ----
 struct Pose{float hop=0,spin=0,lean=0,bow=0,roll=0,pivot=0,squash=0,wiggle=0,look=0,nod=0,whirl=0,lift=0,front=0,arm[2]{.52f,.52f};}pose;
 float lo=-1.6f,hi=1.6f;struct Turn{string v;float len;int n;};vector<Turn> dances;float began=-1,tutu=0,tutuGoal=0,fromX=0,toX=0,fromZ=0;V goTo;
 M turnM()const{return ry(pose.spin)*rz(pose.lean)*rx(pose.bow+pose.roll);}
 void dance(const string&v,float len,int n){if(dances.size()<4)dances.push_back({v,clamp(len,.8f,14.f),max(1,n)});}
 void join(const string&now,float len){ // the same move if he can, otherwise he sways along
  string v=now.substr(0,now.find(' '));if(v=="snowman"||v=="freeze"||v=="sleep"||v=="wake"||!dances.empty())return;
  static const char*const same[][2]={{"spin","spin"},{"twirl","spin"},{"arabesque","spin"},{"jump","jump"},{"leaps","jump"},{"flip","flip"},{"kick","kick"},{"cancan","kick"},{"wave","wave"},{"ripple","arms"},{"arms","arms"},{"donkey","wave"},{"stack","arms"},{"blow","wave"},{"clap","clap"},{"bow","bow"},{"curtsey","bow"},{"plie","bow"},{"nod","bow"}};
  string w="sway";for(auto&k:same)if(v==k[0])w=k[1];if(w=="flip")len=1.7f;if(w=="bow"||w=="clap")len=min(len,2.4f);
  dance(w,len,w=="spin"?max(1,int(len/1.4f)):w=="jump"?max(1,int(len/.62f)):w=="kick"?max(1,int(len/.5f)):1);
 }
 void aside(bool two){ // couples need the middle: he hops to the side, and back when they have gone
  if(whole&&two!=(place.z<-6.3f)){goTo={two?2.42f:0,deck,two?-6.52f:-6.02f};dances.clear();began=-1;dances.push_back({"go",2.2f,5});}}
 void act(float t){ // where this moment of the dance puts him
  Pose q;float beat=t*1.5f;q.lean=.035f*sn(pi*beat/3);q.wiggle=.25f*sn(pi*beat/3+.6f);q.look=.22f*sn(t*.53f);q.nod=.04f*sn(t*.9f);
  if(!whole){pose=any()&&melt<0?Pose{}:pose;if(melt<0)began=-1;return;}
  if(began<0&&!dances.empty()){began=t;fromX=place.x;fromZ=place.z;toX=fromX;auto&v=dances[0].v;if(v=="left"||v=="right")toX=fromX+(v=="left"?-.8f:.8f);if(v=="center")toX=0;toX=toX<fromX?min(fromX,max(toX,lo)):max(fromX,min(toX,hi));if(v=="go")toX=goTo.x;}
  if(began>=0){auto&d=dances[0];float T=t-began,u=sat(T/d.len),in=smooth(min(1.f,min(T,d.len-T)/.35f));const string&v=d.v;
   auto bounce=[&](int n,float high){float a=u*n,f=a-floorf(a);q.hop=high*4*f*(1-f)*(u<1);q.squash=.10f*in*sq(max(0.f,1-6*min(f,1-f)));q.lift=in*(1-2*f)*.6f;};
   if(v=="spin"){float e=smooth(u);q.spin=tau*d.n*e;q.whirl=sn(pi*u);q.arm[0]=q.arm[1]=mix(.52f,.15f,in);q.hop=.05f*in*abs(sn(T*9));}
   else if(v=="jump"||v=="kick"){bounce(d.n,v=="jump"?.45f:.20f);float up=v=="jump"?1.15f:.75f;q.arm[0]=q.arm[1]=mix(.52f,up,in);if(v=="kick")q.lean+=.20f*in*sn(pi*u*d.n);}
   else if(v=="flip"){float a=sat((u-.18f)/.64f);q.hop=1.15f*4*a*(1-a);q.pivot=.85f*in;q.roll=-tau*smooth(a);q.squash=.16f*(sq(sn(pi*sat(u/.2f)))+sq(sn(pi*sat((u-.8f)/.2f))));q.arm[0]=q.arm[1]=mix(.52f,1.2f,in);}
   else if(v=="wave"){q.arm[1]=mix(.52f,1.05f+.35f*sn(T*9.5f),in);q.lean-=.07f*in;q.look=mix(q.look,0.f,in);}
   else if(v=="arms"){q.arm[0]=q.arm[1]=mix(.52f,1.25f+.12f*sn(T*8),in);q.lean+=.06f*in*sn(T*4);}
   else if(v=="clap"){q.front=in*(.5f+.5f*cs(T*tau/.4f));q.arm[0]=q.arm[1]=mix(.52f,.25f,in);q.hop=.05f*in*abs(sn(T*pi/.4f));}
   else if(v=="bow"){q.bow=.50f*smooth(sn(pi*u)*1.4f);q.arm[0]=q.arm[1]=mix(.52f,.05f,in);}
   else if(v=="go"){bounce(d.n,.20f);place.x=mix(fromX,toX,smooth(u));place.z=mix(fromZ,goTo.z,smooth(u));q.lean-=.10f*in*(toX>fromX?1:-1);}
   else if(v=="left"||v=="right"||v=="center"){bounce(max(2,int(abs(toX-fromX)/.28f)),.18f);place.x=mix(fromX,toX,smooth(u));q.lean-=.10f*in*(toX>fromX?1:-1);}
   else{ // sway: hips one way, head the other, a hop on the beat and a slow twirl
    q.wiggle=mix(q.wiggle,1.5f*sn(T*4.7f),in);q.lean=mix(q.lean,.13f*sn(T*4.7f+.5f),in);q.hop=.09f*in*abs(sn(T*4.7f));q.arm[0]=mix(.52f,.55f+.55f*sn(T*4.7f),in);q.arm[1]=mix(.52f,.55f-.55f*sn(T*4.7f),in);
    int k=max(1,int(d.len/5));q.spin=tau*k*smooth(sat((u-.3f)/.5f));q.whirl=.7f*sn(pi*sat((u-.3f)/.5f));}
   if(T>=d.len){dances.erase(dances.begin());began=-1;q=Pose{};q.lean=.035f*sn(pi*beat/3);q.wiggle=.25f*sn(pi*beat/3+.6f);q.look=.22f*sn(t*.53f);q.nod=.04f*sn(t*.9f);}}
  pose=q;for(int k=0;k<3;k++)ball[k].at=seat(k);
 }
 V seat(int k)const{return place+Y*up[k];}
 bool any()const{return ball[0].r>0||ball[1].r>0||ball[2].r>0;}
 void away(){if(any()&&melt<0){melt=0;stood=whole;whole=false;dances.clear();tutuGoal=0;}}
 bool solid()const{return whole||(stood&&melt>=0&&melt<.7f);} // still in the way while it melts
 void step(float h,float t){
  cover=clamp(cover+(falling?(t-since>5.5f?h/15:0):whole||(any()&&melt<0)?0:-h/45),0.f,1.f);
  auto pop=[&](float&x,float g){x=mix(x,g,1-expf(-9*h));};pop(face,faceGoal);pop(nose,noseGoal);pop(buttons,buttonGoal);pop(scarf,scarfGoal);pop(twigs,twigGoal);if(whole||melt>=0)pop(tutu,whole?tutuGoal:0);act(t);
  jolt*=expf(-3.2f*h);if(melt>=0){melt+=h/6;if(melt>=1)fresh();}
 }
 // Where somebody may stand: outside the snowman. side: which way to go when right on top of it.
 V clear(V m,float side)const{
  if(!solid())return m;V g{(m.x-place.x)/.80f,0,(m.z-place.z)/.60f};float e=len(g);if(e>=1)return m;
  if(abs(g.x)<.35f&&abs(g.z)<.45f)g={side<0?-1.f:1.f,0,g.z*.3f};
  g=norm(g);return{place.x+g.x*.80f,m.y,place.z+g.z*.60f};
 }
 void draw(Stage&g,float t){
  const V white=rgb(0xf3f6fc),blue=rgb(0xdde7f6);
  if(cover>0)for(int i=0;i<190;i++){ // patches that grow together into a blanket
   uint32_t k=i*53+9;float o=rnd(k)*.7f,z=smooth((cover-o)/.3f);if(z<=0)continue;
   V q{(((i*.61803f)-floorf(i*.61803f))*2-1)*2.42f,deck,-6.86f+1.52f*rnd(k+1)};
   g.ell(MATTE,q,V{(.20f+.24f*rnd(k+2))*z,(.014f+.026f*rnd(k+3))*z,(.13f+.15f*rnd(k+4))*z},mix(white,blue,rnd(k+5)*.6f),{},12);}
  const float top=6.3f;if(falling||t-until<11)for(int i=0;i<420;i++){
   uint32_t k=i*37+5;float v=.62f+.42f*rnd(k),H=top-deck,y=fmodf(t*v+rnd(k+1)*H,H),born=t-y/v;
   if(born<since+4*rnd(k+2)*rnd(k+6)||(!falling&&born>until))continue;
   float w=t*(1.1f+rnd(k+3))+i;V q{(rnd(k+4)-.5f)*5.6f+.20f*sn(w*.7f),top-y,-6.95f+2.05f*rnd(k+5)+.12f*cs(w*.6f)};
   float z=.013f+.012f*rnd(k+7);g.ell(MATTE|NOCAST,q,V{z,z,z},white*1.25f,{},5);}
  if(!any())return;
  float m=melt<0?0:smooth(melt),flat=1-m*.97f,wide=1+.45f*m,b=.10f*jolt*sn(t*17)-pose.squash;
  const M O=turnM();auto drop=[&](V q){V p=q-place;p.y*=flat*(1+b);return place+Y*pose.hop+O*(p-Y*pose.pivot)+Y*pose.pivot;}; // from standing still to dancing
  const float sway[3]={0,.07f*pose.wiggle,-.05f*pose.wiggle};V mid[3];
  for(int k=0;k<3;k++){auto&q=ball[k];if(q.r<=0)continue;float r=q.r*(1-.35f*m);mid[k]=drop(q.at+X*sway[k]);
   g.ell(MATTE,mid[k],V{r*wide*(1-b*.5f),r*.95f*max(.05f,flat)*(1+b),r*wide*(1-b*.5f)},mix(white,blue,.25f),whole||melt>=0?O:rz(-q.roll),30,.05f);}
  if(ball[2].r<=0)return;const V coal=rgb(0x201d22),bark=rgb(0x5a3d28),red=rgb(0xc3283a);float s_=1-s(.75f,1,m);
  Prop h{g,mid[2],O*ry(pose.look)*rx(pose.nod)},c{g,mid[1],O},lo{g,mid[0],O};
  if(face>.01f){float lid=whole&&fmodf(t+1.1f,4.3f)<.14f?.15f:1;for(float o:{-1.f,1.f})h.egg(GLAZE,{o*.075f,.055f*flat,.195f},V{1,lid,1}*(.026f*face*s_),coal,{},12);
   for(int i=0;i<5;i++){float a=(i-2)*.36f;h.egg(GLAZE,V{.105f*sn(a),(-.055f-.055f*cs(a))*flat,.200f-.02f*abs(a)},V{1,1,1}*(.014f*face*s_),coal,{},8);}}
  if(nose>.01f)h.rod(MATTE,{0,.005f,.19f},{.02f,-.015f-.1f*m,.19f+.25f*nose},.034f*s_,rgb(0xf07a22),12,.006f);
  for(int i=0;i<3;i++)if(buttons*3>i){float z=sat(buttons*3-i)*s_;if(i<2)c.egg(GLAZE,{0,(.10f-.15f*i)*flat,.300f},V{1,1,.7f}*(.028f*z),coal,{},12);else if(tutu<.3f)lo.egg(GLAZE,{0,.20f*flat,.375f},V{1,1,.7f}*(.028f*z*(1-tutu*3)),coal,{},12);}
  if(scarf>.01f){Prop n{g,mix(mid[1],mid[2],.60f),O};float fly=.16f*pose.whirl;n.o.y=mix(n.o.y,deck+.05f,m*.5f);n.ring(CLOTH,{},rx(pi/2),.185f*(1.6f-.6f*scarf),.052f*scarf*s_,red,40,10);
   for(float o:{0.f,1.f})n.rod(CLOTH,{.09f+o*.03f,-.01f,.215f},{.13f+o*.07f+.015f*sn(t*2+o)+fly,-.02f-(.27f-fly)*scarf*flat,.345f-o*.01f+fly},.042f*scarf*s_,red*(1-.12f*o),10,.034f*s_);}
  if(twigs>.01f)for(int j=0;j<2;j++){float o=j?1.f:-1.f,a_=pose.arm[j]+.05f*sn(t*1.7f+o);V a{o*.27f,.07f*flat,0},e=a+V{o*.48f*cs(a_)*twigs,.48f*sn(a_)*twigs*flat,.05f+pose.front*.30f};c.rod(WOOD,a,e,.020f*s_,bark,8,.012f*s_);
   V d_=norm(e-a),n_{-d_.y*o,d_.x*o,0};for(float q:{-1.f,1.f}){V f=mix(a,e,.72f);c.rod(WOOD,f,f+(d_*.10f+n_*(q*.08f))*twigs,.011f*s_,bark,6,.006f*s_);}}
  if(tutu>.01f){Prop w{g,mix(mid[0],mid[1],.50f),O};const V ice=rgb(0xbfe3f5),rose=rgb(0xf6b4cb); // the same skirt as the ballerinas', cut for a fuller figure
   for(int j=0;j<3;j++){auto fab=[&](float u,float v){float a=tau*u+.036f*j,rp=sn(23*a+1.18f*j+.69f*v),r=.215f+v*(.33f+.03f*j)*tutu+.024f*v*rp;
     return V{r*sn(a),(.050f-.045f*j-.069f*v-.075f*v*v+sq(v)*(.041f*rp+.05f*sn(4*a+t*2.7f)+.13f*pose.whirl-.10f*pose.lift))*max(.05f,flat),r*cs(a)};};
    g.grid(SILK,152,14,[&](float u,float v){return Vertex{w(fab(u,v)),v>.926f?gold:j==0?rose:j==1?porcelain:ice,{u*2.7f,v*.41f,0}};},true);w.pipe(METAL,[&](float u){return fab(u,1);},.008f*tutu,gold,150,6);}
   w.ring(SILK,{0,.045f,0},rx(pi/2),.225f,.024f*tutu,rose,40,8);}
 }
};
}
