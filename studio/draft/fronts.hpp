#pragma once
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
inline void cloud(cairo_t*c,const Grade&k){
 auto im=cairo_get_target(c);cairo_surface_flush(im);
 float t=k.t,ash=B(t,143,143.36,146.79,151.99),dt=max(0.f,t-143.f);
 float drift=t*.36f+1.6f*sn(.21*t);
 float weather=(.49f+.64f*k.rain+.52f*k.snow+.47f*B(t,132,136,140,143))*E(0,5,t)*(1-k.night*.6f);
 days::Sun sun(t);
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
 cairo_surface_mark_dirty(im);
}
}
