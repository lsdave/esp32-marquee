#pragma once
#include <stdint.h>
#include <string.h>
#include <stdio.h>
static unsigned scrollMs=55, holdMs=5000, defaultSeconds=0;
enum Icon { HEART, SUN, CLOUD, RAIN, CHART, COIN, BELL, FACE, NONE, BITCOIN, ETHER };
struct Card {
 char text[121];
 Icon icon;
 uint32_t duration;
};
inline Card makeCard(const char* s, Icon icon, unsigned seconds=0){
 Card c={};
 snprintf(c.text,sizeof c.text,"%s",s);
 c.icon=icon;
 int width=strlen(c.text)*6;
 int room=icon==NONE?32:23;
 c.duration=seconds?seconds*1000u:width<=room?holdMs:1500u+scrollMs*width;
 return c;
}
struct Playback {
 Card base={},alert={};
 uint32_t start=0, overrideStart=0;
 bool active=false;
 void cancel(uint32_t now){
  if(active) start+=now-overrideStart;
  active=false;
 }
 void interrupt(Card c,uint32_t now){
  cancel(now);
  alert=c; overrideStart=now; active=true;
 }
 uint32_t age(uint32_t now){
  if(active && now-overrideStart>=alert.duration) cancel(now);
  return now-(active?overrideStart:start);
 }
 bool receive(char* packet,const char* key,uint32_t now){
  size_t n=strlen(key);
  if(!n || !strcmp(key,"CHANGE_ME") || strncmp(packet,key,n) || packet[n]!=' ') return false;
  char* p=packet+n+1;
  if(!strcmp(p,"CLEAR")){cancel(now);return true;}
  unsigned sec=0;
  if(*p<'0'||*p>'9')return false;
  while(*p>='0'&&*p<='9'){
   sec=sec*10+(*p++-'0');
   if(sec>300)return false;
  }
  if(*p++!=' '||!*p||strlen(p)>120)return false;
  for(char* q=p;*q;q++)if(*q<32||*q>126)return false;
  interrupt(makeCard(p,BELL,sec?sec:defaultSeconds),now);
  return true;
 }
};
