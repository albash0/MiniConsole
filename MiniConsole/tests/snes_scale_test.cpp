#include "../src/emulation/SnesScale.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

constexpr int W = 180, H = 135, P = 512;
static uint16_t source[512*512], a[W*H], b[W*H];
static SnesApp::FrameScale<W,H> scale;
void baseline(int w, int h, bool flip) {
  for(int y=0;y<H;y++) {
    const auto *row=source+((flip?H-1-y:y)*h/H)*P;
    for(int x=0;x<W;x++) a[y*W+x]=row[(flip?W-1-x:x)*w/W];
  }
}
int main() {
  for(int i=0;i<512*512;i++) source[i]=(i*71237u)^(i>>3);
  for(int h:{224,239,448,478}) for(int w:{256,512}) for(bool f:{false,true}) {
    baseline(w,h,f);
    scale.copy(b,source,P,w,h,f);
    for(int i=0;i<W*H;i++) assert(a[i]==b[i]);
  }
  std::puts("SNES frame scale matches direct sampling in all tested sizes and both orientations.");
}
