#pragma once
#include "playback.h"
struct Motion {
 unsigned intro=0, delayMs=750, step=85, travel=0;
 char temperature[12]={};
 unsigned offset(unsigned age) const {
  if(age<=intro+delayMs)return 0;
  unsigned distance=(age-intro-delayMs)/step;
  return distance<travel?distance:travel;
 }
 void plan(Card &c,unsigned temp,unsigned pause,unsigned end,unsigned speed,unsigned fixed){
  intro=0;delayMs=pause;step=speed;travel=0;
  if(temp){
   char *space=strchr(c.text,' ');
   if(space && space-c.text<sizeof temperature && space[1]){
    size_t n=space-c.text;
    memcpy(temperature,c.text,n);temperature[n]=0;
    memmove(c.text,space+1,strlen(space+1)+1);
    intro=temp;
   }
  }
  int width=strlen(c.text)*6-1, room=c.icon==NONE?32:23;
  if(width>room)travel=width-room;
  c.duration=intro+(travel?delayMs+step*travel+(end?end:step):fixed);
 }
};
