#pragma once
#include "timing.h"
constexpr unsigned slots=8;
struct Message {
 char text[121];
 uint8_t icon,animated,scroll,seconds;
 uint16_t speed,art[64];
 unsigned pageSize()const{return icon==NONE?5:4;}
 unsigned pages()const{return (strlen(text)+pageSize()-1)/pageSize();}
 void start(Card& c,Motion& m)const{
  c=makeCard(text,icon==9?HEART:Icon(icon));
  m=Motion{};
  if(scroll){
   m.step=speed?speed:scrollMs;
   m.delayMs=0;
   m.travel=(icon==NONE?32:23)+strlen(text)*6;
   c.duration=m.travel*m.step;
  }else c.duration=pages()*seconds*1000u;
 }
 void pageAt(char* out,unsigned age)const{
  unsigned offset=age/(seconds*1000u)*pageSize();
  snprintf(out,pageSize()+1,"%s",text+(offset<strlen(text)?offset:0));
 }
};
