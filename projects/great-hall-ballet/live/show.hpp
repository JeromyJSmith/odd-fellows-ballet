// The live show: three free dancers who can be told what to do at any moment.
// Movement is springs chasing a wanted pose, so any move can follow any other. Travel through the air is ballistic.
// Nothing reads the clock: the same cues on the same frames always give the same show (see --script in live.mm).
#pragma once
#include "men.hpp"
#include "snow.hpp"
#include "donkey.hpp"
#include "piano.hpp"
#include <functional>
#include <map>
#include <sstream>
#include <string>
namespace L{
using namespace D;
constexpr float rate=30,gravity=9.4f,stackStep=1.86f; // frames per second, m/s^2, height one dancer adds to a tower
const char*const names[3]={"gold","teal","violet"};
constexpr float homeX[3]={0,-1.62f,1.62f};

struct Dancer{
 Key goal{},cur{},vel{};float stiff=12;
 V mark,slide;M roll;            // where the toes stand; push from neighbours; somersault
 float peak=0,yaw=0,yawVel=0,face=0,spin=0,whirl=0,whirlGoal=0,step=0,stepGoal=0,sway=0;
 int on=-1;bool air=false,asleep=false,still=false,close=false,riding=false,off=false; // off: outside the door
 V bodice,tulle,bodiceGoal,tulleGoal;
};
struct Act{int who;float a,b;function<void(float u,bool first,bool last)> go;bool begun=false;};
struct Cue{string verb;int mask=7;map<string,string> arg;
 float num(const char*k,float d)const{auto i=arg.find(k);if(i==arg.end())return d;char*e;float v=strtof(i->second.c_str(),&e);return e==i->second.c_str()||!isfinite(v)?d:v;}
 string str(const char*k,const char*d)const{auto i=arg.find(k);return i==arg.end()?d:i->second;}
};
const map<string,V> palette={{"red",rgb(0xe02238)},{"rose",rgb(0xf0709a)},{"pink",rgb(0xff6fb4)},{"orange",rgb(0xf5812a)},{"gold",rgb(0xf0b93f)},{"yellow",rgb(0xffdf45)},
 {"green",rgb(0x2fbf5b)},{"teal",rgb(0x25b5a4)},{"blue",rgb(0x2f62f0)},{"purple",rgb(0x8a3ff0)},{"violet",rgb(0x7a5cf0)},{"white",rgb(0xf6f0e6)},{"black",rgb(0x2a2230)}};

inline Key pose(float h,float lean,float pitch,Foot l,Foot r,Arm a,Arm b,float look=0,float nod=0,float tilt=0,float smile=1){return{0,h,lean,pitch,0,{l,r},{a,b},look,nod,tilt,smile};}
const Key stand_=pose(.872f,0,0,flatL,flatR,low,low),slump=pose(.70f,.07f,.46f,flatL,flatR,hang,hang,.10f,.62f,.17f,0),
 plie=pose(.74f,0,.06f,flatL,flatR,low,low,0,.06f),open_=pose(.90f,0,-.03f,flatL,flatR,second,second,0,-.12f),
 high=pose(.965f,0,-.04f,toeL,toeR,fifth,fifth,0,-.18f),turning=pose(.965f,0,0,passe,stand,first,first),
 tuck=pose(.80f,0,.35f,{-.07f,.56f,.26f,1},{.07f,.56f,.26f,1},first,first,0,.2f),
 falling=pose(.965f,0,.02f,toeL,toeR,second,second,0,.15f),landing=pose(.70f,0,.18f,flatL,flatR,second,second,0,.05f);

// A move for one dancer that lives in its own file: moves/NAME/move.hpp. build.sh lists them in moves/all.hpp.
struct Show;
struct Move{using Go=function<void(Show&,int who,int place,const Cue&)>;static map<string,Go>&all(){static map<string,Go> m;return m;}
 Move(const char*verb,Go go){if(!all().emplace(verb,std::move(go)).second){fprintf(stderr,"Two moves are called %s\n",verb);exit(1);}}};

// Dancers 0-2 are the three leads. 3-5 are their partners, on stage only while with[slot] is set. Slot = i%3.
// In each slot one is a man and the other a ballerina, so changing a lead swaps the two.
struct Show{
 Dancer d[6];Puppet p[6];vector<Act> acts;vector<Cue> queue;string now="ready";
 float t=0,tempo=1,busy=0,clock[6]{},last=0;bool improv=true,own=false;int count=0;
 // lights and picture
 V tint{1,1,1},tintGoal{1,1,1},wash{1,1,1},washGoal{1,1,1};float spot=1,spotGoal=1,house=.22f,houseGoal=.22f;bool disco=false;
 vector<float> petals;string shot="auto";int star=0;bool man_[3]{},manGoal[3]{},with[3]{},withGoal[3]{},planWith[3]{},tutus=false;float transit=0;Mane mane;Snow snow;Donkey donkey;Piano piano;
 V eye,at,eyeVel,atVel;float wide=8,wideVel=0,tall=0;bool cut=true;

 Show(){
  for(int i=0;i<3;i++){
   d[i].mark=d[i+3].mark={homeX[i],deck,upstage};d[i].goal=d[i].cur=d[i+3].goal=d[i+3].cur=stand_;
   }
  costumes();solve();
 }
 void costumes(int only=63){const V c[3][2]={{rgb(0xd9a441),rgb(0xf0dcc0)},{sea,aqua},{violet,lilac}};
  for(int i=0;i<6;i++)if(only>>i&1){d[i].bodice=d[i].bodiceGoal=isMan(i)?menMain[i%3]:c[i%3][0];d[i].tulle=d[i].tulleGoal=c[i%3][1];}}
 bool isMan(int i)const{return man_[i%3]!=(i>2);}
 bool isManSoon(int i)const{return manGoal[i%3]!=(i>2);}
 bool here(int i)const{return i<3||with[i-3];}
 V middle(int slot)const{return{homeX[slot]*.93f,deck,upstage+.02f};}
 V home(int i,const bool*w)const{if(!w[i%3])return lane(i%3);V c=middle(i%3);return isMan(i)?V{c.x-.34f,deck,-6.32f}:V{c.x+.34f,deck,-5.76f};}
 // ---- who is where ----
 int above(int i)const{for(int j=0;j<3;j++)if(d[j].on==i)return j;return -1;}
 int level(int i)const{int n=0;while(d[i].on>=0){i=d[i].on;n++;}return n;}
 bool stacked()const{return d[0].on>=0||d[1].on>=0||d[2].on>=0;}
 V crown(int i)const{return p[i].head+p[i].skull*(isMan(i)?crownOf(i%3):V{0,.268f,-.092f});} // top of the bun
 bool outdoors(int i)const{return i<3&&d[i].off;} // waiting outside the door
 int outside()const{return int(outdoors(0))|int(outdoors(1))<<1|int(outdoors(2))<<2;}
 vector<int> leftToRight(int mask)const{vector<int> v;for(int i=0;i<6;i++)if(mask>>i&1)v.push_back(i);
  sort(v.begin(),v.end(),[&](int a,int b){return (outdoors(a)?homeX[a]:d[a].mark.x)<(outdoors(b)?homeX[b]:d[b].mark.x);});return v;}

 // ---- planning: every move appends timed acts to a dancer's own clock ----
 void act(int i,float len,function<void(float,bool,bool)> go){acts.push_back({i,clock[i],clock[i]+len,std::move(go)});clock[i]+=len;}
 void hold(int i,float len){clock[i]+=len;}
 void sync(){float m=*max_element(clock,clock+6);fill(clock,clock+6,m);}
 void take(int i,Key k,float len,float stiff=12){act(i,len,[=,this](float,bool first,bool){if(first){d[i].goal=k;d[i].stiff=stiff;}});}
 void turn(int i,float yaw){act(i,0,[=,this](float,bool,bool){d[i].face=yaw;});}
 void walk(int i,V to,float speed=1.35f,bool crossing=false,bool front=false){ // tiny quick steps on the toes
  if(snow.whole)to=snow.clear(to,plan[i].x-snow.place.x);
  act(i,.001f,[=,this](float,bool,bool){d[i].goal=high;d[i].goal.arm[0]=d[i].goal.arm[1]=second;d[i].goal.look=0;d[i].stiff=11;});
  auto from=make_shared<V>();float len_=max(.5f,sqrtf(sq(to.x-plan[i].x)+sq(to.z-plan[i].z))/speed);plan[i]=to;
  act(i,len_,[=,this](float u,bool first,bool last){Dancer&q=d[i];if(first)*from=q.mark;
   V m=mix(*from,to,smooth(u));float dx=to.x-from->x;
   m.z+=copysignf(.50f*(crossing?1:s(.9f,1.6f,abs(dx))),dx)*sn(pi*smooth(u)); // rightwards passes in front, leftwards behind
   if(front&&snow.solid())m.z=mix(m.z,-5.5f,smooth((1.45f-abs(m.x-snow.place.x))/.7f)*smooth(abs(m.x-from->x)/.5f)*smooth(abs(m.x-to.x)/.5f)); // on the way to or from the door: round the snowman's front
   q.mark={m.x,deck,clamp(m.z,-6.62f,-5.55f)};q.stepGoal=last?0:1;q.face=last?0:clamp((to.x-from->x)*.35f,-.6f,.6f);});
 }
 // Crouch, fly a true parabola to wherever `target` is by then, and land. on = dancer to land on, or -1.
 void leap(int i,function<V()> target,float rise,float margin,int on,float flips=0,float twist=0,Key air=falling){
  float up=max(rise,0.f)+margin,v=sqrtf(2*gravity*up),T=(v+sqrtf(max(0.f,v*v-2*gravity*rise)))/gravity;
  act(i,.30f,[=,this](float,bool first,bool){if(first){d[i].goal=plie;d[i].stiff=17;d[i].peak=d[i].mark.y+up+1.9f;}}); // the camera hears about it now
  auto from=make_shared<V>();
  act(i,T,[=,this](float u,bool first,bool last){
   Dancer&q=d[i];
   if(first){*from=q.mark+q.slide;q.slide={};q.on=-1;q.air=true;q.stiff=15;q.asleep=false;}
   V to=target();if(on<0)to=snow.clear(to,from->x-snow.place.x);float x=mix(u,smooth(u),.55f);
   q.mark={mix(from->x,to.x,x),mix(from->y,to.y,u)+.5f*gravity*T*T*u*(1-u),mix(from->z,to.z,x)};
   if(snow.solid()&&abs(from->x-snow.place.x)>.5f&&(from->x-snow.place.x)*(to.x-snow.place.x)<0){float o=(q.mark.x-snow.place.x)/.8f;if(abs(o)<1)q.mark.z+=max(0.f,snow.place.z+.66f-q.mark.z)*sq(1-o*o)*smooth(3*min(u,1-u));} // round the front of the snowman
   q.mark.z+=max(0.f,piano.front(q.mark.x)+.10f-q.mark.z)*smooth(4*min(u,1-u)); // and of the piano
   float e=smooth((u-.10f)/.72f);
   q.goal=flips!=0&&u>.08f&&u<.66f?tuck:u<.72f?air:falling;
   if(u<.14f&&flips==0)q.goal.height=.965f;
   q.roll=rx(tau*flips*e);q.spin=tau*twist*e;q.whirlGoal=twist!=0?1:.35f;
   if(last){
    q.roll=M{};q.spin=0;q.whirlGoal=0;q.mark=to;q.air=false;q.peak=0;q.on=on;q.vel.height-=1.5f;q.sway=on>=0?.09f:0;
    for(int j=on;j>=0;j=d[j].on){d[j].vel.height-=.9f;d[j].sway=max(d[j].sway,.05f);}
   }});
  Key k=landing;if(on>=0){k=pose(.80f,0,.10f,{-.045f,.02f,0,1},{.045f,.02f,0,1},second,second,0,.05f);}
  take(i,k,.28f,15);
 }
 V plan[6];
 V lane(int i,float spread=1)const{return{homeX[i]*spread,deck,upstage-.10f*abs(homeX[i])/1.62f};}

