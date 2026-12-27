 if(m==CAST){
   // Chalk dust packed into the irregularities of replacement castings.
   float powder=noise(uv*118),speck=noise(uv*283),smear=noise(uv*21);
   float c=.96f+.05f*smear+.055f*powder+.05f*speck;
   col=col*c;
   n=norm(n+V{.087f*powder,.057f*speck,.048f*smear});
   spec=.042f;gloss=.16f;wrap=.33f;
   flash+=V{1,.74f,.62f}*((9+11*powder)*rim+8*s(.62f,.97f,powder+speck*.61f));
 }
 if(m==FIBRE){
   float w=noise2(uv.x*173+uv.z*104,uv.y*48),b=noise(uv*211);
   col=col*(1+.159f*w+.119f*b);
   spec=.018f;trans=.26f;
   flash+=V{1,.86f,.64f}*(rim*(35+29*b));
 }
 if(m==BLACKWOOD){
   float a=uv.x+.34f*uv.z+.026f*noise(uv*11);
   float rings=sn(71*a+noise(uv*17)*1.82f);
   float grain=noise2(a*173,uv.y*27);
   float scrape=control?0:s(.646f,.892f,rings*grain);
   col=col*(1+.126f*rings+.211f*grain)+rgb(0x8d522b)*(scrape*.27f);
   flash+=mix(rgb(0xff6925),rgb(0x95dcff),sat(.55f+refl.x))*(.15f*bell(refl.y,.33f,.23f)+.24f*rim);
   spec=.149f;gloss=.53f;trans=.019f;
 }
 if(m==QUILT){
   float u=uv.x,v=uv.y;
   float nap=noise2(u*176,v*101)+.36f*noise2(u*321,v*433);
   float weave=sn(250*u)*cs(307*v);
   col=col*((1+.089f*nap+.043f*weave)*(1-.37f*uv.z));
   trans=.16f;spec=.028f;
   flash+=mix(col,rgb(0xfff2c8),.46f)*(rim*(.39f+.086f*nap));
 }
 if(m==STAIN){
  float glow=bell(p.x,.59f,1.61f)*bell(p.y,1.143f,1.973f);
  V c=mix(rgb(0x1e2547),rgb(0xb25f58),glow*.733f);
  return c*(.719f+.277f*shadow+.013f*noise2(p.x*226,p.y*82));
 }
 // The Great Hall. uv is the position in the room, in metres.
 if(m==PLANK){
  float board=floorf(uv.x/.083f),joint=floorf(uv.z/1.9f+.37f*board);
  float tone=bipolar(uint32_t(int(board))*HX+uint32_t(int(joint))*HY),seam=uv.x/.083f-board;
  col=col*(1+.10f*tone+.05f*noise2(uv.x*140,uv.z*5))*(1-.34f*s(.44f,.5f,abs(seam-.5f)));
  spec=.2f;gloss=.62f;
  glow+=V{1.f,.36f,.42f}*(26*near*rim*bell(uv.x,0.f,3.4f)); // the lit stage in the varnish
 }
 if(m==PLASTER){
  col=col*(1+.012f*noise(uv*9)+.012f*noise(uv*61));spec=.012f;
  float run=uv.x+uv.z,lobe=bell(sn(run*1.32f),0.f,.6f)*expf(-.36f*max(0.f,uv.y-1.f));
  glow+=mix(V{98,34,190},V{214,34,92},.5f+.5f*sn(run*.71f+1))*washTint*(wash*lobe);
 }
 if(m==DRAPE){
  float nap=noise2(uv.x*150,uv.y*19)+.5f*noise2(uv.x*37,uv.y*3);
  col=col*(1+.10f*nap);trans=.12f;wrap=.22f;spec=.02f;
  flash+=col*(.30f*rim);
  glow+=V{178,10,44}*(wash*.38f*expf(-.62f*max(0.f,uv.y-.46f))*sat(.35f+.65f*n.z));
 }
 if(m==CARPET){
  col=col*(1+.13f*noise(uv*190)+.06f*noise(uv*23));spec=.01f;trans=.05f;
 }
 if(m==TILE){
  if((int(floorf(uv.x/.305f)+floorf(uv.z/.305f))&1)!=0)col=V{150,44,42};
  col=col*(1+.03f*noise(uv*40));spec=.16f;gloss=.8f;
 }
 if(m==HAIR){ // uv.x and uv.y across a lock, uv.z along it
  float strand=noise2((uv.x+.7f*uv.y)*430,uv.z*5),tress=noise2((uv.x-uv.y)*95,uv.z*3);
  col=col*(1+.20f*strand+.16f*tress);
  spec=.045f;gloss=.35f;trans=.12f;wrap=.28f;
  flash+=mix(col,rgb(0xffd9a8),.25f)*((.30f+.16f*strand)*pow8(sat(1-sq(refl.y-.20f)))*(.35f+.65f*shadow)+.20f*rim);
 }
