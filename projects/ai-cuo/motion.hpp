#pragma once
#include "raster.hpp"
const Col night{16,128,128},champagne{229,102,145},pale{191,136,124},claret{66,110,185};
void title(Frame&fr,float t){
 float a=sm(8.35,9.5,t)*(1-sm(12.25,13.30,t));
 float d=126+6.3*(t-8.3);
 wash(fr,night,.27*a);
 for(int j=0;j<2;j++){
  float dx=(j?1:-1)*d;
  sprite(fr,"type"+to_string(j),{960+dx,465},{246,0},{0,278},a);
 }
 float l=sm(8.5,10.25,t);
 V p{993,310};stroke(fr,p,p+V{-67,294}*l,1.2,scarlet,a);
 sprite(fr,"type2",{960,668},{260,0},{0,82},a*sm(9.25,10.35,t));
}
void endcard(Frame&fr,float t){
 for(int i=0;i<4;i++){
  const float reveal[]={228.2,229.9,232.35,234.55};
  float a=sm(reveal[i],reveal[i]+1.35,t)*(1-sm(240.55,242.68,t));
  if(a<=0)continue;
  string nm="type"+to_string(i+3);Pic&g=sprites[nm];if(!g.w)g.init("fx/"+nm);
  float k=.463;float y=359+i*98+(i>=2?66:0)+11*(1-a);
  sprite(fr,nm,{973,y},{g.w*k,0},{0,g.h*k},a);
 }
 float q=sm(231,232.45,t)*(1-sm(240.55,242.65,t));
 stroke(fr,{960-51*q,539},{960+51*q,539},1.1,scarlet,q);
}
void dust(Frame&fr,float t,int count,bool cool=false){
 for(int i=0;i<count;i++){
  float z=rnd(i,10),phase=rnd(i,19)*6.28f;
  float s=.8+z*z*2.7;
  float x=cycle(1920*rnd(i,20)+sin(t*.61f+phase)*29+t*(z*18+8),1980)-30;
  float y=cycle(1130*rnd(i,21)-t*(12+23*z)+17*sin(.89f*t+i),1140)-30;
  spot(fr,{x,y},s,s,cool?frost:champagne,(.14+.38*rnd(i,5))*(.56+.44*sin(i+t*.9)),3);
 }
}
void rain(Frame&fr,float t,bool window){
 if(window){
  for(int i=1;i<137;i++){
   float x=1920*rnd(i,21),sp=90+360*rnd(i,2);float y=cycle(1400*rnd(i,18)+sp*t+45*sin(t*2+i),1400)-190;
   x+=3*sin(y/80+i);float k=rnd(i,12);
   stroke(fr,{x,y},{x+1.1f,y-k*57},.4+.96*k,frost,.10*k);
   spot(fr,{x,y},k*4+1,k*7+1,night,.47);
   spot(fr,{x-.5f,y+1.7f},k*2.7+.4,k*3+.6,pearl,.55);
  }return;
 }
 for(int i=1;i<1700;i++){
  float k=powf(rnd(i,114),3);float speed=620+1460*k;
  float y=cycle(1400*rnd(i,18)+t*speed,1400)-140;
  float x=cycle(2450*rnd(i,29)-.22*y-20*t,2050)-30;
  stroke(fr,{x,y},{x+3+13*k,y-15-53*k},.25+.6*k,frost,.048+.21*rnd(i,54));
 }
}
// Project wind-borne 3D cards into a 36 mm frame. The flight path and orientation
// are continuous across the edit, only the lighting and the material change.
void flight(Frame&fr,float t,float change,int mode,int n,float speed=1,float opacity=1){
 bool leaves=mode==0;float T=t*speed;
 for(int i=n;i>=1;i--){
  float z=1+5.0f*i/n;
  float phi=6.28*rnd(i,4),omega=.8+2.7*rnd(i,29),theta=phi+omega*T;
  float depth=z+.22f*cosf(theta*.63f);
  float A=mode==1?sm(change-.76f+rnd(i,3)*.84f,change-.16f+rnd(i,3)*.84f,t):mode==2?1:0;
  float vTan=leaves?620:188;
  float across=T*vTan+125*sinf(theta*.69f)+53*sin(T*.8f+phi);
  float down=T*(leaves?236:359)+73*cosf(theta*.93f);
  float x=960+cycle(2960*rnd(i,16)+across/z+1480,2960)-1480;
  float y=540+cycle(1710*rnd(i,66)+down/z+855,1710)-855;
  float size=(.56f+.78f*rnd(i,33))*(leaves?125.f:89.f+136*A)/depth;
  float roll=leaves?theta*.41f:theta*(1-A)*.52f+(.76f*sinf(theta*.53f)+phi-3)*A;
  float pitch=theta, yaw=1.38*sinf(theta*.76f+phi);
  V U=V{cosf(yaw),0}.rot(roll)*size;
  V D=V{sinf(yaw)*sinf(pitch),cosf(pitch)}.rot(roll)*(size*(1+.39f*A));
  V p{x,y};bool soft=(z<1.26f||z>4.8f);
  float alpha=opacity*min(1.f,1.28f-.11f*z);
  if(leaves)sprite(fr,soft?"lsoft":"leaf",p,U,D,alpha);
  else{
   if(A<1)sprite(fr,soft?"petalsoft":"petal",p,U,D,alpha*(1-A));
   if(A>0)sprite(fr,i%4?"doc0":"doc2",p,U,D,alpha*A);
  }
 }
}
void verdict(Frame&fr,float t){
 float m=sm(-.7,.44,t);
 float r=mix(-.60f,.17f,m)+.21f*sin(2.28f*t);
 float sz=102+350*sm(-.54,.88,t)+990*sm(1.52,2.96,t);
 V o{float(964-412*sin(t*1.27f)),float(315+157*t+400*sm(1.4,2.8,t))};
 V u=V{1-.35f*cosf(2.36*t),.05f}.rot(r)*sz;
 V v=V{.16f*cosf(2*t),.68f+.72f*m}.rot(r)*sz;
 sprite(fr,"petal",o,u,v,1-m);sprite(fr,"doc0",o,u,v,m);
}
void legal(Frame&fr,float u,int doc){
 wash(fr,night,.59);
 float k=1600+220*u;
 float r=-.152f+.061f*u;
 V o{float(932-165*u),float(1260-106*u)};
 V U=V{k,0}.rot(r),D=V{-.061f*k,k*1.36f}.rot(r);
 sprite(fr,"doc0",{1307,1080},V{1610,0}.rot(.24),V{0,2174}.rot(.24),.43);
 sprite(fr,"doc"+to_string(doc),o,U,D);
 // Reflected, out-of-focus banker's lamp.
 spot(fr,{float(25+800*u),50},895,255,pearl,.25);
}
void shatter(Frame&fr,float q){
 if(q<=0)return;
 // Displace small wedges like real fractured silver glass, then catch
 // both sides of each glass edge in opposing light.
 V center{969,471};float d=sm(0,.92,q);
 for(int k=0;k<3;k++){
  int w=k?W/2:W,h=k?H/2:H;float sc=w/1920.f;B*p=fr.plane(k);
  for(int j=0;j<h;j++){
   float y=j/sc-center.y;
   float seam=center.x+35*sinf(y*.012)+y*.14f+7*sinf(y*.08);
   int off=max(0,int(d*(18+max(0.f,y)*.055f)*sc));
   int a=clamp(int(seam*sc)-off,0,w-1),b=clamp(a+off*2,0,w-1);
   B*row=p+j*w;
   if(off>0 && y>-1230*q && y<1030*q){
    memmove(row,row+off,a);memmove(row+b,row+b-off,w-b);
    for(int i=a;i<b;i++)row[i]=blend(row[i],k?128:17,roundf(192*d));
   }
  }
 }
 auto edge=[&](V a,V b,float width,float intensity){
  stroke(fr,a+V{1.5,1},b+V{1.5,1},width+.4,night,intensity);stroke(fr,a,b,width,frost,intensity*.95f);
 };
 for(int i=0;i<14;i++){
  float theta=i*PI/7+.32f*rnd(i,11);V p=center;
  for(int j=0;j<26;j++){
   float phase=theta+.64f*(rnd(i,j+60)-.5f);
   V next=p+V{39+32*rnd(i,j+127),0}.rot(phase);
   float a=sm(j*.018f,j*.018f+.06f,q-.15f*rnd(i,41));
   if(!a)break;
   edge(p,next,.48+.85*rnd(i,20),a*(.34+.54*rnd(i,j+1)));
   if(j<9 && rnd(i,j+11)>.62f)edge(next,next+V{52+44*rnd(i,j+53),0}.rot(phase+.68),.65,a*.53);
   p=next;
  }
 }
}
void glint(Frame&fr,V v,float a){
 if(a<.01)return;
 glow(fr,v,110,champagne,a);
 for(float r:{-.21f,1.36f,.67f,2.34f})for(int j=0;j<12;j++){
  float l=j*(r<1?7:4);V dh=V{l,0}.rot(r),du=V{l+7,0}.rot(r);
  for(int k:{-1,1})stroke(fr,v+dh*k,v+du*k,1.35-.09*j,white,a*(1-j*.082f));
 }
}
// A defocused passing pillar / vehicle. It sits between lens and subjects.
void occlude(Frame&fr,float u,float width=.29f){
 float x=1.32f-u*1.66f;
 for(int k=0;k<3;k++){
  int w=k?W/2:W,h=k?H/2:H;B*p=fr.plane(k);
  vector<int> alpha(w);
  for(int j=0;j<w;j++)alpha[j]=int(227*sm(width,.04f,fabsf(j*1.f/w-x)));
  int s=clamp(int((x-width)*w),0,w),e=clamp(int((x+width)*w),0,w);
  for(int y=0;y<h;y++,p+=w)for(int j=s;j<e;j++)p[j]=blend(p[j],k?128:17,alpha[j]);
 }
}
