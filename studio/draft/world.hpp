#pragma once
#include "common.hpp"
#include "daylight.h"
#define OCEAN_INK_ONLY
#include "water.h"
#undef OCEAN_INK_ONLY
namespace tide {
using namespace std;
constexpr int W=1440,H=536;
constexpr double tau=2*M_PI;
inline float fcl(float a){return clamp(a,0.f,1.f);}
inline float E(float a,float b,float x){float v=fcl((x-a)/(b-a));return v*v*(3-2*v);}
inline float B(float t,float a,float b,float c,float d){return E(a,b,t)*E(d,c,t);}
inline float ler(float a,float b,float x){return a+(b-a)*x;}
inline float rn(unsigned n){n+=38156;n^=n>>16;n*=0x7feb352du;n^=n>>15;n*=0x846ca68bu;n^=n>>16;return n*2.3283064e-10f;}
inline float sq(float a){return a*a;}
inline float gs(float n){n=fcl(1.f-0.168f*n*n);n*=n;return n*n*n;}
inline float rem(float x){return x-floorf(x);}
inline float R(int n){return 2*rn(n)-1;}
inline void ink(cairo_t*c,int col,double opacity=1){cairo_set_source_rgba(c,(col>>16)/255.,((col>>8)&255)/255.,(col&255)/255.,clamp(opacity,0.,1.));}
inline void dab(cairo_t*c,double x,double y,double r,int col,double a=1){
 if(a<.002||r<=0)return;ink(c,col,a);cairo_arc(c,x,y,r,0,tau);cairo_fill(c);
}
inline void oval(cairo_t*c,double x,double y,double w,double h,int col,double alpha){
 if(w<.01||h<.01||alpha<.003)return;
 cairo_save(c);cairo_translate(c,x,y);cairo_scale(c,w,h);dab(c,0,0,1,col,alpha);cairo_restore(c);
}
inline void seg(cairo_t*c,double x,double y,double u,double v,double w,int col,double alpha){
 if(alpha<=0.001)return;ink(c,col,alpha);cairo_set_line_width(c,w);cairo_move_to(c,x,y);cairo_line_to(c,u,v);cairo_stroke(c);
}
inline void ring(cairo_t*c,double x,double y,double r,double w,int col,double alpha){
 if(alpha<.001||r<.01)return;ink(c,col,alpha);cairo_set_line_width(c,w);cairo_arc(c,x,y,r,0,tau);cairo_stroke(c);
}
inline void haze(cairo_t*c,double x,double y,double rx,double ry,int col,double alpha){
 if(rx<.1||ry<.1||alpha<.002)return;
 cairo_save(c);cairo_translate(c,x,y);cairo_scale(c,rx,ry);
 auto*g=cairo_pattern_create_radial(0,0,0,0,0,1);
 for(double t:{0.,.29,.65,1.})cairo_pattern_add_color_stop_rgba(g,t,(col>>16)/255.,((col>>8)&255)/255.,(col&255)/255.,alpha*(1-t)*(1-t));
 cairo_set_source(c,g);cairo_rectangle(c,-1,-1,2,2);cairo_fill(c);cairo_pattern_destroy(g);cairo_restore(c);
}
inline void print(cairo_t*c,cairo_surface_t*im,double x,double y,double w,double h,double a=1){
 if(a<.002||fabs(h)<.01||fabs(w)<.01)return;
 cairo_save(c);cairo_translate(c,x,y);cairo_scale(c,w/cairo_image_surface_get_width(im),h/cairo_image_surface_get_height(im));cairo_set_source_surface(c,im,0,0);cairo_rectangle(c,0,0,cairo_image_surface_get_width(im),cairo_image_surface_get_height(im));cairo_clip(c);cairo_paint_with_alpha(c,min(1.,a));cairo_restore(c);
}
struct Texture {
 int w,h;vector<float> p;
 void read(const char*file,int left=0,int top=0,int width=0,int height=0){
    auto*im=loadPNG(file);
    auto*dat=cairo_image_surface_get_data(im);int stride=cairo_image_surface_get_stride(im);
    w=width?width:cairo_image_surface_get_width(im);h=height?height:cairo_image_surface_get_height(im);p.resize(w*h);
    for(int j=0;j<h;j++)for(int i=0;i<w;i++){auto*q=dat+(top+j)*stride+4*(i+left);p[j*w+i]=(.65f*q[1]+.27f*q[2]+.08f*q[0]);}
    cairo_surface_destroy(im);
 }
 // The deformed plates are sampled between texels throughout a geological
 // transition. Recover part of the attenuated contrast once when loading.
 // Bound the correction by the local range to avoid pale outlines.
 void carve(){
    auto copy=p;
    for(int y=1;y<h-1;y++)for(int x=1;x<w-1;x++){
       int i=y*w+x;
       const float *q=copy.data()+i;
       float low=min({q[-1],q[1],q[w],q[-w]});
       float high=max({q[-1],q[1],q[w],q[-w]});
       float mean=.25f*(q[-1]+q[1]+q[w]+q[-w]);
       float gain=clamp(.64f*(q[0]-mean),-9.f,9.f);
       p[i]=clamp(q[0]+gain,min(q[0],low-3.f),max(q[0],high+3.f));
    }
 }
 float at(float x,float y)const{
    x=clamp(x,0.f,w-1.001f);y=clamp(y,0.f,h-1.001f);int u=x,v=y;float a=x-u,b=y-v;auto*s=&p[v*w+u];
    return ler(ler(s[0],s[1],a),ler(s[w],s[w+1],a),b);
 }
};
Texture base,sky,future[3];
float ridge[W],plasma[W],rad[H][W],coastmask[H][W],openSky[H][W];
uint32_t restored[H][W],sea[H][W];
float unit[16384];
unsigned int color[512];
inline unsigned int rgb(float r,float g,float b){return (255U<<24)|(clamp(int(r+.5f),0,255)<<16)|(clamp(int(g+.5f),0,255)<<8)|(clamp(int(b+.5f),0,255));}
inline float sn(float a){return unit[(int(a*2607.5946f))&16383];}
inline void setupWaves(){
 for(int i=0;i<16384;i++)unit[i]=sinf(tau*i/16384.);
}
const Pt ridgepts[]={{0,64},{17,64},{29,76},{45,62},{53,57},{69,64},{78,53},{93,60},{111,43},{121,32},{131,38},{164,8},{188,29},{204,34},{215,54},{232,52},{235,58},{247,56},{282,100},{307,124},{318,117},{332,127},{352,117},{366,110},{380,123},{399,138},{408,141},{425,149},{439,149},{449,163},{472,166},{484,182},{498,181},{510,184},{527,192},{543,200},{1441,200}};
// The print has two gulls. Include the full span of each primary feather
// in the opening sky repair, including the outer ink beyond the body.
inline float flightInk(float x,float y){
 float large=E(38,32,abs(x-1029))*E(16,11,abs(y-87+.404f*(x-1029)));
 float small=E(26,21,abs(x-966))*E(13,9,abs(y-126+.49f*(x-966)));
 return max(large,small);
}
void setup(){
 base.read("coast.png");
 sky.w=2172;sky.h=724;sky.p.resize(2172*724);
 auto fp=fopen("../night/stars.gray","rb");
 if(!fp){perror("stars.gray");abort();}
 for(auto &i:sky.p){int x=fgetc(fp);if(x<0)abort();i=x;}fclose(fp);
 if(filesystem::exists("epoch0.png")){
   for(int i=0;i<3;i++){
     future[i].read(("epoch"+to_string(i)+".png").c_str());
     future[i].carve();
   }
 }else for(auto&f:future)f=base;
 setupWaves();
 for(int x=0,j=0;x<W;x++){
   while(ridgepts[j+1].x<x)++j;
   Pt a=ridgepts[j],b=ridgepts[j+1];
   ridge[x]=ler(a.y,b.y,(x-a.x)/(b.x-a.x));
   plasma[x]=sin(x*.051)+.4*sin(.159*x)+.25*sin(.38*x)+.6*sin(.022*x);
   for(int y=0;y<H;y++){
     rad[y][x]=hypot(x-720,y-197);
     float b=base.p[y*W+x];
     if(x>925&&x<1072&&y>54&&y<147) {
       float w1=gs((x-967)/15.f)*gs((y-(127-(x-967)*.45))/10.f);
       float w2=gs((x-1030)/21.f)*gs((y-(89-(x-1030)*.3))/14.f);
       b=ler(b,base.at(x,y-27)+R(y*W+x)*3,E(.01,.33,max(w1,w2)));
     }
     if(y>371&&x>445&&x<1020){
       // Extend the water into the original player's negative space with
       // a feathered margin. The dry deck covers the western part.
       float a=E(445,536,x)*E(1020,897,x)*E(371,403,y);
       float xx=x+11*sin(.014f*y+.03f*x),yy=381-.51f*(y-381)+1.5f*sin(.032*x);
       float beach=ler(228,.57f*base.at(xx,yy)+108.f,E(500,384,y));
       b=ler(b,beach+R(y*W+x)*4,a);
     }
     restored[y][x]=rgb(b+14,b,b-21);
     float soft=E(275,533,x); float edge=E(-2-soft*12,3+soft*5,ridge[x]-y+plasma[x])*E(200,172,y);
     if(x>1095)edge*=1-E(1120,1390,x)*E(120,197,y)*.53;
     openSky[y][x]=coastmask[y][x]=edge*E(147,157,rad[y][x]);
   }
 }
}
struct Grade{
 float t,night,moon,ash,impact,rain,snow,arc,tide,flow,volc,jungle,glacier,finale,storm;
 Grade(float tt):t(tt){
    night=.81*B(t,1.2,5.9,9.15,14.2)+.66*B(t,99,105.9,111,117.5)+.59*B(t,200,206,211,219)+.64*B(t,170.4,176.38,181.2,186.4)+.33*B(t,233,238,243,251);
    moon=B(t,2,5.4,9.2,13.6)+B(t,101,105.8,112,117)+.45*B(t,231,236,242,247);
    rain=B(t,21.8,24,26.2,29.8)+.66*B(t,132.2,134.7,136.3,139)+.83*B(t,191,195.9,198.6,202);
    snow=B(t,168,173,179,188);
    storm=rain*.8+snow*.42;
    volc=B(t,33.5,43,48,58.5)+B(t,142.8,143.9,148.2,157.5);
    jungle=B(t,55,67,91,102)+B(t,109,118,142.95,144.7)+.86*B(t,149.8,158,165,174)+.68*B(t,201,211,225,235);
    glacier=B(t,166,177,185,196);
    impact=E(142.78,142.9,t)*exp(-max(0.f,t-142.9f)*1.58);
    ash=B(t,143.45,145.1,147.1,152.68);
    arc=B(t,44,48,51,56)+B(t,133,137,141,146)+B(t,251,258,271,277);
    tide=B(t,40,44.3,48.5,55.6)+B(t,130,135.4,139,145.7)+B(t,191.5,196.1,198.6,205);
    flow=B(t,59,63.8,67,74)+B(t,151,155.7,158.3,164.2)+B(t,220.7,226.5,230.7,236.8)+B(t,265,269,273,277.9);
    finale=E(263.5,271,t);
 }
};
// Use the same drifting shoreline for the water and the final colour pass.
// Follow the seal around its rim, then fan out across the open water.
// Coordinates are on the engraved plate, independent of camera / output size.
struct MarineVeil {
 float dy2,left;
 MarineVeil(float y,float t):dy2(sq(y-197)){
    left=756-.0019f*dy2+18*sn(.026f*y-.47f*t)+7*sn(.062f*y+.76f*t);
 }
 float weight(float x,float drift=0)const{
    float outside=E(sq(145),sq(204),sq(x-720)+dy2);
    return outside*E(left,left+245,x+drift);
 }
 static float shore(float x,float t){
    return 406+11*sn(.018f*x-.79f*t)+6*sn(.043f*x+.54f*t);
 }
};
// Cross-section of the rising sea in the first chorus. A lit sheet of
// water sweeps upward as marine life enters, with refracted shafts above
// the seabed. The absorption profile strengthens continuously with depth.
void pelagic(unsigned* data,float t){
 float deep=B(t,53.3,56.11,75.7,79.8);
 if(deep<.001f)return;
 float crest=E(60.7,64.88,t),fall=E(74.8,79.6,t);
 float beams[W*2],edge[W],shore[W];
 for(int x=0;x<W*2;x++){
    float u=x+7.7f*sn(.017f*x+t*.6f);
    float ray=sn(.041f*u+.83f*t+sn(u*.013f-t*.9f))+.61f*sn(.071f*u-.59f*t)+.25f*sn(.19f*u+t);
    beams[x]=8.f*ray+19.f*gs((ray-1.22f)*4.f)+13.f*sn(.005f*u-t*.21f);
    if(x<W){
      edge[x]=(91-82*crest)+29*sn(t*.69f+x*.009f)*(1-crest)+6*sn(t*2.6f+.021f*x)+2*sn(t*2.f-.15f*x)+139*fall;
      shore[x]=MarineVeil::shore(x,t);
    }
 }
 // Each noise octave is bounded by one. Preserve the full moving feather
 // even at maximum refraction, including where the bank curves under the seal.
 constexpr float fine=.47f,finer=.31f,maxTurb=1+fine+finer;
 constexpr float drift=12,crestDrift=5,bedDrift=6,crestStart=-31;
 for(int y=0;y<H;y++){
    MarineVeil veil(y,t);
    float bottom=E(159,351,y);
    for(int x=max(0,int(veil.left-drift*maxTurb));x<W;x++){
      float z=y-edge[x];
      if(z < crestStart-crestDrift*maxTurb || y > shore[x]+bedDrift*maxTurb)continue;
      const auto& g=ocean::grain();
      float turb=g.value(x*.011f-y*.007f+t*.23f,y*.014f-t*.46f)+
          fine*g.value(.056f*x-.13f*t,y*.076f-.31f*t)+finer*g.value(x*.14f+.3f*t,y*.23f+t*.55f);
      float a=deep*veil.weight(x,drift*turb)*E(crestStart,16,z+crestDrift*turb)*E(0,114,shore[x]-y+bedDrift*turb);
      if(a<.002f)continue;
      auto&p=data[y*W+x];
      float d=E(0,290,z);
      float u=beams[int(x+.243*y+2.1*turb)];
      float L=192-64*d+15*turb+u*(1-.77*d)+10*R((y+85)*W+x)+55*gs((z-8-turb*5)*.078);
      L+=18*g.value((x-y*.22)*.048f+t*.41f,.12f*z+t*.28f)*E(150,18,z);
      L+=bottom*23*gs(10*turb+sn(y*.054+t*.91));
      float opacity=a*(.89+.07*bottom);
      p=rgb(ler((p>>16)&255,L+8-14*d,opacity),ler((p>>8)&255,L+5,opacity),ler(p&255,L-13+10*d,opacity));
    }
 }
}
void atmosphere(cairo_t*cr,const Grade &k) {
 days::Sun solar(k.t);
 const float beam=solar.life*(1.-k.night)*(1.-k.ash)*(1.-k.storm*.9f);
 float shaft[W],flare[W],light[W],dusk[W];
 for(int x=0;x<W;++x){
  shaft[x]=gs((x-solar.sx)/328.f)*beam;
  flare[x]=gs((x-solar.sx)/89.f)*beam;
  light[x]=beam*(4.6f*sn(.009f*x+.91f*k.t)+3.2f*sn(.023f*x-.48f*k.t));
  dusk[x]=gs((x-solar.sx)/476.f)*solar.warm*(1-k.night)*(1-k.ash);
 }
 auto*im=cairo_get_target(cr);cairo_surface_flush(im);
 unsigned int*data=(unsigned int*)cairo_image_surface_get_data(im);
 float t=k.t,n=k.night;
 // The water model samples the clean engraved plate with a fresh phase
 // at every frame. Match its ink to the changing light just once, below.
 memcpy(sea,restored,sizeof(sea));
 // During takeoff the low sun can reveal the original etched wingtips.
 // Continue cloud hatching through them until the night sky takes over.
 if(t<4){
   float morning=1-E(2.7,4,t);
   for(int y=54;y<155;++y)for(int x=935;x<1070;++x){
     float a=flightInk(x,y)*morning;
     if(a<=0)continue;
     float l=ler((sea[y][x]>>8)&255,base.at(x,y-31)+R(y*W+x)*3,a);
     sea[y][x]=rgb(l+14,l,l-21);
   }
 }
 ocean::water(reinterpret_cast<unsigned char*>(sea),W*4,t);
 float warm=.6+.27*sin(.12*t+1.3)-.1*cos(.38*t)+.18*k.jungle;
 float glacier=k.glacier;
 for(int i=0;i<512;i++){
   float y=i*.5f,z=y/255.f;
   float s=1+warm*.22-.65*glacier-.8*k.ash;
   float p=1.0f-.48f*abs(z-.58f);
   color[i]=rgb(y+16*p*s,y+.4*p,y-21*p*s);
 }
 float phase=t*.132+sin(t*.083)*1.62;
 float sunX=988+280*sin(phase),sunY=184-135*abs(cos(phase));
 float dayPulse=(1-n)*(.4+.45*abs(cos(phase)))*(1-k.storm*.5);

 float epoch=fcl(k.volc+k.jungle+glacier);
 int id=glacier>=max(k.volc,k.jungle)?2:(k.jungle>=k.volc?1:0);
 float secondary[]={k.volc,k.jungle,glacier};int other=(id==0||id==2)?1:k.volc>glacier?0:2;float mix=secondary[other]/max(.0001f,k.volc+k.jungle+glacier);auto &terrain=future[id];
 // Fast-moving slanting sunlight on the western slope. Its speed
 // accelerates during the old pine's "watching shadows pass" line.
 float slopeLight=B(t,110.5,114.8,119.2,123.1);
 float sunClock=t*.48+9*E(114.5,119.43,t);
 float coldLight=B(t,170.3,176.35,181.44,186.33);
 // Snow is deposited first in shaded gullies. In the last chorus the
 // distant ice repeatedly reaches the lower peaks and recedes again.
 float season=B(t,203.81,218.88,252,263);
 float iceLine=25+89*k.glacier+season*(61+49*sn(.88f*(t-202.f)+.0083f*sq(t-202.f)));
 float snowMask=fcl(k.glacier+season+.44f*B(t,3,9.2,13.12,19.9));
 float shine[W],elev[W],sunLight[W],slope[W],edge[W],aurora[W],ray[W],frost[W];
 for(int x=0;x<W;x++){
    frost[x]=iceLine+11*plasma[x]+7*sn(.047f*x+.66f*t);
    shine[x]=gs((x-sunX)/275.f);
    elev[x]=20*sin(.0065*x+phase*.7)+6*sin(.022*x+.2*t);
    sunLight[x]=gs((x-sunX)/81.f);
    slope[x]=E(620,280,x)*(7.0+35.0*slopeLight)*E(0.,6.,t);
    edge[x]=E(0,.45,abs(x-720)*.0017);
    aurora[x]=56+34*sn(x*.009+t*.44)+10*sn(x*.014-t*.47)+6*sn(x*.048-t*1.6);
    ray[x]=20+8*sn(x*.13+t*.7)+6*sn(x*.44+.08*t)+7*sn(.028*x-.98*t);
 }
 for(int y=0;y<H;y++){
    auto*p=data+y*W;
    float cloudY=gs((y-83)*.009f),ey=E(42,206,y);
    float unity=gs((y-sunY)/145.f),shimmer=gs((y-sunY)/57.f);
    float drift=sn(.047*y-.48*t)*.29f+.0081*y;
    float tideMask=E(384,298,y);
    float descent=E(248,56,y);
    float earth=E(50,170,y)*E(411,268,y);
    float cloudDark=k.ash*(.7+.3*E(400,118,y));
    float west=(y-234)*(1+.035*cos(phase*.65))+234;
    float stretch=1+.014*sn(phase*.73f+1.5708f);
    for(int x=0;x<W;x++){
      float L=(sea[y][x]>>8)&255,r=rad[y][x];
      float keep=E(146,158,r),field=openSky[y][x];
      if(epoch>.001f && keep>.001f){
        // Irregular advancing front rather than a hard linear dissolve.
        float arrival=epoch+(epoch*(1-epoch))*(.58f*sn(drift+.008f*x)+.27f*sn(.04f*x+.027f*y+t*.27f));
        float blend=arrival*keep*edge[x]*tideMask*(1-ocean::foreground(x,y));
        if(blend>.001f){
          float ty=ler(y,west-elev[x]*.29*descent,E(0,56,y));
          float tx=ler(x,(x-720)*stretch+720,E(0,64,min(x,1439-x)));
          float b=terrain.at(tx,ty);if(mix>.0001f)b=ler(b,future[other].at(tx,ty),mix);
          // Accelerating cascades as the new forest colonises the basalt.
          if(k.jungle>.003f && tx>256.f && tx<380.f && ty>165.f && ty<321.f){
             float length=ty-169,dt=sqrtf(max(.01f,length));
             float center=306+19*E(168,305,ty);
             float descent=gs((tx-center)/(16+length*.06))*E(164,180,ty)*E(321,295,ty);
             b+=k.jungle*descent*(12+19*sn(dt*6.f-t*17.f+.51f*tx)+11*sn(dt*7.1f-t*15.f-1.17f*tx));
          }
          L=ler(L,(b-187)*1.045+186,blend*.977f);
        }
      }
      if(field>.001f){
        float wind=sn(x*.012f+y*.018f+t*.58f);
        float wisps=sn(.031f*x-.017f*y-t*.67f+1.4*wind);
        float morning=sn(.006*x-.17*t+.009*y);
        float clouds=.5+.25*wind+.2*wisps+.18*morning+.06*sn(.09f*x+.17f*y+t*.25);
        float veil=cloudY*clouds;
        float daylight=L-25*veil-13*k.storm*wind+dayPulse*(22*unity*shine[x]+36*shimmer*sunLight[x]);
        if(n>0){
           float st=sky.at(1086+(x-720)*1.345f-62*sn(t*.113f),88+2.05*y+24*sn(t*.147f));
           float night=76+(st-73)*.91+86*ey+veil*8;
           if(coldLight>.001f){
              float v=(y-aurora[x]);
              night+=coldLight*(gs(v*.14f)*30+gs((v+31)*.022f)*ray[x]+gs((v-41)*.082f)*17);
           }
           L=ler(L,ler(daylight,night,n),field);
        }else L=ler(L,daylight,field);
      }
      if(x<620&&earth>0.f){
        float cloud=sn(.0131*x+drift-sunClock)*.35f+sn(.026f*x+.013*y-1.8*sunClock)*.25f;
        L+=slope[x]*earth*cloud;
      }
      if(snowMask>.001f&&x<321&&y<183){
        float snow=snowMask*(1-field)*E(321,246,x)*E(183,141,y);
        float catchment=frost[x]-y+(.45f*(L-153.f))+4*R(y*W+x);
        float deposit=snow*E(-22,19,catchment)*E(64,199,L);
        L=ler(L,159+.39f*L,deposit*.77f);
      }
      if(cloudDark>.001f) {
        float ash=sn(.012f*x+2*drift+t)*.6f+sn(.024f*x-.019*y+t*1.6f)*.29f;
        L=ler(L,34+L*.32f+ash*19.f,cloudDark);
      }
      float glint=(.21+.79f*keep)*((7+7*sn(x*.013f+y*.005f+.31f*t))*unity*shine[x]+dayPulse*8*sunLight[x]);
      L+=glint+keep*(7*sn(x*.008f+.18f*t))*E(423,172,y)+k.finale*4;
      if(y>288) L-=E(301,410,y)*(.80f*n+.65f*k.storm)*25;
      if(y>296&&x>1050)L-=E(1050,1180,x)*E(296,400,y)*12.f;
      L=ler(L,244+R(y*W+x)*3,E(436,545,y)*.93);
      // Light passing behind the cloud bank, with a broken path on the
      // water. It is held out of the artwork at the centre of the seal.
      float skyDisc=gs((y-float(solar.sy))/95.f);
      float gleam=skyDisc*(flare[x]*34+shaft[x]*16);
      float mirror=E(290,335,y)*E(434,372,y)*flare[x]*(9+8*sn(.068*x+y*2.7+t*2.35));
      float outside=E(143,188,r);
      L+=outside*(gleam*field+mirror+light[x]*(1-field)*E(434,218,y)+4.8f*shaft[x]);
      // Wet rocks pick up cool ocean light gradually. A hard switch by
      // scanline left a visible horizontal stripe across dark mountains.
      float surf=E(206,339,y)*E(142,177,r);
      float nightTint=n*field;
      float sunset=dusk[x]*outside*E(351,121,y)*(1-field)*(1-surf);
      // A folded, ray-structured curtain rolls across the cold sky
      // on the two "unfolding" notes, clear of the engraved circles.
      float green=0,violet=0;
      if(coldLight>.001f&&field>.001f){
         float v=y-aurora[x]-32;
         float curtain=coldLight*field*E(195,113,y)*E(-119,-46,v)*E(13,-5,v);
         float fine=ray[x]+7*sn(.27f*x+.063f*y+.54f*t);
         green=curtain*(.54f+.023f*fine)*gs((v+9)*.039f);
         violet=curtain*gs((v+46)*.031f);
      }
      int level=clamp(int(2*L),0,511);
      const unsigned plate=color[level];
      float blue=n*surf;
      p[x]=rgb(((plate>>16)&255)+21*sunset-31*nightTint-8*blue-14*green+21*violet,
               ((plate>>8)&255)+2*sunset-9*nightTint-3*blue+46*green,
               (plate&255)-22*sunset+27*nightTint+10*blue+14*green+22*violet);
    }
 }
 pelagic(data,t);
 cairo_surface_mark_dirty(im);
}
}
