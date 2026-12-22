#pragma once
#include "orogeny.hpp"
// Moving cloud decks and the expanding column after the impact. These are
// advected density fields rather than fades between still weather plates.
namespace fronts {
using namespace tide;
inline float eddy(float x,float y,float t){
 auto &g=ocean::grain();
 float u=x+.29f*g.value(y+t*.25f,x+t*.08f);
 float v=y+.31f*g.value(x-t*.5f,y+t*.14f);
 return g.value(u,v)+.51f*g.value(2.1*u+.16*t,2.7*v)+
        .27f*g.value(5.6*u-.2*t,5.5*v+.18*t)+.14f*g.value(11*u,11*v);
}
// A distant fold belt seen down the fjord. The print in front of it stays
// registered. Depth samples run back from the camera. Each rock column is
// raised by the fold and worn back along the drainage network. Reproject
// the surface on each exposure, so the skyline and occlusion change too.
struct Divide {
 static constexpr int width=565,depth=159,rows=210;
 struct Cell {float h,drain,face,aspect,texture;};
 Cell field[width][depth];
 Divide(){
   const auto &g=ocean::grain();
   std::vector<int> order;
   order.reserve(width*depth);
   for(int x=0;x<width;x++)for(int z=0;z<depth;z++){
     float u=x+9*g.value(x*.021f,z*.037f)+3*g.value(x*.043f,z*.069f);
     float v=z+8*g.value(.018f*x,.019f*z);
     auto cone=[&](float i,float j,float h,float slope){
        return h-slope*sqrtf(sq(u-i)+sq((v-j)*1.29f));
     };
     // Stagger the subsidiary peaks. The original highest peak at 164
     // and the lip feeding the waterfall are retained in front.
     float h=max({cone(257,88,147,1.42),cone(305,121,134,1.32),
                  cone(338,86,116,1.41),cone(394,114,128,1.21),
                  cone(434,80,108,1.45),cone(480,113,74,1.41),cone(511,91,68,1.22)});
     // The plane of each folded band intersects the face at an
     // angle. Exposed buttresses and parallel gullies share that strike.
     float rib=x-.4f*z+4*g.value(.054f*x,.04f*z);
     float gully=abs(g.value(.06f*rib,.013f*z+1));
     float rib2=abs(g.value(.16f*rib,.035f*z));
     float ridge=13-23*gully-10*rib2,scale=.026f;
     for(float amp:{31.f,16.2f,8.1f,4.7f,1.8f}){
        float l=g.value(u*scale,v*scale*.82f);
        ridge+=amp*(.39f-abs(l));scale*=2.07f;
     }
     auto &p=field[x][z];
     p.h=max(0.f,h+ridge)*E(0,40,z);
     p.texture=g.value(.22f*x,.17f*z)+.41f*g.at(x,z)+.68f-1.2f*gully-.82f*rib2;
     p.drain=1;
     order.push_back(depth*x+z);
   }
   // Drain each cell to its steepest lower neighbour and accumulate
   // catchment area in descending height order. No state crosses frames.
   auto cell=[&](int i)->Cell&{return field[i/depth][i%depth];};
   sort(order.begin(),order.end(),[&](int a,int b){return cell(a).h>cell(b).h;});
   for(int i:order){
     int x=i/depth,z=i%depth;
     float steep=0;
     int sink=i;
     for(int dx=-1;dx<=1;dx++)for(int dz=-1;dz<=1;dz++){
       if(x+dx<0||x+dx>=width||z+dz<0||z+dz>=depth)continue;
       int n=i+dx*depth+dz;
       float diff=(cell(i).h-cell(n).h)*(dx&&dz?.7071f:1.f);
       if(diff>steep){steep=diff;sink=n;}
     }
     if(sink!=i)cell(sink).drain+=cell(i).drain;
     cell(i).drain=fcl(.18f*logf(cell(i).drain));
   }
   for(int x=0;x<width;x++)for(int z=0;z<depth;z++){
     auto &p=field[x][z];
     auto slope=[&](int span){
       return (field[max(x-span,0)][z].h-field[min(x+span,width-1)][z].h)/(2*span);
     };
     float dx=.6f*slope(4)+.4f*slope(1);
     float dz=(field[x][min(z+3,depth-1)].h-field[x][max(z-3,0)].h)/6;
     float inv=1/sqrtf(1+dx*dx+dz*dz);
     p.face=dx*inv;
     p.aspect=(.75f+.34f*dz)*inv;
   }
 }
 void expose(uint32_t*data,int pitch,const Grade&k,const days::Sun&sun){
   const float t=k.t;
   const float first=B(t,1.2,14.7,25.25,35.82);
   const float fold=B(t,31.63,49.56,63.77,96.25);
   const float old=B(t,89.19,113.73,121.10,140.63);
   const float ice=B(t,151.75,177.43,184.8,203.81);
   const float late=B(t,201.95,227.48,238.42,265.09);
   const float strength=.51f*first+fold+old+ice+.79f*late;
   const float erosion=E(63.77,91.91,t)*fold+.53f*old+
                       E(179.85,197.15,t)*ice+E(228.98,254.97,t)*late;
   // Successive glacial advances become faster during the final million
   // years. The ice line is terrain height, not a stripe in screen space.
   const float cycles=.5f+.5f*sn(.88f*(t-202.f)+.0083f*sq(t-202.f));
   const float freeze=.42f*first+.27f*old+k.glacier+late*(.16f+.78f*cycles);
   const float snowLine=164-75*freeze;
   const float motion=1-B(t,118.36,119.56,121.10,123.4);
   const float shade=B(t,114.1,115.96,117.76,119.32);
   const float sunAngle=.60f+.28f*sun.azimuth*motion;
   const float dusk=34*k.night+21*k.storm+78*k.ash;
   const float warmth=18*sun.warm*(1-k.night);
   // Reset both the far divide and the lower edge of the near fold
   // before reprojecting them, including on out-of-order seeks.
   for(int y=0;y<244;y++)std::copy_n(openSky[y],width,coastmask[y]);
   if(strength<.001f)return;
   for(int x=0;x<width;x++){
     // Slip proceeds from the older, western thrust towards the sea.
     float e=E(31.63,49.56,t-x*.018f);
     float up=.49f+.22f*first+.43f*fold*e+.33f*old+.51f*ice+
              (.31f+.12f*cycles)*late;
     float pass=shade*gs((x-660*E(115.96,118.42,t)+80)*.0095f);
     float front=E(549,467,x)*E(235,327,x)*fcl(strength)*.87f;
     if(front<.001f)continue;
     float rim=rows,prev=rows,tone=190;
     float ink[rows]={};
     for(int z=1;z<depth;z++){
       const auto &p=field[x][z];
       float h=up*p.h-erosion*(14*p.drain+12*gs((x-374.f-.47f*z)/42.f));
       float y=231.f-.39f*z-h;
       float snow=E(snowLine-13,snowLine+14,h+12*p.aspect+22*p.drain-17*p.face+9*p.texture);
       float alignment=sunAngle*p.face+.75f*p.aspect;
       float l=114+94*alignment+24*p.texture-21*p.drain;
       l=ler(l,193+77*alignment+18*p.texture,snow);
       l=ler(l,223,.20f*z/depth)-dusk-pass*49;
       if(y<rim){
          float inv=1/max(.001f,prev-y);
          for(int j=max(0,int(y));j<min(rows,int(ceilf(rim)));j++){
             float w=fcl(rim-j)-fcl(y-j);
             // Resolve split samples exactly once, including when a
             // subpixel of cliff is hidden behind the previous ridge.
             float lum=ler(l,tone,fcl((j+.5f-y)*inv));
             ink[j]+=w*lum;
          }
          rim=y;
       }
       prev=y;tone=l;
     }
     for(int j=max(0,int(rim));j<rows;j++){
        float cover=fcl((j+1)-rim);
        float a=front*E(ridge[x]+30,ridge[x]-9,j)*E(205,150,j)*cover;
        if(a<.001f)continue;
        // Bedding cuts obliquely across the fall line. The leeward
        // flanks carry the most ink and hold their snow the longest.
        float rock=base.at(149+(x-362)*.78f,j*.83f+73-14*sn(x*.026f));
        float lum=ink[j]/cover+R(j*width+x)*7+.54f*(rock-169);
        lum=ler(lum,rock-16-dusk,.21f);
        lum=ler(lum,212-dusk,E(30,180,j)*.47f);
        float blue=freeze*7+13*k.night;
        auto &q=data[j*pitch+x];
        q=rgb(ler(q>>16&255,lum+14+warmth-blue,a),
              ler(q>>8&255,lum,a),ler(q&255,lum-20-warmth*.56f+blue*1.6f,a));
        coastmask[j][x]*=1-a;
     }
   }
 }
};
// Warm light follows the bright sinter channels down the two stepped
// cascades, then cools to grey on the threshold of the first chorus.
// After impact the vent is smothered by the same ash as the nearer rocks.
inline void caldera(cairo_t*c,const Grade&k){
 const float t=k.t;
 float live=B(t,35.82,42.88,50.53,56.33);
 if(live<.001f)return;
 auto im=cairo_get_target(c);cairo_surface_flush(im);
 float core=gs((t-49.56f)*1.4f);
 for(int y=0;y<321;y++){
    auto *p=(uint32_t*)(cairo_image_surface_get_data(im)+y*cairo_image_surface_get_stride(im));
    float hot=E(39,44.3,t-.012f*y)*E(56,51,t-.004f*y);
    float age=sqrtf(max(0.f,y-75.f));
    for(int x=0;x<510;x++){
      float q=x-183.f,v=y-87.f;
      float fire=gs(q*.021f)*gs(v*.032f);
      float fall=E(36,80,y)*E(320,275,y)*E(-2,22,x+.57f*v-52)
                 *E(46,-5,q-1.06f*v-.33f*max(0.f,v-115));
      float a=live*(fire+.76f*fall*hot)*E(510,400,x)*E(8,38,y);
      if(a<.001f)continue;
      auto h=p[x];float r=h>>16&255,g=h>>8&255,b=h&255;
      float crack=E(141,217,g)*(.78f+.22f*sn(2.7f*age-t*4.1f+q*.067f));
      float heat=a*(.23f+crack+.16f*core);
      p[x]=rgb(r+heat*82+core*19*fire,g+heat*(23-31*crack),b-heat*(22+61*crack));
    }
 }
 cairo_surface_mark_dirty(im);
 haze(c,183,87,99,69,0xff7629,live*(.47f+core*.34f));
 haze(c,183,84,38,26,0xffefb6,live*.74f);
 // Wind advects the slowest embers farthest while the larger, denser
 // lapilli fall back into the cone. Independent repeat periods avoid pulses.
 for(int i=0;i<114;i++){
   float seed=rn(i+53),u=rem(t*(.49f+.31f*seed)+rn(i+359));
   float height=13+38*rn(i+613);
   float x=183+8*R(i+441)+39*R(i+701)*u+23*u*u*seed;
   float y=85-4*height*u*(1-u);
   float glow=live*E(0,.21,u)*E(1,.53,u)*(.56f+.31f*seed);
   seg(c,x,y,x+.36f,y+1.81f*(1-2*u),.47f+.88f*seed,i%4?0xffefb6:0xff813a,glow);
 }
}
// Two bands of vapour at different depths. Moist air lifts up the
// orographic slope, pools in the valley at "silence", and fills the
// saddle when the sky comes near. Ash then crosses the same airspace.
inline void stratus(cairo_surface_t*im,const Grade&k){
 float t=k.t;
 float breath=B(t,.0,1.8,17.42,22)*(.65f+.35f*sn((t-13.12f)*.99f));
 float near=B(t,132.44,137.5,138.06,142.42);
 float hush=B(t,115.96,119.96,121.10,124.73);
 float spring=B(t,147.1,149.2,152.68,156.68);
 float melt=B(t,184.8,191.92,197.15,201.72);
 float veil=.32f*breath+.48f*k.rain+.43f*hush+.65f*near+.69f*k.ash+
            .48f*spring+.55f*melt+.24f*B(t,218.88,225,231,236)+.31f*B(t,254.78,259.27,261.55,267);
 if(veil<.001f)return;
 float wind=t*.29f+1.65f*sn(.38f*t)+1.34f*k.storm;
 float umbra=97*k.ash+52*k.storm;
 float light=227-63*k.night-umbra;
 float ashFront=641-327*(t-144.21f);
 float shaft=E(148.2,149.2,t)*E(152.68,149.2,t);
 const auto &g=ocean::grain();
 for(int x=0;x<584;x++){
    float floor=118+.18f*x+13*sn(.021f*x-.84f*wind)+6*sn(.052f*x+.45f*wind);
    float centre=floor+42-56*near-31*k.ash-9*breath;
    float radius=24+22*near+35*k.ash+17*k.storm;
    float cross=E(ashFront-173,ashFront+91,x);
    float a=veil*E(580,384,x)*(1-k.ash*.86f*(1-cross));
    if(a<.001f)continue;
    int lo=max(0,int(centre-radius*2-61)),hi=min(323,int(centre+radius*2));
    auto *p=(uint32_t*)cairo_image_surface_get_data(im)+x;
    int pitch=cairo_image_surface_get_stride(im)/4;
    for(int y=lo;y<hi;y++){
       float v=y-centre;
       float mist=gs(v/radius)+.55f*gs((v+53+8*sn(.025f*x+wind))/(radius*.55f));
       if(mist<.003f)continue;
       float n=g.value(x*.016f-wind,.049f*y+wind*.36f);
       float fine=g.value(.054f*x-.74f*wind,.115f*y+.95f*n-.37f*wind);
       float density=fcl(a*mist*E(-.74,.81,n+.34f+.54f*fine))*E(323,276,y);
       auto &q=p[pitch*y];
       float l=light+11*n+9*fine+20*shaft*gs((x-273-y*.51f)*.012f);
       float cool=k.night+k.storm*.68f;
       q=rgb(ler(q>>16&255,l+14-28*cool+15*shaft,density),
             ler(q>>8&255,l,density),ler(q&255,l-13+31*cool-13*shaft,density));
    }
 }
}
inline void cloud(cairo_t*c,const Grade&k){
 auto im=cairo_get_target(c);cairo_surface_flush(im);
 float t=k.t,ash=B(t,143,143.36,146.79,151.99),dt=max(0.f,t-143.f);
 float drift=t*.36f+1.6f*sn(.21*t);
 float weather=(.49f+.64f*k.rain+.52f*k.snow+.47f*B(t,132,136,140,143))*E(0,5,t)*(1-k.night*.6f);
 days::Sun sun(t);
 static Divide divide;
 divide.expose((uint32_t*)cairo_image_surface_get_data(im),cairo_image_surface_get_stride(im)/4,k,sun);
 massif::ridgeLine(im,k);
 for(int y=0;y<(ash>0 ? 322 : 200);y++){
    auto *p=(uint32_t*)(cairo_image_surface_get_data(im)+y*cairo_image_surface_get_stride(im));
    float Y=y*.026f+.41f*sn(y*.023f-t*.22f);
    float rise=(298.f-y)/(56.f+dt*183.f);
    float size=(1-exp(-dt*1.42f));
    float spill=(126.f+dt*46)*size;
    float height=294.f-235.f*size-42*dt;
    float axis=1114.f+(298-y)*.18f*size+11*sn(.056*y+t)*size;
    float cloudY=gs((y-height-38*size)/(84.f*size+1));
    float stem=E(0,.14,dt)*E(309,272,y)*E(1.37,.77,rise);
    float breadth=spill*(.51f+.56f*cloudY+.21f*sn(y*.029f+dt*2))+.1f;
    float temp=E(150,301,y)*exp(-dt*.79f);
    float sunY=gs((y-sun.sy)*.022f);
    for(int x=0;x<W;x++){
      float sky=coastmask[y][x]*weather;
      if(sky<.003 && (ash==0 || x<740))continue;
      auto q=p[x];float r=q>>16&255,g=q>>8&255,b=q&255;
      if(sky>.003f){
        float u=(x-.52f*y)*.0104f-drift;
        float z=eddy(u,Y,t);
        float a=E(.03,.96,z+.26f*k.storm)*sky*.48f;
        float rim=gs((z-.245f)*4.f)*sky;
        float l=a*((126.-51.*k.storm)-g)+12*rim;
        float sunbeam=gs((x-sun.sx)*.029f)*sunY*sun.life*(1-k.storm)*(1-k.night)*E(1,-.22,z);
        r+=l+32*sunbeam;g+=l+24*sunbeam;b+=l+6*sunbeam;
      }
      if(ash>0 && x>740){
        float n=eddy((x-axis)*.023f-dt*.73f,(y+dt*87)*.032f,dt);
        float s=(x-axis)/breadth;
        float cap=(x-axis)/(spill*1.41f+.1f);
        float density=max(stem*gs(s*1.14f),cloudY*gs(cap));
        density=ash*E(.04,.77,density*(1+.42f*n))*E(318,296,y)*E(740,890,x);
        float fire=(gs(s)*.78f+temp)*E(3.66,.12,dt)*(.91f+.27f*n);
        float graphite=52+21*n+19*cloudY+13*gs((density-.4f)*5);
        r=ler(r,graphite+fire*236+13,density);
        g=ler(g,graphite+fire*117,density);
        b=ler(b,graphite+fire*31-12,density);
      }
      p[x]=rgb(r,g,b);
    }
 }
 cairo_surface_mark_dirty(im);massif::spill(c,k,massif::Cycle(k));cairo_surface_flush(im);
 stratus(im,k);
 cairo_surface_mark_dirty(im);
 caldera(c,k);
}
}
