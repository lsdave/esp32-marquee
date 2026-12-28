#pragma once
#include <Preferences.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Update.h>
#include "ui.h"
constexpr int PIN_LED=2,LAYOUT=0;
Preferences prefs;
WebServer web(80);
DynamicJsonDocument cfg(6144);
const char defaults[]=R"({
"ssid":"","pass":"","admin":"","key":"","port":4210,"seconds":0,
"ip":"","gateway":"","mask":"255.255.255.0","dns":"1.1.1.1",
"zone":"EST5EDT,M3.2.0,M11.1.0","lat":40.7128,"lon":-74.006,"unit":"F",
"token":"","stocks":"AAPL,MSFT","coins":"BTC,ETH","weather":10,"market":5,"crypto":2,
"welcome":"Welcome!","icon":0,"order":"welcome,clock,smile,weather,stocks,crypto",
"fade":0.5,"tempHold": 3, "clockHold": 0, "smileHold": 0, "welcomeHold": 0, "weatherHold": 3, "welcomeStart": 0.75, "welcomeEnd": 1, "welcomeStep": 0, "weatherStart": 0.75, "weatherEnd": 1, "weatherStep": 0, "stocksStart": 0.75, "stocksEnd": 1, "stocksStep": 0, "cryptoStart": 0.75, "cryptoEnd": 1, "cryptoStep": 0,
"entrance":2,"bank":0,"hold":5,"speed":85,"budget":300,"powerVersion":1,"full":60,"brightness":25,"layout":12,"color":"#ffffff","alert":"#ffdf00"
})";
const char* str(const char* k){return cfg[k].as<const char*>();}
String symbols[10],controlKey;
const char *STOCKS[5],*COINS[5];
#define FINNHUB str("token")
#define PORT cfg["port"].as<int>()
#define FAHRENHEIT (str("unit")[0]=='F')
#define LAT String(cfg["lat"].as<double>(),6)
#define LON String(cfg["lon"].as<double>(),6)
uint16_t mapLED(uint16_t x,uint16_t y){
 int l=cfg["layout"].as<int>();
 if(l&1)x=31-x;
 if(l&2)y=7-y;
 int a=l&4?x:y,b=l&4?y:x,n=l&4?8:32;
 return a*n+((l&8)&&(a%2)?n-1-b:b);
}
uint16_t ink(const char* k){
 unsigned long c=strtoul(str(k)+1,nullptr,16);
 return ((c>>8)&0xf800)|((c>>5)&0x7e0)|((c>>3)&31);
}

const char* const timingKeys[]={"fade","tempHold","clockHold","smileHold","welcomeHold","weatherHold","welcomeStart","welcomeEnd","welcomeStep","weatherStart","weatherEnd","weatherStep","stocksStart","stocksEnd","stocksStep","cryptoStart","cryptoEnd","cryptoStep"};
