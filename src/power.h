#pragma once
#include <stdint.h>
struct Power {
 unsigned ma,scale;
 bool limited;
};
// GRB byte order doesn't affect the sum. Reserve 1 mA per controller.
inline Power applyLimit(uint8_t* pixels,unsigned count,unsigned brightness,unsigned full,unsigned budget){
 const unsigned idle=count, span=3*255;
 unsigned sum=0;
 for(unsigned i=0;i<count*3;i++)sum+=pixels[i];
 unsigned scale=brightness;
 if(sum && budget){
  unsigned available=budget>idle?budget-idle:0;
  uint64_t maxScale=uint64_t(available)*span*255/(sum*full);
  if(maxScale<scale)scale=maxScale;
 }
 unsigned output=0;
 for(unsigned i=0;i<count*3;i++){
  pixels[i]=pixels[i]*scale/255;
  output+=pixels[i];
 }
 return {idle+(output*full+span-1)/span,scale,scale<brightness};
}
