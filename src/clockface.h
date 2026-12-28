#pragma once
#include <stdint.h>

// Anchor both pairs at the separator. The classic GFX '1' has a blank
// column on each side. Exclude those bearings when spacing visible pixels.
template<class Display> void drawClock(Display& display,const char* time,uint16_t color){
 for(int side=0;side<2;side++){
  int edge=side?18:13;
  for(int n=0;n<2;n++){
   char digit=time[side?3+n:1-n];
   int bearing=digit=='1'?1:0;
   int width=5-2*bearing;
   int left=side?edge:edge-width+1;
   display.drawChar(left-bearing,0,digit,color,color,1);
   edge+=(side?1:-1)*(width+1);
  }
 }
 display.fillRect(15,1,2,2,color);
 display.fillRect(15,4,2,2,color);
}
