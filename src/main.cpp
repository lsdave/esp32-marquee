#include "clockface.h"
#include <Arduino.h>
#include <Preferences.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <Adafruit_NeoMatrix.h>
#include "config.h"
#include "roots.h"
#include "playback.h"
#include "entrance.h"

Adafruit_NeoMatrix panel(32,8,PIN_LED,LAYOUT,NEO_GRB+NEO_KHZ800);
WiFiUDP udp;
Playback player;
constexpr int stocks=sizeof STOCKS/sizeof *STOCKS, feeds=1+stocks+sizeof COINS/sizeof *COINS;
#include "quotes.h"
struct FeedUpdate { int index; Card card; uint32_t at; int day; uint16_t color; };
DailyQuote history[10]={};
uint16_t tickerColor=0;
void quoteKey(int slot,char* key){snprintf(key,12,"quote%d",slot);}
void loadQuotes(){
 for(int i=0;i<10;i++){
  char key[12];quoteKey(i,key);
  if(prefs.getBytesLength(key)==sizeof(DailyQuote))
   prefs.getBytes(key,&history[i],sizeof(DailyQuote));
 }
}
void trackQuote(FeedUpdate& u,const char* symbol,double price){
 int base=u.index<=stocks?0:5;
 int slot=quoteSlot(history+base,base?COINS:STOCKS,symbol);
 if(slot<0||!u.day)return;
 auto &q=history[base+slot];
 if(strcmp(q.symbol,symbol)){
  q=DailyQuote{};
  snprintf(q.symbol,sizeof q.symbol,"%s",symbol);
 }
 if(q.observe(u.day,price)){
  char key[12];quoteKey(base+slot,key);
  if(prefs.putBytes(key,&q,sizeof q)!=sizeof q)Serial.println("Daily quote storage failed");
 }
 u.color=q.color(u.day,price);
}
QueueHandle_t mailbox;
FeedUpdate cache[feeds]={};
uint32_t period(int i){return 60000u*cfg[!i?"weather":i<=stocks?"market":"crypto"].as<unsigned>();}

bool fetch(int i){
 String url;
 const char* symbol="";
 if(!i) url=String("https://api.open-meteo.com/v1/forecast?latitude=")+LAT+"&longitude="+LON+"&current=temperature_2m,weather_code&temperature_unit="+(FAHRENHEIT?"fahrenheit":"celsius");
 else if(i<=stocks){
  symbol=STOCKS[i-1];
  url=String("https://finnhub.io/api/v1/quote?symbol=")+symbol;
 }else{
  symbol=COINS[i-stocks-1];
  url=String("https://api.coinbase.com/v2/prices/")+symbol+"-USD/spot";
 }
 WiFiClientSecure tls;
 tls.setCACert(roots);
 HTTPClient http;
 http.useHTTP10(true);
 http.setTimeout(6000);
 if(!http.begin(tls,url)) return false;
 if(i && i<=stocks)http.addHeader("X-Finnhub-Token",FINNHUB);
 int status=http.GET();
 Serial.printf("Feed %d HTTP %d\n",i,status);
 if(status!=200)return false;
 StaticJsonDocument<2048> doc;
 if(deserializeJson(doc,http.getStream()))return false;
 char line[100];
 double price=0;
 Icon icon;
 if(!i){
  JsonVariant cur=doc["current"];
  if(!cur["temperature_2m"].is<float>()||!cur["weather_code"].is<int>())return false;
  int w=cur["weather_code"];
  icon=w<2?SUN:w<50?CLOUD:RAIN;
  const char* desc=w<2?"Clear":w<4?"Cloudy":w<50?"Fog":w>=95?"Storm":(w>=71&&w<=77)||w==85||w==86?"Snow":"Rain";
  snprintf(line,sizeof line,"%.0f%c %s",cur["temperature_2m"].as<double>(),FAHRENHEIT?'F':'C',desc);
 }else{
  price=i<=stocks?doc["c"].as<double>():doc["data"]["amount"].as<double>();
  if(!isfinite(price)||price<=0)return false;
  snprintf(line,sizeof line,"%s $%.*f",symbol,price<1?6:2,price);
  icon=i<=stocks?CHART:tokenIcon(symbol);
 }
 FeedUpdate u={i,makeCard(line,icon),millis(),localDay(time(nullptr)),0};
 if(i)trackQuote(u,symbol,price);
 return xQueueSend(mailbox,&u,0)==pdTRUE;
}
void pollFeeds(void*){
 uint32_t last[feeds]={};
 bool attempted[feeds]={};
 while(true){
  for(int i=0;i<feeds;i++){
   if(i && i<=stocks && (!*FINNHUB||!*STOCKS[i-1]))continue;
   if(i>stocks && !*COINS[i-stocks-1])continue;
   if(!strstr(str("order"),!i?"weather":i<=stocks?"stocks":"crypto"))continue;
   if(!WiFi.isConnected()||time(nullptr)<1700000000)break;
   if(attempted[i] && millis()-last[i]<period(i))continue;
   if(!fetch(i))Serial.printf("Feed %d unavailable\n",i);
   attempted[i]=true; last[i]=millis();
   vTaskDelay(pdMS_TO_TICKS(1200));
  }
  vTaskDelay(pdMS_TO_TICKS(1000));
 }
}

