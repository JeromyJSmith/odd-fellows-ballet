// The puppets and the room, shared by the film (d.hpp) and the live show (../../live/show.hpp).
// Stage axes: x right as the audience sees it, y up, z towards the audience, metres.
#pragma once
namespace D{
const V ruby=rgb(0xac1432),skin=rgb(0xf0bd8c),bloom=rgb(0xe07569),black=rgb(0x251326),lapis=rgb(0x173858),sea=rgb(0x136c79),aqua=rgb(0x6fdcca),gold=rgb(0xe8a53b),porcelain=rgb(0xffeac5),wood=rgb(0x642d2b);
const V violet=rgb(0x3b2f7d),lilac=rgb(0xb9a2f0),blush=rgb(0xf3b2b0),rose=rgb(0xa8374f);
const float deck=.46f,upstage=-6.08f; // dais height and the dancers' line, from the hall model
struct Arm{float x,y,z;}; // hand from the pelvis, x outwards
struct Foot{float x,y,z,point;}; // toe from the dancer's mark; point 0 flat, 1 en pointe
struct Key{
 float at,height,lean,pitch,twist;Foot foot[2];Arm arm[2];float look,nod,tilt,smile;
};
constexpr int channels=sizeof(Key)/sizeof(float);
constexpr Arm hang{.21f,-.13f,.12f},low{.10f,-.09f,.20f},first{.08f,.15f,.38f},second{.64f,.35f,.17f},fifth{.17f,.935f,.05f},
 ahead{.05f,.56f,.50f},behind{.52f,.36f,-.20f},offer{.42f,.26f,.32f},wonder{.15f,.58f,.38f};
constexpr Foot flatL{-.17f,.03f,.12f,0},flatR{.17f,.03f,.12f,0},toeL{-.055f,.015f,.02f,1},toeR{.055f,.015f,.02f,1},
 passe{-.10f,.50f,.11f,1},tendu{-.46f,.02f,.12f,.85f},back{-.05f,1.07f,-.88f,1},crossed{-.20f,.03f,-.36f,.5f},stand{.02f,.015f,.0f,1};
struct Puppet{
 float f=0,whirl=0,smile=0,blink=0,headYaw=0,headPitch=0,headTilt=0;int who=0;
 V base,bodice,tulle,mark,head,bun;M body,skull;V hip[2],knee[2],ankle[2],tip[2],shoulder[2],elbow[2],hand[2];
 // Joints from a key. root turns (and may lean) the whole figure about its mark; t drives the blinks.
 void solve(const Key&k,M root,float t){
  float breath=.004f*sn(f*.13f+who);
  base=mark+root*V{0,k.height+breath,0};
  body=root*ry(k.twist)*rz(k.lean)*rx(k.pitch);
  for(int j=0;j<2;j++){tip[j]=mark+root*V{k.foot[j].x,k.foot[j].y,k.foot[j].z};hip[j]=base+body.x*((j?1:-1)*.094f);}
  auto toe=[&](int j){V rest=norm(root*V{j?.42f:-.42f,-.27f,.86f});return norm(mix(rest,norm(tip[j]-hip[j]),k.foot[j].point));};
  for(int j=0;j<2;j++)if(k.foot[j].y<.05f){ // sink until a planted leg can reach the floor
   V a=tip[j]-toe(j)*.153f;V d=a-hip[j];float flat=sq(d.x)+sq(d.z),reach=sqrtf(max(.01f,sq(.804f)-flat));
   float drop=max(0.f,-d.y-reach);base.y-=drop;hip[0].y-=drop;hip[1].y-=drop;}
  for(int j=0;j<2;j++){
   float o=j?1.f:-1.f;V axis=toe(j);ankle[j]=tip[j]-axis*.153f;
   V d=ankle[j]-hip[j];if(len(d)>.805f){ankle[j]=hip[j]+norm(d)*.805f;tip[j]=ankle[j]+axis*.153f;}
   knee[j]=lk(hip[j],ankle[j],.409f,.398f,root*V{o*.85f,.05f,.8f});
   shoulder[j]=base+body*V{o*.16f,.406f,0};
   Arm h=k.arm[j];h.x+=.17f*bell(h.y,.66f,.17f)*s(.36f,.24f,h.z); // open the arms on the way past the face
   V to=base+body*V{o*h.x,h.y,h.z}-shoulder[j];
   hand[j]=shoulder[j]+norm(to)*min(len(to),.556f);
   elbow[j]=lk(shoulder[j],hand[j],.285f,.281f,body*V{o*.55f,-.6f,-.6f});
  }
  headYaw=k.look;headPitch=k.nod;headTilt=k.tilt;smile=k.smile;
  blink=0;for(float b:{140.f,206.f,296.f,339.f,470.f,598.f,672.f})blink+=bell(t,b+who*3,2.2f);
  head=base+body*V{0,.674f,.026f};skull=body*ry(headYaw)*rx(headPitch)*rz(headTilt);bun=head+body*V{-.035f,.17f,-.068f};
 }
};
void face(Prop h,const Puppet&p){
 float smile=p.smile,fear=0,blink=p.blink;
 h.d.globe(CAST,38,24,[&](V q,float u,float v){
  V p=q*V{.157f+.014f*q.y,.178f,.151f};float rouge=bell(abs(q.x),.56f,.199f)*bell(q.y,-.189f,.208f)*s(.32f,.65f,q.z);
  return Vertex{h(p),mix(skin,bloom,rouge),p};
 });
 h.egg(VARNISH,{0,.088f,-.026f},{.169f,.128f,.156f},black,{},32,.013f);
 h.egg(VARNISH,{0,.171f,-.108f},{.11f,.108f,.104f},black,{},24);
 h.ring(METAL,{0,.158f,-.053f},rx(1.064f),.119f,.012f,gold);
 for(int i=-4;i<=4;i++){
  float a=i*.282f;
  h.egg(METAL,{.137f*sn(a),.134f+.063f*bell(i*.39f),.112f*cs(a)},{.019f,.026f,.018f},i%2?gold:aqua,{},13);
 }
 for(float k:{-1.f,1.f}){
   Prop g=h.sub({k*.061f,.012f,.138f},ry(k*.338f));
   float open=.029f*(1-blink)+.008f*fear;
   g.egg(EYE,{0,0,0},{.021f,.001f+open,.014f},black);
   g.egg(BRIGHT,{-.006f,.011f,.012f},{.005f,.005f,.004f},porcelain,{},10);
   g.pipe(CAST,[&](float t){return V{(2*t-1)*.038f,.012f+.016f*sn(t*pi)-.011f*blink,.012f};},.004f,black);
   g.pipe(CAST,[&](float t){return V{(2*t-1)*.039f,.047f+.011f*sn(t*pi)+.011f*fear,-.002f};},.004f,black);
   h.egg(METAL,{k*.151f,-.033f,-.004f},{.019f,.031f,.02f},gold);
 }
 h.egg(CAST,{0,-.028f,.148f},{.02f,.027f,.017f},skin);
 h.pipe(GLAZE,[&](float t){return V{.065f*(t-.5f),-.066f-.018f*smile*sn(t*pi),.133f};},.009f,ruby,18,8);
 if(fear>.01f)h.egg(CAST,{0,-.072f,.138f},{.016f,.017f*fear,.009f},black);
}
void dress(Stage&d,Puppet&p){
 Prop h{d,p.base,p.body};
 h.shape(SILK,{0,-.043f,0},{0,.444f,0},[&](float u){
    float r=cue(u,{{0,.143f},{.27f,.112f},{.711f,.164f},{.831f,.172f},{1,.11f}});
    return Vertex{{},u<.12f||u>.9f?gold:p.bodice,{r,r*.682f,0}};
 },Z,29,24);
 h.limb(CAST,{0,.413f,0},{0,.579f,.013f},.069f,.052f,skin);
 face(h.sub({0,.674f,.026f},ry(p.headYaw)*rx(p.headPitch)*rz(p.headTilt)),p);
 for(int j=0;j<3;j++){
   auto fabric=[&](float u,float t){
      float a=tau*u+.036f*j;
      float ripple=sn(19*a+1.18f*j+.69f*t);
      float r=.113f+t*(.31f+.028f*j)+.024f*t*ripple;
      float y=.073f-.045f*j-.069f*t-.059f*t*t+sq(t)*(.041f*ripple+.05f*sn(4*a+p.f*.112f)+.10f*p.whirl);
      return V{r*sn(a),y,r*cs(a)};
   };
   d.grid(SILK,152,22,[&](float u,float v){V q=fabric(u,v);return Vertex{h(q),v>.926f?gold:j==0?p.tulle:j==1?porcelain:p.bodice,{u*2.7f,v*.41f,0}};},true);
   h.pipe(METAL,[&](float u){return fabric(u,1);},.008f,gold,150,6);
 }
 for(float k:{-1.f,1.f})h.pipe(METAL,[&](float t){return V{.137f*k*(1-t),.361f-.214f*t,.087f+.022f*sn(pi*t)};},.009f,gold,16,6);
}
void doll(Stage&d,Puppet&p){
 Prop h{d};
 for(int i=0;i<2;i++){
   V shoulder=p.shoulder[i],e=p.elbow[i],w=p.hand[i];
   h.egg(CAST,shoulder,{.067f,.063f,.066f},skin);
   h.limb(CAST,shoulder,e,.054f,.041f,skin);
   h.limb(CAST,e,w,.043f,.029f,skin);
   h.egg(WOOD,e,{.041f,.043f,.042f},gold);
   h.ring(METAL,w,orient(w-e),.033f,.009f,gold);
   V direction=norm(w-e+Y*.076f),trans=norm(cross(direction,Z));
   h.egg(CAST,w+direction*.04f,{.033f,.024f,.061f},skin,orient(direction));
   for(int j=0;j<4;j++){
      V a=w+direction*.074f+trans*((j-1.5f)*.014f);
      h.rod(CAST,a,a+direction*(.044f-.011f*abs(j-1.4f))+trans*((j-1.5f)*.006f),.008f,skin,7,.005f);
   }
   h.rod(CAST,w+direction*.031f,w+direction*.069f-trans*.046f,.012f,skin,7,.006f);
   V a=p.hip[i],b=p.knee[i],c=p.ankle[i],q=p.tip[i];
   h.limb(CAST,a,b,.089f,.058f,skin);
   h.egg(METAL,b,{.053f,.055f,.052f},gold);
   h.shape(CAST,b,c,[&](float u){
     float r=cue(u,{{0,.052f},{.299f,.064f},{.7f,.04f},{1,.032f}});
     return Vertex{{},skin,gray(r)};},Z,18,16);
   h.egg(CAST,c,{.036f,.037f,.039f},skin);
   h.limb(SILK,c,q,.042f,.036f,ruby);
   h.egg(SILK,q,{.032f,.023f,.031f},bloom);
   M axis=orient(b-c);
   for(int j=0;j<2;j++)h.pipe(SILK,[&](float u){
      float a=(j?1:-1)*tau*u*1.176f;
      return c+axis*V{.038f*sn(a),.038f*cs(a),.142f*u};
   },.009f,bloom,29,7);
 }
 dress(d,p);
}

// ---- the room ----
struct Hall{vector<Vertex> verts;vector<Face> faces;};
const Hall&hall(){
 static const Hall h=[]{
  Hall h;FILE*f=fopen("hall.bin","rb");int n[2];
  if(!f||fread(n,4,2,f)!=2){fprintf(stderr,"Cannot read hall.bin; run tools/bake_hall.py\n");exit(1);}
  h.verts.resize(n[0]);h.faces.resize(n[1]);
  if(fread(h.verts.data(),sizeof(Vertex),n[0],f)!=size_t(n[0])||fread(h.faces.data(),sizeof(Face),n[1],f)!=size_t(n[1])){fprintf(stderr,"hall.bin is damaged\n");exit(1);}
  fclose(f);return h;}();
 return h;
}
// Puts the room at the front of the scene. It never changes, so a stage that already holds it keeps it.
void room(Stage&d){
 const Hall&h=hall();
 if(d.verts.size()<h.verts.size()||d.faces.size()<h.faces.size()){d.verts=h.verts;d.faces=h.faces;}
 else{d.verts.resize(h.verts.size());d.faces.resize(h.faces.size());}
 d.fixedVerts=h.verts.size();d.fixedFaces=h.faces.size();
}
}
