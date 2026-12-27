// Body of Stage::material. Compiled by both C++ (lens.hpp) and Metal (metal/stage.metal).
 if(m==BRIGHT||m==FOG||m==LAMP)return col;
 if(dot(n,eye)<0)n=-n;
 float shadow=shade(p,n);
 float occ=(m==FIBRE?1.f:ao(x,y,n,z));
 float vn=sat(dot(n,eye)),rim=sq(1-vn);
 V refl=reflect(-eye,n),H=norm(lamp+eye);
 float spec=.065f,gloss=.25f,trans=.03f,wrap=.16f;
 V flash{},shine{1.f,.93f,.83f};
 if(m==CLOTH||m==THREAD||m==SILK){
   float w=sn(uv.x*258+uv.y*86+uv.z*117),b=sn(uv.z*348+uv.x*60-uv.y*129);
   float fibre=noise(uv*129);
   col=col*(1+.066f*w+.042f*b+.088f*fibre);
   trans=.14f;wrap=.24f;spec=.032f;
   flash+=mix(col,rgb(0xffead9),.35f)*(rim*(.24f+.11f*fibre));
   if(m==SILK){spec=.145f;gloss=.55f;flash+=col*(.36f*pow8(sat(1-sq(refl.y-.23f)))*(.3f+.7f*shadow));}
 }
 if(m==WOOD){
   float w=sn(42*uv.x+92*uv.z+9*noise(uv*3)+.8f*noise(uv*19));
   col=col*(1+.088f*w+.073f*noise(uv*71));gloss=.64f;spec=.16f;
 }
 if(m==METAL||m==MIRROR||m==GLAZE||m==EYE||m==VARNISH||m==WET){
   float a=refl.y+.18f*refl.x;
   float ceiling=s(.0f,.17f,a)*s(.95f,.77f,a);
   float lightstrip=bell(a,.29f,.061f)+.53f*bell(a,-.47f,.094f);
   float window=pulse(-.68f,-.61f,-.39f,-.355f,refl.x)*pulse(.08f,.16f,.73f,.79f,a);
   float top=bell(refl.x,.67f,.073f)*s(-.4f,.68f,a);
   float lamp=pow16(sat(dot(refl,norm(V{-.42f,.63f,1}))));
   if(m==METAL||m==MIRROR){
      flash+=col*((.12f+.42f*ceiling+lightstrip*.72f+window*.27f+rim*.21f)*(.32f+.74f*shadow));
      col=col*.69f;gloss=.94f;spec=.65f;
      if(m==MIRROR){col=col*.38f;flash+=rgb(0x7bc3ec)*(s(.19f,.31f,a)*.4f);}
   }else{spec=m==EYE?.6f:.245f;gloss=.91f;}
   float scale=m==MIRROR?.83f:m==METAL?.65f:m==EYE?.94f:.36f;
   flash+=V{1,.98f,.93f}*((window*202+top*130+lamp*102+pow4(lamp)*163+rim*45)*scale*(.38f+.62f*shadow));
 }
 #include "pigment.hpp"
 float ndl=dot(lamp,n);
 float diffuse=(sat((ndl+wrap)/(1+wrap))+trans*sat(-ndl))*shadow;
 V soft=mix(ground,sky,sat(.5f+.5f*n.y))*(ambient/142)+gray(fill*sat(.25f+.78f*vn));
 float edgeDot=sq(sat(dot(n,norm(V{.92f,.44f,-.65f}))))*(.46f+rim*.85f);
 V light=soft*sq(occ)+key*(diffuse*(.41f+.59f*occ))+edge*(edgeDot*occ);
 float sp=pow16(sat(dot(n,H)));
 float highlight=mix(sp*.52f+.48f*sp*sp,pow8(sp),gloss);
 V specular=shine*(255*spec*sqrtf(max(0.f,highlight*shadow))*occ)+edge*(46*rim*occ);
 V res=col*sqrt3(light)+specular+flash*occ;
 return mix(res,fogColour,s(fogStart,fogEnd,z-focus)*fogAmount);
