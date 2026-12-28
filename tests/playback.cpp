#include "../src/playback.h"
#include <cassert>
int main(){
 Playback p;
 p.start=100;
 char bad[]="wrong 3 Test",ok[]="abc 2 Hello",replace[]="abc 1 Next",clear[]="abc CLEAR",huge[]="abc 301 Bad",aut[]="abc 0 A long announcement";
 assert(!p.receive(bad,"abc",200));
 assert(p.receive(ok,"abc",300));
 assert(!p.receive(huge,"abc",400));
 assert(p.age(600)==300 && p.active);
 assert(p.receive(replace,"abc",600));
 assert(!strcmp(p.alert.text,"Next"));
 assert(p.age(1599)==999 && p.active);
 assert(p.age(1600)==200 && !p.active);
 assert(p.receive(aut,"abc",1700)&&p.alert.duration>6000);
 assert(p.receive(clear,"abc",1800)&&p.age(1800)==300&&!p.active);
 p.start=UINT32_MAX-200;
 p.receive(replace,"abc",UINT32_MAX-99);
 assert(p.age(900)==101&&!p.active);
}
