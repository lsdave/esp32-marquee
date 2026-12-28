#include "../src/clockface.h"
#include <cassert>
#include <cstdio>
// Run after PlatformIO has installed the GFX dependency.
#include "../.pio/libdeps/esp32dev/Adafruit GFX Library/src/glcdfont.c"
struct Matrix {
 uint8_t cols[32]={};
 void drawChar(int x,int y,char digit,int fg,int bg,int size){
  assert(y==0&&size==1&&fg==bg&&x>=0&&x+5<=32);
  for(int i=0;i<5;i++)cols[x+i]|=font[digit*5+i];
 }
 void fillRect(int x,int y,int w,int h,int color){
  for(int i=x;i<x+w;i++)for(int j=y;j<y+h;j++)
   if(color)cols[i]|=1<<j;else cols[i]&=~(1<<j);
 }
};
int main(){
 for(int minute=0;minute<1440;minute++){
  Matrix m;char t[6];snprintf(t,6,"%02d:%02d",minute/60,minute%60);
  drawClock(m,t,1);
  assert(m.cols[15]==54&&m.cols[16]==54);
  m.fillRect(15,0,2,8,0);
  int x=3+2*(t[0]=='1')+2*(t[1]=='1');
  for(int i=0;i<5;i++){
   if(i==2){assert(x==15&&!m.cols[15]&&!m.cols[16]&&!m.cols[17]);x=18;continue;}
   for(int j=0;j<5;j++){
    auto bits=font[t[i]*5+j];
    if(bits){assert(m.cols[x]==bits);x++;}
   }
   assert(!m.cols[x]);x++;
  }
 }
}
