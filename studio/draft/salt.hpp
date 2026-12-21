#pragma once
#include "coastline.hpp"

// The centre seal is a magnifying glass over the timber at the end of
// the rail. Light through the salt looks back out over this frame's bay.
namespace brine {
using namespace tide;
inline void face(cairo_t*c, std::initializer_list<Pt> corners,int col,double a,double width=.44){
 auto p=corners.begin();cairo_move_to(c,p->x,p->y);
 for(++p;p!=corners.end();++p)cairo_line_to(c,p->x,p->y);
 cairo_close_path(c);ink(c,col,a);cairo_fill_preserve(c);
 ink(c,0xfffcdf,a*.81);cairo_set_line_width(c,width);cairo_stroke(c);
}
inline void crystal(cairo_t*c,double x,double y,double s,double az,double ray,int i){
 if(s<.38)return;
 // The top and two side faces of a cube share the same three projected
 // basis vectors. Small differences in azimuth change the flashing face.
 const double dx=cos(az)*s,dz=sin(az)*s,h=.92*s;
 Pt a{x,y},b{x-dx,y-.39*dz},d{x+dz,y-.39*dx},e{b.x+dz,b.y-.39*dx};
 Pt A{x,y-h},B{b.x,b.y-h},D{d.x,d.y-h},F{e.x,e.y-h};
 oval(c,x-.23*s,y+.36,s*.94,s*.25,0x472412,.41);
 face(c,{a,b,B,A},i%4?0x93a3ad:0x8da7b5,.88);
 face(c,{a,A,D,d},0xf2eece,.93);
 face(c,{A,B,F,D},0xfffdef,.99,.87);
 const double q=gs((ray-x+6*sn(i*.139))/13);
 if(s>3){
   seg(c,b.x+.5,b.y-.6,A.x-.6,A.y+.45,.74,0xd8f0fc,.7);
   seg(c,A.x,A.y,a.x,a.y,.96,shine,.92);
   seg(c,D.x,D.y,d.x,d.y,.56,0x603913,.59);
   seg(c,b.x,b.y,a.x,a.y,.61,0x422910,.82);
   for(int j=1;j<6;j++){
     const double u=rn(i*41+j);
     seg(c,x-u*dx,y-.39*u*dz-.14*h,x-u*dx,y-.39*u*dz-h*rn(i*31+j),.42,shine,.64);
   }
 }
 if(q>.1&&s>3.55)spark(c,A.x,A.y,(2.1+s*.75)*q,q);
}
inline void draw(cairo_t*c,double t){
 const double a=B(t,18.17,19.9,24.09,26.91);
 if(a<.001)return;
 constexpr int n=572;
 static cairo_surface_t* bay=cairo_image_surface_create(CAIRO_FORMAT_RGB24,n,n);
 // A single frame buffer, read before compositing. No dependence on a
 // previous exposure when seeking or rendering ranges independently.
 auto* sky=cairo_create(bay);
 cairo_scale(sky,n/284.,n/284.);
 cairo_scale(sky,1.16,1.16);
 cairo_set_source_surface(sky,cairo_get_target(c),-881*2904./1440,-135*1080./536);
 cairo_pattern_t*source=cairo_get_source(sky);
 cairo_matrix_t mx;cairo_matrix_init(&mx,2904./1440,0,0,1080./536,881*2904./1440,135*1080./536);
 cairo_pattern_set_matrix(source,&mx);cairo_pattern_set_filter(source,CAIRO_FILTER_BILINEAR);
 cairo_paint(sky);cairo_destroy(sky);
 cairo_save(c);cairo_translate(c,720,197);
 cairo_arc(c,0,0,138.4,0,tau);cairo_clip(c);
 cairo_push_group(c);
 cairo_save(c);cairo_scale(c,284./n,284./n);cairo_set_source_surface(c,bay,-n/2,-n/2);cairo_paint(c);cairo_restore(c);
 ink(c,0xffedcc,.21);cairo_paint(c);
 haze(c,39,-60,124,117,pearl,.74);
 const double wet=E(23.42,24.76,t);
 cairo_rotate(c,-.12435);
 double ray=105-97*(t-18.9)+119*E(20.62,22.07,t);
 // The darker, sawn face follows the lip of the rail. Hatching and
 // cracks separate around a knot and converge on its downstream side.
 auto*g=cairo_pattern_create_linear(0,8,0,125);
 cairo_pattern_add_color_stop_rgb(g,0,.46,.27,.15);
 cairo_pattern_add_color_stop_rgb(g,.05,.86,.66,.41);
 cairo_pattern_add_color_stop_rgb(g,.19,.66,.44,.26);
 cairo_pattern_add_color_stop_rgb(g,.7,.34,.19,.12);
 cairo_pattern_add_color_stop_rgb(g,1,.55,.36,.24);
 cairo_rectangle(c,-170,8,340,180);cairo_set_source(c,g);cairo_fill(c);cairo_pattern_destroy(g);
 for(int i=0;i<247;i++){
   double h=9+rn(i*11+3)*137,x0=-160+rn(i*13)*306,len=21+135*rn(7*i+1);
   auto fibre=[&](double x){
     double u=(x-27)*.025,v=(h-68)*.065;
     return h+2.1*sn(.041*x+.08*h)+.89*sn(.23*x+h*.3)+.41*sn(x*.7+i)+18*(v<0?-1:1)*gs(u)*gs(v*.61);
   };
   cairo_move_to(c,x0,fibre(x0));
   for(double x=x0+3;x<x0+len;x+=3)cairo_line_to(c,x,fibre(x));
   ink(c,i%3?0x452215:0xffdc91,.19+rn(i*47)*.5);cairo_set_line_width(c,.35+1.3*rn(i+72));cairo_stroke(c);
 }
 for(int j=0;j<15;j++){
   double r=2.2+1.76*j;
   orbit(c,29,68,r,.438*r,.75+rn(j),j%3?0x371b0e:0xffdd96,.75,j*.45,4.6+.94*sn(j));
 }
 oval(c,29,68,9,4,0x49250e,.9);
 face(c,{{-164,9},{-129,-23},{182,-23},{164,9}},0xa87747,1.);
 for(int j=0;j<247;j++){
   double x=R(j+41)*158,y=9-31.85*rn(j*3+23);
   seg(c,x,y,x+11+39*rn(32*j),y+R(j+504)*.89,.37+rn(j*19),j%4?0x45220e:pearl,.21+rn(j*14)*.4);
 }
 ink(c,0x392312,wet*.27);cairo_rectangle(c,-161,-23,322,177);cairo_fill(c);
 seg(c,-144,8,144,8,2.4,0x3d210e,.84);
 seg(c,-144,6.7,144,6.7,1.2,pearl,.94);
 // Crystals form along the evaporating brine line. The first impact
 // melts the crystals from the centre out, leaving a bright meniscus.
 for(int row=0;row<7;row++)for(int j=0;j<34;j++){
   int i=34*row+j;
   double x=8.6*j-143+R(i*7+4)*5,y=-19+4.2*row+1.4*R(i*3+5);
   double cluster=gs((x+26)/31)+.73*gs((x-59)/17);
   double size=(1.3+3.5*rn(i*7+2))*(.61+2.71*cluster*rn(i+293));
   if(row==3&&j==14)size=19.5;
   if(row==2&&j==13)size=13.8;
   if(row==4&&j==15)size=10.3;
   size*=.42+.58*E(18.33,19.9,t-.6*rn(i+218));
   size*=1-E(23.78,24.95,t-.008*abs(x+22)-.15*rn(i+223));
   crystal(c,x,y,size,.22+rn(i*5+1)*1.11,ray,i);
 }
 double gl=B(t,19.33,19.90,20.01,20.89);
 spark(c,-24,-35,16,gl);haze(c,-24,-32,54,42,shine,.83*gl);
 for(int j=0;j<14;j++){
   const double age=t-23.92-.108*j,x=j?-116+rn(22*j)*235:-22;
   if(age<-.32||age>1.7)continue;
   if(age<0){
     double y=-12+age*587;
     seg(c,x-10*age,y-19,x,y,1.65,shine,.93);
     oval(c,x,y,1.53,4.1,pearl,.86);continue;
   }
   double r=53*sqrt(age);
   orbit(c,x,-11,r,r*.27,1.25,shine,E(.77,.04,age));
   for(int k=0;k<15;k++){
     double z=age*(1.12+rn(k+77)),xx=x+R(25*k+3)*71*z;
     double y=-11-z*(52+rn(11*k)*121)+z*z*227;
     if(y>6)continue;
     dab(c,xx,y,.5+1.68*rn(77*k),shine,.94);
   }
   if(age>.2){
     double length=156*sq(age-.2),xx=x-.6+2.8*sn(.076*length+j);
     double f=E(1.5,.98,age);
     seg(c,x,8,xx,length+8,2.65,0x291d16,.79*f);
     seg(c,x+1,8,xx+1,length+8,1,shine,.86*f);
     oval(c,xx,length+8,2.74,4.96,pearl,.88*f);
   }
 }
 cairo_pop_group_to_source(c);cairo_paint_with_alpha(c,a);cairo_restore(c);
}
}
