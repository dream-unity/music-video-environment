#pragma once
#include "world.hpp"

// A jointed promontory in front of the distant shoreline. All coordinates
// follow the strata, so notches in the tide zone, caves, bridge roofs,
// isolated stacks and the eroded stumps share the same bedding and faults.
namespace littoral {
using namespace tide;
constexpr int lo=936, nx=W-lo, top=101, rows=237;

struct Exposure {
    struct Rock {float luminosity, fracture, fault, rough, green, ice;};
    Rock field[rows][nx];
    Exposure(){
        auto& n=ocean::grain();
        for(int j=0;j<rows;j++)for(int i=0;i<nx;i++){
            float x=i+lo,y=j+top;
            float q=x+.36f*y+8*n.value(x*.023f,y*.036f);
            float broad=n.value(.039f*q,y*.026f);
            float joint=n.value(.089f*q,y*.018f)+.36f*n.value(.224f*q,.051f*y);
            float rough=n.value(.23f*q,y*.090f)+.6f*n.value(x*.49f,y*.42f);
            float grain=.85f*n.at(i,j)+.43f*n.value(q*.34f,.77f*y);
            float f=7*broad+3*joint+1.91f*rough+1.07f*grain;
            float level=y+.22f*i+5*sn(.021f*x)+1.6f*rough;
            float lip=gs(6.1f*(joint-.28f))-gs(6.4f*(joint-.11f));
            // Take the woodcut grain of the bare cliffs and of the
            // shaded rock faces in the original fern and glacial prints.
            float u=1142+abs(fmodf(x-1142+5*broad+2*rough,259.f));
            float v=240+abs(fmodf(level-240,52.f));
            float stone=tide::future[0].at(u,v);
            float frost=tide::future[2].at(u,v-14);
            float canopy=tide::future[1].at(1274+abs(fmodf((x-1116),148.f)),199+abs(fmodf(y-199,18.f)));
            float slab=sn(.52f*level)+.35f*sn(.95f*level);
            float l=143+.76f*(stone-162)+26*joint+17*rough+9*grain+22*lip
                    -24*gs(4*(slab+.85f))+19*gs(6*(slab-.77f));
            field[j][i]={l,f,4.43f*joint+2.8f*rough+2*grain,rough,canopy,frost};
        }
    }
};

struct Window {
    float x,half,cut,apex,when;
    // Soft strata retreat more rapidly at the foot of the cliff.
    // At failure, the unsupported roof falls under gravity. Flanking
    // shoulders survive with a taper into the new sea stacks.
    float roof(float d,float t) const {
        float s=fcl(t-when-.003f*abs(d));
        return 178*s*s*E(1.08,.50,abs(d)/half);
    }
};

inline void collapse(cairo_t*c,const Window&w,float t,float level,float strength){
    float age=t-w.when;
    if(age<-.38f || age>2.6f)return;
    for(int j=1;j<=148;j++){
        float u=age-.29f*rn(3*j)+.17f*R(j);
        if(u<0)continue;
        float xc=w.x+w.half*.73f*R(j+15),x=xc+29*u*R(2*j+3);
        float y=level-w.apex*(.9f+.31f*rn(4*j+8))+196*u*u;
        // The roof breaks into angular chips rather than dark uniform
        // dashes. Their spin and impact times come from the same launch.
        float d=.39f+2.82f*sq(rn(j+74));
        if(y<level){
            float a=strength*E(0,.13,u)*E(0,7,level-y);
            float angle=6.28f*rn(j+23)+u*R(j+61)*6;
            float dx=d*sn(angle),dy=d*sn(angle+1.571f);
            if(j%4==0)haze(c,x,y-7*u,7+23*u,6+14*u,0xe6d9bd,a*.36);
            if(a<.001f)continue;
            cairo_move_to(c,x-dx,y-dy);
            cairo_line_to(c,x+.54f*dy,y-.54f*dx);
            cairo_line_to(c,x+dx,y+dy);
            cairo_line_to(c,x-.43f*dy,y+.43f*dx);
            cairo_close_path(c);ink(c,j%3?0x625346:0x9b8262,a*.85);cairo_fill(c);
            seg(c,x-dx,y-dy,x+.54f*dy,y-.54f*dx,.37f,0xf4dfc5,a*.74);
        }else{
            float v=u-sqrtf(w.apex*(.9f+.31f*rn(4*j+8))/196.f);
            if(v<0 || v>1.11)continue;
            float a=strength*E(1.11,.21,v)*E(0,.14,v);
            float h=4*v*(1-v)*(11+rn(j)*19);
            float xx=xc+v*R(j+66)*63;
            if(j%7==0)haze(c,xx,level-h*.35,32,15+3*d,0xfff8e3,a*.53);
            seg(c,xx,level-h,xx+R(j)*3,level-h+3,.35+d*.41,0xfffff8,a*.93);
        }
    }
}

inline void expose(cairo_t*c,const Grade&k){
    const float t=k.t;
    const float first=B(t,0,5,47.1,54.5);
    const float older=B(t,76.2,80.8,142.95,143.82);
    const float last=E(147.9,154.4,t);
    const float weight=(first+older+last)*(1-k.ash)*(1-.61f*B(t,237,244,255,264));
    if(weight<.002f)return;
    static Exposure mass;
    static cairo_surface_t* patch=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,nx,rows);
    cairo_surface_flush(patch);
    auto* out=(unsigned*)cairo_image_surface_get_data(patch);
    fill_n(out,nx*rows,0u);
    const days::Sun sun(t);
    const float frost=k.glacier+.48f*B(t,196,201.7,205,217);
    const float plant=k.jungle*(1-k.ash);
    // Three beds of different inclination come up in succession. The
    // first is drowned under the pelagic view. The second is lost in
    // the impact. The last records successive glacial sea-level changes.
    const float lift=first*(78*E(.01,17.6,t)+26*E(18,31,t)-65*E(37,53,t))
        +older*(82*E(75.4,94.35,t)+35*E(96,115.96,t)-28*E(124,142,t))
        +last*(64*E(149,164,t)+66*E(164,182,t)-44*E(186,197.2,t)
               +42*E(199,215,t)-24*E(221,237,t)-28*E(239,261,t)+23*E(262,276,t));
    const float sweep=first*(33*E(4,22,t)+59*E(23,47,t))
        +older*(48*E(83,106,t)+36*E(107,128,t)+25*E(131,142,t))
        +last*(22*E(153,168,t)+34*E(171,195,t)+74*E(198,231,t)+67*E(231,276,t));
    const float x0=t<70?964.f:t<145?1002.f:953.f;
    const float tide=313-8*k.tide-4*k.flow+2*sn(.49*t);
    // Several joints per formation. Breaches accelerate with the water,
    // with a surviving natural bridge visible on the final cadence.
    Window spans[3];
    if(t<70){
        spans[0]={1083,43,E(4,27,t),61,34.28};
        spans[1]={1184,32,E(14,42,t),52,43.38};
        spans[2]={1311,65,E(27,51,t),68,57};
    }else if(t<145){
        spans[0]={1141,55,E(81,105,t),78,116.5};
        spans[1]={1284,83,E(97,135,t),98,138.56};
        spans[2]={1394,31,E(123,143,t),62,143.14};
    }else{
        spans[0]={1094,62,E(153,187,t),92,191.92};
        spans[1]={1249,72,E(182,220,t),91,226.24};
        spans[2]={1386,44,E(218,272,t),48,295};
    }
    const float cool=19*k.night+14*frost+8*k.storm;
    const float fog=19*k.rain+10*k.snow;
    const float cast=sn(.68f*t+.61f*sn(.33f*t));
    for(int i=0;i<nx;i++){
        float x=lo+i;
        float h=lift*(.83f+.28f*E(980,1390,x))+
            16*sn(.026f*x+first*1.6f+older*3.2f)+9*sn(.0443f*x)+
            8*sn(.063f*x+.5f)+4*sn(.167f*x)+2*sn(.62f*x);
        float side=x-x0-sweep;
        h-=.89f*max(0.f,38.f-side);
        h+=15*E(1290,1440,x)+14*older*sn(.035f*x);
        float notch=-60,fall=0,crumble=0;
        for(const Window&w:spans){
            float dx=x-w.x;
            if(abs(dx)>w.half+20.f)continue;
            float xx=dx/(w.half*(.39f+.61f*w.cut));
            // Different joint dips skew the apertures. The harder seams
            // keep flatter roofs as the surf carves the softer beds.
            float dip=.29f*sn(.031f*w.x);
            float arch=.48f+.41f*sn(.069f*w.x);
            float falloff=arch*sq(xx)+(1.09f-arch)*sq(sq(xx));
            float cave=w.apex*(1.11f*w.cut-.11f-falloff+dip*xx);
            notch=max(notch,cave);
            fall=max(fall,w.roof(dx,t));
            crumble=max(crumble,E(.06,.81,t-w.when)*E(1.17,.92,abs(dx)/w.half));
        }
        float sea=tide+1.31f*sn(x*.044f+t*1.57f)+.61f*sn(.29f*x-1.31f*t)
                    +1.61f*sn(.126f*x+t*.83f)+.71f*sn(.61f*x+.57f*t);
        float topRock=312-h;
        float bed=topRock+fall;
        // Sea mist behind the openings scatters the light of the moving
        // sun. The far promontory remains visible through the fog.
        float mist=E(-20,28,notch)*E(160,18,fall)*(1-.52f*frost);
        float light=224-cool+11*gs((x-float(sun.sx))*.01f);
        float shadow=20*sn(.045f*x+.35f*cast)+13*sn(x*.21f)+9*cast;
        if(side<-56 || bed>sea+16+16*crumble)continue;
        int begin=max(0,int(bed)-15-int(16*crumble)-top);
        int end=min(rows,int(sea+15)-top);
        for(int j=begin;j<end;j++){
            float y=top+j;
            auto p=mass.field[j][i];
            float z=sea-y;
            float cap=y-bed+(.88f+crumble*3.26f)*p.fracture;
            float edge=side+.30f*(y-bed)+p.fracture;
            float hole=312-y-notch+1.36f*p.fault;
            float dist=min(min(cap,edge),hole);
            if(z<-12)continue;
            if(dist<-2){
                if(mist>.001f && hole<0){
                    float a=.85f*mist*weight*(1-ocean::foreground(x,y))*E(-8,27,z)*E(topRock-18,topRock+20,y);
                    float l=light+2.7f*p.rough+6*sn(.089f*y+.014f*x+t*.3f);
                    out[j*nx+i]=(unsigned(255*a+.5f)<<24)|(rgb(a*(l+12),a*l,a*(l-19+cool))&0xffffff);
                }
                continue;
            }
            float a=E(-1.32,1.38,dist)*weight*(1-ocean::foreground(x,y))*E(0,19,i);
            float foam=gs((z+1.4f*p.rough)*.31f);
            float wash=E(-11,1,z+2*p.rough);
            a*=wash;
            if(a<.005f)continue;
            float crown=E(24,3,cap);
            float l=p.luminosity+shadow+fog-cool-8;
            float under=E(23,2,hole);
            float cut=E(9,1,edge);
            l+=crown*31+cut*33-61*under+34*gs((dist-1.2f)*1.13f)-29*gs((dist-3.5f)*.82f);
            l=ler(l,p.green-16-cool,crown*plant);
            l=ler(l,p.ice+19-cool,.89f*frost*E(73,2,cap));
            l=ler(l,225+17*p.rough-cool,foam*.86f);
            l=ler(l,198-cool,.092f+.29f*E(37,0,z));
            float leaf=.56f*crown*plant;
            float r=l+13-12*leaf+9*sun.warm-.56f*cool;
            float g=l+6*leaf;
            float b=l-21-7*leaf+1.41f*cool;
            out[j*nx+i]=(unsigned(255*a+.5f)<<24)|
              (rgb(a*clamp(r,0.f,255.f),a*clamp(g,0.f,255.f),a*clamp(b,0.f,255.f))&0xffffff);
        }
    }
    cairo_surface_mark_dirty(patch);
    cairo_save(c);cairo_set_source_surface(c,patch,lo,top);
    cairo_paint(c);cairo_restore(c);
    for(auto&w:spans)collapse(c,w,t,tide,weight);
}
}
