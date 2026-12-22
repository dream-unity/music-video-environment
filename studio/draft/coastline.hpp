#pragma once
#include "terrace.hpp"
#include "world.hpp"
#include "littoral.hpp"
#include "orogeny.hpp"
namespace tide {
constexpr int pearl=0xfffae2,gold=0xffce6c,umber=0x593b22,shine=0xfffff4;
void spark(cairo_t*c,double x,double y,double s,double a,int col=pearl) {
 if(a<.025)return;
 dab(c,x,y,s*.2,col,a);
 haze(c,x,y,s*2,s*2,col,a*.49);
 seg(c,x-s,y,x+s,y,.8,col,a*.7);
 seg(c,x,y-s,x,y+s,.8,col,a*.76);
}
void orbit(cairo_t*c,double x,double y,double rx,double ry,double thickness,int col,double a,double phase=0,double length=tau){
 if(a<.004||rx<.1||ry<.1)return;
 cairo_save(c); cairo_translate(c,x,y);cairo_scale(c,1,ry/rx);
 cairo_arc(c,0,0,rx,phase,phase+length);cairo_restore(c);
 ink(c,col,a);cairo_set_line_width(c,thickness);cairo_stroke(c);
}
void skyart(cairo_t*c,const Grade& k){
 massif::cascade(c,k);
 littoral::expose(c,k);
 double n=k.night,t=k.t;
 if(n>.002) {
  for(int i=1;i<655;i++){
   double x=rn(11*i)*1496-28+19*sin(.13*t),y=rn(i*11+1)*181.-5+7*cos(.188*t+i*.0007);
   if(x<0||x>=W||y<0)continue;
   double a=n*coastmask[int(y)][int(x)]*(.68+.32*cos(t*(1.3+rn(i*11+2)*1.8)+i));
   double size=.34+.82*rn(i*11+4);
   if(i%19==0)spark(c,x,y,(3.5+4.2*rn(i))*size,a,shine);
   else dab(c,x,y,size,i%5?shine:gold,a);
  }
 }
 double m=k.moon;
 if(m>.002){
   bool first=t<50;double d=first?t-7:(t<200?t-108:t-238);
   double x=(first?437:t<200?900:1000)+d*(t<200&&!first?4:6),y=(first?65:79)-d*2.7;
   double r=first?25:37;
   haze(c,x,y,r*4,r*4,pearl,m*.67);
   if(first){
    cairo_save(c);cairo_set_fill_rule(c,CAIRO_FILL_RULE_EVEN_ODD);cairo_arc(c,x,y,r,0,tau);cairo_clip(c);
    cairo_arc(c,x,y,r,0,tau);cairo_new_sub_path(c);cairo_arc(c,x+9,y-5.5,r-1,0,tau);
    ink(c,pearl,.97*m);cairo_fill(c);cairo_restore(c);
    ring(c,x,y,r,.8,pearl,.35*m);
   }else {
    dab(c,x,y,r,pearl,m*.96);
    for(int i=1;i<=140;i++){
     double u=i*2.4,v=r*sqrt(rn(i+6345))*.88;
     dab(c,x+v*sin(u),y+v*cos(u),.4+3.66*rn(i+772),0x916c46,m*.08);
    }
    ring(c,x,y,r+2,.72,shine,.9*m);
    haze(c,x,340,122,70,pearl,m*.72);
    for(int i=0;i<105;i++){
     double v=rem(i*.061+t*.086),xx=x+(.26+v)*(R(i+896)*63+11*sn(v*34+t*1.6));
     double y=300+v*162+1.5*sn(t*3.1+i);
     seg(c,xx-2,y,xx+4+rn(i)*17,y+.3,1+v*1.3,shine,m*(.35+.63*sin(v*M_PI)));
    }
    double clear=B(t,107,109.35,112.5,115.9);
    for(int i=0;i<5;i++){
      double z=rem(.09*t+i*.2),r=25+z*114;
      orbit(c,x,363,r,r*.223,1.3,shine,clear*sin(z*M_PI),.8*t+i,4.77);
      orbit(c,x,365,r,r*.223,.8,umber,.6*clear*sin(z*M_PI),.8*t+i,4.77);
    }
   }
 }
}
void meteor(cairo_t*c,const Grade&k){
 double t=k.t;if(t<137.5||t>152)return;
 double b=B(t,137.62,139.41,142.94,143.45),u=fcl((t-137.62)/5.28);
 double x=1405-291*u*u,y=16+281*u*u*u;
 if(b>.01){
   double len=66+201*u*u;
   for(int i=0;i<99;i++){
    double dx=R(i*5)*14*(.25+u),dy=R(i*5+1)*13*(.25+u);
    double w=rn(i*5+2)*len*(.94+.06*sin(t*5+i));
    seg(c,x+dx*.68,y+dy*.68,x+w+dx,y-w*(.84+.38*u)+dy,rn(i+1)*2+.55,i%4?gold:0xf39049,b*.21);
    seg(c,x+dx*.2,y+dy*.2,x+w*.68+dx,y-w*(.56+.27*u)+dy,.81,pearl,b*.38);
   }
   for(int i=0;i<73;i++){
    double q=rem(.78*t+rn(17*i+3)),d=10+q*len;
    dab(c,x+d+R(17*i+1)*q*33,y-(.91+.29*u)*d+R(17*i+2)*24*q,1+rn(17*i+4)*2.4,0xf6b54e,b*(1-q));
   }
   haze(c,x,y,95,95,0xffab46,b);haze(c,x,y,51,51,shine,b);
   dab(c,x,y,3+u*10,shine,b);
 }
 double p=max(t-142.90,0.),a=E(142.78,142.90,t)*E(146.62,143.72,t);
 if(a<.001)return;
 double v=1-exp(-p*.68);
 haze(c,1114,296,390+370*v,372+296*v,0xffc669,.92*a);
 haze(c,1114,296,225+180*v,223+224*v,shine,k.impact);
 // Backlit ejecta fan out while hotter gas rolls up from the shoreline.
 // Each buoyant volume drifts with the prevailing westerly at altitude.
 for(int j=0;j<111;j++){
   double age=p-.62*rn(17*j+7);
   if(age<0)continue;
   double size=pow(min(1.,age*.75),.64);
   double side=R(17*j+8),up=rn(17*j+9);
   double radius=6+size*(31+41*rn(17*j+10));
   double x=1114+size*(side*(156-65*up)+24*sn(3*age+j)+71*age*up);
   double y=300-size*(26+up*206)-age*31+19*sn(2*age+j);
   double fade=a*E(0,.18,age)*(.65+.35*up);
   int hue=age<.68?(j%3?0xe48731:0xa44e26):(j%3?0x625142:0x513e34);
   haze(c,x,y,radius*1.48,radius*1.21,hue,fade*.84);
   haze(c,x+1,y+radius*.27,radius,radius,.21*age+up>.95?0xe4af6b:0xffdd89,fade*.72);
 }
 haze(c,1114,285,158+101*v,124+122*v,shine,1.2*a*exp(-p*.98));
 haze(c,1114,268,99+86*v,98+91*v,0xffcf6a,1.6*a*exp(-p*1.11));
 for(int i=0;i<2;i++){
   double z=p-i*.445;if(z<=0)continue;
   double r=400*(1-exp(-z*.72));
   // The pressure front piles up a breaking wave, seen obliquely.
   for(int m=0;m<740;m++){
     double q=(m+R(8*m)*.56)*tau/740.,s=sin(q),b=cos(q),radius=r+4.8*sn(m*.103+p*5)+4.2*R(m*5+2);
     double x=1114+radius*1.35*b,y=305+radius*.21*s;
     double h=(5+29*max(0.,s))*(1-exp(-z*4))*exp(-.42*z)*(.63+.37*rn(m));
     double opacity=a*E(.05,.48,z)*exp(-.55*z)*(.55+.44*s);
     seg(c,x,y,x+3*b,y-h,2.+r*.013,0xa07043,opacity*.47);
     seg(c,x,y-3,x+6*b,y-h-4,1.+r*.010,pearl,opacity*.91);
     dab(c,x+6*b,y-h*(1+rn(m*7+6)),.71+1.3*rn(m*7+3),shine,opacity);
   }

 }
 // A ballistic ejecta curtain is strongly backlit near the impact.
 // Damp the glow as it falls. All particles have fixed launch times.
 for(int i=0;i<235;i++){
   double age=p-.23*rn(i*41+25); if(age<=0)continue;
   double sx=R(i*41+3)*282,sy=(108+rn(i*41+13)*196)*(1-.00138*abs(sx));
   auto pos=[&](double u){return Pt{1114+u*sx,295-u*sy+74*u*u};};
   Pt q=pos(age),tail=pos(max(0.,age-.13*rn(i*41+91)));
   double alpha=a*E(307,251,q.y)*E(2.36,.81,age);
   if(alpha<.003)continue;
   seg(c,tail.x,tail.y,q.x,q.y,1.2+rn(i+104)*2.6,0xc3491e,alpha*.8);
   seg(c,tail.x,tail.y,q.x,q.y,.81,0xffdb8e,alpha);
   dab(c,q.x,q.y,.58+rn(i+441)*1.62,pearl,alpha);
 }
 for(int i=0;i<630;i++){
   double q=p-.98*rn(i*5+4);if(q<0)continue;
   double x=1114+q*R(i*5+1)*202,y=294-q*(75+rn(i*5)*249)+q*q*76;
   if(y>321||y<0)continue;
   double d=rn(5*i+3);
   seg(c,x,y,x-2*R(i*5+1),y+5*(1.2-.5*q),.56+2.5*d,i%5?shine:0xdb8430,a*E(350,300,y));
 }
}
void rain(cairo_t*c,const Grade&k){
 double t=k.t;
 if(k.rain>.01){
   for(int i=0;i<900;i++){
    double speed=323+rn(11*i)*340;
    double x=rem(rn(11*i+1)-t*speed*.21/1550)*1550-55,y=rem(rn(11*i+2)+t*speed/553)*553-12;
    double v=rn(i*11+3),a=k.rain*E(515,324,y);
    seg(c,x,y,x-1.9-2.5*v,y+9+12*v,.6+v*.6,i%6?shine:umber,a*(i%6?.63:.24));
   }
   for(int i=0;i<51;i++){
    double u=rem(rn(i*5)+1.51*t);
    orbit(c,rn(i*5+1)*1436,315+rn(i*5+2)*132,u*15,u*3.25,.85,shine,k.rain*(1-u));
   }
 }
 if(k.snow>.01)for(int i=0;i<600;i++){
    double v=rn(i+405),x=rem(rn(9*i+3)+(.02+.017*v)*t)*1510-28+14*sn(t*1.5+i);
    double y=rem(rn(9*i+4)+(.09+v*.11)*t)*492;
    dab(c,x,y,.73+1.66*v,shine,k.snow*E(493,316,y)*(.5+.31*v));
 }
}
// Cut exposed strata along a changing water line. The cliffs are solid
// above the seam and the lower edge disappears into a band of foam.
void shelf(cairo_t*c,cairo_surface_t*rock,double x,double y,double width,double h,double alpha,double t){
 if(alpha<.001)return;
 double left=min(x,x+width),right=max(x,x+width);
 auto coast=[&](double u){
   return y+h*(.818+.035*sn(u*.043+t*1.58)+.034*sn(u*.021-t*1.66)
                  +.018*sn(u*.142+.78*t)+.015*sn(u*.68-t*2.1));
 };
 cairo_save(c);cairo_move_to(c,left,y-3);cairo_line_to(c,right,y-3);
 for(int i=0;i<=160;i++){
    double u=right-(right-left)*i/160; cairo_line_to(c,u,coast(u));
 }
 cairo_close_path(c);cairo_clip(c);
 print(c,rock,x,y,width,h,alpha);
 cairo_restore(c);
 double lower=max(left+5.,856.),upper=min(right-13.,1439.);
 for(int j=0;j<148;j++){
    double u=lower+(upper-lower)*rn(j*32+8)+4*sn(j+t),m=coast(u);
    double a=alpha*(.52+.43*sn(.012*u+t*2.8+.28*j));
    double span=3+15*rn(j*12+1),d=1+2*rn(j*4+5);
    seg(c,u-3,m+d,u+span,coast(u+span)+d,.7+d,pearl,.9*a);
    seg(c,u-1,m+d+2,u+span,coast(u+span)+d+2,.69,umber,.43*a);
 }
}
void basebank(cairo_t*c,const Grade&k){
 static auto*rock=loadPNG("stone.png");
 terrace::draw(c,rock,k);
 // As the last buildings retreat, expose a granite rest for both feet
 // of the returning eagle. The high spot is at x1130, y325.
 double reveal=E(239.8,249.6,k.t);
 if(reveal>.001){
    double h=87*(.46+.54*reveal);
    shelf(c,rock,1101,406-h,416,h,reveal,k.t);
    haze(c,1213,406,259,19,pearl,.63*reveal);
 }
}
void rail(cairo_t*c,const Grade&k){
 double t=k.t,a=B(t,12.2,17.87,30.2,34.15);
 if(a<.002)return;
 auto height=[](double x){return 294.+.125*(425.-x);};
 auto wood=[&](double x,double y,double w,double h,bool post){
    cairo_save(c);cairo_translate(c,x,y);
    if(post)cairo_rotate(c,M_PI/2);
    else{cairo_matrix_t m;cairo_matrix_init(&m,1,-.125,0,1,0,0);cairo_transform(c,&m);}
    cairo_rectangle(c,0,0,w,h);ink(c,0x6a4528,a);cairo_fill(c);
    for(int i=0;i<310;i++){
      double xx=rn(i*5+1)*w,l=rn(i*5+2)*.32*w,v=rn(i*5+3);
      double yy=v*h;
      seg(c,xx,yy,min(w,xx+l),yy+R(i*5+4)*1.5,.35+rn(i*5+5)*1.59,v<.19?pearl:i%2?0xe8b370:0x342314,a*(v<.19?.71:.43));
    }
    seg(c,0,1,w,1,1.8,pearl,a*.92);seg(c,0,h,w,h,1.4,0x402918,.9*a);cairo_restore(c);
 };
 for(int x:{89,254,459}){
  double y=height(x);
  wood(x+9,y-17,436-y,17,true);
  oval(c,x,y-17,9,3,0x6e4629,a);oval(c,x,y-18,7.5,2.1,0xe8c584,a);
  oval(c,x,y-18,4,1.2,0x65412a,a);
 }
 // A second, receding rail. A ridge of light travels down the top face.
 wood(-5,height(-5)+51,479,8,false);
 for (int i=0;i<3;++i){
   double x=std::array<int,3>{89,254,459}[i];
   for(double dy:{7.,55.}){
     dab(c,x,height(x)+dy,2.1,0x32261d,a);
     dab(c,x-.46,height(x)+dy-.61,1.,0xffdf99,a);
   }
 }
 wood(-5,height(-5),488,16,false);
 for(int i=0;i<478;i++){
   double hi=B(t,18.76,19.90,22.31,24.08)*gs((i-424+58*(t-19.9))/48.);
   seg(c,i,height(i),i+1,height(i+1),1.42+3*hi,pearl,a*(.25+.7*hi));
 }
 double gl=B(t,18.81,19.9,23,25.07);
 for(int i=1;i<167;i++){
   double x=rn(i*7+1)*467;if(i>111)x=428+R(i*7+1)*17;
   double r=.65+rn(i*7+2)*(i>111?2.35:1.44),y=height(x)-rn(i*7+3)*r*1.6;
   seg(c,x-r,y+r*.5,x+r,y+r*.5,r*1.6,0x6d492d,.62*a);
   seg(c,x-r,y,x+.44*r,y-.5*r,r*1.36,shine,a);
   if(i%13==0)spark(c,x,y,2+3*gl,a*(.5+.48*cos(4*t+i)));
 }
 spark(c,428,291,10,gl*(.8+.2*sin(t*4.5)));
 haze(c,429,294,39,27,pearl,.7*gl);
 // A gust knocks loose a little spray of salt, then rain washes the timber.
 for(int i=0;i<34;i++){
   double u=t-20.11-.44*rn(i+381);
   if(u<0||u>1.19) continue;
   double q=E(1.19,.57,u),x=428+R(43+i)*9+u*R(92+i)*30;
   double y=291-u*rn(119+i)*27+u*u*126;
   double r=1.22+rn(338+i)*1.52;
   seg(c,x-r*.29,y+.66,x+r*.77,y+1,r,umber,.54*q);
   seg(c,x-r*.29,y,x+r*.77,y-r*.18,r,shine,q);
   if(i%7==0)spark(c,x,y,3.8,q);
 }
}
void tides(cairo_t*c,const Grade&k){
 double t=k.t;
 // The leading edge accelerates on the flood. Bubbles disperse as it runs back out.
 double rise=k.tide,sw=k.flow;
 // During the intake, a broad swell replaces the shore break. The fine
 // foreground crests follow the wind only once rain has ruffled the bay.
 double breeze=.075+.925*E(22.1,42.88,t);
 double wind=.67*t+.95*max(0.,t-22.)+.26*sin(t*.72);
 for(int j=0;j<7;j++){
  double life=rem(.162*t+j*.142857),p=life*life,dr=1+life*2.4;
  double y0=334+152*p-rise*51+8*sn(wind+j*23);
  double a=breeze*(.26+.19*rise)*sin(life*M_PI)*(.56+.3*sw+.38*rise);
  auto wave=[&](double x){return y0+dr*(2.3*sn(x*.024-wind+j*9)+sn(x*.046+wind*.97)+.52*sn(.11*x+.55*wind))+.012*(x-720);};
  double left=302+145*rn(j*5+21),right=1250+126*rn(j*5+22);
  double radius=23+19*p;
  for(int i=0;i<125;i++){
    int q=i*48+j*1553;
    double x=left+((right-left)*i/125)+8*sin(wind+i),y=wave(x);
    double m=a*E(317,364,y)*(.5+.46*sin(x*.022+.9*t+j));
    double span=rn(q+2)*16+3;
    seg(c,x,y,x+span,wave(x+span),dr*rn(q+1),pearl,m*1.67);
    seg(c,x+1,y+dr,x+span,wave(x+span)+dr,.85,0x53371a,m*.69);
    for(int h=0;h<3;h++)dab(c,x+R(q+6+h)*9,y+R(q+13+h)*dr*2,.42+rn(q+3+h),shine,m*1.88);
  }
 }
 // The tide climbs inside the circle and breaks into branching crests.
 double h=sw+.53*rise;
 if(h>.003){
  double y=376-75*rise-38*sw;
  for(int j=0;j<190;j++){
    double x=377+879*rn(j*8+1)+5*sin(t*1.8+j);
    double a=h*E(101,261,abs(x-720))*E(1380,982,x)*E(334,451,x);
    double u=rem(rn(j*8+2)+t*(.34+.16*rn(j*8+3)));
    double v=4*u*(1-u),w=y+22*sn(.022*x+t)-h*(29+78*rn(j*8+6))*v;
    double z=(v*.81+.25)*a;
    seg(c,x,w,x+1.9,w+8*(.5-u),.7+rn(j*8+5)*1.7,shine,z*.87);
    if(j%15==0)spark(c,x,w,4,z);
  }
 }
}
// Three tides share an oblique water plane. Shoaling shortens the waves
// over the ledge, with progressively wider swash towards the last chorus.
struct Swash{
 int event;
 double e,a,contact,release,x,y,swell,front;
 Swash(double t){
   event=t<143?0:t<213?1:2;
   e=t-(event==0?92.8:event==1?184.44:255.88);
   a=B(e,-2.45,-.59,1.2,4.3);
   contact=B(e,-1.15,-.33,.42,1.33);
   release=E(.34,2.56,e);
   x=502.+87*event-37*contact;
   y=385.-event*2.-9*contact;
   swell=B(e,-2.65,-.22,.45,3.85);
   front=x+275-(522+9*event)*swell;
 }
 double edge(double u)const{
   double d=u-x;
   double curve=gs((d-28)/(79+6*event));
   double disturbance=sin(.137*d+e*6)+.87*sn(.25*d-e*4.12);
   double shelf=411+3*gs((d+160)/30)+4*sn(.037*d+e*4.2)+3*sn(.071*d-3.3*e);
   double wash=ler(shelf,y-4.,curve)-16*E(54,126,d)+1.7*disturbance;
   wash+=10*E(-100,-164,d)+2.15*sn(.093*u-e*5.8)+1.2*sn(.059*u+e*1.89);
   double local=B(e+clamp(.0027*d,-.46,.44),-2.7,-.57,.4,3.86);
   return 546.-(546.-wash)*local+53*E(front+46,front-71,u);
 }
};
// The flood reflects whatever is actually standing on the ledge. Read the
// completed exposure before writing any water, so one wave never samples
// a previous frame. The same rule works for vegetation, rock and driftwood.
void flood(cairo_t*c,const Grade& k){
 const double t=k.t;
 Swash shore(t);
 const double mirror=shore.a+B(t,41.65,45.8,48.07,51.11)+.61*B(t,132.15,135.92,137.79,141.4)+.93*B(t,192.36,196.5,198.73,204.24);
 if(mirror<.001)return;
 static auto* wet=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,W,200);
 auto*frame=cairo_get_target(c);
 cairo_surface_flush(frame);cairo_surface_flush(wet);
 const auto *scene=(const uint32_t*)cairo_image_surface_get_data(frame);
 const int width=cairo_image_surface_get_width(frame),height=cairo_image_surface_get_height(frame);
 const int pitch=cairo_image_surface_get_stride(frame)/4;
 auto*dst=(uint32_t*)cairo_image_surface_get_data(wet);
 std::fill_n(dst,200*W,0u);
 double severity=E(186,191,t),rise=mirror*(107+39*severity),cx=391.+78*sn(.055*t);
 for(int x=0;x<840;x++){
   double edge=528.-rise+7*sn(.053*x+t*2.32)+3.5*sn(.094*x-t*2.1)+1.52*sn(x*.35+t*1.64);
   edge+=52*E(198,60,x)+16*gs((x-683)/35.f);
   if(shore.a>0)edge=shore.edge(x);
   for(int y=max(348,int(edge)-4);y<H;y++){
     double u=y-edge;
     const auto& g=ocean::grain();
     double base=g.value(.019f*x-.65f*t,y*.11f+.88f*t);
     double wave=g.value(.062f*x+.28f*t,y*.42f+.61*base+t*1.28f);
     double ripple=g.value(.13f*x+t*.87f,.82f*y+wave-1.57f*t);
     double rough=base+.65*wave+.44*ripple;
     double l=182+23*rough+13*sn(.017*x+.443*y+t*3.3+2.2*base)+16*gs((wave-.36)*6)+7*ripple;
     double a=mirror*E(-3,3,u)*(.77+.19*rough);
     double leading=gs((u-.79-.5*rough)/2.3);
     double lit=.56*gs((x-cx-(y-418)*.5)/77);
     l=ler(l,235+13*rough,lit); l=ler(l,239,leading);
     a=fcl(a+leading*mirror*.81)*E(840,687,x);
     if(shore.a>0){
       double w=E(shore.front-50,shore.front+41,x)*E(shore.x+231,shore.x+113,x);
       double lobe=gs((u-5.*rough)/17.);
       double lace=gs((ripple-.06*(u+2*rough))*2.);
       double foam=fcl(lobe*(.86*E(-.25,.65,rough)+.52*lace));
       l+=10*rough-26*lobe-18*gs((u-22)/13.);
       a=fcl(a+.21*lobe*E(-3,5,u));
       l=ler(l,243+9*rough,foam);
       a*=w*(.82+.18*lobe);
     }
     // Shorten and break reflections as the sheet of water shallows.
     float depth=std::max(0.,y-416.);
     float sx=(x+depth*.163+(.31+.062*depth)*rough*2.4)*width/W;
     float sy=(416.-1.64*depth+3*base+1.5*wave)*height/H;
     unsigned image=scene[clamp(int(sy),0,height-1)*pitch+clamp(int(sx),0,width-1)];
     float clear=E(411,428,y)*E(527,442,y)*(.56f-.19f*abs(ripple))*(1-leading);
     float r=ler(l+13,(image>>16)&255,clear),gr=ler(l,(image>>8)&255,clear),b=ler(l-26,image&255,clear);
     dst[(y-348)*W+x]=(int(255*a)*0x1000000u)+(rgb(r*a,gr*a,b*a)&0xffffff);
   }
 }
 cairo_surface_mark_dirty(wet);
 cairo_save(c);cairo_set_source_surface(c,wet,0,348);cairo_paint(c);cairo_restore(c);
 if(severity>.4&&shore.a==0)for(int i=0;i<45;i++){
    double x=cx+R(i+683)*102,w=5+rn(535+i)*20,yy=408+rn(441+i)*22+4*sn(t*3+i);
    seg(c,x,yy,x+w,yy+1,.61+rn(i*19+44)*1.15,shine,mirror*(.41+.24*sn(t*2.7+x)));
 }
}
// Ash drifts through the foreground on a different depth plane. A few
// embers remain alight until the new growth begins at the returning voice.
void fallout(cairo_t*c,const Grade&k){
 double t=k.t;
 if(t<142.83||t>153.)return;
 double ash=k.ash,blast=k.impact;
 cairo_save(c);ink(c,0xffde9e,.45*blast);cairo_paint(c);
 ink(c,0x352e2c,.28*ash);cairo_paint(c);
 for(int i=0;i<453;i++){
   double v=rn(13*i+2),x=rem(rn(15*i)+(.021+.032*v)*t)*1540-35+18*sn(t*1.87+i);
   double y=rem(rn(15*i+1)+(.095+.19*v)*t)*588-17;
   double a=(.32+.54*v)*ash*E(519,361,y);
   double ember=E(149.75,144.35,t)*(.7+.27*sin(t*4.5+i));
   if(i%7==0){
      haze(c,x,y,9,7,0xff982e,ember*a);
      dab(c,x,y,.43+1.04*v,0xffcf7d,ember*a);
   }else seg(c,x,y,x+1.83*sn(i*34+5.7*t),y+1.36*v,.55+1.16*v,i%5?0x352f29:pearl,a);
 }
 cairo_restore(c);
}
}
