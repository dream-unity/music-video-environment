#pragma once
#include "world.hpp"
// The western divide, in front of the far ridge. Unit-depth transects run
// from the near foot of the mountains to the skyline. The four lobes have
// independent fold histories and share a system of tributaries. As a ridge
// loses height the ray sees past it to another peak, or all the way to sky.
namespace massif {
using namespace tide;
struct Cycle {
 float t,west,east,step,cut,ice,wet,spring,light,reveal;
 Cycle(const Grade& k):t(k.t){
   const float a=B(t,1,6,16,25),w=B(t,20,27,35,47);
   // An old range wears down. A later uplift migrates seaward. The last
   // million years are told by the moving ice front, not plate motion.
   west=.96f-.23f*E(.2,11,t)-.51f*E(14.7,34.28,t)
        +.51f*E(53,76,t)-.47f*E(83,105,t)+.42f*E(107,124,t)
        -.35f*E(127,146,t)+.61f*E(148.2,176.38,t);
   east=.41f+.54f*E(.5,14.7,t)-.75f*E(15,32.57,t)+.77f*E(46,66,t)
        -.48f*E(70,88,t)+.56f*E(91.91,115.96,t)-.72f*E(119,145,t)+.65f*E(149,175,t);
   step=.34f+.57f*w+.5f*B(t,61,84,88,108)+.39f*B(t,121,138,140,149)+.41f*E(150,174,t);
   cut=.07f+.55f*E(4,32,t)-.38f*E(44,62,t)+.39f*E(70,105,t)-.48f*E(106,119,t)
       +.62f*E(120,143.6,t)-.58f*E(148,173,t)+.43f*E(178,234,t);
   float cycle=.5f+.5f*sn(.46f*(t-177)+.004f*sq(t-177)+.45f*sn(t*.16));
   ice=fcl(.56f*a+.41f*B(t,83,92,97,109)+k.glacier+
        B(t,179,188,225,242)*(.13f+.85f*cycle)+.13f*E(251,271,t));
   spring=B(t,9,13.12,16.85,21)+B(t,90,98,108,112)+B(t,179,191,197,205)
         +B(t,205,218,228,236)*(1-cycle)+B(t,246,255,259,265);
   wet=fcl(.14f+.31f*sn(t*.245f)+.6f*k.rain+.52f*k.flow+.66f*spring+.51f*k.tide);
   light=.28f+.57f*days::Sun(t).azimuth;
   reveal=E(.25,7.2,t)*(1-.98f*k.volc);
 }
};
struct Falls {
 float x,lip,awake,flow;
 Falls(const Grade&k,const Cycle&v){
    x=287-24*v.cut+16*v.east;
    lip=328-(86+60*v.east-43*v.cut+15*v.spring);
    awake=E(1,6,k.t)*(1-k.volc)*(1-.97f*k.glacier)*(1-k.ash);
    flow=.08f+.92f*v.wet;
 }
};
struct Fold {
 static constexpr int nx=485,nz=162,ny=265;
 struct Cell {float a,b,c,rough,runoff,lode;};
 Cell cell[nx][nz];
 // Trace exposed facets along eroded gullies in screen space. A direct
 // extrusion of the elevation samples leaves long vertical stripes where
 // a single rock step occupies several rows. Keep the erosion map fixed,
 // and advect the moving silhouette and its sky mask together.
 struct Facet { int x; float u,patina,skyInk; };
 Facet face[244][nx];
 float tone[244][nx],rimAt[nx];
 Fold(){
   auto&g=ocean::grain();
   for(int y=0;y<244;y++)for(int x=0;x<nx;x++){
      float angle=sn(.021f*x+.014f*y);
      float v=(x-.23f*y*angle);
      float f=4.5f*g.value(.021f*v,.030f*y)+1.7f*g.value(.055f*v,.085f*y)
             +.57f*g.value(.14f*v,.19f*y);
      float sx=clamp(x+f+angle*3,0.f,nx-1.001f);
      int a=int(sx);
      float vein=g.value((v+f)*.174f,(y-.23f*x)*.077f);
      float accent=gs((vein-.09f)*5)-gs((vein+.19f)*5);
      float hatch=base.at(33+x*.52f+.18f*y,78+.57f*y+21*sn(.009f*x))-151;
      float laid=sn(y*.92f-x*.55f+.74f*sn(x*.28f)+.55f*sn(.33f*y));
      hatch+=11*laid*E(179,95,hatch+143);
      float skyInk=194+27*E(0,169,y)+3*R(y*W+x);
      face[y][x]={a,sx-a,accent*15+8*vein+hatch*.57f,skyInk};
   }
   for(int i=0;i<nx;i++)for(int j=0;j<nz;j++){
      float u=i+13*g.value(.014f*i,.025f*j)+3*g.value(i*.047f,j*.06f);
      float v=j+8*g.value(.027f*i,.023f*j);
      auto cone=[&](float x,float z,float h,float dx,float dz){
        return h-sqrtf(sq((u-x+(v-z)*.28f)*dx)+sq((v-z)*dz));
      };
      float a=max({cone(163,112,194,1.09,1.92),cone(50,92,145,1.17,1.7),cone(109,70,135,1.87,1.88)});
      float b=max({cone(243,121,166,1.2,1.96),cone(322,102,137,1.48,2.18),cone(379,133,102,1.19,1.5)});
      float c=max({cone(80,38,121,1,2.2),cone(203,46,102,1.46,2.55),cone(265,39,90,.91,2.73),cone(5,52,94,1.4,2.05)});
      // Tilted beds, broken ribs and branching channels in ground space.
      float slip=(u-.42f*v)*.067f;
      float bed=abs(g.value(slip,v*.019f))+.58f*abs(g.value(slip*2.3f,v*.042f));
      float noise=0;
      for(float scale=.018f,amp=31;scale<.89f;scale*=2.1f,amp*=.496f)
        noise+=amp*(.32f-abs(g.value(u*scale,v*scale)));
      float drainage=gs((u-198-.62f*v-7*sn(v*.17f))/29)
            +.77f*gs((u-114+v*.42f-11*sn(.063f*v))/21)
            +.57f*gs((u-332+.13f*v+8*sn(.1f*v))/20);
      float scarp=15-23*bed+noise;
      cell[i][j]={a,b,c,scarp,drainage*34+7*bed,11*g.at(i,j)+18-34*bed};
   }
 }
 inline void paint(cairo_surface_t*im,const Grade&k,const Cycle&v){
   if(v.reveal<.0001f)return;
   auto data=(uint32_t*)cairo_image_surface_get_data(im);
   int pitch=cairo_image_surface_get_stride(im)/4;
   float h[2][nz]={};
   const float t=k.t,wet=v.wet;
   const float shade=51*k.night+28*k.rain+93*k.ash;
   const float sun=days::Sun(t).life, warmth=days::Sun(t).warm;
   float snowline=167-112*v.ice-11*sn(.29f*t);
   for(int i=0;i<nx;i++){
     float*alt=h[i%2],*left=h[(i+1)%2];
     float rim=249.f,prev=rim,old=142;
     float col[ny]={};
     float pass=gs((i+75-637*E(115.96,118.7,t))/148)*B(t,114,116,118,120);
     float cloud=16*sn(.028f*i-t*.79f)+6*sn(.038f*i+t*.45f);
     for(int j=0;j<nz;j++){
       const auto&z=cell[i][j];
       float outer=max({z.a*v.west,z.b*v.east,z.c*v.step});
       float snow=v.ice*E(24,122,j)*E(341,216,i);
       float y0=max(0.f,outer+z.rough*(.28f+.56f*E(18,142,outer))-v.cut*z.runoff);
       float height=(y0+snow*(11+.28f*z.runoff))*E(0,15,j);
       alt[j]=height;
       float y=246-.27f*j-height;
       if(y<rim){
         float dx=left[j]-height,dz=height-alt[max(0,j-1)];
         float inv=1.f/sqrtf(1.f+dx*dx+dz*dz);
         float side=(dx*v.light+.39f*dz+.19f)*inv;
         float ledge=E(snowline-14,snowline+13,height+z.runoff*.6f+22*inv-8*abs(dx*inv)+z.lode*.65f);
         float stone=113+103*side+z.lode*.85f+14*inv-13*wet;
         float ink=ler(stone,175+82*side+z.lode*.53f,ledge);
         ink=ler(ink,221,j*.00166f)-shade+cloud*.57f-46*pass;
         float invdy=1.f/max(.0001f,prev-y);
         for(int yy=max(0,int(y));yy<min(ny,int(ceilf(rim)));yy++){
            float fraction=fcl(rim-yy)-fcl(y-yy);
            col[yy]+=ler(ink,old,fcl((yy+.5f-y)*invdy))*fraction;
         }
         rim=y;old=ink;
       }
       prev=y;
     }
     rimAt[i]=rim;
     for(int y=0;y<244;y++)tone[y][i]=col[y];
   }
   for(int y=0;y<244;y++){
     for(int i=0;i<nx;i++){
       float mix=v.reveal*E(480,331,i);
       float a=mix*E(244,157,y);
       if(a<.001f)continue;
       const auto &rake=face[y][i];
       int u=rake.x;
       float cover=ler(fcl(y+1.f-rimAt[u]),fcl(y+1.f-rimAt[u+1]),rake.u);
       float rock=ler(tone[y][u],tone[y][u+1],rake.u);
       auto &p=data[y*pitch+i];
       float r=p>>16&255,g=p>>8&255,b=p&255;
       // Sky is exposed as rock is lost. Use the same moving stars as the
       // surrounding print and keep the cloud mask attached to the skyline.
       float air=0;
       if(cover<1){
         float day=rake.skyInk+9*sn(.018f*i-.42f*t+.04f*y);
         air=day;
         if(k.night>0){
           float st=sky.at(171+i*1.35f-62*sn(.113f*t),88+2.05f*y+24*sn(t*.147f));
           air=ler(day,61+.83f*(st-73)+84*E(0,184,y),k.night);
         }
         air+=.21f*(base.at(i*.44f+319,y*.39f)-195.f)+5*sn(.015f*i+.017f*y+.4f*t)
              -23*k.storm-95*k.ash;
       }
       float land=rock/max(.001f,cover)+rake.patina+7*sun;
       land=ler(land,208-shade,.25f*E(73,180,y));
       land+=21*gs((y-ler(rimAt[u],rimAt[u+1],rake.u)-.45f)*1.1f);
       float l=ler(air,land,cover);
       float cool=21*k.night+13*v.ice;
       float hot=warmth*16*(1-k.night);
       p=rgb(ler(r,l+14+hot-cool,a),ler(g,l,a),ler(b,l-19+cool*1.46f-hot*.68f,a));
       coastmask[y][i]=ler(coastmask[y][i],1-cover,a);
     }
   }
 }
};
// A waterfall incises the fault. A larger discharge widens the curtain,
// then breaches two side notches. Drops have equal increments of flight
// time, so they spread apart as gravity accelerates them into the pool.
inline void spill(cairo_t*c,const Grade&k,const Cycle&v){
 float t=k.t;
 const Falls falls(k,v);
 if(falls.awake<.003f)return;
 const float erosion=v.cut,lip=falls.lip,x0=falls.x,awake=falls.awake;
 auto im=cairo_get_target(c);
 cairo_surface_flush(im);
 auto pix=(uint32_t*)cairo_image_surface_get_data(im);
 int pitch=cairo_image_surface_get_stride(im)/4;
 auto &grain=ocean::grain();
 // New exposed canyon behind the streams. Mark the steep wall in layered
 // basalt, cool in shadow. Mist intervenes between the head and the pool.
 for(int y=143;y<332;y++){
   float u=E(lip,329,y),cx=x0+27*u;
   float head=lip-13+6*sn(.076f*y+.33f*t);
   float j=6*sn(y*.089f)+4*sn(y*.31f);
   for(int x=197;x<422;x++){
     float edge=abs(x-cx+j);
     float ext=.9f*gs((x-313)/25.f)*E(204,230,y);
     float a=awake*max(ext,E(95+22*erosion,37,edge)*E(head-15,head+17,y))*E(332,286,y);
     if(a<.001f)continue;
     auto &p=pix[y*pitch+x];
     float bed=grain.value(x*.069f-y*.019f,y*.014f)+.5f*grain.value(.16f*x,.057f*y);
     // Fractures slope with the cliff. Match the scales on both axes
     // so the wall behind the streams keeps the grain of the print.
     float l=base.at(22+(x-197)*1.13f+3*bed,92+.91f*(y-143)+7*bed);
     float fault=grain.value(.21f*x-.086f*y+.33f*bed,.059f*y);
     float rim=gs((fault-.17f)*4.6f)-gs((fault+.13f)*5);
     float val=ler(l,91+65*bed,.44f)+18*rim+10*sn(.48f*y+.13f*x+bed)-42*k.night+19*u;
     p=rgb(ler(p>>16&255,val+12,a),ler(p>>8&255,val,a),ler(p&255,val-17,a));
   }
 }
 cairo_surface_mark_dirty(im);
}
// Draw the falling water on the final 1080-line surface. Keep the wet
// rock and distant mist in the earlier pass beneath it. Motion is derived
// from song time, including the side jets and the spray at the foot.
inline void cascade(cairo_t*c,const Grade&k){
 const float t=k.t;
 const Falls falls(k,Cycle(k));
 if(falls.awake<.003f)return;
 const float x0=falls.x,lip=falls.lip,flow=falls.flow,awake=falls.awake;
 for(int m:{-1,1,0}){
   float power=m?E(m>0?.34f:.48f,1,flow)*(.53f+.46f*sn(.18f*t+m*1.56f)):.56f+.44f*flow;
   float a=power*awake;
   if(a<.004f)continue;
   float x=x0+(m==1?57:m==-1?-47:0),top=lip+(m==1?23:m==-1?36:0);
   float width=(m?7.7f:16.8f)*(.37f+power*.78f),height=327-top;
   float jet=9+16*power+4*m;
   float light=1-.25f*k.night-.21f*k.storm;
   float sprayLight=light*fcl((m?1.68f:1.30f)*a);
   // The advancing sheet stretches under gravity. Resolve each surface
   // sample once in flight coordinates. Eddies travel with the stream
   // and break up the rim before it disappears into the plunge pool.
   const auto &g=ocean::grain();
   auto im=cairo_get_target(c);
   cairo_surface_flush(im);
   auto pix=(uint32_t*)cairo_image_surface_get_data(im);
   int pitch=cairo_image_surface_get_stride(im)/4;
   float sx=float(cairo_image_surface_get_width(im))/W;
   float sy=float(cairo_image_surface_get_height(im))/H;
   int first=max(0,int((x-width-19)*sx));
   int last=min(cairo_image_surface_get_width(im),int((x+jet+width+20)*sx));
   for(int row=max(0,int((top-7)*sy));row<332*sy;row++){
      float y=(row+.5f)/sy;
      float u=fcl((y-top+2)/height);
      float foot=E(330,306,y);
      float h=sqrtf(u);
      float center=x-6+(jet+6)*h+1.15f*sn(4*h+.93f*t)*h;
      float span=width*(1-.12f*sn(4*h))+1.5f*u;
      float clock=h-t*(.86f+.04f*m);
      for(int col=first;col<last;col++){
         float offset=(col+.5f)/sx-center;
         float arch=2*sn(.34f*offset+m)+.67f*sn(offset+.61f*t);
         float z=y-top+2-arch;
         float v=offset/span;
         if(abs(v)>1.57f||z<-1)continue;
         float ripple=g.value(.23f*offset+2*m,5*h-.85f*t);
         float seam=.55f*sn(8*v+.18f*t)+.37f*sn(31*v+.42f*t);
         float fi=offset+.85f*ripple+.48f*seam+h*(.82f+u)*sn(4*v+.29f*t);
         float spray=g.value(.72f*fi,13*clock);
         float lace=g.value(.46f*fi+.25f*spray,7.2f*clock);
         float crest=g.value(.23f*fi+h+.38f*lace,h*3.23f-.32f*t);
         float foam=.41f*lace+.34f*crest+.18f*spray+.24f*ripple;
         float a1=E(-.7f,.95f,z)*E(1.12f,.57f,abs(v)-foam*(.25f+.24f*u));
         float alpha=a1*fcl(.95f+.38f*foam)*foot*sprayLight;
         if(alpha<.002f)continue;
         float shadow=E(-.19f,-.68f,crest+.52f*lace+.21f*seam);
         float l=227+42*foam+10*spray-52*shadow+12*gs(.75f*z)-13*k.night;
         auto &p=pix[row*pitch+col];
         p=rgb(ler(p>>16&255,l+8-12*shadow,alpha),
               ler(p>>8&255,l+3,alpha),ler(p&255,l-10+9*shadow,alpha));
      }
   }
   cairo_surface_mark_dirty(im);
   haze(c,x+jet,326,48*power+13,12+power*12,0xfffdf0,.96*sprayLight);
   for(int q=0;q<63;q++){
      float s=R(q*13+19);
      float flight=rem(rn(q+923)+t*(.84f+.19f*rn(q+311)));
      float age=flight*flight;
      float px=x-6+(jet+6)*flight+s*(width+5*age)+1.9f*sn(11*s+t+flight);
      float py=top+age*height;
      float alpha=sprayLight*E(.03,.23,flight)*E(1,.81,flight);
      seg(c,px,py,px+.37f+flight*.57f,py+1.86f+flight*6,.44f+rn(q)*.5f,0xfffefa,alpha*.48f);
      dab(c,px+4*s*age,py,.34f+age*.32f,0xfffffe,alpha);
   }
   for(int j=0;j<190;j++){
      float w=rem(.89f*t+rn(j*24+3));
      float xx=x+jet+width*R(42*j+1)+w*(21*R(431*j+7)+7);
      float yy=327-4*w*(1-w)*(4+16*rn(78*j+13));
      dab(c,xx,yy,.29+.82*rn(j+11),0xfffbe4,sprayLight*E(0,.12,w)*(1-w)*.93f);
   }
   for(int j=0;j<33;j++){
      float s=rem(t*(.62f+.28f*rn(j+32))+rn(14*j+3));
      float xx=x+jet+(R(5*j+7)*40+9*s)*s,yy=326-s*(1-s)*(35+rn(j+4)*58);
      haze(c,xx,yy,9+36*s,6+19*s,0xfffce3,sprayLight*E(0,.14,s)*(1-s)*.41f);
   }
   for(int j=0;j<8;j++){
      float s=rem(.41f*t+j*.125f);
      float r=s*48*power;
      if(r<.1f)continue;
      cairo_save(c);
      cairo_translate(c,x+jet+8*s,327+5*s);cairo_scale(c,1,.12);
      cairo_arc(c,0,0,r,.19+1.1*s,2.89);
      cairo_restore(c);ink(c,0xfffdee,.69*sprayLight*E(0,.16,s)*(1-s));
      cairo_set_line_width(c,.72);cairo_stroke(c);
   }
 }
}
inline void ridgeLine(cairo_surface_t*im,const Grade&k){
 static Fold divide;
 Cycle cycle(k);divide.paint(im,k,cycle);
}
}
