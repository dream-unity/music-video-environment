#pragma once
#include <cairo.h>
#include <bits/stdc++.h>
struct Pt {double x,y;};
inline cairo_surface_t *loadPNG(const char* name) {
 auto *s=cairo_image_surface_create_from_png(name);
 if(cairo_surface_status(s)) { fprintf(stderr,"missing asset %s\n",name); abort(); }
 return s;
}
