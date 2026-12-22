#pragma once
#include <cmath>
#include <algorithm>
#include <cstdint>
#include <cstring>
#include "daylight.h"

// Coast water layer. All clocks are in seconds at the song's sample position.
// No frame-to-frame state: sampling after a seek gives exactly the same water.
namespace ocean {
using std::min; using std::max; using std::abs;
constexpr int W=1440, H=536;
constexpr float Pi=3.14159265359f, circle=2*Pi;
using byte=unsigned char;
inline float clamp(float x){return min(1.f,max(0.f,x));}
inline float sq(float x){return x*x;}
inline float soft(float x){x=clamp(x);return x*x*(3-2*x);}
inline float ease(float lo,float hi,float v){return soft((v-lo)/(hi-lo));}
inline float mix(float a,float b,float t){return a+(b-a)*t;}
inline float bell(float x){return sq(max(0.f,1.f-x*x));}
inline float peak(float t,float rise,float crest,float end){
    return ease(rise,crest,t)*ease(end,crest,t);
}
inline unsigned int hash(unsigned int x){x^=x>>17;x*=0xed5ad4bbu;x^=x>>11;x*=0xac4c1b51u;x^=x>>15;return x;}
inline float rnd(unsigned int n){return float(hash(n)>>8)*(1.f/16777216.f);}
struct Grain {
    float field[256*256];
    Grain(){for(unsigned i=0;i<65536;i++)field[i]=2*rnd(21887+i)-1;}
    inline float at(int x,int y)const{return field[((y&255)<<8)|(x&255)];}
    inline float value(float x,float y)const{
        int i=(int)std::floor(x),j=(int)std::floor(y);x-=i;y-=j;
        return mix(mix(at(i,j),at(i+1,j),x),mix(at(i,j+1),at(i+1,j+1),x),y);
    }
};
inline const Grain& grain(){static const Grain g; return g;}
// ink is the luminance of the green channel. Warm ivory highlights over sepia.
inline void paint(byte* p,float ink,float a){
    if(a<=0)return;
    ink=std::min(242.f,std::max(43.f,ink));
#ifdef OCEAN_INK_ONLY
    // The optional colour grader reads only the middle byte of the plate.
    p[1]=byte(mix(p[1],ink,a)+.5f);
#else
    if(a>=.998f){
        int v=int(ink+.5f);
        p[0]=byte(v-20);
        p[1]=byte(v);
        p[2]=byte(v+13);
        return;
    }
    const float blue=ink-20.f;
    p[0]=byte(mix(p[0],blue,a)+.5f);
    p[1]=byte(mix(p[1],ink,a)+.5f);
    p[2]=byte(mix(p[2],ink+13.f,a)+.5f);
#endif
}
struct View {
    byte *img; int step;
    byte *pixel(int x,int y)const{return img+y*step+4*x;}
    void dot(float x,float y,float radius,float light,float opacity) const {
        if(x<1 || x>W-2 || y<1 || y>H-2 || opacity<.01f)return;
        int xi=(int)x,yi=(int)y;
        if(radius<=1.f){
            float a=opacity*radius,fx=x-xi,fy=y-yi;byte *ptr=pixel(xi,yi);
            paint(ptr,light,(1-fx)*(1-fy)*a);paint(ptr+4,light,fx*(1-fy)*a);
            paint(ptr+step,light,(1-fx)*fy*a);paint(ptr+step+4,light,fx*fy*a);
            return;
        }
        int r=int(radius+.95f);
        float inv=1.f/(radius*radius);
        for(int j=max(0,yi-r);j<min(H,yi+r+1);j++){
            float v=1-sq(y-j)*inv;
            if(v<=0)continue;
            for(int i=max(0,xi-r);i<min(W,xi+r+1);i++)
                paint(pixel(i,j),light,opacity*(v-sq(x-i)*inv));
        }
    }
};
struct SeaState {
    float t,opening,energy,rise,moon,glare,wind,shelter,breath,breakForce;
    explicit SeaState(float now):t(now){
        // Sheltered water is already active on frame zero. The calm in
        // each later section is a different interval between wind sets.
        opening=.14f+.86f*ease(0,15.8f,t);
        breath=peak(t,12.66f,14.70f,16.85f);
        moon=ease(96,106,t)*ease(121,112,t);
        float rain=peak(t,21.66f,25.25f,29.41f);
        float stone=peak(t,27.06f,31.63f,37.54f);
        float winter=peak(t,160,176.38f,184.80f);
        float silence=peak(t,112.64f,119.32f,127.03f);
        float ember=peak(t,198.76f,211.04f,218.88f);
        float release=peak(t,93.10f,96.25f,101)+peak(t,184.80f,187.55f,193)
                     +peak(t,255.88f,259.27f,266.22f);
        float quiet=1-ease(21.4f,43.49f,t);
        shelter=clamp(quiet-.28f*rain+.14f*stone+.87f*moon+.41f*silence+
                      .54f*winter+.47f*ember+.42f*release+.9f*ease(270.19f,276.5f,t));
        rise=peak(t,41.7f,44.30f,54)+peak(t,133.5f,136.23f,144)+peak(t,192.8f,197.15f,205);
        // The first chorus opens the sea, the second rebounds from the
        // impact. The third and reprise carry a longer swell into the coda.
        float tall=peak(t,59.7f,64.87f,73)+.64f*peak(t,152,156.68f,164)
                  +.8f*peak(t,222.3f,227.48f,237)+1.18f*peak(t,266.22f,270.19f,275);
        float bend=peak(t,87,93.1f,96.25f)+.71f*peak(t,178,184.8f,187.55f)
                  +.9f*peak(t,251,255.88f,259.27f);
        float impact=peak(t,143.15f,145.17f,150.4f);
        float background=.48f+.12f*std::sin(.301f*t)+.08f*std::sin(.776f*t+.45f);
        energy=background*(1-.949f*shelter)+.12f*breath+.12f*rain+.65f*rise+
               .74f*tall+.53f*bend+.85f*impact;
        wind=(.75f+.23f*std::sin(.77f*t)+.17f*std::sin(1.485f*t))*(1-.74f*shelter);
        // A long swell needs enough fetch to curl. Exclude unbroken
        // capillary waves, which are handled by the reflection model.
        breakForce=ease(.12f,.59f,energy)*ease(32.57f,42.88f,t);
        glare=.38f+.64f*breath+1.32f*peak(t,43,45.83f,49)+1.8f*peak(t,49,53.5f,58)
            +.9f*peak(t,137,142,148)+.63f*moon+1.5f*ease(260,274,t);
    }
};

// Reconstruct a thin shelf of receding rock behind the moving breaker.
// Sample only the clear part of the original western face and adjacent clouds.
struct ShelfTexture {
    // Construct only once from the input plate shared by all frames.
    byte light[321-109][360], opacity[321-109][360];
    explicit ShelfTexture(View view) {
        const Grain& g=grain();
        for(int y=109;y<321;y++){
            int left=std::max(1080,1260-int(.81f*(y-108)));
            for(int x=left;x<W;x++){
                float clear=ease(110,186,y)*ease(0,36,x-left);

                const float xx=x-1140.f;
                float ridge=217+.095f*xx-11*std::sin(.022f*xx)+5*g.value(.035f*xx,3.4f)+2*g.value(.22f*xx,.2f);
                float ground=ease(-1,2,y-ridge);
                int sx=1100-int((x-1100)*.33f);
                int sy=std::clamp(126+int(.45f*(y-109)+.041f*(x-1310)),85,200);
                float cloud=view.pixel(sx,sy)[1];
                float sky=215.f+10*ease(118,308,y)+.68f*(cloud-215.f)+6*g.value(.006f*x+.014f*y,.021f*y);
                float h1=g.value((x-.5f*y)*.035f,.025f*y);
                float h2=g.value((x-.46f*y)*.20f,.053f*y);
                float h3=g.value((x-.32f*y)*.75f,.23f*y);
                float base=166+17*h1+16*h2+14*h3+16*ease(227,308,y)+12*bell((h1+h2*.4f+h3*.4f)*4.f);
                float mist=bell((y-(290-.112f*xx)+10*h1)/19.f);
                // Jointed basalt etched into the rock, with a lighter
                // lip on each fracture and a thin illuminated ridge.
                float seam=g.value((x-.42f*y+4*h1)*.22f,.096f*y)+.31f*h3;
                float etch=27*bell((seam-.12f)*6)-23*bell((seam+.26f)*6);
                float crag=33*bell((y-ridge+1.f)*.73f)-33*bell((y-ridge-1.1f)*.79f);
                float crack=g.value(.098f*(x-.32f*y)+.37f*h1,.042f*y);
                float recession=17*bell((crack+.17f)*4.7f)-27*bell((crack-.08f)*5.4f);
                float cliff=mix(base+etch+crag+recession,224.f-4*h2,mist*.58f);
                float light=mix(sky,cliff,ground)+4*g.at(x,y);
                this->light[y-109][x-1080]=byte(min(246.f,light));
                opacity[y-109][x-1080]=byte(255.f*clear+.5f);
            }
        }
    }
};
inline void shelf(View view,const SeaState& s){
    static const ShelfTexture tex(view);
    for(int y=109;y<321;y++){
        int left=std::max(1080,1260-int(.81f*(y-108)));
        for(int x=left;x<W;x++){
            float a=tex.opacity[y-109][x-1080]*(1.f/255);
            paint(view.pixel(x,y),tex.light[y-109][x-1080],a);
        }
    }
}

// Project a gravity-wave spectrum onto successive view rays. The slope terms
// share the phases of the displacement field, so bright facets track the crests.
struct SeaWave { float scale,dir,weight,phase; };
inline void surface(View view,const SeaState& s){
    static const SeaWave set[]={
        {53.f,-.73f,.87f,1.1f},{37.f,-.23f,.68f,.09f},{23.f,-.41f,.57f,2.8f},
        {14.1f,.32f,.38f,1.9f},{9.4f,-.59f,.32f,.8f},{6.8f,.22f,.255f,2.4f},
        {4.1f,-.33f,.22f,4.9f},{3.3f,.56f,.20f,3.4f},{2.1f,-.89f,.13f,4.2f}
    };
    struct F {float kx,kz,wt,phi,scale;};
    F wave[9]; int n=0;
    const Grain& g=grain();
    for(const auto& q:set){
        float k=circle/q.scale;
        wave[n++]={k*std::sin(q.dir),k*std::cos(q.dir),q.weight,
            std::remainder(q.phase-std::sqrt(9.81f*k)*s.t,circle),q.scale};
    }
    float before[W/2]={};

    // Each row is contiguous in the surface's rest coordinates. Advance
    // phase by a complex rotation rather than calling trig for every point.
    const float t=s.t;
    const float level=10*s.rise+7.4f*s.breath+2*std::sin(.585f*t+.1f)+1.3f*std::sin(.892f*t);
    const float sunX=mix(720+12*std::sin(.11f*t),900.f+4.f*(t-108.f),s.moon);
    // A fragmented sun road travels at the same bearing as the sky light.
    const days::Sun solar(t);
    float crescent=ease(2,5.4f,t)*ease(13.6f,9.2f,t);
    float dusk=ease(231,236,t)*ease(247,242,t);
    float lamp=mix(float(solar.sx),437+6*(t-7),crescent);
    lamp=mix(lamp,1000+6*(t-238),dusk);
    float power=mix(float(solar.life),.81f,crescent+dusk)*(1-s.moon)*(1-.72f*s.rise);
    const float exposure=.64f+.51f*s.energy;
    // Match the cover exactly. Develop the darker troughs with the
    // incoming swell, keeping the highlights below the glare threshold.
    const float detail=ease(.15f,3.2f,s.t);
    for(int y=288;y<H;y++){
        float d=(y+level-282.f)/233.f;
        float foreshorten=.29f+1.29f*d;
        float z=112.f-87.f/foreshorten;
        float dx=.071f/foreshorten;
        int left=(y<329?320:192);
        alignas(64) float slope[W/2]={}, roll[W/2]={}, cross[W/2]={};
        for(int a=0;a<9;a++){
            F f=wave[a];
            float step=2*f.kx*dx,ang=f.kz*z+f.phi+(left/2-360)*step;
            float strength=f.wt*ease(3.5f,12.f,f.scale*foreshorten);
            if(strength<=0.f)continue;
            float bump=strength*f.scale*.014f*f.kx;
            float vertical=strength*.008f*f.scale;
            constexpr int lanes=16;
            float sn[lanes],cs[lanes];
            float sine=std::sin(step),cosine=std::cos(step);
            sn[0]=std::sin(ang);cs[0]=std::cos(ang);
            for(int k=1;k<lanes;k++){
               sn[k]=sn[k-1]*cosine+cs[k-1]*sine;
               cs[k]=cs[k-1]*cosine-sn[k-1]*sine;
            }
            sine=std::sin(step*lanes);cosine=std::cos(step*lanes);
            for(int x=left/2;x<W/2;x+=lanes){
#if defined(__GNUC__) && !defined(__clang__)
                #pragma GCC ivdep
#endif
                for(int k=0;k<lanes;k++){
                   slope[x+k]+=cs[k]*strength;
                   roll[x+k]+=sn[k]*vertical;
                   cross[x+k]+=cs[k]*bump;
                   float sn2=sn[k]*cosine+cs[k]*sine;
                   cs[k]=cs[k]*cosine-sn[k]*sine; sn[k]=sn2;
                }
            }
        }
        float spread=42+148*d;
        float ry=176.f*std::log(foreshorten);
        float fade=ease(539,472,y);
        float lap=ease(345,411,y);
        float alphaMin=.81f+.19f*lap;
        float alphaMax=1;
        float edge=ease(301-level,311-level,y);
        float prev=192;
        for(int x=left;x<W;x+=2){
            float sx=x-720.f;
            float c=sx*sx+sq(y-201.f);
            float coast=ease(148*148,158*158,c);
            if(x<565){
                float leftEdge=332-28*ease(403,563,x);
                float boulders=166+.97f*(y-351)-2*max(0,y-451);
                coast*=ease(leftEdge-3-level,leftEdge+6-level,y)*ease(boulders+40,boulders+96,x);
            }else coast*=edge;
            if(coast<=0.f)continue;
            float elevation=roll[x/2];
            float rough=slope[x/2]*exposure;
            float offsetY=ry+elevation*9*s.energy;
            float ripple=g.value(.041f*x+.72f*t,offsetY*.34f-.84f*t);
            float fine=g.value(.112f*x+.88f*t+.65f*ripple,offsetY*.86f-2.05f*t);
            float facet=rough+.45f*ripple+.55f*fine;
            float bright=bell((facet-.01f)*1.74f);
            float shine=bell((x-sunX+cross[x/2]*140+38*fine)/spread);
            float envelope=bell((x-sunX)/(180.f+97.f*d));
            float foam=ease(1.0f,1.86f,elevation*.8f+facet*.59f+ripple*.4f);
            float pressure=clamp((rough-before[x/2])*.84f);
            before[x/2]=rough;
            float shadow=clamp(.5f+.47f*rough);
            float lum=201.f+8.f*d-52.f*shadow+23*elevation+13*fine+10*ripple+7*g.at(x,y);
            float ink=(ripple+.58f*fine+.41f*rough+elevation*.4f);
            lum+=31.f*bell((ink-.29f)*5.f)-29.f*bell((ink+.09f)*5.2f)
                  +16.f*bell((fine-.63f)*4.4f)-14.f*bell((fine+.51f)*6.4f);

            lum+=foam*30 + (1-shadow)*pressure*12 + 10*elevation - 11*rough;
            lum+=s.glare*(21*envelope + 49*bright*shine+12*shine);
            float path=bell((x-lamp+cross[x/2]*160+21*fine)/(27+137*d));
            lum+=power*path*(14.f+67.f*bright+33.f*bell((facet+.67f)*5));
            // Arc of broken moonlight seen across the lunar river.
            if(s.moon>0){
                float mx=x-sunX;
                float my=(y-386+16*elevation+5*ripple)*3.2f;
                float r=std::sqrt(mx*mx+my*my);
                lum+=s.moon*(75*bell((r-95)/11.f)-24+30*bright);
            }
            // Fine copperplate foam etched on the advancing ridge.
            float etched=clamp(1.f-abs(.31f-facet)*5.f);
            lum+=etched*(6.f+8*foam);

            if(s.shelter>.001f) {
                // Reflected promontories are read exclusively above the
                // waterline, so they never pick up another reflected row.
                // The shorter gravity waves modulate both the reflected
                // ray and the width of its glint. Low wind leaves the
                // distant cliffs legible between narrow ribbons of light.
                float depth=max(0.f,y-302.f);
                float distance=clamp(depth*.008f);
                float angle=.61f*rough+.21f*ripple+.24f*fine;
                float refY=296.f-.94f*depth+(6.f+28.f*distance)*angle;
                float refX=x+(2.1f+7.f*distance)*(ripple+.28f*fine)+19*cross[x/2];
                int px=std::clamp(int(refX),0,W-2),py=std::clamp(int(refY),0,286);
                auto texel=view.pixel(px,py);
                float u=clamp(refX-px),v=clamp(refY-py);
                float reflection=mix(mix(texel[1],texel[5],u),mix(texel[view.step+1],texel[view.step+5],u),v);
                float track=bell((x-sunX+41*angle)/(47+74*d));
                float channel=ease(261.f,152.f,abs(x-720.f));
                float cliff=mix(reflection,223,channel);
                float slender=bell((angle+.12f)*6.72f);
                float reflectance=.62f-.18f*distance;
                float calm=mix(188+8*d,cliff,reflectance)-12*angle+4*ripple+3*fine+
                          5*g.at(x,y)+9*slender-10*bell((angle-.15f)*8.47f);
                // Copperplate lines are broken at the sloping facets.
                // Their spacing opens toward the camera.
                float ridge=g.value(.027f*x+.09f*t,.43f*offsetY-.65f*t+.27f*angle);
                float hatch=19*bell((ridge-.27f)*5.f)-18*bell((ridge+.09f)*5.7f);
                calm+=hatch+8*ripple+6*rough+detail*(.17f*hatch+2*ripple+2*rough);
                calm+=s.glare*(17*channel+29*track+26*slender*track)+
                       power*path*(22+41*bright+32*slender);
                // Keep the lunar halo intact as the tide goes slack.
                lum=mix(lum,calm,s.shelter*(1-.48f*s.moon));
            }
            float blend=ease(1045,1142,x);
            float a=coast*mix(alphaMin,alphaMax,blend);
            // Keep the narrow shadow at a reflection boundary below
            // the glare rather than clipping the lit facets to white.
            float etch=clamp((231-lum)*.023f)*s.shelter*detail;
            float out=mix(231.f,lum+etch*std::clamp(.2f*(lum-207),-11.f,2.f),fade);
            byte *ptr=view.pixel(x,y);
            paint(ptr+4,out,a);
            paint(ptr,.5f*(prev+out)+6.f*g.at(x,y),a);
            prev=out;
        }
    }
}

// A waterfall's streamlines accelerate with gravity. Cross-channel breakup
// increases with descent and the impact sends a fan of droplets back up.
inline void falls(View view,const SeaState& s){
    float t=s.t;
    const Grain &g=grain();
    for(int y=227;y<342;y++){
        float j=y-227, flight=std::sqrt(j+3.6f)-1.9f;
        float center=296+3.05f*flight+.7f*g.value(1.13f*t,flight*.55f);
        float w=10.f+5.f*ease(257,310,y)+s.rise*4+12.f*ease(295,333,y);
        float density=ease(226,232,y)*ease(340,318,y);
        for(int x=int(center-w);x<center+w;x++){
            float d=(x-center)/w;
            float q=flight*1.9f-11.2f*t;
            float r=(d*7.f+1.23f*g.value(d*3,flight*.27f-t));
            float streams=g.value(r,q*.55f)+.45f*g.value(r*3.f,q*1.28f);
            float a=density*(1-soft((abs(d)-.46f)*1.95f));
            float l=223.f+22*streams+12*std::sin(5*r-.07f*q);
            paint(view.pixel(x,y),l,a*(.23f+.6f*s.opening));
        }
    }
    for(int i=0;i<620;i++){
        float age=std::fmod(t*(.86f+.38f*rnd(i))+rnd(i+241),1.f);
        float v=rnd(255+i);
        float x=325+(rnd(i+501)-.5f)*55.f+(rnd(i+217)-.5f)*117.f*age;
        float y=331-(5.f+22.f*v)*age*4*(1-age);
        view.dot(x,y,(i<130?5.6f:.46f+1.2f*rnd(i+621)),239.f,(.11f+.35f*s.opening)*bell(2*age-1));
    }
}

// The right shoal is a swept, overturning free surface, built in sections
// parallel to the breaker. A crest travels toward shore, steepens, then
// throws its lip along a parabola until the jet strikes the trough.
struct UV {float x,y,s,u,b,a;};
// Periodic foam and flow coordinates travel up the wall and over the
// lip of the wave. Sample the four correlated scales from one packed tile.
struct FlowTex {
    struct Cell {float big,line,thin,bubble;};
    Cell data[513][641];
    FlowTex(){
        const Grain& g=grain();
        for(int j=0;j<=512;j++){
            for(int i=0;i<=640;i++){
                float sv=i,uv=j;
                auto periodic=[&](float a,float b){
                    float w=soft((uv-432.f)/80.f);
                    return mix(g.value(a,b*uv),g.value(a,b*(uv-512.f)),w);
                };
                float big=periodic(sv*.034f,.038f);
                float line=periodic(sv*.196f+big*.92f,.063f);
                float thin=periodic(sv*.423f+big*.88f+.47f*line,.122f);
                float bubble=periodic(sv*.184f+big*.92f,.172f);
                data[j][i]={big,line,thin,bubble};
            }
        }
    }
    static inline Cell lerp(Cell a,Cell b,float t){
        return {mix(a.big,b.big,t),mix(a.line,b.line,t),mix(a.thin,b.thin,t),mix(a.bubble,b.bubble,t)};
    }
    inline Cell sample(float u,float v)const{
        int i=std::clamp(int(u),0,639),j=int(std::floor(v));
        float x=u-i,y=v-j;
        const Cell* a=&data[j&511][i];
        const Cell* b=&data[(j&511)+1][i];
        return lerp(lerp(a[0],a[1],x),lerp(b[0],b[1],x),y);
    }
};
// Coverage of the waves in front of the far shore. The moving mountain
// exposure uses this matte to keep those crests above the horizon.
// It is cleared for every sample, including nonsequential seeks.
inline byte breakerMatte[H][W];
inline float foreground(int x,int y){return breakerMatte[y][x]*(1.f/255);}
struct Strip {
    View view;
    float flow,accent;
    const Grain& field;
    const FlowTex& tex;
    inline void span(int y,const UV& l,const UV& r) const{
        int from=max(0,(int)std::ceil(l.x)),to=min(W,(int)std::ceil(r.x));
        if(to<=from)return;
        float inv=1/(r.x-l.x);
        float ds=(r.s-l.s)*inv,du=(r.u-l.u)*inv,db=(r.b-l.b)*inv,da=(r.a-l.a)*inv;
        float s=l.s+ds*(from-l.x),u=l.u+du*(from-l.x);
        float b=l.b+db*(from-l.x),a=l.a+da*(from-l.x);
        auto ptr=view.pixel(from,y);
        for(int x=from;x<to;x++,s+=ds,u+=du,b+=db,a+=da,ptr+=4){
            float sv=s+.025f*u;
            float uv=u-flow;
            auto cell=tex.sample(sv,uv);
            float large=cell.big, lines=cell.line, streak=cell.thin;
            float shoal=field.value((x+flow*.76f)*.093f+large*.9f,(y-flow*.31f)*.27f+lines*.5f);
            float sea=ease(138.f,55.f,u);
            streak=mix(streak,shoal,sea*.78f);
            float tiny=field.at(x,y);
            float light=b + 18*large + 18*lines + 24*streak + 9*tiny+8*shoal;
            // Incised filaments and filament shadows follow the parcel motion.
            light+=34*bell((.25f-streak)*3.55f)-19*bell((streak+.31f)*3.9f);
            float bubbles=cell.bubble;
            float nearLip=ease(161.f,224.f,u);
            // Long lines follow the pitch of the crest. Its underside is
            // in shadow, while the thinner leading edge catches the light.
            float lipFoam=ease(182.f,227.f,u+18.f*large+12.f*lines);
            float rim=bell((u-204.f-13*large-9*lines)*.046f);
            float hollow=bell((u-169.f+6*streak)*.027f);
            light+=18*rim-17*hollow+11*lines*hollow;
            float froth=ease(.49f,.93f,bubbles+.32f*large+.24f*shoal+.15f*tiny
                     +.43f*nearLip+.34f*lipFoam+.29f*ease(78.f,23.f,u));
            float lace=bell((froth-.55f)*2.f);
            light=mix(light,230.f+20*lines,froth);
            light+=24*lace+9*lipFoam;
            paint(ptr,light,clamp(a));
            if(accent>0){
                byte& cover=breakerMatte[y][x];
                cover=max(cover,byte(255*accent*clamp(a)+.5f));
            }
        }
    }
    static inline UV tween(const UV& p,const UV& q,float n){
        return {mix(p.x,q.x,n),mix(p.y,q.y,n),mix(p.s,q.s,n),mix(p.u,q.u,n),mix(p.b,q.b,n),mix(p.a,q.a,n)};
    }
    inline void triangle(UV a,UV b,UV c) const{
        if((a.x>=W && b.x>=W && c.x>=W)||(a.a<.003f&&b.a<.003f&&c.a<.003f))return;
        if(a.y>b.y)std::swap(a,b);
        if(b.y>c.y)std::swap(b,c);
        if(a.y>b.y)std::swap(a,b);
        int l=max(0,(int)std::ceil(a.y)),h=min(H,(int)std::ceil(c.y));if(l>=h)return;
        float fl=1.f/(c.y-a.y),fr=1.f/max(.00001f,b.y-a.y),fs=1.f/max(.00001f,c.y-b.y);
        for(int y=l;y<h;y++){
            UV p=tween(a,c,(y-a.y)*fl),q=y<b.y?tween(a,b,(y-a.y)*fr):tween(b,c,(y-b.y)*fs);
            if(p.x<q.x)span(y,p,q);else span(y,q,p);
        }
    }
};
inline void breaker(View view,const SeaState& state,float age,int id,float scale,float offset){
    if(age<=0||age>=1.16f)return;
    const Grain& g=grain();
    float t=state.t;
    float pulse=state.breakForce*ease(0,.275f,age)*ease(1.16f,.87f,age);
    if(pulse<=.00001f)return;
    float surf=state.energy;
    float strength=scale*(.12f+.89f*surf)*(.91f+.18f*rnd(id*433u));
    // The outer shelf limits the overturning lip; surplus energy is shed
    // as spray rather than letting the crest pass beyond the camera.
    if(strength>.91f)strength=.91f+.19f*(1-std::exp(-5.26f*(strength-.91f)));
    // A strong set reaches the inlet while the smaller, later wave stays offshore.
    float raised=peak(t,41.7f,44.3f,54);
    float reach=scale*(122.f+67.f*rnd(id*39u)+76.f*state.rise+20.f*surf+105*raised);
    float shift=1410.f-607*age-reach*ease(.0f,.57f,age);

    float velocity=t*24.f+2*std::sin(2.71f*t);
    static const FlowTex tex;
    float accent=peak(t,41.7f,44.30f,49.1f)+.45f*peak(t,133.5f,136.23f,139.59f)
                +.66f*peak(t,143.15f,145.17f,151.75f)+peak(t,152,156.68f,161.8f)
                +.73f*peak(t,178,184.80f,187.55f)+peak(t,222.3f,227.48f,232.86f);
    Strip renderer{view,velocity,accent,g,tex};
    constexpr int N=50,M=76;
    UV last[N+1],row[N+1];
    const float steep=.26f+.16f*rnd(id+493);
    float angle[N+1],shade[N+1],weight[N+1];
    for(int i=0;i<=N;i++){
        float q=min(1.f,i/40.f);
        angle[i]=.48f*std::sin(q*Pi);
        shade[i]=167.f+5*std::sin(q*Pi*4.f)-48*bell((q-.74f)*2.3f)+42*ease(.78f,1.f,q);
        weight[i]=ease(.0f,.23f,q);
    }
    for(int v=0;v<=M;v++){
        float f=v*(1.f/M);
        float along=f*605.f;
        float phase=age+(.61f-f)*steep;
        float build=ease(.015f,.39f,phase)*ease(1.085f,.572f,phase);
        float breaker=ease(.227f,.53f,phase);
        float pivot=ease(.439f,.807f,phase);
        float broken=ease(.703f,.955f,phase);
        float height=253.f*strength*build*ease(.0f,.74f,f)*(1-.25f*ease(.8f,1,f));
        float fluctuation=7*g.value(5.f*f,t*.73f)+2.8f*g.value(19.f*f,1.01f*t);
        height=max(3.f,height+24.f*ease(0,.2f,f)*strength+fluctuation);
        float x=shift+along+11.f*g.value(f*3.5f,.43f*t);
        float y=317.f+155.f*f+57.f*age+offset+4.1f*g.value(f*5.6f,.44f*t);

        float strengthHere=pulse*ease(.01f,.25f,f)*ease(1.f,.90f,f)
                 *ease(1.f,25.f,height)*ease(1.25f,.70f,phase);
        float lipdist=(.4f+.62f*pivot)*(1.f+.10f*g.value(21.f*f,1.08f*t));
        float lift=height*(1-.39f*broken);
        float variation = g.value(14*f,.69f*t)*.058f+g.value(39*f,1.3f*t)*.027f;
        float reflect=bell((f-.172f)*3.4f);
        for(int i=0;i<=N;i++){
            float q=min(i/40.f,1.f);
            float u=max(0.f,(i-40)*(1.f/10));
            float phi=u*lipdist;
            float rx=-1.63f*(1-q)*(1-q)*(1-q)+angle[i]*.69f-.047f
                    +(1-breaker)*(.35f*q-.16f)-breaker*.39f*q*q*q*q;
            float yy=q*(1.f+variation*.58f)-phi*phi*(.12f+1.f*pivot);
            float xx=x+height*(rx-phi*(.265f+.24f*pivot)+.014f*g.value(f*11,2.f*q+t*.45f));
            float sy=y-lift*yy+3.f*g.value(f*9+t*.36f,6*q-.81f*t)+q*u*4.f*g.value(22.f*f+q,t);
            float val=mix(shade[i]-9.f*breaker,214.f,reflect*.46f+broken*.3f);
            float alpha=strengthHere*weight[i]*(1.f-.8f*ease(465.f,550.f,sy));
            if(i>40){
                val=224.f-24.f*u+15.f*g.value(f*28.f,t);
                alpha*=ease(1.f,.82f,u)*(.32f+.68f*breaker);
            }
            row[i]={xx,sy,along,q*205.f+u*145.f,val,alpha};
        }
        if(v>0)for(int i=1;i<=N;i++){
            renderer.triangle(last[i-1],row[i-1],last[i]);
            renderer.triangle(row[i-1],row[i],last[i]);
        }
        // Jets of salt mist travelling with the crest. Spray arcs rise
        // against the wind and accelerate back under a shared gravity.
        float s=pulse*strengthHere*ease(7,110,height)*(.52f+.48f*breaker);
        if(s>.02f && x<1710){
            unsigned seed=19+v*6217+id*42115u;
            for(int i=0;i<75;i++){
                unsigned h=seed+i*37;
                float r=rnd(h+8),z=rnd(h+16);
                float ageDrop=std::fmod(t*(.79f+.82f*rnd(h+6))+rnd(h+11),1.f);
                UV& launch=row[40+(int)(9.f*rnd(h+94))];
                float windage=state.wind*ageDrop;
                float dx=(rnd(h+1)-.69f)*174*windage;
                float dy=(-89.f*r+105.f*ageDrop)*ageDrop*(.39f+strength);
                float px=launch.x+dx+9.f*(z-.5f);
                float py=launch.y+dy-8.f*rnd(h+21);
                float bright=216+33*rnd(h+14);
                float sz=.46f+1.3f*rnd(h+39);
                if(i%5==0){sz*=3.25f;bright=232;}
                // Wind pulls suspended mist off the crest in its wake.
                // Broad translucent puffs diffuse the base of the plume.
                if(i%9==0 && ageDrop<.87f){
                    auto& edge=row[40];
                    float dim=bell(2*ageDrop-1);
                    float x=edge.x+ageDrop*(76*rnd(h+17)+37*state.wind);
                    float y=edge.y-(110*r-59*ageDrop)*ageDrop;
                    view.dot(x,y,5.f+8*ageDrop,239.f,.22f*s*dim);
                }
                view.dot(px,py,sz,bright,s*(1-ageDrop*ageDrop)*.88f);
            }
        }
        std::memcpy(last,row,sizeof(row));
    }
}
// The attached groups travel at different speeds. The larger one reaches
// the shelf on the sung “water rose”, “growing tall”, “tide” and “flood”.
// Cubic Hermite interpolation preserves velocity between cue points.
inline float groupClock(float t){
    constexpr float sec[]={-6.f,4.2f,14.1f,24.6f,34.9f,44.3f,53.7f,64.87f,75.3f,83.9f,
        93.10f,105.1f,116.8f,126.6f,136.23f,145.17f,156.68f,166.7f,175.9f,184.80f,197.15f,
        206.3f,217.5f,227.48f,236.4f,247.8f,255.88f,270.19f,280.7f,291.f};
    constexpr int count=sizeof(sec)/sizeof(float);
    int i=1;while(i<count-3 && sec[i+1]<t)i++;
    float h=sec[i+1]-sec[i];
    float u=(t-sec[i])/h;
    float d1=2*h/(sec[i+1]-sec[i-1]),d2=2*h/(sec[i+2]-sec[i]);
    return (i+.482f)+u+u*(1-u)*((1-u)*(d1-1)-u*(d2-1));
}
inline void breakers(View view,const SeaState& state){
    float clock=groupClock(state.t);
    int id=(int)clock; float p=clock-id;
    breaker(view,state,p,id,1.f,0);
    if(p<.16f)breaker(view,state,p+1,id-1,1.f,0);
    clock=state.t*.113f+.647f+.052f*std::sin(state.t*.37f);
    int id2=(int)clock; float a=clock-id2;
    breaker(view,state,a,id2+71,.52f,41.f);
    if(a<.16f)breaker(view,state,a+1,id2+70,.52f,41.f);
}
// The two shallow-water runs split on the projecting spur. Each leaves a
// shorter counter-moving wash at its foot and throws up spindrift on impact.
inline void swash(View view,const SeaState& sea){
    float t=sea.t;
    const Grain& g=grain();
    float clock=(t-14.22f)*.215f+.75f+.047f*std::sin((t-14.2f)*.76f);
    int id=int(std::floor(clock));
    float dt=clock-id;
    for(int k=0;k<2;k++){
        float p=dt+k;
        float amp=sea.opening*ease(.0f,.37f,p)*ease(1.18f,.78f,p)*min(1.f,sea.energy*1.2f);
        if(amp<=0)continue;
        float r=rnd(824u+id-k);
        float x0=577.f-p*374.f;
        float y0=334.f+130.f*p*p-11*sea.rise+12.f*r;
        for(int x=209;x<790;x++){
            float dx=x-300.f;
            float sx=(x-x0);
            float bend=dx*.1f-.00023f*sq(dx);
            float y=y0+bend+g.value(x*.027f+.83f*t,3*r+.32f*t)*3.f+g.value(x*.125f,1.03f*t)*1.4f;
            float edge=(y>441?294.f-1.34f*(y-441):238.f+(y-388.f)*.97f);
            // Let the foam dissipate inside both ends of the sampled shore.
            float a=amp*ease(-22.f,30.f,x-edge)*ease(-230.f,-90.f,sx)*ease(440.f,110.f,sx)
                       *ease(209,252,x)*ease(790,691,x);
            if(a<.01f)continue;
            float local=g.value(.025f*x+t*1.2f,-t*.59f);
            float h=(6.f+8.f*p+4*local)*(.45f+.55f*sea.energy);
            int begin=max(0,int(y-h)),end=min(H,int(y+h*1.18f)+1);
            for(int j=begin;j<end;j++){
                float d=(j-y)/h;
                float f=g.value(x*.19f+1.8f*t,d*3.8f-.48f*t);
                float q=d+.14f*f;
                float white=bell((q-.07f)*2.7f)+.28f*bell((q+.39f)*5.3f);
                float occlusion=bell((q-.47f)*2.11f);
                float value=189.f+23*local+18.f*f+11.f*g.at(x,j)+65.f*white-53.f*occlusion;
                float amount=clamp(white+.72f*occlusion+.12f*bell(d));
                paint(view.pixel(x,j),value,a*amount);
            }
        }
        float hit=ease(.52f,.715f,p)*ease(1.1f,.78f,p);
        if(hit<.005f)continue;
        for(int n=0;n<470;n++){
            unsigned seed=51u*(id-k)+17u+n*79u;
            float age=(p-.558f-.18f*rnd(seed))*3.18f;
            if(age<=0||age>=1)continue;
            float r=rnd(seed+46);
            float x=315.f-29.f*r+24.f*(rnd(seed+1)-.5f);
            float y=443.f-24.f*r-9.f*sea.rise;
            x+=age*(rnd(seed+7)*108.f-66.f);
            y+=(-66.f*rnd(seed+35)+73.f*age)*age*(.39f+sea.energy);
            float radius=.5f+1.48f*rnd(seed+8);
            if(n%6==0)radius*=2.22f;
            float fade=bell((age-.49f)*2.f);
            view.dot(x,y,radius,238.f,fade*amp*hit*.67f);
        }
    }
}
// At the end of the rocky spur the incoming wave runs up one face, breaks
// into white water, and sends a reflected wave back out across the inlet.
// Calculate each front in the local time of its impact rather than reusing
// a looping sprite. The two paths share their position at the collision.
inline void inlet(View view,const SeaState& state){
    const float t=state.t;
    const Grain& g=grain();
    struct Set {float hit,size;};
    static constexpr Set fronts[]={
        {1.9f,.76f},{6.6f,.52f},{10.52f,.57f},{14.95f,1.28f},{19.4f,.73f},{24.5f,.91f},
        {28.86f,.60f},{32.07f,1.f},{38.1f,.58f},{44.93f,1.49f},{49.9f,.69f},{54.3f,.63f},
        {58.88f,.61f},{65.68f,1.35f},{71.13f,.68f},{76.71f,.88f},{81.94f,.59f},{86.2f,.69f},
        {93.12f,1.1f},{98.7f,.51f},{104.9f,.41f},{109.24f,.40f},{115.8f,.69f},{120.5f,.64f},
        {125.24f,.53f},{129.9f,.67f},{136.1f,1.32f},{140.3f,.69f},{145.17f,1.87f},{147.24f,1.22f},
        {151.18f,.65f},{157.67f,1.38f},{163.01f,.73f},{168.8f,.42f},{174.6f,.59f},
        {179.1f,.62f},{184.83f,1.03f},{189.75f,.80f},{193.3f,.90f},{197.38f,1.47f},
        {201.9f,.76f},{206.2f,.61f},{211.08f,.54f},{215.14f,.76f},{220.08f,.69f},
        {223.19f,.81f},{227.71f,1.39f},{233.08f,.83f},{239.22f,.58f},{244.06f,.61f},
        {248.57f,.58f},{252.45f,.77f},{256.08f,1.1f},{261.6f,.77f},{265.f,.53f},
        {270.58f,1.32f},{275.7f,.56f}
    };
    for(const auto& front:fronts){
        float dt=t-front.hit;
        if(dt<=-4.f||dt>=4.7f)continue;
        int id=int(front.hit*1024);
        float strength=front.size*(.68f+.36f*state.energy)*(1-.83f*state.shelter);
        float origin=404.f+10*rnd(id)-15.f*state.rise;
        float x0=768+7*rnd(id+1);
        float rise=state.opening*(1-.94f*state.shelter)*ease(-4.f,-1.3f,dt)*ease(4.7f,2.47f,dt);
        float speed=93.f+24.f*rnd(id+23);
        float heading=.12f+.063f*rnd(id+45);
        float span=245+123*rnd(id+19);
        // Compute the wave in the frame of the moving foam. The steep,
        // shaded face rolls under the light as the lip starts to spill.
        float travel=speed*(std::sqrt(dt*dt+.023f)-.12f)*(1-.06f*min(dt,0.f))/(1+.19f*max(dt,0.f));
        float xc=x0+travel;
        float z=origin+.151f*dt*speed;
        float runDown=ease(.1f,2.48f,dt);
        float size=(10+32*strength)*(.9f-.56f*runDown)*(.72f+.27f*ease(-2,0,dt));
        for(int x=max(610,int(xc-span)); x<min(W,int(xc+span)); x++){
            float rx=x-xc;
            float parcel=x+19*dt-.31f*travel;
            float v=g.value(parcel*.023f,id*.01f+.66f*dt);
            float grainlet=g.value(parcel*.10f,3+.73f*dt);
            float a=bell(rx/span)*rise*ease(640,773,x)*(.91f-.45f*runDown);
            float y=z+heading*rx+.00023f*rx*rx+v*5+2*grainlet;
            float h=size*(1+.22f*v+.09f*grainlet);
            float lip=y-h;
            float inbound=ease(0.f,.72f,-dt);
            float breaker=ease(-2.13f+.63f*v,-.38f,dt)*(.84f+.16f*grainlet);
            float tail=h*(.49f+.45f*breaker+1.53f*runDown);
            float top=lip-h*(.25f+.15f*breaker);
            for(int j=max(302,int(top));j<min(H,int(y+tail));++j){
                float under=(j-lip)/h;
                float curl=parcel+.42f*h*bell(under-.47f)*breaker;
                float streak=g.value(.097f*curl+.57f*v,.052f*j+2.14f*dt);
                float cell=g.value(.239f*curl+.61f*streak,.26f*(j-lip)-2.6f*dt);
                float ink=g.at(x,j);
                float q=under+.1f*streak+.05f*cell;
                float edge=ease(-.11f,.05f,q+.15f*breaker)*ease(y+tail,y-.35f*h,j);
                float sheet=ease(.07f,.52f,q)*ease(1.12f,.46f,q);
                float froth=ease(.04f,.78f,.39f*streak+.51f*cell+.17f*v+.17f*ink
                                        +.58f*breaker+.85f*bell(q*3)-.35f*sheet*inbound);
                float lum=188-60*sheet+27*streak+10*ink+18*cell;
                lum+=29*bell((streak+.35f)*4.7f)-18*bell((streak-.09f)*4);
                lum=mix(lum,231+12*streak+12*cell,froth)+24*bell((froth-.5f)*4);
                paint(view.pixel(x,j),lum,a*edge*ease(302,323,j));
            }
        }
        // A broad body of water and finer, windblown droplets are ejected
        // by the impact. Ejecta leave from a succession of narrow jets.
        if(dt<-.32f||dt>2.73f)continue;
        for(int j=0;j<62;j++){
            unsigned seed=id+j*8393u;
            float launch=-.29f+.81f*rnd(seed);
            float xstart=x0+34*rnd(seed+3)-14,ystart=origin-14*strength+15*rnd(seed+5);
            float speedX=(rnd(seed+11)-.29f)*151.f;
            float speedY=(63.f+134.f*rnd(seed+12))*std::sqrt(strength);
            for(int n=0;n<39;n++){
                unsigned i=seed+n*47u;
                float time=dt-launch-.21f*rnd(i+2);
                if(time<=0)continue;
                const float accel=145.f;
                float vy=speedY*(.79f+.29f*rnd(i+5));
                float life=vy/accel;
                float age=time/life;
                if(age>=1)continue;
                float vx=speedX+38*(rnd(i+3)-.5f);
                float x=xstart+time*(vx-17*state.wind*time)+11*(rnd(i+1)-.5f);
                float y=ystart+time*(accel*time-vy)+8*(rnd(i+4)-.5f);
                float bright=224+21*rnd(i+9);
                float alpha=rise*ease(0,.12f,age)*ease(1,.6f,age);
                if(n%4==0) view.dot(x,y,3.f+5.f*rnd(i+7),bright,.31f*alpha);
                else view.dot(x,y,.7f+1.54f*rnd(i+7),bright,.95f*alpha);
            }
        }
    }
}
// Project the short, expanding crown and the slower trailing ring from a
// raindrop in perspective. The same storm windows drive the falling rain.
inline void rainfall(View view,const SeaState& state){
    float t=state.t;
    float storm=ease(21.8f,24,t)*ease(29.8f,26.2f,t)
             +.66f*ease(132.2f,134.7f,t)*ease(139,136.3f,t)
             +.83f*ease(191,195.9f,t)*ease(202,198.6f,t);
    if(storm<.01f)return;
    static const auto spokes=[]{
        std::array<std::pair<float,float>,40> p{};
        for(unsigned i=0;i<p.size();i++){
            float angle=circle*i/p.size();
            p[i]={std::cos(angle),std::sin(angle)};
        }
        return p;
    }();
    for(unsigned i=0;i<417;i++){
        unsigned h=2729*i;
        float ticks=t*(.87f+.71f*rnd(h+7))+rnd(h+1);
        unsigned key=h+unsigned(ticks);
        float age=ticks-unsigned(ticks);
        float x=341+1102*rnd(key+2)-6*state.wind*age;
        float depth=rnd(key+3);
        float y=351+108*depth+age*(2+8*depth);
        float arc=storm*ease(0,.08f,age)*ease(1,.31f,age)*(.45f+.38f*depth);
        if(age<.36f){
            float q=age/.36f;
            view.dot(x,y-5*4*q*(1-q),1.1f+depth,242,arc);
        }
        float r=(2.8f+9.2f*depth)*std::sqrt(age);
        for(auto [u,v]:spokes){
            float px=x+r*u,py=y+(.15f+.105f*depth)*r*v;
            view.dot(px,py,.93f,v<0?103.f:242.f,arc*(.45f+.43f*abs(v)));
        }
    }
}
// An incoming sheet pushes around the stone point in the first line.
// At the turning point its speed reaches zero. Entrained foam then
// drains down the slope behind the returning edge of the water.
inline void breathe(View view,const SeaState& s){
    float t=s.t;
    float active=ease(11.63f,13.12f,t)*ease(18.45f,16.4f,t);
    if(active<.001f)return;
    const auto& g=grain();
    for(int x=612;x<W;x++){
        float dx=x-770,local=t-.00079f*abs(dx);
        float advance=peak(local,12.51f,14.70f,17.44f);
        float back=ease(14.7f,16.22f,local);
        float delay=peak(local,12.72f,15.18f,18.3f);
        float crest=349.f+.035f*dx+.00012f*dx*dx;
        float slosh=5*g.value(.017f*x,.37f*t)+1.9f*g.value(.098f*x,-.61f*t);
        float front=crest+72*advance+slosh;
        float retreat=crest+72*delay+slosh;
        float spread=9+12*advance;
        float coverage=active*ease(612,808,x)*ease(1440,1110,x);
        for(int y=max(336,int(front-2*spread));y<min(H,int(retreat+2*spread));y++){
            float z=(y-front)/spread;
            float foam=g.value(.071f*x,.34f*(y-front)+.58f*t)+.37f*g.value(.18f*x,1.13f*y-.91f*t);
            float edge=bell((z-.22f*foam)*3.9f);
            float line=bell((z+.67f-.19f*foam)*5.7f);
            float wake=bell((y-retreat+3.f*foam)/5.9f);
            float l=bell((z+.28f)*1.6f);
            float lace=ease(-.31f,.34f,foam);
            float value=192+63*edge+30*line-42*l+9*foam+29*wake;
            float a=clamp(edge*(.59f+.51f*lace)+.28f*line+.68f*l+.56f*wake*back*lace);
            paint(view.pixel(x,y),value,a*coverage);
        }
    }
}
inline void water(byte *img,int step,double time){
    View v{img,step};SeaState s((float)time);
    memset(breakerMatte,0,sizeof(breakerMatte));
    shelf(v,s);surface(v,s);falls(v,s);swash(v,s);breakers(v,s);inlet(v,s);breathe(v,s);rainfall(v,s);
}
} // namespace ocean
