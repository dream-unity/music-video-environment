#pragma once
// A continuous exposure pass on the assembled frame. It keeps moonlight,
// weather, the backlit crest and both banks in the same space.
namespace light {
using namespace tide;
inline void finish(cairo_surface_t *out,const Grade &k,lens::Mark view){
 constexpr int nx=lens::width,ny=lens::height;
 float t=k.t;
 days::Sun s(t);
 float active=E(0,3.45,t);
 float blue=active*(.09f+.38f*(1-s.life)+.48*k.rain+.35f*k.glacier);
 float eclipse=active*(k.night+.2f*k.glacier);
 float fire=B(t,138.7,143,143.52,148.85);
 float sea=B(t,52.31,57.29,75,81.3);
 float thaw=B(t,147.77,150.4,161.8,169.93);
 float bloom=B(t,263,267.71,272,277);
 float season=k.jungle*.67f+thaw*.32f;
 float shore=active*(1-k.ash)*(1-.63*k.impact);
 float amber=(1-k.rain)*(1-k.night)*s.warm;
 float beam=amber+.33f*s.life*(1-k.night)+.45f*fire;
 float dusk=(.19f+.81f*s.life)*(1-k.rain)*(1-k.night);
 float lamp=E(206.9,209.6,t)*E(215.6,212,t);
 // Two series of moving shafts, at different depths in the mist.
 float edge[nx],sx[nx],wet[nx],forest[nx],back[nx],core[nx],seabed[nx],slant[3100];
 for(int i=0;i<3100;i++){
   float p=(i-550)-s.sx;
   slant[i]=gs(p*.0027f)*(.48+.27*sn(.028*p-.49*t)+.22*sn(.079*p+.38*t)+.14*sn(.119*p+.3*t));
 }
 for(int i=0;i<nx;i++){
   float z=(i+.5f)/nx*2-1;
   float x=view.x+z*720/view.z;
   sx[i]=x;
   edge[i]=sq(z*z);
   forest[i]=E(853,1030,x)+E(535,337,x);
   wet[i]=E(347,611,x);
   if(sea>0)seabed[i]=MarineVeil::shore(x,t);
   back[i]=gs((x-720)/182.f);
   core[i]=gs((x-720)/140.f);
 }
 for(int j=0;j<ny;j++){
   float v=(j+.5f)/ny*2-1,y=view.y+v*268/view.z;
   float top=E(233,46,y),surf=E(275,340,y)*E(493,383,y),land=E(79,210,y)*E(383,320,y);
   float area=E(540,421,y);
   MarineVeil veil(y,t);
   float exposure=shore*area;
   float flash=fire*E(392,169,y);
   float shafts=beam*E(422,134,y)*(1-k.ash);
   float lantern=(bloom+.26*lamp)*gs((y-196)*.0088f);
   float skew=(y-float(s.sy))*(.38f*float(s.azimuth)+.039f);
   auto *p=(uint32_t*)(cairo_image_surface_get_data(out)+j*cairo_image_surface_get_stride(out));
   for(int i=0;i<nx;i++){
     unsigned q=p[i];float r=q>>16&255,g=q>>8&255,b=q&255;
     float l=(r*.245f+g*.635f+b*.12f)/255.f,mid=4*l*(1-l);
     float amberInk=fcl((r-b-32)*.032f);
     float ray=slant[int(sx[i]+skew+550)]*shafts;
     float haze=core[i]*lantern,sky=top*(1-back[i]);
     float kelp=land*season*forest[i];
     float shoal=surf*wet[i];
     if(sea>0)shoal+=sea*veil.weight(sx[i])*E(0,114,seabed[i]-y);
     float saturation=mid*(1-.79f*amberInk)*(1-.84f*haze);
     float cool=(blue+eclipse*.78f+shoal*.66f+sky*.28f)*saturation;
     float dark=(.17f+.18f*(1-dusk)+.12f*edge[i]+.061f*sq(v*v)+
           eclipse*.275f+k.storm*.18f+.086f*kelp+.105f*shoal-.12f*haze);
     // Lift the toe of the curve so hatching, wet stone and folds stay visible.
     float lift=mid*(12+27*l-dark*113+ray*54+12*haze+7*flash)+5*(1-l);
     float warm=mid*(amber*15+19*ray+12*flash+16*haze);
     r+=exposure*(lift+warm-38*cool-17*kelp*saturation);
     g+=exposure*(lift+warm*.36f-4*cool+7*kelp*saturation+7*shoal*saturation);
     b+=exposure*(lift-warm*.53f+33*cool+14*sky*mid-8*kelp*mid);
     p[i]=rgb(r,g,b);
   }
 }
 cairo_surface_mark_dirty(out);
}
}
