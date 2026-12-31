#pragma once
#include <time.h>
#include <stdint.h>
#include <string.h>

// Gregorian calendar day number independent of 23/25-hour DST days.
inline int localDay(time_t timestamp){
 tm local={};
 if(timestamp<1700000000 || !localtime_r(&timestamp,&local))return 0;
 int y=local.tm_year+1899;
 return 365*y+y/4-y/100+y/400+local.tm_yday+1;
}
struct DailyQuote {
 double first,previous;
 int day;
 char symbol[121];
 bool observe(int today,double price){
  if(today<=day || !(price>0))return false;
  previous=day==today-1?first:0;
  first=price;day=today;
  return true;
 }
 uint16_t color(int today,double price)const{
  if(day!=today||previous<=0||price==previous)return 0;
  return price>previous?0x07e0:0xf800;
 }
};
// Stocks and crypto each have five slots. Reuse retired symbols first.
inline int quoteSlot(DailyQuote* history,const char* const* symbols,const char* symbol){
 int freeSlot=-1;
 for(int i=0;i<5;i++){
  if(!strcmp(history[i].symbol,symbol))return i;
  bool used=false;
  for(int j=0;j<5;j++)if(*history[i].symbol&&!strcmp(history[i].symbol,symbols[j]))used=true;
  if(!used)freeSlot=i;
 }
 return freeSlot;
}

#include <stdio.h>
#include <math.h>
inline void formatQuote(char* line,size_t size,const char* symbol,double price,bool crypto){
 bool whole=crypto&&(!strcmp(symbol,"BTC")||!strcmp(symbol,"ETH"));
 if(whole)snprintf(line,size,"%s $%.0f",symbol,round(price));
 else snprintf(line,size,"%s $%.*f",symbol,price<1?6:2,price);
}