 void unstack(){
  if(!stacked())return;
  tall=0;vector<int> order;for(int n=2;n>0;n--)for(int i=0;i<3;i++)if(level(i)==n)order.push_back(i);
  int base=0;for(int i=0;i<3;i++)if(d[i].on<0&&above(i)>=0)base=i;
  float bx=d[base].mark.x,wait=0;int free=-1;for(int i=0;i<3;i++)if(i!=base&&d[i].on<0)free=i;
  for(size_t k=0;k<order.size();k++){
   int i=order[k];float side=free>=0?(d[free].mark.x>bx?-1.f:1.f):(k==0?1.f:-1.f);
   V to{clamp(bx+side*1.55f,-2.1f,2.1f),deck,upstage+.12f};to=snow.clear(to,side);plan[i]=to;
   hold(i,wait);wait+=.5f;
   act(i,.001f,[=,this](float,bool,bool){for(int j=0;j<3;j++)d[j].still=false;});
   leap(i,[=]{return to;},-stackStep*level(i),.45f,-1,k==0&&level(i)==2?1.f:0.f,k==0&&level(i)==2?0.f:1.f);
   take(i,open_,.45f);
  }
  sync();
 }
 void stack(const Cue&c){
  vector<int> order;for(char ch:c.str("order",""))if(ch>='0'&&ch<='2'&&find(order.begin(),order.end(),ch-'0')==order.end())order.push_back(ch-'0');
  int want=clamp(int(c.num("n",3)),2,3);
  for(int i:{1,0,2})if((int)order.size()<want&&find(order.begin(),order.end(),i)==order.end())order.push_back(i);
  unstack();
  float x=order.size()==2?-.9f:0;V foot{x,deck,upstage-.05f};
  walk(order[0],foot);
  for(int k=1;k<3;k++){int i=k<(int)order.size()?order[k]:3-order[0]-order[1];
   walk(i,{k==1?foot.x-1.75f:foot.x+1.75f,deck,upstage+.1f});}
  sync();
  act(order[0],.001f,[=,this](float,bool,bool){tall=stackStep*order.size()+.45f;});
  Key strong=pose(.86f,0,-.02f,{-.24f,.03f,.10f,0},{.24f,.03f,.10f,0},fifth,fifth,0,-.02f);
  take(order[0],strong,.7f);
  for(size_t k=1;k<order.size();k++){
   int i=order[k],under=order[k-1];sync();
   leap(i,[=,this]{return crown(under);},stackStep*k,.62f,under,k==2?1.f:0.f,k==1?1.f:0.f);
   Key balance=pose(.93f,0,0,{-.045f,.015f,0,1},{.045f,.015f,0,1},second,second,0,-.02f);
   if(k+1<order.size())balance.arm[0]=balance.arm[1]=fifth;
   take(i,balance,.55f,9);
  }
  sync();hold(0,1.2f);
 }
 // ---- the donkey: in by the door, one of them jumps on, a turn, a buck, and out again. The rider walks back. ----
 void ride(int r){
  vector<int> rest;for(int i:leftToRight(7))if(i!=r)rest.push_back(i);const float x=-1.15f;const V wait{x,deck,-6.20f};
  walk(r,wait);walk(rest[0],{.92f,deck,upstage-.05f});walk(rest[1],{1.95f,deck,upstage-.05f});sync();
  act(r,3.7f,[=,this](float u,bool first,bool){if(first)donkey.come();float e=u<.8f?u/.9f:1-sq(1-u)/.36f;donkey.x=mix(Donkey::away,x,sat(e));}); // trots in
  for(int i:rest){hold(i,1.1f);turn(i,-1.0f);take(i,pose(.90f,0,-.05f,flatL,flatR,{.36f,.40f,.30f},{.36f,.40f,.30f},0,-.05f),2.2f,9);}
  {float c=clock[r];clock[r]=c-2.4f;turn(r,-1.1f);take(r,pose(.90f,0,-.04f,flatL,flatR,low,low),2.0f,8);clock[r]=c;} // hears it coming
  sync();
  act(r,1.3f,[=,this](float u,bool first,bool last){Dancer&q=d[r];donkey.bray=last?0:max(0.f,sn(u*tau*1.5f));q.face=0;q.stiff=13;if(first)q.goal=stand_;q.goal.arm[0]=q.goal.arm[1]=u<.75f?Arm{.36f,.72f+.10f*sn(u*30),.16f}:low;if(u>.78f)q.goal=plie;});
  for(int i:rest)take(i,open_,1.0f);
  auto from=make_shared<V>();const float T0=.72f,T1=1.6f,T2=2.9f,T3=4.3f,T4=7.4f,T5=7.7f,T6=10.2f; // land, sit, turn round, buck, out, pause, back
  const Key sit=pose(.86f,0,.06f,{-.29f,.20f,.13f,0},{.29f,.20f,.13f,0},{.09f,.14f,.40f},{.09f,.14f,.40f},0,-.04f);
  act(r,T6,[=,this](float u,bool first,bool last){Dancer&q=d[r];float T=u*T6;
   if(first){*from=q.mark+q.slide;q.slide={};q.air=q.riding=true;q.asleep=false;q.face=0;}
   donkey.bray=0;
   if(T<T4){
    donkey.turn=smooth((T-T1)/(T2-T1));float k=sat((T-T2)/(T3-T2));donkey.rear=T<T3?sq(sn(pi*k)):0;if(T<T0+.5f)donkey.rear=0;
    float go=sat((T-T3)/(T4-T3));donkey.x=mix(x,Donkey::away,go<.2f?go*go/.36f:(go-.1f)/.9f);
    V s_=donkey.seat()+Y*(.05f-sit.height+(T>T0?-.05f*expf(-5*(T-T0))*cs(9*(T-T0)):0));float j=smooth(T/T0);
    if(T<T0){float e=T/T0;q.mark=mix(*from,s_,e);q.mark.y+=1.05f*4*e*(1-e)*.55f;q.goal=e<.55f?pose(.93f,0,.10f,{-.34f,.24f,.05f,1},{.34f,.24f,.05f,1},second,second):sit;q.stiff=16;}
    else{q.mark=s_;q.goal=sit;q.stiff=13;q.roll=rx(-.40f*donkey.rear);
     if(donkey.rear>.05f||(T>T3&&T<T3+2.6f)){q.goal.arm[1]={.34f,.92f+.05f*sn(T*13),.10f};q.goal.look=.45f*(T>T3);} // one hand high
     q.goal.pitch+=.05f*donkey.moving*sn(donkey.gait*tau*2)+.30f*donkey.rear;}
    q.spin=donkey.yaw()*j;q.whirlGoal=0;q.stepGoal=0;
    if(T>T3)for(int i:rest){if(T<T3+2.4f){d[i].face=-.9f;d[i].goal=stand_;d[i].goal.arm[1]={.36f+.15f*sn(T*9.5f+i),.84f,.18f};d[i].goal.arm[0]=low;d[i].stiff=16;}else{d[i].face=0;d[i].goal=open_;}}
   }else{
    if(donkey.on){donkey.on=false;donkey.rear=0;}q.roll=M{};
    float e=sat((T-T5)/(T6-T5)),go=e<.85f?e/.925f:1-sq(1-e)/.2775f;float px=mix(Donkey::away,x,sat(go));V m=Donkey::spot(px);m.z=mix(m.z,wait.z,smooth((px+2.7f)/1.4f));
    q.mark=m;q.goal=high;q.goal.arm[0]=q.goal.arm[1]={.40f,.70f+.08f*sn(T*11),.20f};q.goal.pitch=.10f;q.stiff=12;q.stepGoal=e<.97f?1:0;q.spin=Donkey::heading(px)*.85f*(1-smooth((e-.80f)/.2f));}
   if(last){q.mark=wait;q.roll=M{};q.spin=0;q.air=q.riding=false;q.stepGoal=q.whirlGoal=0;q.peak=0;q.goal=open_;}
  });plan[r]=wait;
  for(int i:rest){hold(i,T4-1.f);}
  sync();take(r,pose(.84f,0,.78f,flatL,flatR,{.34f,-.05f,.30f},{.34f,-.05f,.30f},0,.35f),1.1f,8);take(r,open_,.5f,8);for(int i:rest){Cue k{"clap",7,{{"times","4"}}};solo("clap",i,0,k);}
 }
 // ---- building a snowman: left rolls the base, right the body, the middle one makes the head ----
 Arm toward(int i,int j,V w)const{V v=w-p[i].base;const M&b=p[i].body;return{(j?1.f:-1.f)*dot(v,b.x),dot(v,b.y),dot(v,b.z)};}
 void grip(int i,const Snow::Ball&b){for(int j=0;j<2;j++)d[i].goal.arm[j]=toward(i,j,b.at+p[i].body.x*((j?1:-1)*b.r*.72f)-p[i].body.z*(b.r*.62f));}
 void build(){
  auto all=leftToRight(7);const int L_=all[0],M_=all[1],R_=all[2];
  if(snow.whole){ // it is there already: say hello to it
   for(int i:all){turn(i,clamp((snow.place.x-plan[i].x)*.9f,-.9f,.9f));Cue w{"wave",7,{}};solo("wave",i,0,w);turn(i,0);}sync();return;}
  const float z=snow.place.z;float wait=snow.falling&&snow.cover>.3f?0.f:2.6f;
  act(0,.001f,[=,this](float,bool first,bool){if(first){snow.fresh();snow.start(t);for(auto&q:d)q.asleep=false;}});sync();
  if(wait>0){for(int i:all)take(i,pose(.90f,0,-.10f,flatL,flatR,{.42f,.34f,.30f},{.42f,.34f,.30f},.12f*(i-1),-.46f),wait,6);sync();} // look up
  walk(L_,{-1.98f,deck,z});walk(M_,{0,deck,-6.64f});walk(R_,{1.98f,deck,z});sync();
  for(int k=0;k<3;k++){int i=k==0?L_:k==1?R_:M_;float way=k==0?1.f:k==1?-1.f:0.f; // everybody packs a snowball
   act(i,1.9f,[=,this](float u,bool first,bool){Dancer&q=d[i];q.close=true;q.face=way*1.35f;q.stiff=13;
    q.goal=pose(u<.45f?.58f:.80f,0,u<.45f?.80f:.22f,flatL,flatR,low,low,0,.25f);auto&b=snow.ball[k];(void)first;
    b.r=.11f*smooth((u-.25f)/.4f);b.at=p[i].base+p[i].body.y*(u<.45f?-.10f:.16f)+p[i].body.z*.40f;float pat=.03f*sn(u*30);b.at.y=max(b.at.y,deck+.10f);
    if(u<.25f){b.r=0;q.goal.arm[0]=q.goal.arm[1]={.12f,-.10f+.05f*sn(u*50),.46f};}else{grip(i,b);q.goal.arm[0].x+=pat;q.goal.arm[1].x+=pat;}});}
  sync();
  auto roll=[&](int i,int k,float way,float from,float to,float len){auto hand=make_shared<V>();
   act(i,len,[=,this](float u,bool first,bool){Dancer&q=d[i];auto&b=snow.ball[k];if(first)*hand=b.at;
    float e=smooth(u);b.r=mix(.11f,Snow::R[k],e);float x=mix(from,to,e);V flr{x,deck+b.r*.93f,z};b.at=mix(*hand,flr,smooth(u/.16f));b.roll=(x-from)/max(.2f,b.r)*1.2f;
    float gap=b.r+mix(.42f,.34f,e);q.mark={mix(q.mark.x,x-way*gap,smooth(u/.16f)),deck,z};q.face=way*1.45f;q.stiff=15;q.stepGoal=u>.1f&&u<.92f?.9f:0;
    q.goal=pose(mix(.60f,.80f,e),0,mix(.92f,.42f,e),flatL,flatR,low,low,0,mix(-.2f,0.f,e));grip(i,b);});plan[i]={to-way*(Snow::R[k]+.34f),deck,z};};
  roll(L_,0,1,-1.42f,0,4.2f);roll(R_,1,-1,1.42f,.86f,4.2f);
  act(M_,4.2f,[=,this](float u,bool,bool){Dancer&q=d[M_];auto&b=snow.ball[2];b.r=mix(.11f,Snow::R[2],smooth(u*1.2f));q.face=0;q.stiff=15;
   q.goal=pose(.875f,.05f*sn(u*16),0,flatL,flatR,low,low,.25f*sn(u*9),.05f);b.at=p[M_].base+p[M_].body*V{0,.42f,.38f};grip(M_,b);float pat=.05f*max(0.f,sn(u*44));q.goal.arm[u*44/tau-floorf(u*44/tau)>.5f].x+=pat;});
  sync();
  // The body goes on top: right lifts, left steadies the base.
  act(R_,2.3f,[=,this](float u,bool,bool last){Dancer&q=d[R_];auto&b=snow.ball[1];float a=smooth(u/.55f),c=smooth((u-.40f)/.50f);V from{.86f,deck+Snow::R[1]*.93f,z},to=snow.seat(1);
   b.at={mix(from.x,to.x,c),mix(from.y,to.y+.10f,a)-.10f*smooth((u-.85f)/.15f),z};q.mark.x=mix(.86f+Snow::R[1]+.34f,.70f,c);q.face=-1.45f;q.stiff=17;q.stepGoal=c>.02f&&c<.98f?.6f:0;
   q.goal=pose(mix(.74f,.885f,a),0,mix(.45f,-.05f,a),flatL,flatR,low,low);grip(R_,b);if(last){b.at=to;snow.jolt=1;q.goal=open_;}});plan[R_]={.70f,deck,z};
  act(L_,2.3f,[=,this](float u,bool,bool last){Dancer&q=d[L_];q.goal=pose(.80f,0,.30f,flatL,flatR,low,low,0,-.25f);grip(L_,snow.ball[0]);q.stepGoal=0;if(last)q.goal=open_;});
  act(M_,2.3f,[=,this](float u,bool,bool){Dancer&q=d[M_];auto&b=snow.ball[2];q.goal=pose(.875f,0,0,flatL,flatR,low,low,.35f,.1f);b.at=p[M_].base+p[M_].body*V{0,.42f,.38f};grip(M_,b);});
  sync();
  // The head: the middle one carries it round, everybody else makes room.
  act(L_,1.5f,[=,this](float u,bool,bool last){Dancer&q=d[L_];float e=smooth(u);q.mark={mix(-.76f,-1.62f,e),deck,mix(z,z+.42f,e)};q.face=.6f;q.stepGoal=last?0:1;q.goal=open_;});plan[L_]={-1.62f,deck,z+.42f};
  act(M_,1.9f,[=,this](float u,bool,bool last){Dancer&q=d[M_];auto&b=snow.ball[2];float e=smooth(u);q.mark={mix(0.f,-.74f,e),deck,mix(-6.64f,z,e*e)};q.face=1.45f*e;q.stepGoal=last?0:1;q.goal=pose(.93f,0,-.05f,toeL,toeR,low,low);
   b.at=p[M_].base+p[M_].body*V{0,.42f,.40f};grip(M_,b);});plan[M_]={-.74f,deck,z};
  auto from=make_shared<V>();sync();
  act(M_,1.9f,[=,this](float u,bool first,bool last){Dancer&q=d[M_];auto&b=snow.ball[2];if(first)*from=b.at;V to=snow.seat(2);float a=smooth(u/.55f),c=smooth((u-.35f)/.45f);
   b.at={mix(from->x,to.x,c),mix(from->y,to.y+.16f,a)-.16f*smooth((u-.80f)/.2f),mix(from->z,to.z,c)};q.stiff=17;q.goal=pose(.95f,0,mix(-.05f,.12f,c),toeL,toeR,low,low,0,-.1f);grip(M_,b);if(last){b.at=to;snow.jolt=1;q.goal=open_;}});
  sync();
  // Eyes and a carrot, a scarf, buttons.
  act(R_,2.6f,[=,this](float u,bool,bool last){Dancer&q=d[R_];q.mark.z=mix(z,z+.24f,smooth(u*4));q.face=-1.25f;q.stiff=15;q.goal=pose(.92f,0,.10f,flatL,flatR,low,low,0,-.05f);
   V f=snow.ball[2].at+V{.10f,0,.24f};for(int j=0;j<2;j++)q.goal.arm[j]=toward(R_,j,f+V{0,.05f*(j?1:-1)+.02f*sn(u*30),0});if(u>.35f)snow.faceGoal=1;if(u>.75f)snow.noseGoal=1;if(last)q.goal=open_;});
  act(M_,2.6f,[=,this](float u,bool,bool last){Dancer&q=d[M_];q.stiff=15;q.goal=pose(.90f,0,.10f,flatL,flatR,low,low);V n=snow.ball[1].at+Y*.27f;float a=u*9;
   q.goal.arm[0]=toward(M_,0,n+V{-.12f,.03f*sn(a),.22f});q.goal.arm[1]=toward(M_,1,n+V{-.12f,.03f*cs(a),-.20f});if(u>.45f)snow.scarfGoal=1;if(last)q.goal=open_;});
  act(L_,2.6f,[=,this](float u,bool,bool last){Dancer&q=d[L_];float e=smooth(u*2.6f)*(1-smooth((u-.80f)*5));q.mark={mix(-1.62f,-.98f,e),deck,mix(z+.42f,z+.50f,e)};q.face=1.05f;q.stiff=15;q.stepGoal=u<.35f||u>.82f?.9f:0;q.goal=pose(.80f,0,.42f,flatL,flatR,low,low);
   q.goal.arm[1]=toward(L_,1,snow.ball[1].at+V{0,-.05f+.10f*cs(u*7),.32f});if(u>.42f)snow.buttonGoal=smooth((u-.42f)/.3f);if(last){q.goal=open_;q.stepGoal=0;snow.buttonGoal=1;}});
  sync();
  // Ta-da.
  auto back=[&](int i,V to){auto f=make_shared<V>();plan[i]=to;act(i,1.1f,[=,this](float u,bool first,bool last){Dancer&q=d[i];if(first)*f=q.mark;q.mark=mix(*f,to,smooth(u));q.face=last?0:q.face*.9f;q.stepGoal=last?0:1;q.goal=open_;q.stiff=12;});};
  back(L_,{-1.84f,deck,z});back(M_,{-.98f,deck,z+.10f});back(R_,{1.10f,deck,z+.05f});sync();
  for(int i:all)act(i,.001f,[=,this](float,bool,bool){d[i].close=false;d[i].face=0;snow.twigGoal=1;snow.jolt=.8f;snow.whole=true;});
  for(int i:all){take(i,plie,.25f,16);take(i,high,1.5f,11);take(i,open_,.5f);}
 }
 // ---- two together: a leads, b follows, C is the spot they share ----
 static V edge(){return{-2.2f,deck,-5.55f};} // where the way to the door leaves the stage
 void path(int i,bool in){ // between the stage and the hall's own door, over the steps
  auto from=make_shared<V>();plan[i]=in?edge():Donkey::spot(Donkey::away);
  act(i,1.8f,[=,this](float u,bool first,bool last){Dancer&q=d[i];
   if(first){*from=in?V{}:q.mark+q.slide-Donkey::spot(edge().x);q.slide={};q.off=false;q.air=q.riding=true;q.roll=M{};q.asleep=false;q.goal=high;q.goal.arm[0]=q.goal.arm[1]=second;q.stiff=11;}
   float x=in?mix(Donkey::away,edge().x,u):mix(edge().x,Donkey::away,u);V far=edge()-Donkey::spot(edge().x);
   q.mark=Donkey::spot(x)+(in?far*smooth((u-.8f)/.2f):*from*(1-smooth(u*4)))+Z*((in?.34f:-.34f)*smooth((x+5.3f)/.5f)*smooth((-2.4f-x)/.5f));q.stepGoal=1;q.face=.9f*(in?Donkey::heading(x):Donkey::heading(x)-pi);
   if(last){if(in){q.air=q.riding=false;q.mark=edge();q.face=0;}else{q.off=true;q.stepGoal=0;q.face=0;}}});
 }
 void leave(int i,float wait){hold(i,wait);walk(i,edge(),2.1f,false,true);path(i,false);}
 void enter(int i,float wait,V to){hold(i,wait);path(i,true);walk(i,to,2.1f,false,true);take(i,open_,.45f);}
 // Somebody else takes a dancer's place: the one walks out by the door, the other walks in. Nothing happens in the dark.
 void recast(int slots,const string&set){
  int m=0;for(int i=0;i<3;i++)if(slots>>i&1){bool g=set=="men"||(set=="other"&&!man_[i]);manGoal[i]=g;if(g!=man_[i]||outdoors(i))m|=1<<i;}
  if(!m)return;if(stacked())unstack();sync();
  for(int i=0;i<3;i++)if(m>>i&1&&planWith[i]){m&=~(1<<i); // both are here already: the other one of the couple takes the lead
   act(i,.002f,[=,this](float,bool first,bool){if(first){swap(d[i],d[i+3]);swap(p[i],p[i+3]);man_[i]=manGoal[i];}});clock[i+3]=clock[i];Cue k{"spin",7,{}};solo("spin",i,0,k);solo("spin",i+3,1,k);}
  auto out=leftToRight(m);vector<V> place(6);float wait=0;for(int i:out){place[i]=outdoors(i)?lane(i):plan[i];if(outdoors(i))hold(i,wait);else leave(i,wait);wait+=.5f;
   act(i,.002f,[=,this](float,bool first,bool){if(first){man_[i]=manGoal[i];costumes(1<<i);}});enter(i,0,place[i]);} // the first one in passes the last one out
  sync();transit=clock[0];
 }
 // Everybody walks off and the stage stays empty until somebody is asked for.
 void exit_(){
  if(outside()==7)return;enlist(7,false);if(stacked())unstack();sync();float wait=0;for(int i:leftToRight(7&~outside())){leave(i,wait);wait+=.5f;}
  sync();transit=clock[0];
 }
 void entrance(int m){ // whoever is outside comes on, the far side first
  vector<int> v;for(int i=0;i<3;i++)if(m>>i&1)v.push_back(i);sort(v.begin(),v.end(),[&](int a,int b){return homeX[a]>homeX[b];});
  float wait=0;for(int i:v){enter(i,wait,lane(i));wait+=.6f;}sync();transit=clock[0];
 }
 void enlist(int slots,bool on){ // partners come in by the door and leave by it
  int m=0;for(int i=0;i<3;i++)if(slots>>i&1&&planWith[i]!=on)m|=1<<i;if(!m)return;
  if(stacked())unstack();sync();for(int i=0;i<3;i++)if(m>>i&1)planWith[i]=on;
  bool two=planWith[0]||planWith[1]||planWith[2];act(0,.001f,[=,this](float,bool first,bool){if(first)snow.aside(two);}); // couples need the middle of the stage
  vector<int> who;for(int i=0;i<3;i++)if(m>>i&1)who.push_back(i);float wait=0;
  if(on){sort(who.begin(),who.end(),[&](int a,int b){return homeX[a]>homeX[b];});
   for(int i:who){walk(i,home(i,planWith));take(i,open_,.4f);int j=i+3;
    act(j,.002f,[=,this](float,bool first,bool){if(first){Dancer n;n.goal=n.cur=stand_;n.mark=Donkey::spot(Donkey::away);n.off=n.air=n.riding=true;d[j]=n;costumes(1<<j);with[i]=withGoal[i]=true;}});
    enter(j,wait,home(j,planWith));wait+=.6f;}}
  else{sort(who.begin(),who.end(),[&](int a,int b){return d[a+3].mark.x<d[b+3].mark.x;});
   for(int i:who){int j=i+3;leave(j,wait);act(j,.002f,[=,this](float,bool,bool last){if(last){with[i]=withGoal[i]=false;d[j].off=d[j].air=d[j].riding=false;}});hold(i,wait+.5f);walk(i,lane(i));wait+=.55f;}}
  sync();transit=clock[0];
 }
 void both(int a,int b,float len,function<void(Dancer&q,int role,float u,V from)> f,V endA,V endB){
  clock[a]=clock[b]=max(clock[a],clock[b]);
  for(int k=0;k<2;k++){int i=k?b:a;V end=k?endB:endA;auto from=make_shared<V>();plan[i]=end;
   act(i,len,[=,this](float u,bool first,bool last){Dancer&q=d[i];if(first){*from=q.mark+q.slide;q.slide={};q.close=true;q.face=0;q.asleep=false;q.stiff=12;}
    f(q,k,u,*from);if(last){q.mark=end;q.spin=0;q.roll=M{};q.air=q.close=false;q.peak=q.stepGoal=q.whirlGoal=0;}});}
 }
 static V glide(V from,V to,V end,float T,float len){return T<len*.5f?mix(from,to,smooth(T/.8f)):mix(end,to,smooth((len-T)/.8f));}
 void waltz(int a,int b,V C,V ea,V eb,float turns){
  float len=1.6f+1.9f*turns;
  both(a,b,len,[=](Dancer&q,int k,float u,V from){float T=u*len,o=k?1.f:-1.f,in=min(smooth(T/.8f),smooth((len-T)/.8f)),th=tau*turns*mix(u,smooth(u),.6f);
   q.mark=glide(from,C+ry(th)*V{o*.31f,0,0},k?eb:ea,T,len);q.spin=th-o*.5f*pi*in;q.stepGoal=u<.97f?.7f:0;q.whirlGoal=u<.85f?.45f:0;
   Key g=pose(.925f+.025f*sn(T*6.3f),.05f*sn(T*3.1f),k?-.10f:-.02f,toeL,toeR,low,low,k?.16f:-.10f,k?-.10f:.02f);
   if(k){g.arm[0]={.40f,.44f,.30f};g.arm[1]={.15f,.44f,.44f};}else{g.arm[1]={.40f,.44f,.30f};g.arm[0]={.08f,.20f,.42f};g.foot[0]=flatL;g.foot[1]=flatR;g.height=.875f;}
   q.goal=in>.3f?g:open_;},ea,eb);
 }
 void twirl(int a,int b,V C,V ea,V eb,float turns){
  float len=1.8f+turns/1.5f;
  both(a,b,len,[=](Dancer&q,int k,float u,V from){float T=u*len,in=min(smooth(T/.8f),smooth((len-T)/.8f)),e=smooth((T-.8f)/(len-1.6f));
   q.mark=glide(from,C+(k?V{.24f,0,.04f}:V{-.27f,0,-.06f}),k?eb:ea,T,len);
   if(k){q.spin=tau*turns*e;q.whirlGoal=T>.7f&&T<len-1.1f?1:0;q.stiff=14;q.goal=T>.6f&&T<len-.8f?turning:open_;if(T>.6f&&T<len-.8f){q.goal.arm[0]={.13f,.95f,.02f};q.goal.arm[1]=first;}}
   else{q.spin=.65f*in;q.goal=pose(.88f,.05f,0,flatL,flatR,{.42f,.12f,.10f},in>.4f?Arm{.36f,.89f,.16f}:second,.15f,-.12f);}},ea,eb);
 }
 void lift(int a,int b,V C,V ea,V eb){
  const float len=7.2f;V A=C+V{0,0,-.18f};
  both(a,b,len,[=](Dancer&q,int k,float u,V from){
   float T=u*len,h=smooth((T-1.0f)/1.1f)*smooth((len-.9f-T)/1.1f),ph=.5f*pi*h+tau*smooth((T-1.9f)/3.4f); // up, once round, down
   float in=T<len*.5f?smooth(T/.8f):smooth((len-T)/.8f);V m=glide(from,A,k?eb:ea,T,len);q.spin=ph;
   if(!k){q.mark=m;q.stepGoal=h>.9f&&T<5.4f?.5f:0;q.stiff=13;
    q.goal=T<.7f?open_:T<1.05f||h<.02f?pose(.78f,0,.10f,flatL,flatR,{.17f,.16f,.38f},{.17f,.16f,.38f}):pose(.89f,0,-.02f,{-.20f,.03f,.10f,0},{.20f,.03f,.10f,0},fifth,fifth,0,-.16f);if(T>len-.8f)q.goal=open_;return;}
   V hip=A+ry(ph)*V{0,0,.40f*(1-h)}+Y*(.85f+1.14f*h);V floor_=glide(from,A+V{0,0,.40f},eb,T,len);
   q.air=T>.9f&&T<len-.9f;q.peak=deck+3.1f;q.stiff=10;
   if(q.air){q.mark=hip-Y*.85f;q.roll=rx(1.32f*h);}else{q.mark=floor_;q.roll=M{};}
   q.goal=T<.65f?open_:T<1.0f?plie:h>.25f?pose(.965f,0,-.30f,{-.05f,.62f,-.52f,1},{.05f,.06f,-.05f,1},second,second,0,-.45f):falling;(void)in;},ea,eb);
 }
 void dip(int a,int b,V C,V ea,V eb){
  const float len=4.0f;
  both(a,b,len,[=](Dancer&q,int k,float u,V from){float T=u*len,o=k?1.f:-1.f,in=min(smooth(T/.8f),smooth((len-T)/.8f));bool down=T>.9f&&T<2.9f;
   q.mark=glide(from,C+V{o*.27f-.08f,0,.05f},k?eb:ea,T,len);q.spin=-o*.5f*pi*in;q.stiff=7;
   if(!k)q.goal=down?pose(.74f,0,.52f,{-.17f,.03f,-.18f,0},{.17f,.03f,.24f,0},{.05f,.16f,.50f},{.14f,.34f,.46f},0,.12f):pose(.87f,0,0,flatL,flatR,{.08f,.20f,.42f},{.12f,.32f,.42f});
   else q.goal=down?pose(.70f,0,-.98f,flatL,{.10f,.42f,.34f,1},{.15f,.50f,.30f},{.42f,.66f,-.12f},.25f,-.55f):pose(.88f,0,-.05f,toeL,toeR,{.15f,.44f,.42f},low);
   if(in<.3f)q.goal=open_;},ea,eb);
 }
 static bool duo(const string&v){return v=="waltz"||v=="twirl"||v=="lift"||v=="dip"||v=="duet";}
 void duet(const string&v,int a,int b,V C,V ea,V eb,float n){
  if(v=="waltz"||v=="duet")waltz(a,b,C,ea,eb,n?n:2);
  if(v=="twirl"||v=="duet")twirl(a,b,C,ea,eb,n?n:2);
  if(v=="lift"||v=="duet")lift(a,b,C,ea,eb);
  if(v=="dip"||v=="duet")dip(a,b,C,ea,eb);
  take(a,open_,.4f);take(b,open_,.4f);
 }
 // The dancers a cue is for. part picks the man or the ballerina of a couple; without a couple it is always the lead.
 int bits(const Cue&c)const{
  if(group(c.verb)||c.verb=="cast"||c.verb=="exit"||c.verb=="pair"||c.verb=="apart")return 63;string part=c.str("part","");int m=0;
  if(duo(c.verb)&&c.arg.count("order"))return 63;
  for(int i=0;i<3;i++)if(c.mask>>i&1){if(!with[i])m|=1<<i;else if(duo(c.verb)||part=="")m|=9<<i;else m|=(isMan(i)==(part=="man"))?1<<i:8<<i;}
  return m;
 }
 // Moves for one dancer. n is that dancer's place in the canon.
 bool solo(const string&v,int i,int n,const Cue&c){
  float times=clamp(c.num("times",0),0.f,9.f);
  auto live=[&](float len,function<void(float,float)> f){act(i,len,[f,len](float u,bool,bool){f(u,u*len);});}; // called every frame
  if(auto own_=Move::all().find(v);own_!=Move::all().end()){own_->second(*this,i,n,c);return true;}
  if(v=="spin"){
   float k=times?times:3,len=.35f+k/1.75f;take(i,pose(.76f,0,.05f,{-.24f,.03f,-.12f,0},flatR,first,second),.38f,14);
   act(i,len,[=,this](float u,bool first,bool last){Dancer&q=d[i];if(first){q.goal=turning;q.stiff=15;}
    float e=u<.12f?u*u/.24f/.88f:u>.88f?1-sq(1-u)/.24f/.88f:(u-.06f)/.88f;q.spin=last?0:tau*k*e;q.whirlGoal=u<.86f?1:0;});
   take(i,open_,.6f);
  }else if(v=="wave"){
   live(times?times*.8f:2.4f,[=,this](float u,float s_){Dancer&q=d[i];q.stiff=16;q.goal=q.on>=0||above(i)>=0?q.goal:stand_;
    q.goal.arm[1]={.36f+.15f*sn(s_*9.5f),.84f,.18f};q.goal.arm[0]=low;q.goal.tilt=.14f*sn(s_*4.7f);q.goal.look=0;q.goal.nod=-.1f;});
   act(i,.3f,[=,this](float,bool,bool){d[i].goal.arm[1]=second;d[i].stiff=12;});
  }else if(v=="arms"){
   take(i,high,1.6f,9);
  }else if(v=="plie"){
   for(int k=0;k<(times?times:3);k++){take(i,plie,.36f);take(i,stand_,.36f);}
  }else if(v=="bow"){
   take(i,pose(.84f,0,.78f,flatL,flatR,{.34f,-.05f,.30f},{.34f,-.05f,.30f},0,.35f),1.5f,8);take(i,open_,.7f,8);
  }else if(v=="curtsey"){
   take(i,pose(.735f,0,.20f,crossed,flatR,{.52f,.10f,.22f},{.52f,.10f,.22f},0,.42f,.06f),1.5f,7);take(i,open_,.7f,8);
  }else if(v=="arabesque"){
   turn(i,1.18f);take(i,pose(.76f,0,.05f,flatL,flatR,first,first),.4f);
   take(i,pose(.955f,0,.32f,{-.05f,1.12f,-.86f,1},stand,behind,{.05f,.62f,.48f},0,-.42f),2.6f,7);turn(i,0);take(i,open_,.6f,9);
  }else if(v=="kick"){
   for(int k=0;k<(times?times:4);k++){int leg=k&1;
    Key a=pose(.93f,0,-.08f,leg?flatL:Foot{-.05f,1.42f,.74f,1},leg?Foot{.05f,1.42f,.74f,1}:flatR,{.50f,.22f,.05f},{.50f,.22f,.05f},0,-.05f);
    take(i,plie,.30f,16);take(i,a,.36f,17);}
   take(i,open_,.4f);
  }else if(v=="jump"){
   bool big=c.str("size","")=="big";float m=big?1.25f:.42f;
   for(int k=0;k<(times?times:big?1:3);k++){leap(i,[=,this]{return V{d[i].mark.x,deck,d[i].mark.z};},0,m,-1,0,0,big?pose(.965f,0,-.1f,{-.52f,.42f,.05f,1},{.52f,.42f,.05f,1},fifth,fifth,0,-.2f):falling);}
   take(i,open_,.35f);
  }else if(v=="flip"){
   for(int k=0;k<(times?times:1);k++)leap(i,[=,this]{return V{d[i].mark.x,deck,d[i].mark.z};},0,1.15f,-1,c.str("way","back")=="front"?1:-1);
   take(i,open_,.5f);
  }else if(v=="clap"){
   live(times?times*.4f:2.4f,[=,this](float,float s_){Dancer&q=d[i];q.stiff=26;float a=max(0.f,cs(s_*tau/.4f));q.goal=stand_;q.goal.arm[0]=q.goal.arm[1]={.02f+.24f*a,.42f,.40f};q.goal.nod=.06f*a;});
   act(i,.2f,[=,this](float,bool,bool){d[i].stiff=12;});
  }else if(v=="nod"||v=="shake"){
   live(1.5f,[=,this](float u,float s_){Dancer&q=d[i];q.stiff=20;(v=="nod"?q.goal.nod:q.goal.look)=(v=="nod"?.28f:.55f)*sn(s_*11)*s(1,.8f,u);});
  }else if(v=="shrug"){
   take(i,pose(.86f,0,-.03f,flatL,flatR,{.40f,.34f,.26f},{.40f,.34f,.26f},.15f,0,.30f,.1f),1.2f,13);take(i,stand_,.4f);
  }else if(v=="sleep"){
   act(i,1.4f,[=,this](float,bool first,bool){if(first){d[i].goal=slump;d[i].stiff=4;d[i].asleep=true;}});
  }else if(v=="wake"){
   take(i,high,.9f,6);take(i,open_,.5f);
  }else if(v=="freeze"){
   act(i,times?times:3,[=,this](float,bool first,bool last){if(first){d[i].goal=d[i].cur;d[i].vel=Key{};}d[i].still=!last;});
  }else if(v=="blow"){ // a kiss to the house
   take(i,pose(.88f,0,-.02f,flatL,flatR,low,{.03f,.62f,.30f},0,.05f,.1f),.7f,13);take(i,pose(.90f,0,-.06f,flatL,flatR,low,{.46f,.62f,.42f},.1f,-.16f,-.1f),1.0f,8);
  }else if(v=="forward"||v=="back"||v=="left"||v=="right"||v=="center"){
   V to=d[i].mark;if(v=="forward")to.z=-5.62f;if(v=="back")to.z=-6.55f;if(v=="left")to.x=max(-2.1f,to.x-1.3f);if(v=="right")to.x=min(2.1f,to.x+1.3f);if(v=="center")to.x=0;
   to.y=deck;walk(i,to);take(i,open_,.4f);
  }else return false;
  return true;
 }
 static bool group(const string&v){return v=="stack"||v=="unstack"||v=="circle"||v=="swap"||v=="line"||v=="gather"||v=="spread"||v=="ripple"||v=="cancan"||v=="leaps"||v=="dance"||v=="snowman"||v=="donkey";}
 // Moves that work while standing on somebody's head.
 static bool light(const string&v){return v=="wave"||v=="arms"||v=="nod"||v=="shake"||v=="ripple"||v=="freeze"||v=="spin"||v=="arabesque"||v=="blow";}
 // Returns false when the verb is not a dance move.
 bool perform_(const Cue&c){
  const string&v=c.verb;auto who=leftToRight(bits(c));bool couples=planWith[0]||planWith[1]||planWith[2];float n_=clamp(c.num("times",0),0.f,4.f);
  if(v=="exit"){exit_();return true;}
  if(v=="cast"){recast(c.mask,c.str("set","other"));return true;}
  if(v=="pair"||v=="apart"){enlist(c.mask,v=="pair");return true;}
  if(duo(v)||(v=="dance"&&couples)){
   string o=c.str("order",""),w=v=="dance"?"duet":v;
   if(o.size()==2&&o[0]!=o[1]&&o[0]>='0'&&o[0]<='2'&&o[1]>='0'&&o[1]<='2'){ // two of the leads
    int a=o[0]-'0',b=o[1]-'0',z=3-a-b;enlist(7,false);if(stacked())unstack();float side=d[z].mark.x<0||(z==0&&d[a].mark.x>d[z].mark.x)?-1.f:1.f;
    float o=snow.whole?-side*.85f:0;walk(z,{side*1.75f,deck,upstage-.05f});duet(w,a,b,{o-side*.35f,deck,upstage+.02f},{o-side*(snow.whole?.75f:1.05f),deck,upstage-.05f},{o+side*(snow.whole?0:.25f),deck,upstage+.05f},n_);return true;}
   int m=v=="dance"?(planWith[0]|planWith[1]<<1|planWith[2]<<2):c.mask;enlist(m,true);if(stacked())unstack();
   for(int s_=0;s_<3;s_++)if(m>>s_&1){int a=isManSoon(s_)?s_:s_+3,b=a<3?a+3:a-3;duet(w,a,b,middle(s_),home(a,planWith),home(b,planWith),n_);}
   return true;}
  if(couples&&group(v))enlist(7,false);
  if(stacked()&&v!="stack"&&(group(v)||!light(v))&&v!="ripple")unstack();
  if(v=="stack")stack(c);
  else if(v=="snowman")build();
  else if(v=="donkey")ride(c.mask==1?0:c.mask==4?2:1);
  else if(v=="unstack"){for(int i=0;i<3;i++)walk(i,lane(i));}
  else if(v=="line"||v=="gather"||v=="spread"){float w=v=="gather"?.60f:v=="spread"?1.28f:1;auto all=leftToRight(7);const float x[3]={-1.62f,0,1.62f};
   for(int k=0;k<3;k++)walk(all[k],{x[k]*w,deck,upstage-.05f});}
  else if(v=="swap"){
   auto pair=who.size()==2?who:leftToRight(7);size_t n=pair.size();vector<V> spots;for(int i:pair)spots.push_back({d[i].mark.x,deck,upstage});
   for(size_t k=0;k<n;k++){int i=pair[k];walk(i,spots[(k+1)%n],k+1==n&&n==3?2.5f:1.25f,true);take(i,open_,.3f);}}
  else if(v=="circle"){
   auto all=leftToRight(7);float turns=clamp(c.num("times",1),1.f,4.f);const float ph[3]={pi*7/6,.5f*pi,-pi/6};
   for(int k=0;k<3;k++)walk(all[k],{1.52f*cosf(ph[k]),deck,upstage+.50f*sinf(ph[k])});
   sync();
   for(int k=0;k<3;k++){int i=all[k];act(i,4.6f*turns,[=,this](float u,bool,bool last){
     float a=ph[k]-tau*turns*smooth(u)*.5f-tau*turns*u*.5f;Dancer&q=d[i];q.mark={1.52f*cosf(a),deck,upstage+.50f*sinf(a)};
     q.goal=high;q.goal.arm[0]=sn(a)>0?fifth:second;q.goal.arm[1]=sn(a)>0?second:fifth;q.stiff=7;q.stepGoal=last?0:1;q.face=last?0:.32f*sn(a);});
    plan[i]={1.52f*cosf(ph[k]),deck,upstage};walk(i,{k==0?-1.62f:k==1?0:1.62f,deck,upstage});}}
  else if(v=="ripple"){
   for(int k=0;k<2;k++){int n=0;for(int i:leftToRight(7)){hold(i,n++*.28f);act(i,.6f,[=,this](float,bool first,bool){if(first){d[i].goal.arm[0]=d[i].goal.arm[1]=fifth;d[i].goal.height=.95f;d[i].stiff=11;}});
     act(i,.5f,[=,this](float,bool first,bool){if(first)d[i].goal.arm[0]=d[i].goal.arm[1]=second;});}sync();}}
  else if(v=="cancan"){Cue g{"gather",7,{}};perform_(g);sync();Cue k{"kick",7,{{"times","8"}}};int n=0;for(int i:leftToRight(7))solo("kick",i,n++,k);}
  else if(v=="leaps"){ // grand jete to the next place; the last one runs round behind
   auto all=leftToRight(7);Key split=pose(.965f,0,.05f,{-.04f,.80f,-.88f,1},{.04f,.80f,.88f,1},ahead,behind,0,-.1f);
   for(int k=0;k<3;k++){int i=all[k];
    if(k==2){V back{0,deck,-6.60f};walk(i,back,2.2f);walk(i,{-1.62f,deck,upstage},2.2f);}
    else{V to{k==0?0:1.62f,deck,upstage+.15f};hold(i,(1-k)*.55f);turn(i,1.35f);plan[i]=to;leap(i,[=]{return to;},0,.62f,-1,0,0,split);turn(i,0);take(i,open_,.4f);}}}
  else if(v=="dance"){
   static const char*const steps[]={"leaps","circle","spin","swap","arabesque","jump","ripple","kick"};
   for(int k=0;k<3;k++){Cue g{steps[hash32(uint32_t(count*7+k*3+1))%8],7,{}};perform_(g);sync();}}
  else{
   int n=0;bool any=false;for(int i:who){hold(i,who.size()>1&&v!="clap"&&v!="kick"&&v!="freeze"?.13f*n:0);any|=solo(v,i,n,c);n++;}
   return any;}
  return true;
 }
 // Lights, camera, costumes. They take effect at once.
 bool stage(const Cue&c){
  const string&v=c.verb;string col=c.str("color","");auto it=palette.find(col);
  auto rel=[&](V a,float x){float m=max({a.x,a.y,a.z});return mix(V{1,1,1},a/m*1.35f,x);};
  if(v=="light"){disco=col=="disco";
   if(it!=palette.end()&&col!="black"){tintGoal=col=="white"?V{1,1,1}:rel(it->second,.86f);V w=it->second/255;washGoal=col=="white"?V{1,1,1}:V{w.x*1.3f,w.y*5.5f,w.z*1.7f};}
   else if(!disco){tintGoal=washGoal={1,1,1};}}
  else if(v=="dim"){houseGoal=.05f;spotGoal=.75f;}
  else if(v=="bright"){houseGoal=.85f;spotGoal=1;}
  else if(v=="blackout"){houseGoal=0;spotGoal=0;}
  else if(v=="normal"){houseGoal=.22f;spotGoal=1;tintGoal=washGoal={1,1,1};disco=false;shot="auto";tempo=1;}
  else if(v=="snow")snow.start(t);
  else if(v=="thaw")snow.stop(t);
  else if(v=="piano"){float gap[2]={9,9};for(int k=0;k<2;k++){for(int i=0;i<6;i++)if(here(i))gap[k]=min(gap[k],abs(d[i].mark.x+d[i].slide.x-(k?.97f:-.97f)));if(snow.whole)gap[k]=min(gap[k],abs(snow.place.x-(k?.97f:-.97f)));}piano.come(gap[1]>gap[0]+.08f?1:-1);} // where he will be seen
  else if(v=="hoist")piano.leave();
  else if(v=="melt")snow.away();
  else if(v=="frosty"){ // the snowman's own cues; before he is built they wait for him
   string w=c.str("move","sway");int n=int(c.num("times",0));if(w=="tutu"||w=="bare")snow.tutuGoal=w=="tutu";
   else snow.dance(w,w=="spin"?.8f+.7f*(n?n:2):w=="jump"?.62f*(n?n:3):w=="kick"?.5f*(n?n:6):w=="flip"?1.7f:w=="bow"?1.8f:w=="sway"?6:w=="left"||w=="right"||w=="center"?1.3f:2.4f,n?n:w=="spin"?2:w=="kick"?6:3);}
  else if(v=="petals"){petals.push_back(t);if(petals.size()>3)petals.erase(petals.begin());}
  else if(v=="camera"){shot=c.str("shot","auto");star=c.mask==7?leftToRight(7)[1]:leftToRight(c.mask)[0];}
  else if(v=="tempo"){tempo=clamp(c.num("rate",1),.35f,1.9f);}
  else if(v=="dress"){if(it!=palette.end())for(int i:leftToRight(c.mask*9)){d[i].tulleGoal=mix(it->second,V{255,250,240},.42f);d[i].bodiceGoal=it->second*.82f;}}
  else if(v=="cast"&&t<.1f){string s_=c.str("set","other");for(int i=0;i<3;i++)if(c.mask>>i&1)man_[i]=manGoal[i]=s_=="men"||(s_=="other"&&!manGoal[i]);costumes();solve();} // before the show; later they walk (recast)
  else if(v=="exit"&&t<.1f){for(int i=0;i<3;i++){Dancer&q=d[i];q.off=q.air=q.riding=true;q.mark=Donkey::spot(Donkey::away);}solve();} // the show opens on an empty stage
  else if(v=="tutu"){tutus=c.str("on","1")!="0";snow.tutuGoal=tutus;}
  else if(v=="improv"){improv=c.str("on","1")!="0";}
  else return false;
  return true;
 }
 // "verb who key=value ... & verb who ..." : parts joined by & start together when their dancers differ.
 void tell(const string&line){
  stringstream parts(line);string part;bool dance=false;string group_;
  while(getline(parts,part,'&')){
   stringstream in(part);Cue c;string who,kv;if(!(in>>c.verb))continue;in>>who;int m=0;for(char ch:who)if(ch>='0'&&ch<='2')m|=1<<(ch-'0');if(m)c.mask=m;
   while(in>>kv){auto e=kv.find('=');if(e!=string::npos)c.arg[kv.substr(0,e)]=kv.substr(e+1);}
   if(c.verb=="stop"){queue.clear();stop();continue;}
   if(c.verb=="begin"){ // from the top: everything as on the first evening, and an empty stage
    queue.clear();stop();for(const char*v:{"normal","thaw","melt","hoist"})stage(Cue{v,7,{}});stage(Cue{"tutu",7,{{"on","0"}}});stage(Cue{"improv",7,{{"on","1"}}});petals.clear();
    const V first_[3][2]={{rgb(0xd9a441),rgb(0xf0dcc0)},{sea,aqua},{violet,lilac}};for(int i=0;i<6;i++){d[i].bodiceGoal=isMan(i)?menMain[i%3]:first_[i%3][0];d[i].tulleGoal=first_[i%3][1];}
    own=false;dance=true;queue.push_back({"exit",7,{{"with","0"}}});continue;}
   if(stage(c))continue;
   if(own){stop();own=false;}
   c.arg["with"]=dance?"1":"0";dance=true;if(queue.size()<24)queue.push_back(c);
  }
 }
 // Drops what is planned. Dancers in the air finish their jump first.
 void stop(){
  if(t<transit){erase_if(acts,[&](const Act&a){return !a.begun&&a.a>=transit-1e-3f;});busy=transit;return;} // whoever is on the way in or out finishes the walk
  float end=t;for(auto&a:acts)if(a.begun&&d[a.who].air)end=max(end,a.b+.3f);
  erase_if(acts,[&](const Act&a){return !d[a.who].air||(!a.begun&&a.a>end);});
  for(auto&q:d)q.peak=q.air?q.peak:0;
  for(auto&q:d)if(!q.air){q.yaw+=remainderf(q.spin,tau);q.spin=0;q.stepGoal=q.whirlGoal=q.face=0;q.still=q.close=false;q.goal=q.on<0?stand_:q.goal;}
  if(donkey.on){bool up=false;for(auto&q:d)up|=q.riding;donkey.flee=!up;} // nobody on it yet: off it goes
  if(!snow.whole)snow.away(); // half built: it sinks away
  if(!stacked())tall=0;busy=end;now="ready";last=t;
 }
 void next(){
  if(t<busy)return;
  if(!acts.empty())return;
  if(queue.empty()){
   if(now!="ready"&&now!="resting"){now="ready";last=t;}
   bool asleep=d[0].asleep&&d[1].asleep&&d[2].asleep;
   if(improv&&!asleep&&!outside()&&t-last>(stacked()?9:6)){ // nobody is asking: they amuse themselves
    static const char*const free[]={"spin","leaps","wave","arabesque","circle","jump","ripple","swap","curtsey","kick"},*const up[]={"wave","ripple","arms"};
    uint32_t h=hash32(++count*2654435761u);static const char*const two[]={"waltz","twirl","lift","dip","wave"};bool c_=with[0]||with[1]||with[2];string v=stacked()?up[h%3]:c_?two[h%5]:free[h%10];queue.push_back({v,c_?with[0]|with[1]<<1|with[2]<<2:h>>8&1?7:1<<(h>>9)%3,{{"with","0"},{"own","1"}}});
   }else return;
  }
  for(int i=0;i<6;i++){clock[i]=t;plan[i]=d[i].mark;}copy(withGoal,withGoal+3,planWith);
  int need=bits(queue.front());for(size_t k=1;k<queue.size()&&queue[k].arg["with"]=="1";k++)need|=bits(queue[k]);
  if(int m=outside()&need;m&&queue.front().verb!="cast"&&queue.front().verb!="exit"){own=false;now="entrance";entrance(m);busy=*max_element(clock,clock+6);return;} // first they walk on, then they do it
  own=queue.front().arg.count("own");now="";count++;int used=0;
  do{
   Cue c=queue.front();queue.erase(queue.begin());int m=bits(c);
   if(used&m){queue.insert(queue.begin(),c);queue.front().arg["with"]="0";break;}
   if(c.verb!="sleep"&&c.verb!="stack")for(int i=0;i<6;i++)if(m>>i&1)d[i].asleep=false;
   if(c.verb=="stack")for(auto&q:d)q.asleep=false;
   if(perform_(c)){now+=(now.empty()?"":" + ")+c.verb;used|=m;}
  }while(!queue.empty()&&queue.front().arg["with"]=="1");
  busy=*max_element(clock,clock+6);if(now.empty())now="ready";
  if(snow.whole&&(used&7)==7)snow.join(now,busy-t); // everybody dances: so does he
 }
 // ---- one frame ----
 void idle(int i){
  Dancer&q=d[i];if(q.asleep){q.goal=slump;q.stiff=4;return;}
  float beat=t*1.5f+.1f*i,bar=beat/3;int up=above(i);
  if(q.on>=0||up>=0){ // holding the tower together
   Key k=q.on>=0?pose(.93f,0,0,{-.045f,.015f,0,1},{.045f,.015f,0,1},second,second,0,-.02f):pose(.86f,0,-.02f,{-.24f,.03f,.10f,0},{.24f,.03f,.10f,0},fifth,fifth,0,-.02f);
   if(up>=0)k.arm[0]=k.arm[1]=fifth;else{k.arm[0].y+=.16f*sn(t*2.3f+i);k.arm[1].y-=.16f*sn(t*2.3f+i);}
   k.lean=.03f*sn(t*1.9f+i);q.goal=k;q.stiff=8;return;}
  static const Arm port[4]={low,first,second,second};int b=int(bar)&3;
  Key k=stand_;k.height=.878f-.030f*sq(sn(pi*beat));k.arm[0]=port[b];k.arm[1]=port[(b+(i%3==0))&3];
  k.lean=.045f*sn(pi*bar);k.tilt=-.06f*sn(pi*bar);k.look=.16f*sn(t*.6f+i*2);k.nod=-.06f;q.goal=k;q.stiff=6.5f;
 }
 static void spring(float&x,float&v,float to,float w,float h){float e=expf(-w*h),g=x-to,c=v+w*g;x=to+(g+c*h)*e;v=(v-w*c*h)*e;}
 void solve(){
  int order[6]={0,1,2,3,4,5};sort(order,order+3,[&](int a,int b){return level(a)<level(b);});
  for(int i:order){
   Dancer&q=d[i];Puppet&u=p[i];
   if(q.on>=0)q.mark=crown(q.on);
   Key k=q.cur;
   for(int j=0;j<2;j++){float b=max(0.f,sn(t*32+j*pi+i));k.foot[j].y+=.028f*b*q.step;k.foot[j].z+=(j?.03f:-.03f)*q.step;}
   int n=level(i);bool tower=n>0||above(i)>=0;
   float a=tower&&!q.air?.016f+q.sway:0;
   M tilt=rz(a*sn(t*2.6f+n*1.9f)*(n?1.f:.45f))*rx(a*.6f*sn(t*2.1f+n*2.3f));
   u.f=t*24;u.who=i;u.whirl=q.whirl;u.bodice=q.bodice;u.tulle=q.tulle;u.mark=q.mark+q.slide;
   M root=tilt*ry(q.yaw+q.spin);
   if(q.air){V c=u.mark+Y*.85f;root=q.roll.x.x==1&&q.roll.y.y==1?root:ry(q.yaw+q.spin)*q.roll;u.mark=c-root*V{0,.85f,0};}
   u.solve(k,root,fmodf(t*24+i*53,150)+130); // a blink or two in every few seconds
   if(q.asleep)u.blink=max(u.blink,s(.45f,.60f,q.cur.nod));
  }
 }
 void step(){
  float h=tempo/rate;t+=h;next();
  for(int i=0;i<6;i++){bool any=false;for(auto&a:acts)any|=a.who==i;if(!any&&!d[i].still)idle(i);}
  for(size_t k=0;k<acts.size();k++){auto&a=acts[k];if(t<a.a)continue;
   bool first=!a.begun,last_=t>=a.b;a.begun=true;a.go(last_?1:sat((t-a.a)/max(1e-6f,a.b-a.a)),first,last_);if(last_)a.b=-1;}
  erase_if(acts,[](const Act&a){return a.b<0;});
  for(int i=0;i<6;i++){Dancer&q=d[i];
   Key g=q.goal;if(above(i)>=0){g.nod=0;g.look*=.25f;g.tilt=0;g.pitch*=.3f;} // steady the head somebody stands on
   for(int c=1;c<channels;c++)spring(reinterpret_cast<float*>(&q.cur)[c],reinterpret_cast<float*>(&q.vel)[c],reinterpret_cast<const float*>(&g)[c],q.stiff,h);
   spring(q.yaw,q.yawVel,q.face,8,h);
   q.whirl=mix(q.whirl,q.whirlGoal,1-expf(-6*h));q.step=mix(q.step,q.stepGoal,1-expf(-9*h));q.sway*=expf(-.8f*h);
   q.tulle=mix(q.tulle,q.tulleGoal,1-expf(-2.5f*h));q.bodice=mix(q.bodice,q.bodiceGoal,1-expf(-2.5f*h));
  }
  auto apart=[&](int i,int j){return !here(i)||!here(j)||d[i].on>=0||d[j].on>=0||d[i].air||d[j].air||(d[i].close&&d[j].close);};
  V push[6];for(int i=0;i<6;i++)for(int j=i+1;j<6;j++){ // skirts need room
   if(apart(i,j))continue;
   V g=d[j].mark-d[i].mark;g.y=0;float l=len(g);if(l<.92f){V n=l>.02f?g/l:X;float o=(.92f-l)*.6f;push[i]+=n*-o;push[j]+=n*o;}}
  for(int i=0;i<6;i++){V m=d[i].mark+push[i];push[i].z=clamp(m.z,max(-6.66f,piano.front(m.x)),-5.52f)-d[i].mark.z;
   if(snow.solid()&&!d[i].close){V c=snow.clear(m,m.x+d[i].slide.x-snow.place.x);push[i].x+=c.x-m.x;push[i].z+=c.z-m.z;}
   V go=d[i].on>=0||d[i].air?V{}:mix(d[i].slide,push[i],1-expf(-12*h)),by=go-d[i].slide;float l=len(by);d[i].slide=l>.13f&&snow.any()&&!d[i].air?d[i].slide+by*(.13f/l):go;}
  for(int pass=0;pass<12;pass++)for(int i=0;i<6;i++)for(int j=i+1;j<6;j++){ // and whatever the paths say, never closer than this
   if(apart(i,j))continue;
   V a=d[i].mark+d[i].slide,b=d[j].mark+d[j].slide,g=b-a;g.y=0;float l=len(g);if(l>=.66f)continue;
   V n=l>.02f?g/l:X;float o=min(.10f,(.66f-l)*.5f);
   auto shove=[&](Dancer&q,V m){V p_=q.mark+q.slide+m;p_.z=clamp(p_.z,max(-6.72f,piano.front(p_.x)),-5.45f);p_.x=clamp(p_.x,-2.3f,2.3f);q.slide=p_-q.mark;q.slide.y=0;};
   shove(d[i],n*-o);shove(d[j],n*o);}
  solve();
  float r=1/rate;
  int long_=man_[1]?1:4;if(here(long_)&&!d[long_].off)mane.step(p[long_],h);else mane.live=false;
  tint=mix(tint,tintGoal,1-expf(-3*r));wash=mix(wash,washGoal,1-expf(-3*r));spot=mix(spot,spotGoal,1-expf(-2.5f*r));house=mix(house,houseGoal,1-expf(-2.5f*r));
  snow.lo=-1.6f;snow.hi=1.6f;for(auto&q:d){V p=q.mark+q.slide;if(abs(p.z-snow.place.z)>.8f)continue; // he keeps out of whoever stands beside him
   if(p.x<snow.place.x)snow.lo=max(snow.lo,p.x+.95f);else snow.hi=min(snow.hi,p.x-.95f);}
  snow.step(h,t);donkey.step(h);piano.step(h);frameUp(r);
 }
 void frameUp(float r){ // a camera operator: keeps everybody in the picture
  V lo{99,99,99},hi{-99,-99,-99};for(int i=0;i<6;i++)if(here(i)&&!d[i].off)for(auto&u=p[i];V v:{u.head,u.mark,u.hand[0],u.hand[1]}){if(d[i].riding)v.x=clamp(v.x,-2.9f,2.9f);lo={min(lo.x,v.x),min(lo.y,v.y),min(lo.z,v.z)};hi={max(hi.x,v.x),max(hi.y,v.y),max(hi.z,v.z)};}
  if(lo.x>50){lo={-2,deck,upstage};hi={2,deck+1.8f,upstage};} // an empty stage
  float peak=0;for(auto&q:d)peak=max(peak,q.peak);
  float top=max({hi.y+.45f,deck+tall,peak+.35f}),w=max(6.4f,2*max(abs(lo.x),abs(hi.x))+1.5f),cy,ratio=1.12f,x=.9f*sn(t*.11f),y=1.55f;V look{0,0,upstage};
  float need=max(top-deck+.75f,2.6f);w=max(w,need*2.32f);cy=deck-.32f+.5f*w/2.32f;
  if(shot=="close"){V h=p[star].head;h.x=clamp(h.x,-2.9f,2.9f);look={h.x,0,h.z};cy=h.y-.12f;w=2.7f;ratio=.80f;x=h.x+.35f*sn(t*.2f);y=h.y+.05f;}
  else if(shot=="wide"){w=max(w,14.5f);cy=3.1f;y=2.3f;ratio=1.35f;}
  else if(shot=="side"){x=-4.6f;w=max(6.2f,w*.92f);y=1.2f;}
  else if(shot=="top"){x=-4.4f;y=5.2f;w=max(6.6f,w*.95f);cy=1.2f+.3f*(top-2.6f);}
  else if(shot=="orbit"){x=5.0f*sn(t*.35f);w=max(6.6f,w);y=1.9f+.7f*sn(t*.23f);}
  look.y=cy;float D=w/ratio,off=clamp(x-look.x,-D*.8f,D*.8f);V e{look.x+off,y,look.z+sqrtf(max(1.f,D*D-off*off))};e.z=min(e.z,7.2f);
  if(cut){eye=e;at=look;wide=w;cut=false;}
  const float k=shot=="close"?5.5f:peak>0?4.6f:2.3f;for(auto q:{array<float*,3>{&eye.x,&eyeVel.x,&e.x},{&eye.y,&eyeVel.y,&e.y},{&eye.z,&eyeVel.z,&e.z},{&at.x,&atVel.x,&look.x},{&at.y,&atVel.y,&look.y},{&at.z,&atVel.z,&look.z}})spring(*q[0],*q[1],*q[2],k,r);
  spring(wide,wideVel,w,k,r);
 }
 void shoot(Stage&g){
  room(g);float up=upstage;
  g.view(eye,at,wide*len(eye-at)/max(.1f,len(V{at.x,at.y,up}-eye)),{at.x,1.4f,up},shot=="close"?9:4);g.keep=1.3f;
  float top=0;for(int i=0;i<6;i++)if(here(i))top=max(top,p[i].head.y);float big=s(2.4f,6,top);
  g.sun({-.26f,.74f,.62f},{0,mix(1.5f,3.f,big),up},mix(8.2f,11.f,big));
  g.near=spot;V hue=tint;if(disco)hue=V{.75f+.6f*sn(t*2.2f),.75f+.6f*sn(t*2.2f+2.1f),.75f+.6f*sn(t*2.2f+4.2f)};
  for(int i=0;i<3;i++){g.spot[i]=(with[i]?(p[i].base+p[i+3].base)*.5f-Y*.87f:p[i].mark)+Y*.95f;g.spot[i].x=clamp(g.spot[i].x,-2.6f,2.6f);g.spotI[i]=spot;}
  g.spotR=with[0]||with[1]||with[2]?1.25f:1.02f;g.spotTint=hue;g.washTint=disco?hue*1.3f:wash;
  g.house=house;g.zenith=g.horizon=rgb(0x3a261a)*(.3f+.7f*house);g.windows=.55f+.5f*house;g.wash=.72f;g.haze=20*(1-.35f*big);g.exposure=s(-.1f,.6f,t);
  g.edge={.72f,.60f,.95f};g.ground=rgb(0xdd798b);g.sky=rgb(0xc9d3ee);g.key={1.02f,.93f,.76f};g.fill=.113f;g.ambient=.258f;
  g.grain=1.2f;g.vignette=.4f;g.fogStart=3;g.fogEnd=22;g.fogAmount=.10f;g.fogColour=rgb(0x2a1c3c);g.bloom=.11f;
  dressing(g);for(int i=0;i<6;i++)if(here(i)&&!d[i].off){if(isMan(i))man(g,p[i],i%3,tutus,i%3==1?&mane:nullptr);else doll(g,p[i]);}
 }
 void dressing(Stage&g){
  snow.draw(g,t);donkey.draw(g,t);piano.draw(g,t);
  for(int i=0;i<13;i++){V a{(i-6)*.44f,deck,-5.19f};g.ell(METAL,a+V{0,.035f,.035f},{.075f,.06f,.022f},gold,{},14);g.ell(WINDOW,a+V{0,.03f,-.005f},{.026f,.03f,.026f},rgb(0xffd9a0)*(.25f+.8f*spot),{},10);}
  for(size_t b=0;b<petals.size();b++)for(int i=0;i<150;i++){
   uint32_t k=i*31+uint32_t(petals[b]*977);float a=t-petals[b]-rnd(k+7)*3.5f;if(a<0)continue;
   float v=.85f+.3f*rnd(k+3),sp=1.8f+1.2f*rnd(k+4),y=6.4f-a*v,w=a*sp+i;bool down=y<deck+.012f;if(down){w=(6.4f-deck)/v*sp+i;y=deck+.012f;}
   if(a>30)continue;V q{(rnd(k+1)-.5f)*4.9f+.16f*sn(w),y,upstage+(rnd(k+2)-.55f)*1.75f+.09f*cs(w*.8f)};float z=s(30,27,a);
   g.ell(SILK,q,V{.052f,.007f,.040f}*z,i%3?rgb(0xc42448):rgb(0xf4a3ad),down?ry(w):ry(w)*rx(.9f*sn(w*1.3f)),8);}
 }
 string status()const{
  int m=manGoal[0]+manGoal[1]+manGoal[2];string s_=string("{\"cast\":\"")+(m==3?"men":m?"mixed":"ballerinas")+"\",\"pairs\":\""+(with[0]?"0":"")+(with[1]?"1":"")+(with[2]?"2":"")+"\",\"now\":\""+now+"\",\"queued\":"+to_string(queue.size())+",\"empty\":"+(outside()==7?"true":"false")+",\"stacked\":"+(stacked()?"true":"false")+",\"height\":";
  int n=1;for(int i=0;i<3;i++)n=max(n,level(i)+1);s_+=to_string(n)+",\"order\":[";auto o=leftToRight(7);for(int k=0;k<3;k++)s_+=(k?",":"")+to_string(o[k]);
  s_+="],\"levels\":[";for(int k=0;k<3;k++)s_+=(k?",":"")+to_string(level(k));
  return s_+"],\"snow\":"+(snow.falling?"true":"false")+",\"snowman\":"+(snow.whole?"true":"false")+",\"piano\":"+(piano.any()?"true":"false")+",\"improvising\":"+(own?"true":"false")+",\"camera\":\""+shot+"\",\"t\":"+to_string(t)+"}";
 }
};
#include "moves/all.hpp"
}
