#include "../src/dissolve.h"
#include "../src/playback.h"
#include <cassert>
int main(){
 Dissolve f;
 uint8_t pixels[768]={255,0};
 f.begin(500);assert(f.duration==0);
 f.mix(pixels,0);
 f.begin(500);
 Playback p;
 p.interrupt(makeCard("Live",BELL,1),200);
 assert(p.age(1200)==200&&!p.active);
 for(unsigned i=0;i<=500;i++){
  pixels[0]=0;pixels[1]=255;
  f.mix(pixels,i);
  assert(pixels[0]==255*(500-i)/500&&pixels[1]==255*i/500);
  assert(pixels[0]+pixels[1]<=255);
  assert(f.contentAge(i)==0);
 }
 assert(f.contentAge(501)==1);
 f.begin(0);pixels[0]=42;f.mix(pixels,0);assert(pixels[0]==42);
}
