// Three marionettes on the stage of the Great Hall, Boulder Odd Fellows Lodge. 720 frames, 24 fps.
// Music runs at 90 bpm in three: one beat is 16 frames, one bar is 48.
// Stage axes: x right as the audience sees it, y up, z towards the audience, metres.
#include "cast.hpp"
namespace D{
struct Line{
 V a,b;float L;
 V at(float t){
   // Solve the catenary in the vertical plane through both eyelets.
   V dx=b-a;dx.y=0;
   double d=len(dx),h=b.y-a.y;
   if(control||d<.0001||len(b-a)>L-.001f)return mix(a,b,t);
   double ratio=sqrt(max(.0001,L*L-h*h))/d;
   double lo=.0001,hi=16;
   for(int i=0;i<20;i++){double u=.5*(lo+hi);if(sinh(u)/u>ratio)hi=u;else lo=u;}
   double z=(lo+hi)*.5,c=d/(2*z),q=.5*d-c*asinh(h/(2*c*sinh(z)));
   // Arc-length sampling protects a nearly vertical loop at the turn.
   double x=q+c*asinh(t*L/c-sinh(q/c));
   return a+dx*(float)(x/d)+Y*(float)(c*(cosh((x-q)/c)-cosh(q/c)));
 }
};
// ---- choreography ----
const vector<Key> score={
 {  0,.70f, .07f,.46f,0,{flatL,flatR},{hang,hang}, .10f,.62f, .17f,0},
 { 84,.70f, .07f,.46f,0,{flatL,flatR},{hang,hang}, .10f,.62f, .17f,0},
 {104,.76f,-.04f,.26f,0,{flatL,flatR},{low,hang},-.10f,.40f,-.12f,0},
 {132,.872f,0,.0f,0,{flatL,flatR},{low,low},0,-.08f,0,.2f},
 {150,.872f,0,.0f,0,{flatL,flatR},{low,low},0,-.02f,.05f,.2f},
 {172,.872f,0,.0f,0,{flatL,flatR},{first,first},0,.10f,0,.3f},
 {194,.85f,.05f,0,0,{tendu,flatR},{second,second},.45f,-.05f,-.08f,.4f},
 {208,.79f,0,.03f,0,{flatL,flatR},{low,low},.1f,.14f,0,.4f},
 {224,.965f,0,-.02f,0,{toeL,toeR},{first,first},0,-.05f,0,.4f},
 {242,.965f,-.03f,-.05f,0,{toeL,toeR},{fifth,fifth},-.25f,-.24f,.06f,.5f},
 {262,.965f,0,-.02f,0,{toeL,toeR},{second,second},.2f,-.08f,0,.5f},
 {284,.872f,0,0,0,{flatL,flatR},{low,low},0,.05f,0,.3f},
 {304,.87f,.04f,0,.0f,{flatL,flatR},{low,wonder},.42f,-.02f,.08f,.2f},
 {330,.87f,.05f,-.02f,.0f,{flatL,flatR},{offer,{.22f,.70f,.34f}},.40f,-.18f,.08f,.8f},
 {352,.87f,0,-.05f,0,{flatL,flatR},{second,second},0,-.16f,0,1},
 {374,.75f,0,.05f,0,{{-.24f,.03f,-.12f,0},flatR},{first,second},-.1f,.04f,0,1},
 {388,.965f,0,0,0,{passe,stand},{first,first},0,-.03f,0,1},
 {448,.965f,0,0,0,{passe,stand},{first,first},0,-.03f,0,1},
 {462,.80f,0,.03f,0,{{-.24f,.03f,-.12f,0},flatR},{second,second},0,.0f,0,1},
 {480,.965f,0,0,0,{toeL,toeR},{first,first},.0f,.0f,0,1},
 {504,.965f,.05f,-.03f,0,{toeL,toeR},{fifth,second},.3f,-.14f,.05f,1},
 {534,.965f,-.05f,-.03f,0,{toeL,toeR},{second,fifth},-.3f,-.14f,-.05f,1},
 {556,.965f,0,-.03f,0,{toeL,toeR},{fifth,fifth},0,-.18f,0,1},
 {572,.90f,0,0,0,{{-.11f,.02f,.07f,.5f},{.11f,.02f,.07f,.5f}},{second,second},0,-.05f,0,1},
 {588,.78f,0,.05f,0,{flatL,flatR},{low,first},.1f,.10f,0,1},
 {610,.955f,0,.30f,0,{back,stand},{behind,ahead},0,-.38f,0,1},
 {646,.955f,0,.35f,0,{{-.05f,1.13f,-.86f,1},stand},{behind,{.05f,.62f,.48f}},0,-.46f,0,1},
 {666,.872f,0,0,0,{flatL,flatR},{second,second},0,-.08f,0,1},
 {690,.735f,.0f,.20f,0,{crossed,flatR},{{.52f,.10f,.22f},{.52f,.10f,.22f}},0,.42f,.06f,1},
 {706,.735f,.0f,.20f,0,{crossed,flatR},{{.52f,.10f,.22f},{.52f,.10f,.22f}},0,.40f,.06f,1},
 {734,.80f,.0f,.02f,0,{crossed,flatR},{second,second},0,-.10f,0,1},
};
Key perform(float t){ // cubic through the keys, flat where a value turns or holds
 int i=0;while(i+2<(int)score.size()&&score[i+1].at<=t)i++;
 auto v=[&](int k,int c){return reinterpret_cast<const float*>(&score[clamp(k,0,(int)score.size()-1)])[c];};
 float h=v(i+1,0)-v(i,0),u=sat((t-v(i,0))/h);Key out{};
 auto slope=[&](int k,int c){
  if(k==0||k==(int)score.size()-1)return 0.f;
  float a=(v(k,c)-v(k-1,c))/(v(k,0)-v(k-1,0)),b=(v(k+1,c)-v(k,c))/(v(k+1,0)-v(k,0));
  return a*b<=0?0.f:2*a*b/(a+b);};
 for(int c=1;c<channels;c++){
  float a=v(i,c),b=v(i+1,c),p=slope(i,c)*h,q=slope(i+1,c)*h;
  reinterpret_cast<float*>(&out)[c]=a+u*(p+u*((3*(b-a)-2*p-q)+u*(p+q-2*(b-a))));
 }
 return out;
}
// When the strings let go. The gold wrist thread is last.
constexpr float freed[5]={346,318,300,306,332};
float lag(int who){return who==0?0.f:who==1?7.f:12.f;} // centre, left, right: a short canon
struct Pose:Puppet{
 M crosspiece;V rig,thread[5],point[5];
 Pose(float frame,int which){
  f=frame;who=which;
  const V colour[3][2]={{rgb(0xd9a441),rgb(0xf0dcc0)},{sea,aqua},{violet,lilac}};bodice=colour[who][0];tulle=colour[who][1];
  float t=f<470?f-lag(who):f-lag(who)*s(560,470,f); // unison from the ring onwards
  Key k=perform(t);
  // Marks: a line, a third of a turn round a shallow ring, and the line again with the places changed.
  float side=who==0?0.f:who==1?-1.f:1.f,ring=pulse(478,504,546,575,f);
  float phase=who==0?.5f*pi:who==1?pi*7/6:-pi/6,go=-tau/3*smooth((f-482)/84),after=s(512,544,f);
  side=mix(side,who==0?1.f:who==1?0.f:-1.f,after);
  V lane{side*1.62f,deck,upstage-.10f*abs(side)},orbit{1.52f*cosf(phase+go),deck,upstage+.53f*sinf(phase+go)};
  mark=mix(lane,orbit,ring);
  // Three turns, spotting the audience, then quarter profile for the arabesque.
  float spin=sat((t-384)/68),turns=tau*3*(spin<.12f?spin*spin/.24f/.88f:spin>.88f?1-sq(1-spin)/.24f/.88f:(spin-.06f)/.88f);
  if(spin<=0||spin>=1)turns=0;
  float yaw=turns+.32f*ring*sn(phase+go)-.16f*side*s(300,140,f)+1.18f*pulse(584,604,650,668,f)+.42f*s(668,688,f)*(side<-.5f?1:side>.5f?-1:0);
  yaw+=.05f*sn(f*.05f+who*2)*s(60,120,f);
  whirl=pulse(384,400,440,458,t)+.35f*pulse(484,500,560,580,f);
  float flutter=pulse(480,492,564,576,f);
  for(int j=0;j<2;j++){ // bourree: tiny alternating steps while the marks travel
   float b=max(0.f,sn(f*1.35f+j*pi+who));k.foot[j].y+=.026f*b*flutter;k.foot[j].z+=(j?.03f:-.03f)*flutter;}
  solve(k,ry(yaw),t);
  // The wooden cross leads the arms, then flies out once the last string is off.
  float lift=cue(t,{{84,2.36f},{132,2.62f},{172,2.60f},{194,2.68f},{208,2.55f},{242,2.86f},{284,2.66f},{352,2.70f}});
  lift+=6.6f*sq(s(352,430,t));
  rig=mark+V{.05f*sn(f*.07f+who),lift,.10f};
  crosspiece=rz(.22f*(hand[1].y-hand[0].y)+.03f*sn(f*.11f+who))*ry(.09f*sn(f*.06f+who));
  thread[0]=rig+crosspiece.x*.62f;point[0]=hand[1];
  thread[1]=rig-crosspiece.x*.62f;point[1]=hand[0];
  thread[2]=rig-crosspiece.x*.20f+crosspiece.z*.30f;point[2]=knee[0];
  thread[3]=rig+crosspiece.x*.20f+crosspiece.z*.30f;point[3]=knee[1];
  thread[4]=rig-crosspiece.z*.22f;point[4]=bun;
 }
};
void lines(Stage&d,Pose&p){
 float t=p.f-lag(p.who);
 if(t>432)return;
 // Fixed string lengths: the longest span each one has to cover before it lets go.
 static const array<array<float,5>,3> limits=[]{
  array<array<float,5>,3> L{};
  for(int w=0;w<3;w++)for(int f=0;f<360;f++){Pose q(f,w);for(int j=0;j<5;j++)if(f-lag(w)<=freed[j])L[w][j]=max(L[w][j],len(q.point[j]-q.thread[j]));}
  return L;}();
 Prop cross{d,p.rig,p.crosspiece};
 cross.box(WOOD,{0,0,0},{.68f,.024f,.036f},wood,.28f);
 cross.box(WOOD,{0,.028f,.04f},{.034f,.026f,.36f},wood,.31f);
 d.bar(THREAD,p.rig,{p.rig.x,9.1f,p.rig.z},.008f,rgb(0xb09468),6);
 for(int j=0;j<5;j++){
  V a=p.thread[j],b=p.point[j];float L=limits[p.who][j]+.004f,go=t-freed[j];
  V col=j==0?rgb(0xffcf66):rgb(0xf2dcc0);
  d.ell(METAL,a,{.026f,.028f,.024f},gold,{},10);
  if(go<0)d.ell(METAL,b,{.018f,.02f,.018f},gold,{},10);
  else{ // let go: swing in below the cross and settle
   float e=1-expf(-go*.075f)*cosf(go*.16f),sway=expf(-go*.03f);
   V rest=a-Y*(L*.985f)+V{.10f*sway*sn(go*.17f+j),0,.05f*sway*cs(go*.14f)};
   b=mix(b,rest,s(0,16,go)*min(e,1.08f));
   if(len(b-a)>L)b=a+norm(b-a)*L;
  }
  Line cable{a,b,L};
  vector<V> knots(89);for(int i=0;i<=88;i++)knots[i]=cable.at(i/88.f);
  d.tube(BRIGHT,88,6,[&](float u){return knots[int(u*88+.5f)];},col*(.35f+.65f*sat(d.near)),j==0?.0062f:.0042f);
 }
}
void dressing(Stage&d,float f){
 for(int i=0;i<13;i++){ // footlights along the lip of the dais
  float x=(i-6)*.44f;V at{x,deck,-5.19f};
  d.ell(METAL,at+V{0,.035f,.035f},{.075f,.06f,.022f},gold,{},14);
  d.ell(WINDOW,at+V{0,.03f,-.005f},{.026f,.03f,.026f},rgb(0xffd9a0)*(.25f+.8f*d.near),{},10);
 }
 for(int i=0;i<190;i++){ // rose petals for the finale, each on its own closed-form fall
  float t=f-590-rnd(i*31+7)*100;if(t<0)continue;
  float x=(rnd(i*31+1)-.5f)*4.9f,z=upstage+(rnd(i*31+2)-.55f)*1.75f,v=.034f+.012f*rnd(i*31+3),y=6.2f-t*v,w=t*(.07f+.05f*rnd(i*31+4))+i;
  bool down=y<deck+.012f;if(down){w=(6.2f-deck)/v*(.07f+.05f*rnd(i*31+4))+i;y=deck+.012f;}
  V p{x+.16f*sn(w),y,z+.09f*cs(w*.8f)};
  d.ell(SILK,p,{.052f,.007f,.040f},i%3?rgb(0xc42448):rgb(0xf4a3ad),down?ry(w):ry(w)*rx(.9f*sn(w*1.3f)),8);
 }
}
void shoot(Stage&d){
 const float f=d.frame;
 room(d);
 Pose cast[3]={{f,0},{f,1},{f,2}};
 // Six shots, cut on the bar.
 V eye,at;float wide,ap=4;
 auto shot=[&](float a,float b,V e0,V e1,V t0,V t1,float w0,float w1){ // widths are per metre of distance
  float u=(f-a)/(b-a);u=mix(u,smooth(u),.6f);eye=mix(e0,e1,u);at=mix(t0,t1,u);wide=mix(w0,w1,u)*len(eye-at);};
 if(f<144)shot(0,143,{-2.5f,2.4f,6.9f},{-.5f,1.8f,1.2f},{.9f,3.2f,-6},{0,1.75f,-6},1.34f,.86f);
 else if(f<288)shot(144,287,{2.3f,1.35f,-.8f},{1.1f,1.25f,-1.5f},{0,1.62f,-6},{0,1.72f,-6},1.02f,1.0f);
 else if(f<384){shot(288,383,{-.95f,1.95f,-3.3f},{-.35f,1.85f,-3.6f},{.05f,1.90f,-6},{0,1.82f,-6},.72f,.78f);ap=13;}
 else if(f<480)shot(384,479,{-3.9f,.92f,-2.7f},{-2.5f,.80f,-1.9f},{.35f,1.55f,-6.1f},{.1f,1.6f,-6.1f},1.0f,.98f);
 else if(f<576)shot(480,575,{-5.2f,4.7f,-1.2f},{-3.6f,4.0f,-.6f},{.1f,1.25f,-6.1f},{0,1.3f,-6.1f},.90f,.86f);
 else shot(588,712,{0,1.35f,-1.9f},{0,2.45f,5.6f},{0,1.55f,-6},{0,3.1f,-6},1.05f,1.34f);
 if(f>=576&&f<588)shot(0,1,{0,1.35f,-1.9f},{0,1.35f,-1.9f},{0,1.55f,-6},{0,1.55f,-6},1.05f,1.05f);
 d.view(eye,at,wide,{0,1.4f,upstage},ap);d.keep=1.3f;
 d.sun({-.26f,.74f,.62f},{0,1.5f,upstage},8.2f);
 const float cueAt[3]={46,62,78};d.near=0;
 for(int i=0;i<3;i++){d.spot[i]=cast[i].mark+Y*.95f;d.spotI[i]=s(cueAt[i],cueAt[i]+7,f);d.near+=d.spotI[i]/3;}
 d.spotR=1.02f;
 float finale=s(640,704,f);
 d.house=mix(mix(.95f,.10f,s(10,58,f)),.85f,finale);
 d.zenith=d.horizon=rgb(0x3a261a)*(.3f+.7f*d.house);
 d.windows=mix(mix(.95f,.62f,s(18,60,f)),1.f,finale);
 d.wash=mix(.25f+.55f*s(30,90,f),.70f,finale);d.haze=(f>=480&&f<576?17:28)*(1-.6f*finale);
 d.exposure=s(-7,14,f)*s(721,704,f);
 d.edge={.72f,.60f,.95f};d.ground=rgb(0xdd798b);d.sky=rgb(0xc9d3ee);d.key={1.02f,.93f,.76f};d.fill=.113f;d.ambient=.258f;
 d.grain=1.6f;d.vignette=.55f;d.fogStart=3;d.fogEnd=22;d.fogAmount=.10f;d.fogColour=rgb(0x2a1c3c);d.bloom=.11f;
 dressing(d,f);
 for(auto&p:cast){doll(d,p);lines(d,p);}
}
}
