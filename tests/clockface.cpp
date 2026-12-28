#include "../src/clockface.h"
#include <cassert>
#include <cstdio>
struct Matrix {
 bool pixels[8][32]={};
 void drawPixel(int x,int y,int){assert(x>=5&&x<27&&y>=0&&y<7);pixels[y][x]=true;}
 void fillRect(int x,int y,int w,int h,int color){
  for(int i=x;i<x+w;i++)for(int j=y;j<y+h;j++)pixels[j][i]=color;
 }
};
int main(){
 for(int minute=0;minute<1440;minute++){
  Matrix m;char t[6];snprintf(t,6,"%02d:%02d",minute/60,minute%60);
  drawClock(m,t,1);
  int before=0,after=0;
  for(auto &row:m.pixels){
   assert(!row[9]&&!row[14]&&!row[17]&&!row[22]);
   for(bool lit:row)before+=lit;
  }
  m.fillRect(15,0,2,8,0);
  for(auto &row:m.pixels)for(bool lit:row)after+=lit;
  assert(before-after==8);
 }
}
