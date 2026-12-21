#pragma once
#include "common.hpp"
namespace days {
// A shared accelerated solar cycle for sky, terrain and character. Each
// sunrise sweeps in from the east. Light fades before the bearing resets.
struct Sun{
 double altitude,azimuth,life,hour,sx,sy,height,warm,wind;
 explicit Sun(double t){
  double th=.612*t+.52*sin(.153*t)+.27*sin(.41*t)-.42;
  hour=th;
  double y=sin(th);
  altitude=.5+.5*y;
  auto ease=[](double v){v=std::clamp(v,0.,1.); return v*v*(3.-2.*v);};
  azimuth=cos(th);
  life=ease((y+.19)*2.32);
  sx=740+613*azimuth;sy=177-144*y;
  height=.32+.67*altitude;
  warm=life*(1.-.87*altitude);
  wind=sin(t*2.34+.33*sin(.75*t))+.48*sin(1.65*t+.33*th);
 }
};
}
