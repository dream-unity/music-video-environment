#pragma once
#include "world.hpp"
namespace terrace {
using namespace tide;
// Stratigraphic section of the near bank. The low shelf remains load-bearing
// for the rooted plants. Past the fault a tilted slab is progressively
// quarried by waves. Fresh beds emerge below the previous erosion surface.
struct Bench {
 static constexpr int x0=249, top=313,nx=554,ny=536-top;
 struct Cell {float wear,seam,grain,light,face,soil;};
 Cell f[ny][nx];
 cairo_surface_t* layer=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,nx,ny);
 Bench(cairo_surface_t*rock){
   cairo_surface_flush(rock);
   auto src=(uint32_t*)cairo_image_surface_get_data(rock);
   int pitch=cairo_image_surface_get_stride(rock)/4;
   auto&g=ocean::grain();
   for(int j=0;j<ny;j++)for(int i=0;i<nx;i++){
      float x=i+x0,y=j+top;
      float a=g.value(x*.027f,y*.043f),q=g.value(x*.10f,y*.08f),r=g.at(i,j);
      float joint=x+.28f*y+5*a+2*q+.9f*r;
      float tilt=y+.31f*(x-658)+6*sn(.033f*x)+5*a+q+.61f*r;
      float strata=sn(.53f*tilt)+.65f*sn(.33f*tilt)+.25f*sn(2*tilt);
      float fault=gs((joint-793)*.24f)+gs((joint-836)*.25f)+gs((joint-728)*.42f);
      // Sample ink from the oblique fractured sandstone on the near
      // face. Different beds show different joints as the fault recedes.
      int tx=clamp(int(260+i*1.43f+.24f*j),250,1128);
      int ty=clamp(int(160+abs(fmod(j*.83f+9*sn(.019f*i)+120.f,174.f)-87.f)),153,248);
      float l=(src[pitch*ty+tx]>>8)&255;
      float face=tilt+1.7f*strata;
      float seam=.5f+.5f*sn(.23f*joint+3*a+q);
      f[j][i]={8*a+3*q+2*r-9*fault,seam,12*r+11*q,
           144+.91f*(l-144)+4*strata-42*fault+9*q+9*r,face,20*seam+15*a+6*q+5*r};
   }
 }
 void draw(cairo_t*c,cairo_surface_t*rock,const Grade&k){
   float t=k.t;
   float first=E(1,14.7,t)-.88f*E(20,37.54,t);
   float wash=B(t,41,55,71,84);
   float bed=B(t,71,97,102,135);
   float cliff=B(t,107,133,136,144.6);
   float after=B(t,141.88,145,150,166);
   float scour=B(t,153,171,183,200);
   float third=B(t,193,216,234,261);
   float rise=E(246,274,t);
   float flood=B(t,190,195.62,197.5,202.1);
   float face=1+first*.14f-.46f*wash+.27f*bed+.87f*cliff-.6f*after+.27f*scour-.26f*third+.47f*rise;
   float retreat=E(15,38,t)*66+109*wash-74*bed+109*after-61*scour+124*flood+72*third-45*rise;
   float abrasion=E(1,36,t)*.45f+.42f*wash+.82f*after+.47f*flood+.17f*third;
   float ice=k.glacier+.32f*B(t,207,212,221,233);
   float tide=338+108*wash+57*after+128*flood+24*k.tide;
   float wet=.73f*k.rain+.26f*k.tide+.69f*flood;
   float dark=73*k.ash+24*k.night+26*wet;
   cairo_save(c);
   // Bed one is cut away by the advancing sea cliff. The narrow erosion
   // front travels inland across the existing high point with each flood.
   cairo_surface_flush(layer);
   auto pix=(unsigned*)cairo_image_surface_get_data(layer);
   for(int i=0;i<nx;i++){
      float x=x0+i;
      float power=E(414,620,x);
      float xx=x+.42f*retreat;
      float high=max({0.f,69-abs(xx-718)*.83f,56-abs(xx-639)*.94f,34-abs(xx-578)*.68f});
      high+=9*sn(.035f*xx)+4*sn(.073f*xx);
      float topY=max(360.f,456-high*face+3*sn(xx*.081f)+4*sn(.026f*xx)+12*abrasion);
      float salt=2.f*sn(.21f*x+1.2f*t)+6*sn(.04f*x+1.66f*t);
      float horizon=E(556,712,x)*(1+.08f*sn(t*.6f));
      for(int j=0;j<ny;j++){
         float y=j+top;
         auto &m=f[j][i];
         float z=y-topY+m.wear;
         float flank=725-retreat*.76f-x+(.46f*(y-409))+m.wear+7*sn(.092f*y+.31f*m.wear);
         flank=min(flank,789-x+4*sn(.051f*y)+m.wear);
         float dist=min(z,flank);
         float cover=E(-1.4f,1.4f,dist)*power*E(0,18,j);

         float frost=ice*E(-37,12,m.soil)*E(523,454,y);
         float exposed=E(38,1,z);
         float l=m.light+(21*m.seam+7)*exposed-dark;
         l+=38*gs((dist-2)*.45f)-24*gs((dist-6)*.37f);
         l+=12*sn(.027f*x+t*.7f)+7*sn(.18f*m.face+t*.23f);
         l=ler(l,210+.84f*m.grain,frost);
         float algae=k.jungle*exposed*.38f;
         float red=l+16-29*algae-15*frost,green=l+9*algae,blue=l-24-9*algae+34*frost;
         // Sea foam flows over the lowest terrace before the exposed
         // platform is replaced by skerries and patches of sediment.
         float surge=(tide+salt+33*horizon-4*m.seam-y);
         float water=E(-11,9,surge+3*sn(y*.38f-t*2))*power*E(343,439,tide)*E(365,453,y)*E(797,603,x);
         float foam=gs(surge*.148f);
         float value=165+m.grain+31*sn(.18f*y-2.2f*t+.02f*x)+55*foam;
         red=ler(red,value+4,water);green=ler(green,value+12,water);blue=ler(blue,value+8,water);
         float ash=k.ash*E(399,462,y+m.soil)*E(248,441,x)*E(779,619,x);
         red=ler(red,87+m.grain,ash);green=ler(green,81+m.grain,ash);blue=ler(blue,69+m.grain,ash);
         float a=fcl(max(cover,max(water,ash)))*E(803,795,x);
         pix[j*nx+i]=(unsigned(255*a+.5f)<<24)|(rgb(red*a,green*a,blue*a)&0xffffff);
      }
   }
   cairo_surface_mark_dirty(layer);
   // Recession removes the cap rock before the next layer can show.
   float cut=694-1.11f*retreat-113*abrasion;
   auto*g=cairo_pattern_create_linear(cut-41,0,cut+41,0);
   cairo_pattern_add_color_stop_rgba(g,0,1,1,1,.965);cairo_pattern_add_color_stop_rgba(g,1,1,1,1,0);
   cairo_save(c);
   cairo_pattern_t*tile=cairo_pattern_create_for_surface(rock);
   cairo_matrix_t xform;cairo_matrix_init(&xform,1254./922.,0,0,270./306.,121.*1254./922.,-263.*270./306.);
   cairo_pattern_set_matrix(tile,&xform);cairo_set_source(c,tile);cairo_mask(c,g);
   cairo_pattern_destroy(tile);cairo_pattern_destroy(g);cairo_restore(c);
   cairo_set_source_surface(c,layer,x0,top);cairo_paint(c);
   cairo_restore(c);
 }
};
inline void draw(cairo_t*c,cairo_surface_t*rock,const Grade&k){static Bench b(rock);b.draw(c,rock,k);}
}
