// 爱错 — 24 fps / BT.709. Frame space is 1920x1080 in logical units.
#include "motion.hpp"
vector<Shot> edit;
vector<int> frames;
set<string> requested;
void readTimeline(){
 ifstream is("timeline.txt");string line;
 while(getline(is,line)){
  if(line.empty()||line[0]=='#')continue;
  istringstream ls(line);Shot s{};double seconds;
  if(!(ls>>seconds>>s.name>>s.trans>>s.x0>>s.y0>>s.z0>>s.x1>>s.y1>>s.z1>>s.fx))throw runtime_error(line);
  s.start=lround(seconds*24.0);
  if(!edit.empty()){
   auto &a=edit.back();a.end=s.start;a.duration=a.end-a.start;
   if(a.duration<=0)throw runtime_error("Non-increasing timeline");
  }
  edit.push_back(s);
 }
}
void render(Frame&fr,Shot&s,int i,bool gather){
 float t=i/24.f,u=sat(float(i-s.start)/s.duration),sec=(i-s.start)/24.f;
 float u1=.57*u+.43*ease(u);
 auto has=[&](const string&name){return s.has(name);};
 string id=s.name;
 if(id=="BLACK"){
  if(!gather){memset(fr.plane(0),16,N);memset(fr.plane(1),128,N/2);endcard(fr,t);}
  return;
 }
 string target=has("chain")?"tokens1":has("fabric")?"gown1":has("seasons")?"tree1":"";
 if(gather){
  requested.insert(id);if(!target.empty())requested.insert(target);
  if(has("soft")||has("arrive")||has("safe")||has("last")||has("open")||has("street")||has("shutter"))requested.insert(id+"+");
  return;
 }
 Pic&im=plates.at(id);
 Cam cam=camera(im,s,u1);
 auto bump=[&](float x,float y){
  cam.dx=clamp(cam.dx+x*cam.ww/1920,.001f,.999f-cam.ww);
  cam.dy=clamp(cam.dy+y*cam.hh/1080,.001f,.999f-cam.hh);
 };
 if(has("handheld"))bump(6.2f*sin(7*t)+3.5f*sin(19*t),4.2f*cos(10*t)+3.9f*sin(14*t));
 if(has("track")||has("street"))bump(1.8f*sin(9*t),3.1f*cos(8*t)+1.6f*sin(13*t));
 if(has("hammer"))bump(0,-54*max(0.f,1-6*sec)+31*expf(-sec*10)*sin(49*sec));
 sample(fr,im,cam,has("warm")?2*sin(3*t):0);
 float blur=0;
 if(has("arrive")||has("open"))blur=1-sm(0,.26,u);
 if(has("soft"))blur=1-sm(.06,.53,u);
 if(has("shutter"))blur=1-sm(.04,.38,u);
 if(has("last"))blur=sm(.38,.89,u);
 if(has("safe"))blur=sm(.74,1,u);
 if(has("street"))blur=.21f*sm(.45,.92,u);
 if(blur>.004f){sample(defocus,plates.at(id+"+"),cam,0);cross(fr,defocus,blur);}
 if(has("cold"))wash(fr,Col{22,133,126},.068);
 if(has("contract"))legal(fr,u,1);
 if(has("value"))legal(fr,u,2);
 if(!target.empty()){
  auto &b=plates.at(target);sample(defocus,b,camera(b,s,u1),0);
  if(has("chain"))cross(fr,defocus,sm(.26,.77,u),&rad);
  else cross(fr,defocus,sm(.18,.82,u),&wipe);
 }
 if(has("ring"))glint(fr,cam.pos(.651,.671),sm(.15,.43,u)*(1-sm(.43,.85,u))*.82);
 if(has("pen")){
  auto p=cam.pos(.478,.808);glint(fr,p,.42f*sinf(PI*u));
 }
 if(has("sand")){
  auto p=cam.pos(.499,.307),b=cam.pos(.499,.603);
  for(int j=0;j<142;j++){
   float v=fract(rnd(j,8)+t*1.65);float h=v*v;
   spot(fr,p+(b-p)*h+V{(rnd(j,3)-.5f)*(4+14*v),0},1.7,3,gold,.78,3);
  }
  glint(fr,cam.pos(.65,.416),.67f*sin(u*PI));
 }
 if(has("dinner"))spot(fr,cam.pos(.21,.58),194,184,frost,.057+.04*sinf(5*t));
 if(has("cracks")){
  float e=t-116.64f;shatter(fr,e);
  wash(fr,frost,.23f*(1-sm(.0,.24,e))*sm(-.04,0,e));
 }
 if(has("rain"))rain(fr,t,false);
 if(has("glass"))rain(fr,t,true);
 if(has("steam")){
  V p=id=="echo0"?cam.pos(.543,.735):cam.pos(.487,.81);
  for(int j=0;j<31;j++){
   float a=fract(.28f*t+rnd(j,14));float x=sin(t*1.8+j*.5+a*5)*26+(rnd(j,274)-.5f)*70;
   spot(fr,p+V{x,-248*a},19+44*a,32+49*a,pearl,.067f*sin(a*PI));
  }
 }
 if(has("warm")||has("sunlight")||has("flare")){
  float ux=id=="youth1"?.57f:(has("flare")?.24f:.12f);
  V at=cam.pos(ux+.06f*sin(t),.08f);
  glow(fr,at,has("warm")?570:897,champagne,.35+.31f*sin(4*u));
  if(!has("warm"))spot(fr,at,975,95,champagne,.105f*sin(PI*u));
 }
 if(has("dust")||has("hammer"))dust(fr,t,has("hammer")?395:100,has("cold"));
 if(has("petals"))flight(fr,t,0,3,96);
 if(has("leaves"))flight(fr,t,0,0,has("seasons")?70:23);
 if(has("track"))occlude(fr,u,.19);
 if(has("street")){
  for(int j=0;j<4;j++){
   float v=cycle(t*1490+j*731,3010)-440;
   spot(fr,{v,330.f+124*j},437,72,j%2?scarlet:champagne,.18);
  }occlude(fr,u,.20);
 }
 if(has("open"))wash(fr,night,1-sm(0,.33,sec));
 if(t>34.64f && t<35.16f)wash(fr,white,.82f*sm(34.64,34.84,t)*(1-sm(34.84,35.16,t)));
 if(has("press")||has("flash")){
  float st=has("press")?.32:.89;
  float op=expf(-fabsf(u-st)*36)+.75f*expf(-fabsf(u-.757f)*48);
  wash(fr,frost,.69*op);
 }
 if(has("diamond"))glint(fr,cam.pos(.485,.51),sm(.15,.51,u)*(1-sm(.51,.79,u)));
 if(has("storm")){
  float dt=t-164.6875f;
  flight(fr,dt,0,1,163,1);
  verdict(fr,dt);
 }
 if(has("fabric")&&u>.35f){
  // The list materializes along the moving transition.
  flight(fr,u-.8f,-.03f,1,34,.89,sm(.35,.68,u));
 }
 if(has("title"))title(fr,t);
 if(has("fade"))wash(fr,night,sm(.56,.99,u));
 if(has("arrive"))wash(fr,night,1-sm(0,.31,u));
 if(has("last")){
  flight(fr,sec,0,0,72,1.41f);
  float a=sm(.39,.937,u);
  V pos{float(-596+1660*a),float(197+441*a)};
  float size=220+2970*a*a;
  sprite(fr,"lsoft",pos,V{size,0}.rot(1.2f-a),V{0,size}.rot(1.2f-a),.98);
  wash(fr,night,sm(.705,.963,u));
 }
}
void compose(int i,bool gather){
 int k=0;while(edit[k].end<=i)k++;
 auto&s=edit[k];render(f,s,i,gather);
 int len=s.trans=="C"?0:stoi(s.trans);
 if(i<s.start+len){
  render(other,edit.at(k-1),i-len/2,gather);
  if(!gather)cross(f,other,1-sm(s.start,s.start+len,i+.5));
 }
}
void prepare(){
 string cmd="python3 prepare.py "+to_string(W);
 for(auto &id:requested){
  if(id.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789+")!=string::npos)throw runtime_error("Bad plate id");
  cmd+=" "+id;
 }
 FILE*in=popen(cmd.c_str(),"r");
 for(auto &id:requested){
  auto&im=plates[id];
  if(fread(&im.w,4,1,in)!=1||fread(&im.h,4,1,in)!=1)throw runtime_error("Missing plate "+id);
  size_t size=im.w*im.h*3/2;im.b.resize(size+128);
  if(fread(im.b.data(),1,size,in)!=size)throw runtime_error("Short read "+id);
 }if(pclose(in))throw runtime_error("Artwork preparation failed");
 wipe.resize(N+128);rad.resize(N+128);
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){
  float u=x*1.f/W,v=y*1.f/H;
  wipe[y*W+x]=clamp(int(36+158*u+41*v+16*sinf(12*v+7*u)+7*sinf(51*u-14*v)+7*rnd(y*W+x,8)),0,255);
  rad[y*W+x]=clamp(int(446*abs(.5f-u)+17*sinf(v*9)+11*rnd(y*W+x,92)),0,255);
 }
}
int main(int argc,char**argv){
 readTimeline();int count=edit.back().start;
 if(argc>=2&&string(argv[1])=="stills"){
  for(int i=2;i<argc;i++)frames.push_back(clamp(int(lround(atof(argv[i])*24)),0,count-1));
 }else{
  int j0=argc>1?atoi(argv[1]):0,j1=argc>2?atoi(argv[2]):count;
  for(int i=max(0,j0);i<min(j1,count);i++)frames.push_back(i);
 }
 for(int i:frames)compose(i,true);prepare();
 int n=0;auto start=chrono::steady_clock::now();
 for(int i:frames){
  compose(i,false);if(fwrite(f.b.data(),1,N*3/2,stdout)!=N*3/2)return 3;
  if(++n%240==0)cerr<<n<<"/"<<frames.size()<<"   "<<n/chrono::duration<double>(chrono::steady_clock::now()-start).count()<<" fps"<<endl;
 }
 return 0;
}
