#pragma once
#include <stdint.h>
// Four 4x7 numerals, a one-column gap and a centered 2x2-dot separator.
constexpr uint8_t clockDigits[10][7]={
 {6,9,9,9,9,9,6},{2,6,2,2,2,2,7},{6,9,1,2,4,8,15},
 {14,1,1,6,1,1,14},{2,6,10,10,15,2,2},{15,8,8,14,1,1,14},
 {6,8,8,14,9,9,6},{15,1,2,2,4,4,4},{6,9,9,6,9,9,6},{6,9,9,7,1,1,6}
};
template<class Display> void drawClock(Display& display,const char* time,uint16_t color){
 for(int i=0;i<5;i++){
  if(i==2)continue;
  int digit=time[i]-'0';
  if(digit<0||digit>9)continue;
  int left=5+5*i-(i>2?2:0);
  for(int y=0;y<7;y++)for(int x=0;x<4;x++)
   if(clockDigits[digit][y]&(8>>x))display.drawPixel(left+x,y,color);
 }
 display.fillRect(15,1,2,2,color);
 display.fillRect(15,4,2,2,color);
}
