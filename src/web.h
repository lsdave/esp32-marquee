#include "version.h"
#include <mbedtls/sha256.h>
bool ap=false,mdns=false,uploaded=false;
uint32_t rebootAt=0;
String randomKey(){
 char b[25];
 snprintf(b,sizeof b,"%08x%08x%08x",esp_random(),esp_random(),esp_random());
 return String(b);
}
bool authorized(){
 if(!web.authenticate("admin",str("admin"))){web.requestAuthentication();return false;}
 web.sendHeader("Cache-Control","no-store");
 web.sendHeader("X-Frame-Options","DENY");
 if(web.method()==HTTP_POST && web.header("X-Marquee")!="1"){web.send(403);return false;}
 return true;
}
void reply(String s,int code=200){web.send(code,"text/plain",s);}
bool save(JsonDocument &d){
 String data;
 serializeJson(d,data);
 return !d.overflowed() && prefs.putString("dashboard",data)==data.length();
}
bool asciiText(const char* s,int max){
 if(!s||!*s||strlen(s)>max)return false;
 while(*s){if(*s<32||*s>126)return false;s++;}
 return true;
}
#include "library.h"
bool valid(JsonDocument& d){
 for(JsonPair p:cfg.as<JsonObject>()){
  auto v=d[p.key()];
  if(p.value().is<const char*>()){
   if(!v.is<const char*>()||strlen(v.as<const char*>())>120)return false;
  }else if(!v.is<double>()||!isfinite(v.as<double>()))return false;
 }
 auto in=[&](const char* k,int a,int b){return d[k].is<int>()&&d[k]>=a&&d[k]<=b;};
 for(auto k:timingKeys){
  double v=d[k].as<double>();
  if(!strcmp(k,"fade")&&v>5)return false;
  if(strstr(k,"Step")){if(v!=0&&!in(k,20,300))return false;}
  else if(v<0||v>120||(v>0&&v<0.05))return false;
 }
 if(!in("entrance",0,5)||!in("budget",300,20000)||!in("full",10,80))return false;
 if(!in("port",1024,65535)||!in("seconds",0,300)||!in("speed",20,300)||!in("hold",1,60)||!in("brightness",1,255)||!in("icon",0,8)||!in("layout",0,15))return false;
 for(auto k:{"weather","market","crypto"})if(!in(k,1,1440))return false;
 if(fabs(d["lat"].as<double>())>90||fabs(d["lon"].as<double>())>180)return false;
 auto get=[&](const char*k){return d[k].as<const char*>();};
 if(strlen(get("ssid"))>32||strlen(get("pass"))>63||strlen(get("admin"))<12||!asciiText(get("admin"),48)||!asciiText(get("welcome"),120)||!asciiText(get("zone"),64))return false;
 if(*get("token")&&!asciiText(get("token"),96))return false;
 if(!asciiText(get("key"),48)||strlen(get("key"))<12||strchr(get("key"),' '))return false;
 for(auto k:{"color","alert"})if(strlen(get(k))!=7||get(k)[0]!='#'||strspn(get(k)+1,"0123456789abcdefABCDEF")!=6)return false;
 for(auto k:{"stocks","coins"}){
  const char*s=get(k);
  int n=1;
  for(;*s;s++)if(*s==','){if(++n>5)return false;}else if(!isalnum(*s)&&*s!='.'&&*s!='-')return false;
 }
 IPAddress ip;
 if(*get("ip"))for(auto k:{"ip","mask","gateway","dns"})if(!ip.fromString(get(k)))return false;
 return !d.overflowed();
}
void routes(){
 const char* headers[]={"X-Marquee","X-Firmware-SHA256"};
 web.collectHeaders(headers,2);
 web.on("/",HTTP_GET,[]{if(authorized())web.send_P(200,"text/html; charset=utf-8",page);});
 web.on("/config",HTTP_GET,[]{
  if(!authorized())return;
  DynamicJsonDocument d(12288);d.set(cfg);exportMessages(d);
  for(auto k:{"key","pass","admin","token"})d.remove(k);
  d["build"]=MARQUEE_BUILD;d["hasToken"]=*FINNHUB!=0;
  String s;serializeJson(d,s);reply(s);
 });
 web.on("/timing",HTTP_POST,[]{
  if(!authorized())return;
  DynamicJsonDocument d(6144),input(3072);d.set(cfg);
  if(deserializeJson(input,web.arg("plain")))return reply("Invalid timing",400);
  for(auto k:timingKeys)if(input.containsKey(k))d[k]=input[k];
  d["key"]=controlKey;
  if(!valid(d))return reply("Check timing values",400);
  if(!save(d))return reply("Storage full",500);
  for(auto k:timingKeys){if(strstr(k,"Step"))cfg[k]=d[k].as<int>();else cfg[k]=d[k].as<double>();}
  reply("Timing saved. Applies when each item starts.");
 });
 web.on("/save",HTTP_POST,[]{
  if(!authorized())return;
  DynamicJsonDocument d(6144),input(12288);d.set(cfg);
  if(deserializeJson(input,web.arg("plain")))return reply("Invalid JSON",400);
  for(JsonPair p:input.as<JsonObject>()){
   const char*k=p.key().c_str();
   if(cfg.containsKey(k)&&strcmp(k,"key")&&strcmp(k,"bank"))d[k]=p.value();
  }
  d["key"]=controlKey;
  if(!valid(d))return reply("Check settings, symbols and field lengths",400);
  if(input.containsKey("messages")&&!storeMessages(d,input["messages"].as<JsonArray>()))return reply("Invalid message or insufficient storage",400);
  if(!save(d))return reply("Storage full",500);
  reply("Saved. Reconnecting in 10 seconds.");rebootAt=millis()+500;
 });
 web.on("/key",HTTP_POST,[]{
  if(!authorized())return;
  if(web.arg("plain")=="rotate"){
   DynamicJsonDocument d(6144);d.set(cfg);
   String key=randomKey();d["key"]=key;
   if(!save(d))return reply("Unable to save",500);
   controlKey=key;
  }
  reply(controlKey);
 });
 web.on("/message",HTTP_POST,[]{
  if(!authorized())return;
  DynamicJsonDocument d(1024);
  if(deserializeJson(d,web.arg("plain")))return reply("Bad request",400);
  if(d["clear"]==true){player.cancel(millis());return reply("Playlist resumed");}
  const char*t=d["text"]|"";
  int i=d["icon"]|-1,s=d["seconds"]|-1;
  if(!asciiText(t,120)||i<0||i>8||s<0||s>300)return reply("Use 1–120 printable ASCII characters",400);
  player.interrupt(makeCard(t,Icon(i),s),millis());reply("Message sent");
 });
 web.on("/live",HTTP_GET,[]{
  if(!authorized())return;
  // One character per output pixel. Allow all 64 painted colors plus text and background.
  uint32_t colors[66]={};bool raw=false;
  char pixels[257];unsigned count=1;
  for(int y=0;y<8;y++)for(int x=0;x<32;x++){
   uint32_t color=panel.getPixelColor(mapLED(x,y))&0xffffff;
   unsigned j=0;while(j<count && colors[j]!=color)j++;
   if(j==count && count<66)colors[count++]=color;
   if(j>=66)raw=true;
   pixels[y*32+x]="0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ-_.~"[j%66];
  }
  pixels[256]=0;
  String s;s.reserve(740);
  s=(ap?WiFi.softAPIP():WiFi.localIP()).toString()+" "+shown+" ";
  if(raw){
   s+="!";
   for(int y=0;y<8;y++)for(int x=0;x<32;x++){
    char hex[7];snprintf(hex,7,"%06x",unsigned(panel.getPixelColor(mapLED(x,y))&0xffffff));s+=hex;
   }
  }else{
  s+=pixels;
  s+=":";
  for(unsigned i=0;i<count;i++){char hex[7];snprintf(hex,sizeof hex,"%06x",unsigned(colors[i]));s+=hex;}
  }
  s+=" "+String(powerState.ma)+" "+String(powerState.scale)+" "+String(powerState.limited?1:0)+" "+String(frameRate)+" "+String(cfg["budget"].as<int>());
  reply(s);
 });
 web.on("/update",HTTP_POST,[]{
  if(!authorized())return;
  if(!uploaded)return reply("Update failed or checksum mismatch. Retry later or use the application binary.",400);
  reply("Firmware installed. Restarting.");rebootAt=millis()+800;
 },[]{
  if(!web.authenticate("admin",str("admin"))||web.header("X-Marquee")!="1")return;
  HTTPUpload &u=web.upload();
  static mbedtls_sha256_context hash;
  static bool writing=false;
  static String expected;
  if(u.status==UPLOAD_FILE_START){
   uploaded=false;
   if(writing){Update.abort();mbedtls_sha256_free(&hash);}
   expected=web.header("X-Firmware-SHA256");
   writing=Update.begin(UPDATE_SIZE_UNKNOWN);
   if(writing){
    mbedtls_sha256_init(&hash);
    if(mbedtls_sha256_starts_ret(&hash,0)!=0){
     Update.abort();mbedtls_sha256_free(&hash);writing=false;
    }
   }
  }else if(writing){
   if(u.status==UPLOAD_FILE_WRITE){
    if(mbedtls_sha256_update_ret(&hash,u.buf,u.currentSize)==0 &&
       Update.write(u.buf,u.currentSize)==u.currentSize)return;
   }else if(u.status==UPLOAD_FILE_END){
    uint8_t digest[32];char hex[65];
    if(mbedtls_sha256_finish_ret(&hash,digest)==0){
     for(int i=0;i<32;i++)snprintf(hex+2*i,3,"%02x",digest[i]);
     if(!expected.length()||expected==hex)uploaded=Update.end(true);
    }
   }
   if(!uploaded)Update.abort();
   mbedtls_sha256_free(&hash);writing=false;
  }
 });
 web.begin();
}
void configure(){
 WiFi.persistent(false);WiFi.mode(WIFI_STA);
 prefs.begin("marquee",false);
 deserializeJson(cfg,defaults);
 DynamicJsonDocument saved(6144);
 deserializeJson(saved,prefs.getString("dashboard",prefs.getString("settings","{}")));
 for(JsonPair p:saved.as<JsonObject>())if(cfg.containsKey(p.key()))cfg[p.key()]=p.value();
 if(!*str("key"))cfg["key"]=randomKey();
 if(!*str("admin"))cfg["admin"]=randomKey().substring(0,16);
 bool migrate=!saved.containsKey("powerVersion");
 if(migrate){
  if(cfg["brightness"].as<int>()>25)cfg["brightness"]=25;
  cfg["budget"]=300;
 }
 if(migrate||!saved.containsKey("admin"))save(cfg);
 controlKey=str("key");
 Serial.printf("\nMarquee admin password: %s\n",str("admin"));
 scrollMs=cfg["speed"];holdMs=1000*cfg["hold"].as<int>();defaultSeconds=cfg["seconds"];
 for(int i=0;i<2;i++){
  String list=str(i?"coins":"stocks");
  for(int j=0;j<5;j++){
   int pos=list.indexOf(',');
   String &sym=symbols[i*5+j];
   sym=pos<0?list:list.substring(0,pos);
   (i?COINS:STOCKS)[j]=sym.c_str();
   list=pos<0?"":list.substring(pos+1);
  }
 }
 loadMessages();
 String order=String(str("order"))+",";
 while(order.length()&&countCards<24){
  int end=order.indexOf(',');
  String name=order.substring(0,end);order.remove(0,end+1);
  if(name.length()==2&&name[0]=='m'&&name[1]>='0'&&name[1]<='7'){
   int idx=name[1]-'0';
   if(messages[idx].text[0])sequence[countCards++]=14+idx;
  }
  const char* names[]={"welcome","clock","smile","weather","stocks","crypto"};
  for(int i=0;i<6;i++)if(name==names[i]){
   for(int j=0;j<(i<4?1:5)&&countCards<24;j++)sequence[countCards++]=(i==5?9:i)+j;
  }
 }
 if(*str("ip")){
  IPAddress ip,gw,mask,dns;
  ip.fromString(str("ip"));gw.fromString(str("gateway"));mask.fromString(str("mask"));dns.fromString(str("dns"));
  WiFi.config(ip,gw,mask,dns);
 }
 if(*str("ssid"))WiFi.begin(str("ssid"),str("pass"));
 routes();
}
void service(){
 static uint32_t lastOnline=0;
 if(WiFi.isConnected()){
  lastOnline=millis();
  if(ap){WiFi.softAPdisconnect(true);ap=false;}
  if(!mdns){mdns=MDNS.begin("marquee");if(mdns)MDNS.addService("http","tcp",80);}
 }else if(!ap&&(!*str("ssid")||millis()-lastOnline>25000)){
  WiFi.mode(WIFI_AP_STA);
  ap=WiFi.softAP("Marquee-Setup",str("admin"));
  if(ap)Serial.println("Setup: http://192.168.4.1");
 }
 if(rebootAt){if(int32_t(millis()-rebootAt)>=0)ESP.restart();}
 else web.handleClient();
}