#include "messages.h"
Message messages[slots]={};
const Message* custom=nullptr;
int sequence[24],countCards=0;
#include "timing.h"
Motion motion;
const char* shown="Starting";
const char* item="Waiting";
bool clockCard=false;
unsigned secondsMs(const char*k){return unsigned(cfg[k].as<double>()*1000+0.5);}
void scheduleItem(int pos){
 item=pos==0?"Welcome":pos==1?"Clock":pos==2?"Smile":pos==3?"Conditions":pos<9?"Stock":"Crypto";
 const char* prefix=pos==0?"welcome":pos==1?"clock":pos==2?"smile":pos==3?"weather":pos<9?"stocks":"crypto";
 char key[32];
 auto field=[&](const char* suffix){snprintf(key,sizeof key,"%s%s",prefix,suffix);return key;};
 unsigned fixed=secondsMs(field("Hold"));
 unsigned step=cfg[field("Step")].as<unsigned>();
 unsigned pause=secondsMs(field("Start"));
 unsigned end=secondsMs(field("End"));
 motion.plan(player.base,pos==3?secondsMs("tempHold"):0,pause,end,step?step:scrollMs,fixed?fixed:holdMs);
}
void nextCard(uint32_t now){
 clockCard=false;custom=nullptr;tickerColor=0;
 static int cursor=0;
 for(int j=0;j<countCards;j++){
  int pos=sequence[cursor++%countCards];
  if(pos>=14){
   custom=&messages[pos-14];
   custom->start(player.base,motion);
   item="Message";player.start=now;return;
  }
  if(!pos)player.base=makeCard(str("welcome"),Icon(cfg["icon"].as<int>()));
  else if(pos==1){
   time_t utc=time(nullptr);
   if(utc<1700000000)continue;
   tm local; localtime_r(&utc,&local);
   char t[8]; strftime(t,sizeof t,"%H:%M",&local);
   player.base=makeCard(t,NONE);
   clockCard=true;
  }else if(pos==2)player.base=makeCard("Hi!",FACE);
  else{
   FeedUpdate &u=cache[pos-3];
   if(!u.card.duration)continue;
   if(now-u.at>3*period(u.index)){u.card.duration=0;continue;}
   player.base=u.card;
   if(u.index&&u.day==localDay(time(nullptr)))tickerColor=u.color;
  }
  scheduleItem(pos);player.start=now;return;
 }
 motion=Motion{};item="Waiting";player.base=makeCard("Waiting",CLOUD);player.start=now;
}
const uint8_t sprites[][8]={
 {0,102,255,255,126,60,24,0},
 {8,66,60,189,60,60,66,16},
 {0,0,56,124,254,255,126,0},
 {24,60,126,255,126,0,68,17},
 {0,15,7,15,25,48,96,192},
 {60,66,153,165,165,153,66,60},
 {24,60,60,60,126,255,0,24},
 {60,126,219,255,189,195,126,60},
 {0}, // NONE
 {0x28,0x7c,0x22,0x3c,0x22,0x22,0x7c,0x28},
 {0x18,0x3c,0x7e,0xff,0x3c,0xc3,0x66,0x18}
};
#include "power.h"
#include "dissolve.h"
Dissolve fade;
unsigned scrollInset=0;
Power powerState={};
unsigned frameRate=0;
void render(uint32_t now){
 static unsigned frames=0;
 static uint32_t since=0;
 if(now-since>=1000){frameRate=frames*1000/(now-since);frames=0;since=now;}
 frames++;
 uint32_t elapsed=player.age(now);
 if(!player.active && elapsed>=player.base.duration+fade.duration){
  nextCard(now);
  fade.begin(secondsMs("fade"));
  scrollInset=0;
  if(custom&&custom->scroll&&secondsMs("fade")){
   // Keep the first and last two characters visible at the transition.
   scrollInset=strlen(custom->text)>1?12:6;
   motion.travel-=2*scrollInset;
   player.base.duration=(motion.travel+1)*motion.step;
  }
  elapsed=0;
 }
 uint32_t age=player.active?elapsed:fade.contentAge(elapsed);
 bool fading=!player.active&&elapsed<fade.duration;
 Card &c=player.active?player.alert:player.base;
 bool hideColon=false;
 if(clockCard && !player.active){
  timeval tv; gettimeofday(&tv,nullptr);
  time_t utc=tv.tv_sec;
  tm local; localtime_r(&utc,&local);
  strftime(c.text,sizeof c.text,"%H:%M",&local);
  hideColon=tv.tv_usec>=500000;
 }
 bool temperature=!player.active && age<motion.intro;
 const char* text=temperature?motion.temperature:c.text;
 const Message* msg=player.active?nullptr:custom;
 char segment[6];
 if(msg&&!msg->scroll){msg->pageAt(segment,age);text=segment;}
 int left=(c.icon==NONE||(temperature&&strlen(text)>4))?0:9, width=strlen(text)*6;
 int x=(32+left-width+1)/2;
 if(msg&&msg->scroll)x=32-int(scrollInset)-int(motion.offset(age));
 else if(!player.active && !temperature && motion.travel)x=left-int(motion.offset(age));
 else if(player.active && width>32-left)x=left-int(age>750?(age-750)/scrollMs:0);
 panel.fillScreen(0);
 panel.setCursor(x,0);
 panel.setTextColor(player.active?ink("alert"):(tickerColor?tickerColor:ink("color")));
 if(clockCard && !player.active)drawClock(panel,text,ink("color"));
 else panel.print(text);
 uint8_t* bytes=panel.getPixels();
 if(left){
  panel.fillRect(0,0,9,8,0);
  int mode=msg&&msg->animated!=1?msg->animated:cfg["entrance"].as<int>();
  Entrance entrance(c.icon,player.active?age:elapsed,mode);
  auto dot=[&](int x,int y,uint16_t color){
   if(entrance.place(x,y))panel.drawPixel(x,y,color);
  };
  bool phase=entrance.phase;
  if(msg&&msg->icon==9){
   if(!phase)for(int i=0;i<64;i++)dot(i%8,i/8,msg->art[i]);
  }else{
  const uint16_t colors[]={0xf80d,0xff60,0xaffe,0x45ff,0x47ec,0xfd80,0xffe0,0x67ff,0,0xfd00,0x8cff};
  for(int y=0;y<8;y++){
   uint8_t row=sprites[c.icon][y];
   if(phase)switch(c.icon){
    case FACE:if(y==2)row=251;break;
    case RAIN:if(y>=6)row=y==6?17:68;break;
    case COIN:row=y==0||y==7?24:36;break;
    case SUN:if(y==0||y==7)row=36;break;
    case CHART:if(y<3)row=0;break;
    case BELL:if(y==7)row=12;break;
    default:break;
   }
   for(int j=0;j<8;j++)if(row&(128>>j))
    dot(j,y-(phase&&(c.icon==HEART||c.icon==CLOUD)),colors[c.icon]);
  }
 }
 }
 powerState=applyLimit(bytes,256,cfg["brightness"].as<unsigned>(),cfg["full"].as<unsigned>(),cfg["budget"].as<unsigned>());
 // Mask after limiting to keep the digits at constant brightness.
 if(hideColon)panel.fillRect(15,0,2,8,0);
 if(!player.active){
  unsigned sum=fade.mix(bytes,elapsed);
  if(fading)powerState.ma=256+(sum*cfg["full"].as<unsigned>()+764)/765;
 }
 shown=fading?"Dissolve":player.active?"Interrupt":temperature?"Temperature":item;
 panel.show();
}
#include "web.h"
void setup(){
 Serial.begin(115200);
 configure();
 loadQuotes();
 panel.begin();panel.setRemapFunction(mapLED);panel.setBrightness(255);panel.setTextWrap(false);
 mailbox=xQueueCreate(feeds,sizeof(FeedUpdate));
 configTzTime(str("zone"),"pool.ntp.org","time.google.com");
 if(mailbox)xTaskCreate(pollFeeds,"feeds",16384,nullptr,1,nullptr);
}
void loop(){
 service();
 static bool listening=false;
 static uint32_t frame=0,retry=0;
 if(WiFi.isConnected()){
  if(!listening){
   listening=udp.begin(PORT);
   Serial.println(WiFi.localIP());
  }
  int size=udp.parsePacket();
  if(size>0){
   char buf[200];
   int n=udp.read(buf,sizeof buf-1);
   udp.flush();
   if(n==size && !memchr(buf,0,n)){
    buf[n]=0;
    player.receive(buf,controlKey.c_str(),millis());
   }
  }
 }else{
  if(listening){udp.stop();listening=false;}
  if(!ap && millis()-retry>20000){retry=millis();WiFi.reconnect();}
 }
 FeedUpdate u;
 while(mailbox && xQueueReceive(mailbox,&u,0))cache[u.index]=u;
 uint32_t now=millis();
 if(now-frame>=16){frame=now-frame>=32?now:frame+16;render(now);}
 delay(1);
}
