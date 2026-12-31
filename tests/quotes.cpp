#include "../src/quotes.h"
#include <cassert>
#include <cstdlib>
static int day(int year,int month,int date){
 tm t={};t.tm_year=year-1900;t.tm_mon=month-1;t.tm_mday=date;t.tm_hour=12;t.tm_isdst=-1;
 return localDay(mktime(&t));
}
int main(){
 char line[64];
 formatQuote(line,sizeof line,"BTC",65000.49,true);assert(!strcmp(line,"BTC $65000"));
 formatQuote(line,sizeof line,"ETH",3000.50,true);assert(!strcmp(line,"ETH $3001"));
 formatQuote(line,sizeof line,"ETH",32.45,false);assert(!strcmp(line,"ETH $32.45"));
 formatQuote(line,sizeof line,"SOL",120.50,true);assert(!strcmp(line,"SOL $120.50"));
 formatQuote(line,sizeof line,"DOGE",0.125,true);assert(!strcmp(line,"DOGE $0.125000"));
 setenv("TZ","EST5EDT,M3.2.0,M11.1.0",1);tzset();
 assert(day(2025,1,1)==day(2024,12,31)+1);
 assert(day(2024,3,1)==day(2024,2,28)+2);
 assert(day(2025,3,9)==day(2025,3,8)+1);
 assert(day(2025,11,2)==day(2025,11,1)+1);
 DailyQuote h[10]={};
 const char* list[]={"BTC","ETH","","",""};
 int i=quoteSlot(h,list,"BTC");assert(i>=0);
 strcpy(h[i].symbol,"BTC");
 auto &q=h[i];
 assert(!q.observe(0,100)&&q.observe(1,100));
 assert(!q.observe(1,110)&&!q.color(1,110));
 assert(q.observe(2,101)&&q.color(2,101)==0x07e0);
 DailyQuote stored;
 memcpy(&stored,&q,sizeof q);
 assert(!stored.observe(2,97)&&stored.color(2,97)==0xf800);
 assert(!stored.color(2,100)&&!stored.color(3,97));
 assert(stored.observe(3,100)&&stored.color(3,100)==0xf800);
 assert(stored.observe(5,103)&&!stored.color(5,103));
 const char* reordered[]={"ETH","BTC","","",""};
 assert(quoteSlot(h,reordered,"BTC")==i);
 assert(quoteSlot(h,reordered,"ETH")!=i);
 assert(h[5+quoteSlot(h+5,list,"BTC")].day==0);
}
