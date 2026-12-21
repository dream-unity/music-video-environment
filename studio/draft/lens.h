#pragma once
#include "common.hpp"
// Locked tripod. The 1440 x 536 composition fills a 2904 x 1080 frame
// throughout the film, including the salt, impact and fingertip contact.
// This projection has no animation channels. Only the scene can move.
namespace lens {
constexpr int width=2904, height=1080;
struct Mark {double z,x,y;};
constexpr Mark at(double) { return {1.,720.,268.}; }

// Separable Catmull-Rom. Build the map once, evaluate each source scanline
// once and keep the four rows needed by the vertical pass in cache. Keep
// signed intermediate samples so highlights are only clamped at output.
struct Tap {int i[4];float w[4];};
template<int in, int out> auto mapAxis(){
 std::array<Tap,out> taps;
 for(int j=0;j<out;j++){
  double x=(j+.5)*in/out-.5;
  int b=std::floor(x);
  float u=x-b, v=1-u;
  auto& t=taps[j];
  for(int a=0;a<4;a++) t.i[a]=std::clamp(b-1+a,0,in-1);
  t.w[0]=-.5f*u*v*v; t.w[1]=1-u*u*(2.5f-1.5f*u);
  t.w[2]=1-v*v*(2.5f-1.5f*v); t.w[3]=-.5f*v*u*u;
 }
 return taps;
}
cairo_surface_t* develop(cairo_surface_t*s){
 static auto sheet=cairo_image_surface_create(CAIRO_FORMAT_RGB24,width,height);
 static const auto col=mapAxis<1440,width>(); static const auto row=mapAxis<536,height>();
 struct Scan {float r[width],g[width],b[width];};
 static Scan lines[4];
 cairo_surface_flush(s);cairo_surface_flush(sheet);
 auto src=(unsigned*)cairo_image_surface_get_data(s);
 auto dst=(unsigned*)cairo_image_surface_get_data(sheet);
 int pitch=cairo_image_surface_get_stride(s)/4;
 int last=-1;
 for(int j=0;j<height;j++){
  auto& t=row[j];
  while(last<t.i[3]){
   ++last;
   auto& line=lines[last%4];
   auto p=src+last*pitch;
   for(int x=0;x<width;x++){
    auto& c=col[x]; float r=0,g=0,b=0;
    for(int k=0;k<4;k++){
     unsigned a=p[c.i[k]];
     r+=c.w[k]*float((a>>16)&255);g+=c.w[k]*float((a>>8)&255);b+=c.w[k]*float(a&255);
    }
    line.r[x]=r;line.g[x]=g;line.b[x]=b;
   }
  }
  auto& a=lines[t.i[0]%4];auto& b=lines[t.i[1]%4];
  auto& c=lines[t.i[2]%4];auto& d=lines[t.i[3]%4];
  auto chan=[&](float p,float q,float r,float s){
   float v=t.w[0]*p+t.w[1]*q+t.w[2]*r+t.w[3]*s;
   return unsigned(std::clamp(v+.5f,0.f,255.f));
  };
  for(int x=0;x<width;x++){
   dst[x]=0xff000000u|(chan(a.r[x],b.r[x],c.r[x],d.r[x])<<16)
         |(chan(a.g[x],b.g[x],c.g[x],d.g[x])<<8)|chan(a.b[x],b.b[x],c.b[x],d.b[x]);
  }
  dst+=width;
 }
 cairo_surface_mark_dirty(sheet);
 return sheet;
}
}
