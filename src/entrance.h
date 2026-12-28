#pragma once
#include "playback.h"
inline Icon tokenIcon(const char* symbol){
 return !strcmp(symbol,"BTC")?BITCOIN:!strcmp(symbol,"ETH")?ETHER:COIN;
}
struct Entrance {
 int dx=0,dy=0;
 bool phase=false;
 Entrance(Icon icon,unsigned age,int mode){
  if(icon==BITCOIN||icon==ETHER||icon==NONE)return;
  phase=(mode==1||mode==6)&&((age/320)%2);
  int shift=age>=336?0:7-int(age/48);
  if(mode==2)dx=-shift;
  if(mode==3)dy=-shift;
  if(mode==4)dy=shift;
  if(mode==5)dx=shift;
 }
 bool place(int& x,int& y)const{
  x+=dx;y+=dy;
  return x>=0 && x<8 && y>=0 && y<8;
 }
};
