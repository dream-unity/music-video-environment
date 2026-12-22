#pragma once
#include "common.hpp"
#include "terrace.hpp"
// Re-project the fine work of the original engraved plate in camera space.
// Fixed registration keeps the etched linework attached to the mountains.
namespace engraving {
using namespace tide;
struct Print {
  cairo_surface_t* original = loadPNG("parts/master-print.png");
  int w=cairo_image_surface_get_width(original),h=cairo_image_surface_get_height(original);
  int pitch=cairo_image_surface_get_stride(original)/4;
  unsigned* ink=(unsigned*)cairo_image_surface_get_data(original);
  std::vector<float> detail;
  Print() : detail(w*h) {
    if (w!=1819 || h!=865) abort();
    for (int y=2;y<h-2;y++) for (int x=2;x<w-2;x++) {
      const unsigned *p=ink+y*pitch+x;
      auto l=[&](int i){return float((p[i]>>8)&255);};
      float ring=(l(1)+l(-1)+l(pitch)+l(-pitch))*.25f;
      float outer=(l(2)+l(-2)+l(pitch*2)+l(-pitch*2))*.25f;
      detail[y*w+x]=std::clamp(.74f*(l(0)-ring)+.26f*(l(0)-outer),-32.f,32.f);
    }
  }
  float sample(float x,float y) const {
    x=std::clamp(x,0.f,w-1.001f);y=std::clamp(y,0.f,h-1.001f);
    int i=int(x),j=int(y);
    float a=x-i,b=y-j;
    const float *p=detail.data()+j*w+i;
    return ler(ler(p[0],p[1],a),ler(p[w],p[w+1],a),b);
  }
};
inline Print& print(){static Print p;return p;}
// On a locked camera the original strokes can be mapped to output
// pixels once. Keep only fine engraving, without the painted waterfall,
// static crests or either gull. The coast mask then follows the moving
// ridgeline, so exposed sky never acquires rock grain.
struct Relief {
  static constexpr int width=lens::width*570/W,rows=lens::height*327/H;
  struct Grain {float original,rock;};
  Grain field[rows][width];
  Relief(const Print&source){
    const auto& g=ocean::grain();
    for(int y=0;y<rows;y++)for(int x=0;x<width;x++){
       float u=(x+.5f)*W/lens::width,v=(y+.5f)*H/lens::height;
       float clear=E(327,291,v)*E(570,412,u);
       float margin=E(ridge[int(u)]+1,ridge[int(u)]+13,v);
       float original=source.sample(u*source.w/W-.5f,v*source.h/684.f-.5f);
       // Alternate the strike of the exposed bed at each fault. Sample
       // the lower slope at the native spacing of the pen nib.
       float bend=8*g.value(.016f*u,.033f*v)+2*g.value(.074f*u,.065f*v);
       float i=19+abs(fmodf(.85f*x+.11f*y+bend+383,650)-325);
       float j=181+abs(fmodf(.83f*y+.13f*x+bend+40,238)-119);
       // Break up mirror seams where the sampler changes direction.
       float taper=E(0,21,i-19)*E(325,301,i-19)*E(0,17,j-181)*E(119,103,j-181);
       float alternate=source.sample(340-i,256+(.21f*i-.69f*(j-181)));
       float rock=ler(alternate,source.sample(i,j),taper);
       field[y][x]={.84f*clear*margin*original,.82f*rock*clear};
    }
  }
};
void project(cairo_surface_t*target,const Grade&k,lens::Mark) {
  static const Relief plate(print());
  const float clear=(1-k.ash)*(1-k.impact)*(1-.31f*k.storm);
  if(clear<.001f)return;
  const float land=1-fcl(k.volc+k.jungle+k.glacier);
  const float reveal=E(.25,7.2,k.t);
  int pitch=cairo_image_surface_get_stride(target)/4;
  auto data=(unsigned*)cairo_image_surface_get_data(target);
  float bare[Relief::width],scarp[Relief::width];
  for(int i=0;i<Relief::width;i++){
    float x=(i+.5f)*W/lens::width;
    float fold=reveal*E(480,331,x);
    bare[i]=clear*land*(1-fold);
    scarp[i]=clear*fold*(1-.79f*k.volc);
  }
  for(int j=0;j<Relief::rows;j++){
    int y=(j*H+H/2)/lens::height;
    unsigned *row=data+j*pitch;
    for(int i=0;i<Relief::width;i++){
      const auto &grain=plate.field[j][i];
      float exposed=1-coastmask[y][(i*W+W/2)/lens::width];
      unsigned c=row[i];
      float d=grain.original*bare[i]+grain.rock*scarp[i]*exposed;
      row[i]=rgb(((c>>16)&255)+d,((c>>8)&255)+d,(c&255)+d);
    }
  }
  cairo_surface_mark_dirty(target);
}
// Give the summit the same clear sky above it on the still and the motion
// plate. Only the western ridge changes. The portal, surf, distant horizon
// and both vertical edges stay registered, with no time-dependent scaling.
void summit(cairo_surface_t *out,float t=0){
  float stay=1.f-E(.25,7.2,t); if(!stay)return;
  constexpr int w=lens::width,h=lens::height;
  constexpr int region=w*444/1440,rows=h*185/536;
  cairo_surface_flush(out);
  auto *data=(unsigned*)cairo_image_surface_get_data(out);
  int pitch=cairo_image_surface_get_stride(out)/4;
  // Work from bottom to top. Interpolate hatching along the short vertical
  // span and continue the sky above the ridge with the light from its side.
  static const auto shift=[]{
    std::array<float,region> q;
    for(int i=0;i<region;i++){
      float x=(i+.5f)*1440.f/w;
      q[i]=h*16.f/536*E(0,131,x)*E(444,211,x);
    }
    return q;
  }();
  for(int j=rows-1;j>=0;j--){
    float m=E(rows,48,j);
    auto *row=data+j*pitch;
    for(int i=0;i<region;++i){
      float u=j-m*shift[i]*stay;
      if(u<0){
        int dx=int(-u*1.16f),r=int(-u*.37f);
        row[i]=data[r*pitch+i+dx];
      }else{
        int y=int(u);
        auto a=data[y*pitch+i],b=data[(y+1)*pitch+i];
        auto f=[&](int bit){return ler((a>>bit)&255,(b>>bit)&255,u-y);};
        row[i]=rgb(f(16),f(8),f(0));
      }
    }
  }
  cairo_surface_mark_dirty(out);
}
// The reference also contains a painted waveform and links. Continue the
// water through that narrow patch instead of ever showing replica controls.
cairo_surface_t* proof() {
  auto &source=print();
  constexpr int w=lens::width,h=lens::height;
  auto *sheet=cairo_image_surface_create(CAIRO_FORMAT_RGB24,w,h);
  auto *cr=cairo_create(sheet);
  cairo_scale(cr,double(w)/source.w,double(h)*684/(source.h*536));
  cairo_set_source_surface(cr,source.original,0,0);
  cairo_pattern_set_extend(cairo_get_source(cr),CAIRO_EXTEND_PAD);
  cairo_pattern_set_filter(cairo_get_source(cr),CAIRO_FILTER_BEST);
  cairo_paint(cr);cairo_destroy(cr);cairo_surface_flush(sheet);
  auto *pix=(unsigned*)cairo_image_surface_get_data(sheet);
  // Sample the identical headland and still water as the first moving
  // exposure. The full-resolution hatching of the sky and all the land
  // outside the printed breaker remain untouched.
  Texture lagoon;
  lagoon.w=W; lagoon.h=H; lagoon.p.resize(W*H);
  auto field=std::make_unique<unsigned[]>(W*H);
  memcpy(field.get(),restored,sizeof(restored));
  ocean::View coast{reinterpret_cast<unsigned char*>(field.get()),4*W};
  ocean::SeaState dawn(0);
  ocean::shelf(coast,dawn); ocean::surface(coast,dawn);
  for(int i=0;i<W*H;i++)lagoon.p[i]=(field[i]>>8)&255;
  for(int j=0;j<h;j++)for(int i=0;i<w;i++){
    float x=1440*(i+.5f)/w,y=536*(j+.5f)/h;
    unsigned v=pix[j*w+i];
    float d=.46f*source.sample(x*source.w/1440.f-.5f,y*source.h/684.f-.5f);
    // Replace the old painted controls with the same water continuing
    // across the bay. The engraved foam fades along its irregular contours,
    // including where the two rocky shores meet the page.
    float shoal=7*sn(.019f*x)+3*sn(.042f*x)+1.4f*sn(.095f*x);
    float wipe=E(447,531,y+shoal);
    float centre=E(445,536,x)*E(984,892,x)*E(364,399,y);
    float m=std::max(centre,wipe);
    float water=base.at(x+11*sn(y*.041f+.006f*x),378-.32f*(y-378)+1.25f*sn(.05f*x));
    float paper=231.5f+R(j*w+i)*2.1f+sn(x*.034f)*sn(y*.05f);
    float l=paper+E(477,371,y)*centre*.48f*(water-211);
    float cape=E(1077,1131,x)*E(112,172,y);
    float bay=E(816,1008,x)*E(305,337,y);
    float wet=std::max(cape,bay);
    float glass=lagoon.at(x-.5f,y-.5f)+R(j*w+i)*3.f;
    glass=ler(glass,paper,wipe);
    pix[j*w+i]=rgb(ler(ler(((v>>16)&255)+d,l+12,m),glass+14,wet),
                     ler(ler(((v>>8)&255)+d,l,m),glass,wet),
                     ler(ler((v&255)+d,l-19,m),glass-21,wet));
  }
  cairo_surface_mark_dirty(sheet);
  summit(sheet);
  // The foreground platform belongs to the very first exposure too.
  auto *bank=cairo_create(sheet);
  cairo_scale(bank,double(w)/W,double(h)/H);
  auto *stone=loadPNG("stone.png");
  terrace::draw(bank,stone,Grade(0));
  cairo_surface_destroy(stone);cairo_destroy(bank);cairo_surface_flush(sheet);
  return sheet;
}
// Start on the very same plate as the cover. As a result a first decoded
// frame can replace the still without the foreground rocks popping in.
inline double posterOpacity(double t){
  // The first frame is identical to the poster. The wet plate begins
  // moving on the very next frame, then eases out of the transition.
  double left=1-std::clamp(t/.92,0.,1.);
  return left*left;
}
void open(cairo_surface_t *out,double t){
  double opacity=posterOpacity(t);
  if(opacity<=0)return;
  static auto *sheet=proof();
  // Hand the two printed silhouettes to their animated counterparts
  // while their bodies still coincide. Let the rest of the sky develop
  // at its own speed. Blending the whole plate for .92 s duplicates them.
  constexpr int x0=1870,y0=0,nx=300,ny=318;
  auto *data=(unsigned*)cairo_image_surface_get_data(out);
  int pitch=cairo_image_surface_get_stride(out)/4;
  static unsigned live[ny][nx];
  for(int j=0;j<ny;++j)memcpy(live[j],data+(j+y0)*pitch+x0,nx*sizeof(unsigned));
  auto *cr=cairo_create(out);
  cairo_set_source_surface(cr,sheet,0,0);
  cairo_paint_with_alpha(cr,opacity);
  cairo_destroy(cr);cairo_surface_flush(out);
  if(t<=0)return;
  float takeover=E(0,.20,t);
  const auto *paper=(const unsigned*)cairo_image_surface_get_data(sheet);
  const int row=cairo_image_surface_get_stride(sheet)/4;
  for(int j=90;j<ny;j++)for(int i=0;i<nx;i++){
    float x=(x0+i+.5f)*W/lens::width,y=(y0+j+.5f)*H/lens::height;
    float a=takeover*flightInk(x,y);
    if(a<=0)continue;
    unsigned &dst=data[(j+y0)*pitch+x0+i],src=live[j][i];
    // Keep the same cloud exposure on both sides of the ink. Take
    // the paper grain from unoccupied sky one wing chord higher and
    // subtract its moving background before adding the new silhouette.
    unsigned base=paper[(j-62)*row+i+x0];
    auto channel=[&](int bit){
      float clear=0;
      for(int k=-4;k<=4;k++)clear+=(live[j-62+k][i]>>bit)&255;
      float ink=((src>>bit)&255)+opacity*(((base>>bit)&255)-clear/9);
      return ler((dst>>bit)&255,ink,a);
    };
    dst=rgb(channel(16),channel(8),channel(0));
  }
  cairo_surface_mark_dirty(out);
}
int poster(const char *file) {
  auto *sheet=proof();
  int error=cairo_surface_write_to_png(sheet,file);cairo_surface_destroy(sheet);
  return error;
}
}
