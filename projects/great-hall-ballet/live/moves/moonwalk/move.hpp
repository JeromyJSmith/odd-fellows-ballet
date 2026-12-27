// Faces sideways and glides backwards, one flat foot sliding while the other stands on its toes.
static Move moonwalk{"moonwalk",[](Show&s,int i,int,const Cue&){
 float from=s.plan[i].x,way=from>0?-1.f:1.f,to=clamp(from+way*.95f,-2.1f,2.1f); // plan: where the dancer will be by then
 s.turn(i,-way*1.3f);s.take(i,stand_,.45f,12);
 s.plan[i].x=to;
 s.act(i,3.0f,[&s,i,from,to](float u,bool first,bool){
  Dancer&q=s.d[i];if(first)q.stiff=22;
  float beat=u*6,part=beat-floorf(beat);bool left=int(beat)&1;
  q.mark.x=mix(from,to,u);
  float slide=.17f*(1-2*smooth(part));
  q.goal=pose(.865f,0,.10f,left?Foot{-.07f,.015f,slide,0}:Foot{-.07f,.03f,-slide,1},left?Foot{.07f,.03f,-slide,1}:Foot{.07f,.015f,slide,0},{.30f,.12f,.16f*(left?1.f:-1.f)},{.30f,.12f,.16f*(left?-1.f:1.f)},0,.12f);
 });
 s.turn(i,0);s.take(i,open_,.6f);
}};
