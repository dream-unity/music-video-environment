#pragma once
#include "coastline.hpp"
namespace tide {
// One squall crosses the whole valley. Its rain shadow moves against the
// foam. At the opening in the cloud, broken wavelets catch the sky again.
inline void squall(cairo_t*c,double t){
 double grief=B(t,189.78,192.6,195.94,200.39);
 double release=B(t,197.63,199.81,202.79,206.81);
 if(grief+release<.001)return;
 cairo_save(c);
 auto *g=cairo_pattern_create_linear(0,4,0,497);
 cairo_pattern_add_color_stop_rgba(g,0,.05,.091,.16,.44*grief);
 cairo_pattern_add_color_stop_rgba(g,.47,.095,.134,.19,.32*grief);
 cairo_pattern_add_color_stop_rgba(g,1,.08,.136,.185,.19*grief);
 cairo_set_source(c,g);cairo_paint(c);cairo_pattern_destroy(g);
 double part=E(197.2,201.8,t),sun=1017.-288*part;
 if(release>.001){
   for(int j=0;j<63;j++){
     double x=sun+R(j)*169*part,y=69+R(j+23)*58,dx=-358*part+R(j+457)*210;
     double length=261+rn(j+407)*147;
     auto *shaft=cairo_pattern_create_linear(x,y,x+dx,y+length);
     cairo_pattern_add_color_stop_rgba(shaft,0,1.,.92,.68,0.);
     cairo_pattern_add_color_stop_rgba(shaft,.32,1.,.92,.68,.056*release);
     cairo_pattern_add_color_stop_rgba(shaft,.85,1.,.98,.84,.029*release);
     cairo_pattern_add_color_stop_rgba(shaft,1.,1.,.98,.84,0.);
     cairo_move_to(c,x,y);cairo_line_to(c,x+dx-24,y+length);cairo_line_to(c,x+dx+44,y+length);
     cairo_close_path(c);cairo_set_source(c,shaft);cairo_fill(c);cairo_pattern_destroy(shaft);
   }
   haze(c,sun,121,378,158,pearl,.9*release);
   haze(c,630,371,423,115,gold,.56*release);
 }
 for(int j=0;j<413;j++){
   double u=rem(rn(3*j)+t*(.072+.061*rn(4*j))),x=1513-1610*u;
   double y=425+R(3*j+1)*88+sin(x*.024+t*3.86)*5;
   double wet=grief*E(140,394,x)*E(497,391,y);
   double glint=release*gs((x-704)/264.f);
   double a=(wet*.53+glint*.74)*(.6+.37*sn(2.34*t+j))*E(0,.06,u)*E(1,.94,u);
   double d=5+21*rn(j*14+2);
   seg(c,x,y,x-d,y+R(j*7+3)*1.65,.48+rn(j+501)*1.46,shine,a);
   if(j%23==0)spark(c,x,y,4,glint*a);
 }
 cairo_restore(c);
}
}
