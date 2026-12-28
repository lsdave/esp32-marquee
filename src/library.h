#pragma once
const char* bankName(int bank){return bank?"itemsB":"itemsA";}
void loadMessages(){
 auto key=bankName(cfg["bank"].as<int>());
 if(prefs.getBytesLength(key)==sizeof messages)prefs.getBytes(key,messages,sizeof messages);
}
void exportMessages(JsonDocument& d){
 JsonArray a=d.createNestedArray("messages");
 for(auto &m:messages){
  if(!*m.text){a.add(nullptr);continue;}
  auto o=a.createNestedObject();
  o["text"]=m.text;o["icon"]=m.icon;o["animated"]=m.animated;
  o["scroll"]=m.scroll;o["seconds"]=m.seconds;o["speed"]=m.speed;
  String pixels;pixels.reserve(256);
  for(auto color:m.art){char hex[5];snprintf(hex,sizeof hex,"%04x",unsigned(color));pixels+=hex;}
  o["art"]=pixels;
 }
}
bool storeMessages(JsonDocument& d,JsonArray a){
 if(a.size()!=slots)return false;
 static Message pending[slots];
 memset(pending,0,sizeof pending);
 for(unsigned i=0;i<slots;i++){
  if(a[i].isNull())continue;
  JsonObject o=a[i].as<JsonObject>();
  const char*t=o["text"]|"",*art=o["art"]|"";
  if(!asciiText(t,120)||strlen(art)!=256||strspn(art,"0123456789abcdefABCDEF")!=256)return false;
  auto range=[&](const char*k,int lo,int hi){return o[k].is<int>()&&o[k]>=lo&&o[k]<=hi;};
  if(!range("icon",0,9)||!range("scroll",0,1)||!range("animated",0,6)||!range("seconds",1,120)||!(range("speed",0,0)||range("speed",20,300)))return false;
  auto &m=pending[i];
  strcpy(m.text,t);m.icon=o["icon"];m.animated=o["animated"];m.scroll=o["scroll"];m.seconds=o["seconds"];m.speed=o["speed"];
  for(int j=0;j<64;j++){char h[5]={};memcpy(h,art+4*j,4);m.art[j]=strtoul(h,nullptr,16);}
 }
 if(!memcmp(pending,messages,sizeof messages))return true;
 int bank=1-cfg["bank"].as<int>();
 if(prefs.putBytes(bankName(bank),pending,sizeof pending)!=sizeof pending)return false;
 d["bank"]=bank;
 return true;
}
